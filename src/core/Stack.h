// Stack.h
// Hand-written LIFO stack (singly linked) used by the undo engine.
#pragma once

#include <iostream>
#include <cstddef>
#include <stdexcept>
#include <utility>

using namespace std;

namespace mcs {

template <typename T>
class Stack {
public:
    // capacity 0 = unlimited. When full, the oldest (bottom) entry is dropped
    // so undo history cannot grow without bound.
    explicit Stack(size_t capacity = 0) : capacity_(capacity) {}
    ~Stack() { clear(); }

    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    // O(1) (O(n) only when the capacity limit forces the bottom out).
    void push(T value) {
        top_ = new Link{move(value), top_};
        ++size_;
        if (capacity_ && size_ > capacity_) dropBottom();
    }

    // O(1)
    T pop() {
        if (!top_) throw underflow_error("pop on empty stack");
        Link* old = top_;
        T value = move(old->value);
        top_ = old->below;
        delete old;
        --size_;
        return value;
    }

    // O(1)
    const T& peek() const {
        if (!top_) throw underflow_error("peek on empty stack");
        return top_->value;
    }

    bool empty() const { return top_ == nullptr; }
    size_t size() const { return size_; }
    size_t capacity() const { return capacity_; }

    // Visit from top to bottom (for the DSA inspector).
    template <typename F>
    void forEachFromTop(F f) const {
        for (Link* l = top_; l; l = l->below) f(l->value);
    }

    void clear() {
        while (top_) {
            Link* below = top_->below;
            delete top_;
            top_ = below;
        }
        size_ = 0;
    }

private:
    struct Link {
        T value;
        Link* below;
    };

    void dropBottom() {
        if (!top_ || !top_->below) return;
        Link* cur = top_;
        while (cur->below->below) cur = cur->below;
        delete cur->below;
        cur->below = nullptr;
        --size_;
    }

    Link* top_ = nullptr;
    size_t size_ = 0;
    size_t capacity_ = 0;
};

} // namespace mcs
