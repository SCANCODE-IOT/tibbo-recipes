#include "access_core.hpp"
using namespace access_demo;
#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)

int main() {
    Frame short_frame{};
    for (unsigned i = 0; i < 26; ++i) short_frame.push(i == 25);
    CHECK(short_frame.valid());
    short_frame.data[0] ^= 128;
    CHECK(!short_frame.valid());
    Frame f{};
    uint64_t card = 0x0123456789abcdefULL;
    for (int i = 63; i >= 0; --i) f.push((card >> i) & 1);
    CHECK(f.valid() && f.data[0] == 1 && f.data[7] == 239);
    Queue q{};
    CHECK(!q.enqueue(f, 4, 0, 0, 0) && !q.enqueue(f, 0, 16, 0, 0));
    for (unsigned i = 0; i < 64; ++i) CHECK(q.enqueue(f, i % 4, 2, i * 100, i));
    CHECK(!q.enqueue(f, 0, 0, 0, 0));
    f.push(false);
    CHECK(!f.valid());
    for (int i = 0; i < 256; ++i) f.push(true);
    CHECK(!f.valid());
    Event e{};
    for (unsigned i = 0; i < 64; ++i) {
        CHECK(q.pop(e) && e.sequence == i && e.milliseconds == 100 * i);
        CHECK(e.tag == 32 + i % 4 && e.bits == 64 && e.data[0] == 1);
    }
    CHECK(!q.pop(e) && !q.enqueue(f, 0, 1, 0, 0));
    CHECK(ack_matches("001", 3, "001", 3));
    CHECK(!ack_matches("001", 3, "001x", 4));
    CHECK(!ack_matches("001", 3, "002", 3));
    return 0;
}
