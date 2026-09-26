#ifndef SEARCH_ENGINE_HPP
#define SEARCH_ENGINE_HPP

#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <algorithm>
#include <unordered_set>

#include "trie.hpp"
#include "bk_tree.hpp"
#include "lru_cache.hpp"
#include "qwerty_spatial.hpp"

struct SearchResult {
    std::string word;
    int frequency;
    double spatialDistance; // Key distance metric (e.g. 0.5 for adjacent keys)
    double compositeScore;  // Composite ranking score
    std::string matchType;  // "EXACT_PREFIX" or "SPATIAL_FUZZY"
};

struct QueryResponse {
    std::string query;
    std::vector<SearchResult> suggestions;
    double latencyMicroseconds;
    bool cacheHit;
    size_t bkNodesEvaluated;
};

class SearchEngine {
private:
    Trie trie;
    BKTree bkTree;
    ThreadSafeLRUCache<std::string, std::vector<SearchResult>> lruCache;
    QwertySpatial spatialMetric;

public:
    explicit SearchEngine(size_t cacheCapacity = 500)
        : lruCache(cacheCapacity) {}

    // Loads dictionary dataset file into Trie and BK-Tree indices
    bool loadDataset(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) return false;

        std::string word;
        int freq;
        size_t count = 0;

        while (file >> word) {
            if (file >> freq) {
                trie.insert(word, freq);
                bkTree.insert(word, freq);
            } else {
                trie.insert(word, 1);
                bkTree.insert(word, 1);
                file.clear();
            }
            count++;
        }
        file.close();
        return count > 0;
    }

    QueryResponse search(const std::string& queryInput, size_t maxSuggestions = 10) {
        auto startTime = std::chrono::high_resolution_clock::now();

        std::string input = queryInput;
        // Convert input to lowercase
        std::transform(input.begin(), input.end(), input.begin(), [](unsigned char c) {
            return std::tolower(c);
        });

        QueryResponse response;
        response.query = input;
        response.cacheHit = false;
        response.bkNodesEvaluated = 0;

        if (input.empty()) {
            response.latencyMicroseconds = 0.0;
            return response;
        }

        // 1. Check LRU Cache
        std::vector<SearchResult> cachedResults;
        if (lruCache.get(input, cachedResults)) {
            response.suggestions = cachedResults;
            response.cacheHit = true;
            auto endTime = std::chrono::high_resolution_clock::now();
            response.latencyMicroseconds = std::chrono::duration<double, std::micro>(endTime - startTime).count();
            return response;
        }

        std::vector<SearchResult> finalResults;
        std::unordered_set<std::string> seenWords;

        // 2. Trie Prefix Lookup (Exact Prefix Matching)
        auto prefixMatches = trie.searchPrefix(input);
        for (const auto& [word, freq] : prefixMatches) {
            double distance = spatialMetric.getSpatialDistance(input.back(), word[std::min(input.size() - 1, word.size() - 1)]);
            double score = 100.0 + freq; // Higher baseline priority for exact prefix match

            finalResults.push_back({
                word,
                freq,
                0.0, // Exact prefix has 0 spatial distance error
                score,
                "EXACT_PREFIX"
            });
            seenWords.insert(word);
            if (finalResults.size() >= maxSuggestions) break;
        }

        // 3. BK-Tree Fuzzy Lookup (Spatial QWERTY Key Distance Matching)
        // Invoked if prefix matches are fewer than maxSuggestions
        if (finalResults.size() < maxSuggestions) {
            // Search BK-Tree within max tolerance distance of 20 (scaled 2.0 key distance)
            auto bkResults = bkTree.search(input, 20);
            response.bkNodesEvaluated = bkTree.getNodesEvaluatedInLastSearch();

            for (const auto& res : bkResults) {
                if (seenWords.find(res.word) != seenWords.end()) continue;

                // Composite score formula: higher frequency & lower spatial key distance = higher score
                double score = (res.frequency * 10.0) / (res.spatialDistance + 0.5);

                finalResults.push_back({
                    res.word,
                    res.frequency,
                    res.spatialDistance,
                    score,
                    "SPATIAL_FUZZY"
                });
                seenWords.insert(res.word);
                if (finalResults.size() >= maxSuggestions * 2) break;
            }
        }

        // 4. Sort aggregated results by composite score descending
        std::sort(finalResults.begin(), finalResults.end(), [](const SearchResult& a, const SearchResult& b) {
            if (a.matchType != b.matchType) {
                // Exact prefix gets priority over spatial fuzzy
                return a.matchType == "EXACT_PREFIX";
            }
            if (std::abs(a.compositeScore - b.compositeScore) > 0.001) {
                return a.compositeScore > b.compositeScore;
            }
            return a.spatialDistance < b.spatialDistance;
        });

        if (finalResults.size() > maxSuggestions) {
            finalResults.resize(maxSuggestions);
        }

        // 5. Store in LRU Cache
        lruCache.put(input, finalResults);

        response.suggestions = finalResults;
        auto endTime = std::chrono::high_resolution_clock::now();
        response.latencyMicroseconds = std::chrono::duration<double, std::micro>(endTime - startTime).count();

        return response;
    }

    void learnWord(const std::string& word) {
        trie.incrementFrequency(word);
        bkTree.insert(word, 1);
        lruCache.clear(); // Clear cache when dictionary updates
    }

    size_t getTrieWordCount() const {
        return trie.getTotalWords();
    }

    size_t getBKTreeNodeCount() const {
        return bkTree.getTotalNodes();
    }

    auto getCacheStats() const {
        return lruCache.getStats();
    }
};

#endif // SEARCH_ENGINE_HPP
