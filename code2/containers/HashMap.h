#ifndef MY_HASHMAP_H
#define MY_HASHMAP_H

#include "IDictionary.h"
#include "Pair.h"

namespace my {

template<typename K, typename V>
class HashMap : public IDictionary<K, V> {
public:
    HashMap();
    HashMap(const HashMap& other);
    HashMap& operator=(const HashMap& other);
    ~HashMap() override;

    void put(const K& key, const V& value) override;
    bool has(const K& key) const override;
    V& at(const K& key) override;
    const V& at(const K& key) const override;
    bool remove(const K& key) override;

    std::uint64_t size() const override;
    void clear() override;
    Array<K> keys() const override;

private:
    using Bucket = Array<Pair<K, V>>;

    Array<Bucket> buckets_;
    std::uint64_t size_;

    static constexpr double kMaxLoadFactor = 0.75;
    static constexpr std::uint64_t kInitialBuckets = 16;

    std::uint64_t bucketFor(const K& key) const;
    void rehashIfNeeded();
};

} // namespace my

#include "HashMap.tpp"

#endif // MY_HASHMAP_H