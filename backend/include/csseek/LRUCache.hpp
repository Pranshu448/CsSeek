// backend/include/csseek/LRUCache.hpp
#pragma once

#include <cstddef>
#include <cstdint>
#include <list>
#include <mutex>
#include <unordered_map>
#include <utility>

namespace csseek {

template <typename Key, typename Value>
class LRUCache {
public:
    explicit LRUCache(size_t capacity = 500) : capacity_(capacity) {}

    bool get(const Key& key, Value& out_value) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = map_.find(key);
        if (it == map_.end()) {
            ++misses_;
            return false;
        }

        // Move accessed item to the front (most recently used)
        items_.splice(items_.begin(), items_, it->second);
        out_value = it->second->second;
        ++hits_;
        return true;
    }

    void put(const Key& key, const Value& value) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (capacity_ == 0) return;

        auto it = map_.find(key);
        if (it != map_.end()) {
            it->second->second = value;
            items_.splice(items_.begin(), items_, it->second);
            return;
        }

        if (items_.size() >= capacity_) {
            const Key& oldest_key = items_.back().first;
            map_.erase(oldest_key);
            items_.pop_back();
        }

        items_.emplace_front(key, value);
        map_[key] = items_.begin();
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        items_.clear();
        map_.clear();
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return items_.size();
    }

    uint64_t hits() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return hits_;
    }

    uint64_t misses() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return misses_;
    }

private:
    size_t capacity_;
    std::list<std::pair<Key, Value>> items_;
    std::unordered_map<Key, typename std::list<std::pair<Key, Value>>::iterator> map_;
    mutable std::mutex mutex_;
    uint64_t hits_ = 0;
    uint64_t misses_ = 0;
};

}  // namespace csseek
