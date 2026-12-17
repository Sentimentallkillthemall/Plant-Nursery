#pragma once

#include "exceptions/IndexException.h"
#include "exceptions/EmptyException.h"
#include "exceptions/NotFoundException.h"
#include <vector>
#include <functional>
#include <iostream>

template <typename T>
class Collection {
private:
    std::vector<T> data;
public:
    Collection() = default;

    void add(const T& item) { data.push_back(item); }
    void add(T&& item) { data.push_back(std::move(item)); }

    void remove(int index) {
        if (index < 0 || index >= static_cast<int>(data.size()))
            throw IndexException("remove: индекс вне диапазона");
        data.erase(data.begin() + index);
    }

    void removeItem(const T& item) {
        if (data.empty()) throw EmptyException("removeItem: коллекция пуста");
        for (auto it = data.begin(); it != data.end(); ++it) {
            if (*it == item) { data.erase(it); return; }
        }
        throw NotFoundException("removeItem: элемент не найден");
    }

    int find(const T& item) const {
        for (int i = 0; i < static_cast<int>(data.size()); ++i) {
            if (data[i] == item) return i;
        }
        return -1;
    }

    int getSize() const { return static_cast<int>(data.size()); }
    bool empty() const { return data.empty(); }

    T& get(int index) {
        if (index < 0 || index >= static_cast<int>(data.size()))
            throw IndexException("get: индекс вне диапазона");
        return data[index];
    }
    const T& get(int index) const {
        if (index < 0 || index >= static_cast<int>(data.size()))
            throw IndexException("get: индекс вне диапазона");
        return data[index];
    }

    void clear() { data.clear(); }

    void print() const {
        for (const auto& item : data) std::cout << item << "\n";
    }

    typename std::vector<T>::iterator begin() { return data.begin(); }
    typename std::vector<T>::iterator end() { return data.end(); }
    typename std::vector<T>::const_iterator begin() const { return data.begin(); }
    typename std::vector<T>::const_iterator end() const { return data.end(); }

    const std::vector<T>& getData() const { return data; }
    std::vector<T>& getData() { return data; }
};

template <typename T, typename Pred>
int findIf(const Collection<T>& col, Pred pred) {
    for (int i = 0; i < col.getSize(); ++i) {
        if (pred(col.get(i))) return i;
    }
    return -1;
}

template <typename T, typename Pred>
int countIf(const Collection<T>& col, Pred pred) {
    int n = 0;
    for (const auto& item : col) if (pred(item)) ++n;
    return n;
}

template <typename T, typename Pred>
Collection<T> filter(const Collection<T>& col, Pred pred) {
    Collection<T> result;
    for (const auto& item : col) if (pred(item)) result.add(item);
    return result;
}
