#ifndef TRIE_HPP
#define TRIE_HPP

#include <iostream>
#include <unordered_map>
#include <vector>
#include <string>
#include <memory>
#include <fstream>
#include <algorithm>

struct TrieNode {
    std::unordered_map<char, std::unique_ptr<TrieNode>> children;
    bool isEndOfWord;
    int frequency;

    TrieNode() : isEndOfWord(false), frequency(0) {}
};

class Trie {
private:
    std::unique_ptr<TrieNode> root;
    size_t totalWords;

    void collectWords(const TrieNode* node, std::string currentWord, std::vector<std::pair<std::string, int>>& results) const {
        if (!node) return;

        if (node->isEndOfWord) {
            results.push_back({currentWord, node->frequency});
        }

        for (const auto& [ch, childNode] : node->children) {
            collectWords(childNode.get(), currentWord + ch, results);
        }
    }

    void saveNode(std::ofstream& file, const TrieNode* node, const std::string& currentWord) const {
        if (!node) return;

        if (node->isEndOfWord) {
            file << currentWord << " " << node->frequency << "\n";
        }
        for (const auto& [ch, childNode] : node->children) {
            saveNode(file, childNode.get(), currentWord + ch);
        }
    }

public:
    Trie() : root(std::make_unique<TrieNode>()), totalWords(0) {}

    // Inserts a word into the Trie with an optional initial frequency
    void insert(const std::string& word, int initialFreq = 1) {
        if (word.empty()) return;

        TrieNode* node = root.get();
        for (char ch : word) {
            ch = static_cast<char>(std::tolower(ch));
            if (node->children.find(ch) == node->children.end()) {
                node->children[ch] = std::make_unique<TrieNode>();
            }
            node = node->children[ch].get();
        }

        if (!node->isEndOfWord) {
            node->isEndOfWord = true;
            node->frequency = initialFreq;
            totalWords++;
        } else {
            node->frequency += initialFreq;
        }
    }

    // Searches for exact word match and returns true if found
    bool searchWord(const std::string& word, int& outFreq) const {
        const TrieNode* node = root.get();
        for (char ch : word) {
            ch = static_cast<char>(std::tolower(ch));
            auto it = node->children.find(ch);
            if (it == node->children.end()) {
                outFreq = 0;
                return false;
            }
            node = it->second.get();
        }
        if (node->isEndOfWord) {
            outFreq = node->frequency;
            return true;
        }
        outFreq = 0;
        return false;
    }

    // Increment word frequency
    void incrementFrequency(const std::string& word) {
        insert(word, 1);
    }

    // Finds all completions starting with prefix
    std::vector<std::pair<std::string, int>> searchPrefix(const std::string& prefix) const {
        const TrieNode* node = root.get();
        for (char ch : prefix) {
            ch = static_cast<char>(std::tolower(ch));
            auto it = node->children.find(ch);
            if (it == node->children.end()) {
                return {};
            }
            node = it->second.get();
        }

        std::vector<std::pair<std::string, int>> results;
        collectWords(node, prefix, results);

        // Sort by frequency descending
        std::sort(results.begin(), results.end(), [](const auto& a, const auto& b) {
            return a.second > b.second;
        });

        return results;
    }

    size_t getTotalWords() const {
        return totalWords;
    }

    void loadFromFile(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) return;

        std::string word;
        int freq;
        while (file >> word) {
            if (file >> freq) {
                insert(word, freq);
            } else {
                insert(word, 1);
                file.clear();
            }
        }
        file.close();
    }

    void saveToFile(const std::string& filename) const {
        std::ofstream file(filename);
        if (!file.is_open()) return;
        saveNode(file, root.get(), "");
        file.close();
    }
};

#endif // TRIE_HPP
