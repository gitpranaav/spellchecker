#ifndef HTTP_SERVER_HPP
#define HTTP_SERVER_HPP

#include <iostream>
#include <string>
#include <sstream>
#include <thread>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    typedef SOCKET SocketType;
    #define CLOSE_SOCKET(s) closesocket(s)
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    typedef int SocketType;
    #define INVALID_SOCKET (-1)
    #define SOCKET_ERROR (-1)
    #define CLOSE_SOCKET(s) close(s)
#endif

#include "search_engine.hpp"

class HttpServer {
private:
    int port;
    SearchEngine& engine;
    SocketType listenSocket;
    bool isRunning;

    std::string escapeJson(const std::string& s) {
        std::ostringstream o;
        for (char c : s) {
            if (c == '"') o << "\\\"";
            else if (c == '\\') o << "\\\\";
            else if (c == '\b') o << "\\b";
            else if (c == '\f') o << "\\f";
            else if (c == '\n') o << "\\n";
            else if (c == '\r') o << "\\r";
            else if (c == '\t') o << "\\t";
            else o << c;
        }
        return o.str();
    }

    std::string buildJsonResponse(const QueryResponse& resp) {
        std::ostringstream json;
        json << "{\n";
        json << "  \"query\": \"" << escapeJson(resp.query) << "\",\n";
        json << "  \"latency_us\": " << resp.latencyMicroseconds << ",\n";
        json << "  \"latency_ms\": " << (resp.latencyMicroseconds / 1000.0) << ",\n";
        json << "  \"cache_hit\": " << (resp.cacheHit ? "true" : "false") << ",\n";
        json << "  \"bk_nodes_evaluated\": " << resp.bkNodesEvaluated << ",\n";
        json << "  \"suggestions\": [\n";

        for (size_t i = 0; i < resp.suggestions.size(); ++i) {
            const auto& item = resp.suggestions[i];
            json << "    {\n";
            json << "      \"rank\": " << (i + 1) << ",\n";
            json << "      \"word\": \"" << escapeJson(item.word) << "\",\n";
            json << "      \"frequency\": " << item.frequency << ",\n";
            json << "      \"spatial_distance\": " << item.spatialDistance << ",\n";
            json << "      \"composite_score\": " << item.compositeScore << ",\n";
            json << "      \"match_type\": \"" << item.matchType << "\"\n";
            json << "    }" << (i + 1 < resp.suggestions.size() ? "," : "") << "\n";
        }
        json << "  ]\n";
        json << "}\n";
        return json.str();
    }

    std::string buildStatsJson() {
        auto stats = engine.getCacheStats();
        std::ostringstream json;
        json << "{\n";
        json << "  \"trie_words_loaded\": " << engine.getTrieWordCount() << ",\n";
        json << "  \"bk_tree_nodes\": " << engine.getBKTreeNodeCount() << ",\n";
        json << "  \"lru_cache_size\": " << stats.size << ",\n";
        json << "  \"lru_cache_capacity\": " << stats.capacity << ",\n";
        json << "  \"lru_cache_hits\": " << stats.hits << ",\n";
        json << "  \"lru_cache_misses\": " << stats.misses << ",\n";
        json << "  \"lru_cache_hit_ratio_pct\": " << stats.hitRatio << "\n";
        json << "}\n";
        return json.str();
    }

    void handleClient(SocketType clientSocket) {
        char buffer[4096] = {0};
        int bytesRead = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytesRead <= 0) {
            CLOSE_SOCKET(clientSocket);
            return;
        }

        std::string request(buffer, bytesRead);
        std::istringstream reqStream(request);
        std::string method, path, protocol;
        reqStream >> method >> path >> protocol;

        std::string httpResponse;
        std::string body;
        std::string status = "HTTP/1.1 200 OK\r\n";

        if (path.rfind("/api/autocomplete", 0) == 0) {
            std::string queryParam = "";
            size_t qpos = path.find("q=");
            if (qpos != std::string::npos) {
                queryParam = path.substr(qpos + 2);
                size_t amppos = queryParam.find('&');
                if (amppos != std::string::npos) {
                    queryParam = queryParam.substr(0, amppos);
                }
            }

            QueryResponse resp = engine.search(queryParam);
            body = buildJsonResponse(resp);
        } else if (path == "/api/stats") {
            body = buildStatsJson();
        } else {
            body = "{\n  \"service\": \"AutoSearch Engine C++ REST API\",\n  \"status\": \"running\",\n  \"endpoints\": [\"/api/autocomplete?q=gut\", \"/api/stats\"]\n}\n";
        }

        std::ostringstream respStream;
        respStream << status;
        respStream << "Content-Type: application/json\r\n";
        respStream << "Access-Control-Allow-Origin: *\r\n";
        respStream << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
        respStream << "Access-Control-Allow-Headers: *\r\n";
        respStream << "Content-Length: " << body.size() << "\r\n";
        respStream << "Connection: close\r\n\r\n";
        respStream << body;

        httpResponse = respStream.str();
        send(clientSocket, httpResponse.c_str(), static_cast<int>(httpResponse.size()), 0);
        CLOSE_SOCKET(clientSocket);
    }

public:
    HttpServer(int portNum, SearchEngine& eng)
        : port(portNum), engine(eng), listenSocket(INVALID_SOCKET), isRunning(false) {}

    ~HttpServer() {
        stop();
    }

    bool start() {
#ifdef _WIN32
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            std::cerr << "WSAStartup failed." << std::endl;
            return false;
        }
#endif

        listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (listenSocket == INVALID_SOCKET) {
            std::cerr << "Socket creation failed." << std::endl;
#ifdef _WIN32
            WSACleanup();
#endif
            return false;
        }

        int opt = 1;
#ifdef _WIN32
        setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
#else
        setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

        sockaddr_in serverAddr;
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_addr.s_addr = INADDR_ANY;
        serverAddr.sin_port = htons(port);

        if (bind(listenSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
            std::cerr << "Bind failed on port " << port << std::endl;
            CLOSE_SOCKET(listenSocket);
#ifdef _WIN32
            WSACleanup();
#endif
            return false;
        }

        if (listen(listenSocket, SOMAXCONN) == SOCKET_ERROR) {
            std::cerr << "Listen failed." << std::endl;
            CLOSE_SOCKET(listenSocket);
#ifdef _WIN32
            WSACleanup();
#endif
            return false;
        }

        isRunning = true;
        std::cout << "\n=======================================================\n";
        std::cout << " [HTTP REST API SERVER STARTED] listening on http://localhost:" << port << "\n";
        std::cout << " Try: http://localhost:" << port << "/api/autocomplete?q=gut\n";
        std::cout << " Try: http://localhost:" << port << "/api/stats\n";
        std::cout << "=======================================================\n\n";

        while (isRunning) {
            SocketType clientSocket = accept(listenSocket, NULL, NULL);
            if (clientSocket == INVALID_SOCKET) {
                if (!isRunning) break;
                continue;
            }
            std::thread(&HttpServer::handleClient, this, clientSocket).detach();
        }

        return true;
    }

    void stop() {
        if (isRunning) {
            isRunning = false;
            if (listenSocket != INVALID_SOCKET) {
                CLOSE_SOCKET(listenSocket);
                listenSocket = INVALID_SOCKET;
            }
#ifdef _WIN32
            WSACleanup();
#endif
        }
    }
};

#endif // HTTP_SERVER_HPP
