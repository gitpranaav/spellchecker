#ifndef LRU_CACHE_HPP
#define LRU_CACHE_HPP

#include <unordered_map>
#include <list>
#include <mutex>
#include <utility>
#include <cstddef>

template <typename Key, typename Value>
class ThreadSafeLRUCache {
private:
    size_t capacity;
    size_t hitCount;
    size_t missCount;
    mutable std::mutex cacheMutex;

    // Doubly linked list storing (Key, Value) pairs
    std::list<std::pair<Key, Value>> itemsList;

    // Hash map mapping Key to list iterator for O(1) lookup and update
    std::unordered_map<Key, typename std::list<std::pair<Key, Value>>::iterator> itemsMap;

public:
    explicit ThreadSafeLRUCache(size_t cap = 500)
        : capacity(cap), hitCount(0), missCount(0) {}

    bool get(const Key& key, Value& value) {
        std::lock_guard<std::mutex> lock(cacheMutex);
        auto it = itemsMap.find(key);
        if (it == itemsMap.end()) {
            missCount++;
            return false;
        }

        // Move the accessed key-value pair to the front (Most Recently Used)
        itemsList.splice(itemsList.begin(), itemsList, it->second);
        value = it->second->second;
        hitCount++;
        return true;
    }

    void put(const Key& key, const Value& value) {
        std::lock_guard<std::mutex> lock(cacheMutex);
        auto it = itemsMap.find(key);

        if (it != itemsMap.end()) {
            // Update existing entry and move to front
            it->second->second = value;
            itemsList.splice(itemsList.begin(), itemsList, it->second);
            return;
        }

        // Evict Least Recently Used (LRU) item from back if full
        if (itemsMap.size() >= capacity) {
            auto lruPair = itemsList.back();
            itemsMap.erase(lruPair.first);
            itemsList.pop_back();
        }

        // Insert new item at front
        itemsList.push_front({key, value});
        itemsMap[key] = itemsList.begin();
    }

    void clear() {
        std::lock_guard<std::mutex> lock(cacheMutex);
        itemsList.clear();
        itemsMap.clear();
        hitCount = 0;
        missCount = 0;
    }

    struct CacheStats {
        size_t size;
        size_t capacity;
        size_t hits;
        size_t misses;
        double hitRatio;
    };

    CacheStats getStats() const {
        std::lock_guard<std::mutex> lock(cacheMutex);
        size_t total = hitCount + missCount;
        double ratio = (total > 0) ? (static_cast<double>(hitCount) / total) * 100.0 : 0.0;
        return { itemsMap.size(), capacity, hitCount, missCount, ratio };
    }
};

#endif // LRU_CACHE_HPP
