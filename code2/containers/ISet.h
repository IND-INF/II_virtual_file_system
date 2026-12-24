#ifndef MY_ISET_H
#define MY_ISET_H

#include "Array.h"

namespace my {

template<typename T>
class ISet {
public:
    virtual ~ISet() = default;

    virtual void add(const T& value) = 0;
    virtual bool has(const T& value) const = 0;
    virtual bool remove(const T& value) = 0;

    virtual std::uint64_t size() const = 0;
    virtual void clear() = 0;
    virtual Array<T> toArray() const = 0;
};

} // namespace my

#endif // MY_ISET_H