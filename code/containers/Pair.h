#ifndef MY_PAIR_H
#define MY_PAIR_H

namespace my {

template<typename K, typename V>
struct Pair {
    K first;
    V second;

    Pair() : first(), second() {}
    Pair(const K& k, const V& v) : first(k), second(v) {}
};

} // namespace my

#endif // MY_PAIR_H