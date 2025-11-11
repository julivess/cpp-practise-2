#pragma once

#include <stack>
#include <mutex>
#include <optional>
#include <atomic>

template <class T>
struct Node {
    T value;
    Node* next;

    Node(T val) : value(std::move(val)), next{nullptr} {
    }
};

template <class T>
class MPSCStack {
public:
    MPSCStack() : head_{nullptr} {
    }

    ~MPSCStack() {
        ResetStack();
    }

    void Push(T value) {
        auto new_node = new Node<T>(std::move(value));
        auto old_head = head_.load();

        do {
            new_node->next = old_head;
        } while (!head_.compare_exchange_weak(old_head, new_node));
    }

    std::optional<T> Pop() {
        auto current_head = head_.load();

        if (!current_head) {
            return std::nullopt;
        }

        while (!head_.compare_exchange_weak(current_head, current_head->next)) {
            if (!current_head) {
                return std::nullopt;
            }
        }
        T value = std::move(current_head->value);
        delete current_head;
        return std::move(value);
    }

    void PopAll(auto&& callback) {
        auto current_head = head_.exchange(nullptr);
        auto current = current_head;
        while (current) {
            callback(std::move(current->value));
            auto next = current->next;
            delete current;
            current = next;
        }
    }

    MPSCStack(const MPSCStack&) = delete;
    MPSCStack& operator=(const MPSCStack&) = delete;
    MPSCStack(MPSCStack&&) = delete;
    MPSCStack& operator=(MPSCStack&&) = delete;

private:
    void ResetStack() {
        auto current = head_.load();
        while (current) {
            auto next = current->next;
            delete current;
            current = next;
        }
    }

    std::atomic<Node<T>*> head_;
};
