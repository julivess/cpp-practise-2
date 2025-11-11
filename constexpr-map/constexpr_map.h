#pragma once

#include <iostream>
#include <utility>
#include <array>
#include <span>

template <class K, class V, int MaxSize = 8>
class ConstexprMap {
public:
    constexpr V& operator[](const K& key) {
        for (auto& elem : std::span(data_.begin(), size_)) {
            if (elem.first != key) {
                continue;
            }
            return elem.second;
        }
        if (size_ >= MaxSize) {
            throw std::runtime_error("Map is full");
        }
        ++size_;
        data_[size_ - 1].first = key;
        return data_[size_ - 1].second;
    }

    constexpr const V& operator[](const K& key) const {
        for (auto& elem : std::span(data_.begin(), size_)) {
            if (elem.first != key) {
                continue;
            }
            return elem.second;
        }
        throw std::runtime_error("Key not found");
    }

    constexpr bool Erase(const K& key) {
        size_t index = size_;
        for (size_t i = 0; i < size_; ++i) {
            if (data_[i].first != key) {
                continue;
            }
            index = i;
            break;
        }
        if (index == size_) {
            return false;
        }
        for (size_t i = index; i < size_ - 1; ++i) {
            data_[i] = data_[i + 1];
        }
        --size_;
        return true;
    }

    constexpr bool Find(const K& key) const {
        for (auto elem : std::span(data_.begin(), size_)) {
            if (elem.first != key) {
                continue;
            }
            return true;
        }
        return false;
    }

    constexpr size_t Size() const {
        return size_;
    }

    constexpr std::pair<K, V>& GetByIndex(size_t pos) {
        return pos < size_ ? data_[pos] : data_[0];
    }

    constexpr const std::pair<K, V>& GetByIndex(size_t pos) const {
        return pos < size_ ? data_[pos] : data_[0];
    }

private:
    std::array<std::pair<K, V>, MaxSize> data_;
    size_t size_ = 0;
};
