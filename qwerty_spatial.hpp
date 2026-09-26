#ifndef QWERTY_SPATIAL_HPP
#define QWERTY_SPATIAL_HPP

#include <string>
#include <unordered_map>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cctype>

// 2D Spatial Coordinate representation of a key on QWERTY layout
struct KeyPoint {
    double x;
    double y;
};

class QwertySpatial {
private:
    std::unordered_map<char, KeyPoint> keyMap;

public:
    QwertySpatial() {
        // Row 0 (q, w, e, r, t, y, u, i, o, p)
        keyMap['q'] = {0.0, 0.0}; keyMap['w'] = {1.0, 0.0}; keyMap['e'] = {2.0, 0.0};
        keyMap['r'] = {3.0, 0.0}; keyMap['t'] = {4.0, 0.0}; keyMap['y'] = {5.0, 0.0};
        keyMap['u'] = {6.0, 0.0}; keyMap['i'] = {7.0, 0.0}; keyMap['o'] = {8.0, 0.0};
        keyMap['p'] = {9.0, 0.0};

        // Row 1 (a, s, d, f, g, h, j, k, l) - Staggered offset 0.5
        keyMap['a'] = {0.5, 1.0}; keyMap['s'] = {1.5, 1.0}; keyMap['d'] = {2.5, 1.0};
        keyMap['f'] = {3.5, 1.0}; keyMap['g'] = {4.5, 1.0}; keyMap['h'] = {5.5, 1.0};
        keyMap['j'] = {6.5, 1.0}; keyMap['k'] = {7.5, 1.0}; keyMap['l'] = {8.5, 1.0};

        // Row 2 (z, x, c, v, b, n, m) - Staggered offset 1.0
        keyMap['z'] = {1.0, 2.0}; keyMap['x'] = {2.0, 2.0}; keyMap['c'] = {3.0, 2.0};
        keyMap['v'] = {4.0, 2.0}; keyMap['b'] = {5.0, 2.0}; keyMap['n'] = {6.0, 2.0};
        keyMap['m'] = {7.0, 2.0};
    }

    // Calculates raw Euclidean distance between two key characters
    double getRawKeyDistance(char c1, char c2) const {
        c1 = static_cast<char>(std::tolower(c1));
        c2 = static_cast<char>(std::tolower(c2));

        if (c1 == c2) return 0.0;

        auto it1 = keyMap.find(c1);
        auto it2 = keyMap.find(c2);

        if (it1 != keyMap.end() && it2 != keyMap.end()) {
            double dx = it1->second.x - it2->second.x;
            double dy = it1->second.y - it2->second.y;
            return std::sqrt(dx * dx + dy * dy);
        }
        return 2.5; // Default distance penalty for non-alphanumeric/special characters
    }

    // Gets substitution cost scaled by 10 (returns integer metric for BK-Tree integer edge branching)
    // Adjacent key (~1.0 Euclidean distance) -> cost ~ 5 (0.5 unit)
    // Far key (~2.0+ Euclidean distance)     -> cost ~ 15 (1.5 units)
    int getScaledSubstitutionCost(char c1, char c2) const {
        if (c1 == c2) return 0;
        double rawDist = getRawKeyDistance(c1, c2);
        
        // Adjacent keys (dist <= 1.2) get cost 5 (0.5 scaled)
        // Diagonal/Near keys get cost proportional to distance up to max 15 (1.5 scaled)
        double cost = std::min(1.5, 0.5 * rawDist);
        return static_cast<int>(std::round(cost * 10.0));
    }

    // Unscaled floating point spatial distance for score metrics
    double getSpatialDistance(char c1, char c2) const {
        if (c1 == c2) return 0.0;
        double rawDist = getRawKeyDistance(c1, c2);
        return std::min(1.5, 0.5 * rawDist);
    }

    // Weighted Levenshtein Distance DP returning scaled integer distance
    int getScaledWeightedLevenshtein(const std::string& s1, const std::string& s2) const {
        int len1 = static_cast<int>(s1.size());
        int len2 = static_cast<int>(s2.size());

        std::vector<std::vector<int>> dp(len1 + 1, std::vector<int>(len2 + 1));

        // Insertion / Deletion base cost = 10 (1.0 scaled)
        for (int i = 0; i <= len1; ++i) dp[i][0] = i * 10;
        for (int j = 0; j <= len2; ++j) dp[0][j] = j * 10;

        for (int i = 1; i <= len1; ++i) {
            for (int j = 1; j <= len2; ++j) {
                int subCost = getScaledSubstitutionCost(s1[i - 1], s2[j - 1]);
                dp[i][j] = std::min({
                    dp[i - 1][j] + 10,          // Deletion
                    dp[i][j - 1] + 10,          // Insertion
                    dp[i - 1][j - 1] + subCost  // Spatial Substitution
                });
            }
        }
        return dp[len1][len2];
    }

    // Converts scaled integer distance back to human-readable floating point spatial distance
    static double toUnscaledDistance(int scaledDist) {
        return static_cast<double>(scaledDist) / 10.0;
    }
};

#endif // QWERTY_SPATIAL_HPP
