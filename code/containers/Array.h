#ifndef MY_ARRAY_H
#define MY_ARRAY_H

#include <cstddef>

namespace my {

template<typename T>
class Array {
public:
    Array();
    explicit Array(std::size_t initialSize);
    Array(const Array& other);
    Array& operator=(const Array& other);
    ~Array();

    void push_back(const T& value);
    void pop_back();
    void clear();

    T& operator[](std::size_t i);
    const T& operator[](std::size_t i) const;

    T& front();
    const T& front() const;
    T& back();
    const T& back() const;

    std::size_t size() const;
    bool empty() const;

private:
    T* data_;
    std::size_t size_;
    std::size_t capacity_;

    void growIfNeeded();

    static T* allocate(std::size_t n);
    static void deallocate(T* p);
};

} // namespace my

#include "Array.tpp"

#endif // MY_ARRAY_H