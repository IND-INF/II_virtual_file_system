#ifndef MY_IDICTIONARY_H
#define MY_IDICTIONARY_H

#include "Array.h"

namespace my {

template<typename K, typename V>
class IDictionary {
public:
    virtual ~IDictionary() = default;

    virtual void put(const K& key, const V& value) = 0;
    virtual bool has(const K& key) const = 0;
    virtual V& at(const K& key) = 0;
    virtual const V& at(const K& key) const = 0;
    virtual bool remove(const K& key) = 0;

    virtual std::uint64_t size() const = 0;
    virtual void clear() = 0;
    virtual Array<K> keys() const = 0;
};

} // namespace my

#endif // MY_IDICTIONARY_H