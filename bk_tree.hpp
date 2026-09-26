#ifndef BK_TREE_HPP
#define BK_TREE_HPP

#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include <algorithm>
#include "qwerty_spatial.hpp"

struct BKResult {
    std::string word;
    int frequency;
    int scaledDistance;     // Scaled integer distance (e.g. 5 = 0.5 unit)
    double spatialDistance; // Unscaled double distance (e.g. 0.5 unit)
};

struct BKNode {
    std::string word;
    int frequency;
    std::unordered_map<int, std::unique_ptr<BKNode>> children;

    BKNode(std::string w, int f) : word(w), frequency(f) {}
};

class BKTree {
private:
    std::unique_ptr<BKNode> root;
    QwertySpatial spatialMetric;
    size_t totalNodes;
    mutable size_t nodesEvaluatedLastSearch;

    void insertNode(BKNode* node, const std::string& word, int frequency) {
        int dist = spatialMetric.getScaledWeightedLevenshtein(node->word, word);
        if (dist == 0) return; // Duplicate word

        auto it = node->children.find(dist);
        if (it == node->children.end()) {
            node->children[dist] = std::make_unique<BKNode>(word, frequency);
            totalNodes++;
        } else {
            insertNode(it->second.get(), word, frequency);
        }
    }

    void searchNode(const BKNode* node, const std::string& target, int maxScaledTolerance, std::vector<BKResult>& results) const {
        if (!node) return;
        nodesEvaluatedLastSearch++;

        int dist = spatialMetric.getScaledWeightedLevenshtein(node->word, target);
        
        if (dist <= maxScaledTolerance) {
            results.push_back({
                node->word,
                node->frequency,
                dist,
                QwertySpatial::toUnscaledDistance(dist)
            });
        }

        // Triangle Inequality Branch Pruning!
        // A child node at edge weight 'k' can only contain words within 'maxScaledTolerance' if:
        // dist - maxScaledTolerance <= k <= dist + maxScaledTolerance
        int low = dist - maxScaledTolerance;
        int high = dist + maxScaledTolerance;

        for (const auto& [edgeWeight, child] : node->children) {
            if (edgeWeight >= low && edgeWeight <= high) {
                searchNode(child.get(), target, maxScaledTolerance, results);
            }
        }
    }

public:
    BKTree() : root(nullptr), totalNodes(0), nodesEvaluatedLastSearch(0) {}

    void insert(const std::string& word, int frequency = 1) {
        if (word.empty()) return;
        if (!root) {
            root = std::make_unique<BKNode>(word, frequency);
            totalNodes = 1;
        } else {
            insertNode(root.get(), word, frequency);
        }
    }

    std::vector<BKResult> search(const std::string& target, int maxScaledTolerance = 20) const {
        nodesEvaluatedLastSearch = 0;
        std::vector<BKResult> results;
        if (!root || target.empty()) return results;

        searchNode(root.get(), target, maxScaledTolerance, results);

        // Sort by spatial distance ascending, then frequency descending
        std::sort(results.begin(), results.end(), [](const BKResult& a, const BKResult& b) {
            if (a.scaledDistance != b.scaledDistance) {
                return a.scaledDistance < b.scaledDistance;
            }
            return a.frequency > b.frequency;
        });

        return results;
    }

    size_t getTotalNodes() const {
        return totalNodes;
    }

    size_t getNodesEvaluatedInLastSearch() const {
        return nodesEvaluatedLastSearch;
    }

    const QwertySpatial& getSpatialMetric() const {
        return spatialMetric;
    }
};

#endif // BK_TREE_HPP
