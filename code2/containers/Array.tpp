#ifndef MY_ARRAY_TPP
#define MY_ARRAY_TPP

#include <stdexcept>

namespace my {

namespace {

template<typename T>
T* arrayAllocate(std::uint64_t n) {
    return n > 0 ? new T[n]() : nullptr;
}

template<typename T>
void arrayDeallocate(T* p) {
    delete[] p;
}

} // namespace

template<typename T>
Array<T>::Array() : data_(nullptr), size_(0), capacity_(0) {}

template<typename T>
Array<T>::Array(std::uint64_t initialSize) : data_(arrayAllocate<T>(initialSize)), size_(initialSize),
                                             capacity_(initialSize) {}

template<typename T>
Array<T>::Array(const Array& other) : data_(nullptr), size_(0), capacity_(0) {
    T* newData = arrayAllocate<T>(other.size_);
    try {
        for (std::uint64_t i = 0; i < other.size_; ++i) {
            newData[i] = other.data_[i];
        }
    } catch (...) {
        arrayDeallocate(newData);
        throw;
    }
    data_ = newData;
    size_ = other.size_;
    capacity_ = other.size_;
}

template<typename T>
Array<T>& Array<T>::operator=(const Array& other) {
    if (this != &other) {
        T* newData = arrayAllocate<T>(other.size_);
        try {
            for (std::uint64_t i = 0; i < other.size_; ++i) {
                newData[i] = other.data_[i];
            }
        } catch (...) {
            arrayDeallocate(newData);
            throw;
        }
        arrayDeallocate(data_);
        data_ = newData;
        size_ = other.size_;
        capacity_ = other.size_;
    }
    return *this;
}

template<typename T>
Array<T>::~Array() {
    arrayDeallocate(data_);
}

template<typename T>
void Array<T>::growIfNeeded() {
    if (size_ < capacity_) return;
    const std::uint64_t newCap = (capacity_ == 0) ? 4 : capacity_ * 2;
    T* newData = arrayAllocate<T>(newCap);
    try {
        for (std::uint64_t i = 0; i < size_; ++i) {
            newData[i] = data_[i];
        }
    } catch (...) {
        arrayDeallocate(newData);
        throw;
    }
    arrayDeallocate(data_);
    data_ = newData;
    capacity_ = newCap;
}

template<typename T>
void Array<T>::push_back(const T& value) {
    growIfNeeded();
    data_[size_++] = value;
}

template<typename T>
void Array<T>::pop_back() {
    if (size_ == 0) {
        throw std::out_of_range("Array::pop_back: empty");
    }
    --size_;
}

template<typename T>
void Array<T>::pop_back(std::uint64_t count) {
    if (count == 0) {
        return;
    }
    if (count > size_) {
        throw std::out_of_range(
            "Array::pop_back: count exceeds size");
    }
    const std::uint64_t newSize = size_ - count;
    size_ = newSize;
}

template<typename T>
void Array<T>::clear() {
    size_ = 0;
}

template<typename T>
T& Array<T>::operator[](std::uint64_t i) { return data_[i]; }

template<typename T>
const T& Array<T>::operator[](std::uint64_t i) const { return data_[i]; }

template<typename T>
T& Array<T>::front() { return data_[0]; }

template<typename T>
const T& Array<T>::front() const { return data_[0]; }

template<typename T>
T& Array<T>::back() { return data_[size_ - 1]; }

template<typename T>
const T& Array<T>::back() const { return data_[size_ - 1]; }

template<typename T>
std::uint64_t Array<T>::size() const { return size_; }

template<typename T>
bool Array<T>::empty() const { return size_ == 0; }

} // namespace my

#endif // MY_ARRAY_TPP