#ifndef MY_ARRAY_H
#define MY_ARRAY_H

#include <cstdint>

namespace my {

template<typename T>
class Array {
public:
    Array();
    explicit Array(std::uint64_t initialSize);
    Array(const Array& other);
    Array& operator=(const Array& other);
    ~Array();

    void push_back(const T& value);
    void pop_back();
    void pop_back(std::uint64_t count);
    void clear();

    T& operator[](std::uint64_t i);
    const T& operator[](std::uint64_t i) const;

    T& front();
    const T& front() const;
    T& back();
    const T& back() const;

    std::uint64_t size() const;
    bool empty() const;

private:
    T* data_;
    std::uint64_t size_;
    std::uint64_t capacity_;

    void growIfNeeded();
};

} // namespace my

#include "Array.tpp"

#endif // MY_ARRAY_H