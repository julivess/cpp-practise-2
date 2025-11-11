#pragma once

#include <type_traits>
#include <unordered_set>
#include <set>
#include <memory>
#include <iostream>
namespace detail {
// оператор ==
template <class T>
struct HasEqualOperator {
private:
    template <class U>
    static auto Test(const U&)
        -> decltype(std::declval<U>() == std::declval<U>(), std::true_type{});

    template <class>
    static std::false_type Test(...);

public:
    static constexpr bool kValue = decltype(Test<T>(std::declval<T>()))::value;
};

// оператор !=
template <class T>
struct HasNotEqualOperator {
private:
    template <class U>
    static auto Test(const U&)
        -> decltype(std::declval<U>() != std::declval<U>(), std::true_type{});

    template <class>
    static std::false_type Test(...);

public:
    static constexpr bool kValue = decltype(Test<T>(std::declval<T>()))::value;
};

// std::hash
template <class T>
struct HasHashSpecialization {
private:
    template <class U>
    static auto Test(const U&)
        -> decltype(std::declval<std::hash<T>>()(std::declval<U>()), std::true_type{});

    template <class>
    static std::false_type Test(...);

public:
    static constexpr bool kValue = decltype(Test<T>(std::declval<T>()))::value;
};

// оператор <
template <class T>
struct HasLessOperator {
private:
    template <class U>
    static auto Test(const U&) -> decltype(std::declval<U>() < std::declval<U>(), std::true_type{});
    template <class>
    static std::false_type Test(...);

public:
    static constexpr bool kValue = decltype(Test<T>(std::declval<T>()))::value;
};

// оператор >
template <class T>
struct HasMoreOperator {
private:
    template <class U, class = decltype(std::declval<U>() > std::declval<U>())>
    static std::true_type Test(const U&);

    template <class>
    static std::false_type Test(...);

public:
    static constexpr bool kValue = decltype(Test<T>(std::declval<T>()))::value;
};

template <class T>
struct CanUseUnorderedSet {
    static constexpr bool kValue =
        (HasEqualOperator<T>::kValue || HasNotEqualOperator<T>::kValue) &&
        HasHashSpecialization<T>::kValue;
};

template <class T>
struct CanUseSetLess {
    static constexpr bool kValue = HasLessOperator<T>::kValue;
};

template <class T>
struct CanUseSetMore {
    static constexpr bool kValue = HasMoreOperator<T>::kValue;
};

template <class T>
struct Comparator {
    bool operator()(const T& a, const T& b) const {
        return a > b;
    }
};

template <class U, typename = void>
struct StorageLogic {
    std::unordered_set<const U*> data_;

    bool Insert(const U& value) {
        return data_.insert(&value).second;
    }
    bool Erase(const U& value) {
        return data_.erase(&value);
    }
    bool Find(const U& value) const {
        return data_.find(&value) != data_.end();
    }
    size_t Size() const {
        return data_.size();
    }
};

template <class U>
struct StorageLogic<U, typename std::enable_if<CanUseUnorderedSet<U>::kValue>::type> {
    std::unordered_set<U> data_;
    bool Insert(const U& value) {
        return data_.insert(value).second;
    }
    bool Erase(const U& value) {
        return data_.erase(value);
    }
    bool Find(const U& value) const {
        return data_.find(value) != data_.end();
    }
    size_t Size() const {
        return data_.size();
    }
};

template <class U>
struct StorageLogic<
    U, typename std::enable_if<!CanUseUnorderedSet<U>::kValue && CanUseSetLess<U>::kValue>::type> {
    std::set<U> data_;

    bool Insert(const U& value) {
        return data_.insert(value).second;
    }
    bool Erase(const U& value) {
        return data_.erase(value);
    }
    bool Find(const U& value) const {
        return data_.find(value) != data_.end();
    }
    size_t Size() const {
        return data_.size();
    }
};

template <class U>
struct StorageLogic<
    U, typename std::enable_if<!CanUseUnorderedSet<U>::kValue && CanUseSetMore<U>::kValue>::type> {
    std::set<U, detail::Comparator<U>> data_;

    bool Insert(const U& value) {
        return data_.insert(value).second;
    }
    bool Erase(const U& value) {
        return data_.erase(value);
    }
    bool Find(const U& value) const {
        return data_.find(value) != data_.end();
    }
    size_t Size() const {
        return data_.size();
    }
};
}  // namespace detail

template <class T>
class CleverSet {
public:
    bool Insert(const T& value) {
        return data_.Insert(value);
    }

    bool Erase(const T& value) {
        return data_.Erase(value);
    }

    bool Find(const T& value) const {
        return data_.Find(value);
    }

    size_t Size() const {
        return data_.Size();
    }

private:
    detail::StorageLogic<T> data_;
};
