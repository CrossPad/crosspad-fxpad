// SPDX-License-Identifier: GPL-3.0-or-later
// Host test of the bytes FX Pad sends to a computer that shows the CrossPad:
// round trips, every message cut short, every checked field out of range.
//   c++ -std=c++17 -I../src ../src/FxFeed.cpp test_fx_feed.cpp -o test_fx_feed && ./test_fx_feed
#include "FxFeed.hpp"

#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

using namespace fx_feed;

namespace {

int failures = 0;
void check(bool ok, const char* what)
{
    if (!ok) { std::printf("FAIL %s\n", what); ++failures; }
}

using Decode = std::function<bool(const uint8_t*, size_t)>;

void cut(const uint8_t* d, size_t n, const Decode& take, const char* what)
{
    check(take(d, n), what);
    for (size_t i = 0; i < n; ++i) check(!take(d, i), "cut short");
    std::vector<uint8_t> b(d, d + n);
    b.push_back(0);
    check(!take(b.data(), b.size()), "too long");
    b.pop_back();
    b[0] ^= 1;
    check(!take(b.data(), b.size()), "other kind");
    b[0] ^= 1;
    b[1] = kVersion + 1;
    check(!take(b.data(), b.size()), "other version");
}

void bad(const uint8_t* d, size_t n, size_t at, int v, const Decode& take, const char* what)
{
    std::vector<uint8_t> b(d, d + n);
    b[at] = (uint8_t)v;
    check(!take(b.data(), b.size()), what);
}

void state()
{
    State s;
    s.tab = 3; s.bank = 1; s.active = 31; s.esel = 3; s.ssel = 3; s.flags = 255; s.outs = 7; s.avail = 15;
    for (int i = 0; i < kSources; ++i) s.send[i] = (uint8_t)(100 - i);
    s.snap = 0x80000001u; s.exp = 0x12345678u; s.swap = 0xFFFFFFFFu;
    for (int i = 0; i < CP_FX_BANK; ++i) s.padfx[i] = (int8_t)(i ? i + 16 : -1);   // bank B at pads 2..16
    for (int i = 0; i < CP_FX_COUNT; ++i) s.vel[i] = (uint8_t)(127 - i);
    s.bpm10 = 1285;
    uint8_t d[kStateBytes], again[kStateBytes];
    const size_t n = encodeState(s, d);
    check(n == kStateBytes, "state size");
    State got;
    check(decodeState(d, n, got) && encodeState(got, again) == n && !std::memcmp(d, again, n), "state round trip");
    check(got.padfx[0] == -1 && got.padfx[15] == 31 && got.swap == s.swap && got.bpm10 == 1285, "state values");
    const Decode take = [](const uint8_t* p, size_t len) { State o; return decodeState(p, len, o); };
    cut(d, n, take, "state");
    bad(d, n, 2, 4, take, "tab");
    bad(d, n, 3, 2, take, "bank");
    bad(d, n, 4, 32, take, "active");
    bad(d, n, 5, 4, take, "edit row");
    bad(d, n, 6, 4, take, "source");
    bad(d, n, 8, 8, take, "outputs");
    bad(d, n, 9, 16, take, "available");
    for (int i = 0; i < kSources; ++i) bad(d, n, 10 + i, 101, take, "send");
    const size_t padfx = 10 + kSources + 12;
    for (int i = 0; i < CP_FX_BANK; ++i) bad(d, n, padfx + i, CP_FX_COUNT + 1, take, "pad's effect");
    bad(d, n, padfx + 1, 3 + 1, take, "another pad's effect");
    for (int i = 0; i < CP_FX_COUNT; ++i) bad(d, n, padfx + CP_FX_BANK + i, 128, take, "velocity");
    bad(d, n, n - 1, 0xFF, take, "tempo");
}

void moving()
{
    Moving m, got;
    m.nheld = 2; m.held[0] = 0; m.held[1] = 31; m.vel[0] = 1; m.vel[1] = 127;
    m.x = 65535; m.y = 0; m.tn = kTrail;
    for (int i = 0; i < kTrail; ++i) { m.tx[i] = (uint16_t)(kPadW - 1 - i); m.ty[i] = (uint8_t)(kPadH - 1 - i); }
    uint8_t d[kMaxMoving];
    const size_t n = encodeMoving(m, d);
    check(n == kMaxMoving, "moving size");
    check(decodeMoving(d, n, got) && got.held[1] == 31 && got.x == 65535 && got.tx[0] == kPadW - 1 && got.ty[4] == kPadH - 5,
          "moving round trip");
    const Decode take = [](const uint8_t* p, size_t len) { Moving o; return decodeMoving(p, len, o); };
    cut(d, n, take, "moving");
    bad(d, n, 2, CP_FX_SLOTS + 1, take, "held count");
    bad(d, n, 3, CP_FX_COUNT, take, "held effect");
    bad(d, n, 4, 128, take, "held velocity");
    bad(d, n, 5, m.held[0], take, "an effect held twice");
    bad(d, n, 11, kTrail + 1, take, "trail count");
    bad(d, n, 13, 2, take, "trail x");
    bad(d, n, 14, kPadH, take, "trail y");

    const Moving none;
    check(encodeMoving(none, d) == 8 && decodeMoving(d, 8, got) && !got.nheld && !got.tn, "nothing held");
}

} // namespace

int main()
{
    state();
    moving();
    std::printf(failures ? "%d failed\n" : "passed\n", failures);
    return failures ? 1 : 0;
}
