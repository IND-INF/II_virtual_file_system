#ifndef MY_HASHMAP_TPP
#define MY_HASHMAP_TPP

#include <functional>
#include <stdexcept>

namespace my {

template<typename K, typename V>
HashMap<K, V>::HashMap() : buckets_(kInitialBuckets), size_(0) {}

template<typename K, typename V>
HashMap<K, V>::HashMap(const HashMap& other) : buckets_(other.buckets_), size_(other.size_) {}

template<typename K, typename V>
HashMap<K, V>& HashMap<K, V>::operator=(const HashMap& other) {
    if (this != &other) {
        buckets_ = other.buckets_;
        size_ = other.size_;
    }
    return *this;
}

template<typename K, typename V>
HashMap<K, V>::~HashMap() = default;

template<typename K, typename V>
std::uint64_t HashMap<K, V>::bucketFor(const K& key) const {
    return std::hash<K>{}(key) % buckets_.size();
}

template<typename K, typename V>
void HashMap<K, V>::rehashIfNeeded() {
    const double load = static_cast<double>(size_) / static_cast<double>(buckets_.size());
    if (load <= kMaxLoadFactor) return;

    const std::uint64_t newCap = buckets_.size() * 2;
    Array<Bucket> newBuckets(newCap);

    for (std::uint64_t i = 0; i < buckets_.size(); ++i) {
        for (std::uint64_t j = 0; j < buckets_[i].size(); ++j) {
            const K& k = buckets_[i][j].first;
            const std::uint64_t idx = std::hash<K>{}(k) % newCap;
            newBuckets[idx].push_back(buckets_[i][j]);
        }
    }
    buckets_ = newBuckets;
}

template<typename K, typename V>
void HashMap<K, V>::put(const K& key, const V& value) {
    Bucket& bucket = buckets_[bucketFor(key)];
    for (std::uint64_t i = 0; i < bucket.size(); ++i) {
        if (bucket[i].first == key) {
            bucket[i].second = value;
            return;
        }
    }
    bucket.push_back(Pair<K, V>(key, value));
    ++size_;
    rehashIfNeeded();
}

template<typename K, typename V>
bool HashMap<K, V>::has(const K& key) const {
    const Bucket& bucket = buckets_[bucketFor(key)];
    for (std::uint64_t i = 0; i < bucket.size(); ++i) {
        if (bucket[i].first == key) return true;
    }
    return false;
}

template<typename K, typename V>
V& HashMap<K, V>::at(const K& key) {
    Bucket& bucket = buckets_[bucketFor(key)];
    for (std::uint64_t i = 0; i < bucket.size(); ++i) {
        if (bucket[i].first == key) return bucket[i].second;
    }
    throw std::out_of_range("HashMap::at: key not found");
}

template<typename K, typename V>
const V& HashMap<K, V>::at(const K& key) const {
    const Bucket& bucket = buckets_[bucketFor(key)];
    for (std::uint64_t i = 0; i < bucket.size(); ++i) {
        if (bucket[i].first == key) return bucket[i].second;
    }
    throw std::out_of_range("HashMap::at: key not found");
}

template<typename K, typename V>
bool HashMap<K, V>::remove(const K& key) {
    Bucket& bucket = buckets_[bucketFor(key)];
    for (std::uint64_t i = 0; i < bucket.size(); ++i) {
        if (bucket[i].first == key) {
            for (std::uint64_t j = i; j + 1 < bucket.size(); ++j) {
                bucket[j] = bucket[j + 1];
            }
            bucket.pop_back();
            --size_;
            return true;
        }
    }
    return false;
}

template<typename K, typename V>
std::uint64_t HashMap<K, V>::size() const {
    return size_;
}

template<typename K, typename V>
void HashMap<K, V>::clear() {
    for (std::uint64_t i = 0; i < buckets_.size(); ++i) {
        buckets_[i].clear();
    }
    size_ = 0;
}

template<typename K, typename V>
Array<K> HashMap<K, V>::keys() const {
    Array<K> result(size_);
    std::uint64_t idx = 0;
    for (std::uint64_t i = 0; i < buckets_.size(); ++i) {
        for (std::uint64_t j = 0; j < buckets_[i].size(); ++j) {
            result[idx++] = buckets_[i][j].first;
        }
    }
    return result;
}

} // namespace my

#endif // MY_HASHMAP_TPP