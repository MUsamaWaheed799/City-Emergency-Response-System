#pragma once
#include <vector>

// Stable merge sort, O(n log n). Used by Kruskal.
template <class T, class Less>
void mergeSort(std::vector<T>& v, Less less) {
    std::vector<T> tmp(v);
    for (size_t w = 1; w < v.size(); w *= 2) {
        for (size_t lo = 0; lo < v.size(); lo += 2 * w) {
            size_t mid = lo + w < v.size() ? lo + w : v.size(), hi = lo + 2 * w < v.size() ? lo + 2 * w : v.size();
            size_t i = lo, j = mid, k = lo;
            while (i < mid && j < hi) tmp[k++] = less(v[j], v[i]) ? v[j++] : v[i++];
            while (i < mid) tmp[k++] = v[i++];
            while (j < hi) tmp[k++] = v[j++];
        }
        v = tmp;
    }
}
