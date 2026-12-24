#ifndef MY_HASHSET_H
#define MY_HASHSET_H

#include "HashMap.h"
#include "ISet.h"

namespace my {

template<typename T>
class HashSet : public ISet<T> {
public:
    HashSet() = default;

    void add(const T& value) override;
    bool has(const T& value) const override;
    bool remove(const T& value) override;
    
    std::uint64_t size() const override;
    void clear() override;
    Array<T> toArray() const override;

private:
    HashMap<T, bool> map_;
};

} // namespace my

#include "HashSet.tpp"

#endif // MY_HASHSET_H