#ifndef TRANSACTIONUTILS_H
#define TRANSACTIONUTILS_H

#include <vector>

template <typename T, typename Predicate>
std::vector<T> filterRecords(const std::vector<T>& records, Predicate pred) {
    std::vector<T> out;
    for (const auto& r : records) {
        if (pred(r)) {
            out.push_back(r);
        }
    }
    return out;
}

#endif
