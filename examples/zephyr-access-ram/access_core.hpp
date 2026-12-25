#pragma once
#include <stdint.h>

namespace access_demo {
enum class Command : uint8_t { sync };
static_assert(sizeof(Command) == 1);

struct Frame {
    uint8_t data[8]{};
    uint8_t count{};
    void push(bool bit) {
        if (count < 64 && bit)
            data[count / 8] |= uint8_t(128u >> (count % 8));
        if (count < 65) ++count; // saturate at the first invalid length
    }
    bool valid() const {
        if (count == 64) return true; // raw mode in this example
        if (count != 26) return false;
        unsigned parity[2]{};
        for (unsigned i = 0; i < 26; ++i)
            parity[i / 13] ^= (data[i / 8] >> (7 - i % 8)) & 1u;
        return parity[0] == 0 && parity[1] == 1;
    }
};

struct Event {
    uint32_t milliseconds;
    uint16_t sequence;
    uint8_t tag, bits;
    uint8_t data[8];
};
static_assert(sizeof(Event) == 16);

// Single-threaded model. In Zephyr use a synchronized queue.
struct Queue {
    Event entries[64]{};
    unsigned head{}, used{};
    bool enqueue(const Frame& f, unsigned lane, unsigned kind, uint32_t ms, uint16_t seq) {
        if (used == 64 || lane >= 4 || kind > 15 || !f.valid()) return false;
        auto& e = entries[(head + used++) % 64];
        e = Event{ms, seq, uint8_t(kind << 4 | lane), f.count, {}};
        for (unsigned i = 0; i < 8; ++i) e.data[i] = f.data[i];
        return true;
    }
    bool pop(Event& e) {
        if (!used) return false;
        e = entries[head];
        head = (head + 1) % 64;
        --used;
        return true;
    }
};
static_assert(sizeof(Queue::entries) == 1024);

inline bool ack_matches(const char* sent, unsigned n, const char* reply, unsigned m) {
    if (!sent || !reply || !n || n != m) return false;
    for (unsigned i = 0; i < n; ++i)
        if (sent[i] != reply[i]) return false;
    return true;
}
} // namespace access_demo
