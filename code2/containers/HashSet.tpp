#ifndef MY_HASHSET_TPP
#define MY_HASHSET_TPP

namespace my {

template<typename T>
void HashSet<T>::add(const T& value) {
    map_.put(value, true);
}

template<typename T>
bool HashSet<T>::has(const T& value) const {
    return map_.has(value);
}

template<typename T>
bool HashSet<T>::remove(const T& value) {
    return map_.remove(value);
}

template<typename T>
std::uint64_t HashSet<T>::size() const {
    return map_.size();
}

template<typename T>
void HashSet<T>::clear() {
    map_.clear();
}

template<typename T>
Array<T> HashSet<T>::toArray() const {
    return map_.keys();
}

} // namespace my

#endif // MY_HASHSET_TPP