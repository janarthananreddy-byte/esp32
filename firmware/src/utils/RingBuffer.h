// Fixed-capacity ring buffer, header-only template. Used by sensor/ (pulse
// interval smoothing) and anywhere else that needs a small lock-friendly
// circular buffer without heap churn.
#pragma once

#include <cstddef>

namespace rd {

template <typename T, size_t Capacity>
class RingBuffer {
public:
    static_assert(Capacity > 0, "RingBuffer capacity must be > 0");

    void push(const T& value) {
        buf_[head_] = value;
        head_ = (head_ + 1) % Capacity;
        if (count_ < Capacity) {
            count_++;
        }
    }

    void clear() {
        head_ = 0;
        count_ = 0;
    }

    size_t size() const { return count_; }
    bool empty() const { return count_ == 0; }
    bool full() const { return count_ == Capacity; }

    // index 0 = oldest retained element, size()-1 = most recently pushed.
    const T& at(size_t index) const {
        size_t start = (head_ + Capacity - count_) % Capacity;
        return buf_[(start + index) % Capacity];
    }

    T average() const {
        if (count_ == 0) return T{};
        T sum{};
        for (size_t i = 0; i < count_; i++) {
            sum = sum + at(i);
        }
        return sum / static_cast<T>(count_);
    }

private:
    T buf_[Capacity]{};
    size_t head_ = 0;
    size_t count_ = 0;
};

}  // namespace rd
