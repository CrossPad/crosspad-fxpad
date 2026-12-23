// SPDX-License-Identifier: GPL-3.0-or-later
#include "FxFeed.hpp"

namespace fx_feed {
static_assert(CP_FX_SLOTS == 2, "decodeMoving() compares the second held with the first");
namespace {

struct Writer {
    uint8_t* p;
    size_t n = 0;
    void u8(int v) { p[n++] = (uint8_t)v; }
    void u16(uint32_t v) { u8(v & 255); u8((v >> 8) & 255); }
    void u32(uint32_t v) { u16(v); u16(v >> 16); }
};

struct Reader {
    const uint8_t* p;
    size_t n;
    size_t at = 0;
    bool ok = true;
    uint32_t u8()
    {
        if (at >= n) { ok = false; return 0; }
        return p[at++];
    }
    uint32_t u16()
    {
        const uint32_t lo = u8();
        return lo | (u8() << 8);
    }
    uint32_t u32()
    {
        const uint32_t lo = u16();
        return lo | (u16() << 16);
    }
    uint8_t upTo(uint32_t mx)
    {
        const uint32_t v = u8();
        if (v > mx) ok = false;
        return ok ? (uint8_t)v : 0;
    }
};

} // namespace

size_t encodeState(const State& s, uint8_t* out)
{
    Writer w{out};
    w.u8(kState);
    w.u8(kVersion);
    w.u8(s.tab);
    w.u8(s.bank);
    w.u8(s.active);
    w.u8(s.esel);
    w.u8(s.ssel);
    w.u8(s.flags);
    w.u8(s.outs);
    w.u8(s.avail);
    for (uint8_t v : s.send) w.u8(v);
    w.u32(s.snap);
    w.u32(s.exp);
    w.u32(s.swap);
    for (int8_t f : s.padfx) w.u8(f + 1);
    for (uint8_t v : s.vel) w.u8(v);
    w.u16(s.bpm10);
    return w.n;
}

bool decodeState(const uint8_t* d, size_t n, State& out)
{
    Reader r{d, n};
    if (n != kStateBytes || r.u8() != kState || r.u8() != kVersion) return false;
    State s;
    s.tab = r.upTo(3);
    s.bank = r.upTo(CP_FX_COUNT / CP_FX_BANK - 1);
    s.active = r.upTo(CP_FX_COUNT - 1);
    s.esel = r.upTo(3);
    s.ssel = r.upTo(kSources - 1);
    s.flags = r.upTo(255);
    s.outs = r.upTo((1 << kOutputs) - 1);
    s.avail = r.upTo((1 << kSources) - 1);
    for (uint8_t& v : s.send) v = r.upTo(100);
    s.snap = r.u32();
    s.exp = r.u32();
    s.swap = r.u32();
    for (int i = 0; i < CP_FX_BANK; ++i) {
        s.padfx[i] = (int8_t)(r.upTo(CP_FX_COUNT) - 1);
        // A pad starts the effect at its own place, in either bank.
        if (s.padfx[i] >= 0 && s.padfx[i] % CP_FX_BANK != i) return false;
    }
    for (uint8_t& v : s.vel) v = r.upTo(127);
    s.bpm10 = (uint16_t)r.u16();
    if (s.bpm10 > 9999) return false;
    if (!r.ok || r.at != n) return false;
    out = s;
    return true;
}

size_t encodeMoving(const Moving& m, uint8_t* out)
{
    Writer w{out};
    w.u8(kMoving);
    w.u8(kVersion);
    w.u8(m.nheld);
    for (int i = 0; i < m.nheld; ++i) {
        w.u8(m.held[i]);
        w.u8(m.vel[i]);
    }
    w.u16(m.x);
    w.u16(m.y);
    w.u8(m.tn);
    for (int i = 0; i < m.tn; ++i) {
        w.u16(m.tx[i]);
        w.u8(m.ty[i]);
    }
    return w.n;
}

bool decodeMoving(const uint8_t* d, size_t n, Moving& out)
{
    Reader r{d, n};
    if (r.u8() != kMoving || r.u8() != kVersion) return false;
    Moving m;
    m.nheld = r.upTo(CP_FX_SLOTS);
    for (int i = 0; r.ok && i < m.nheld; ++i) {
        m.held[i] = r.upTo(CP_FX_COUNT - 1);
        if (i && m.held[i] == m.held[0]) return false;       // an effect is held once
        m.vel[i] = r.upTo(127);
    }
    m.x = (uint16_t)r.u16();
    m.y = (uint16_t)r.u16();
    m.tn = r.upTo(kTrail);
    for (int i = 0; r.ok && i < m.tn; ++i) {
        m.tx[i] = (uint16_t)r.u16();
        if (m.tx[i] >= kPadW) return false;
        m.ty[i] = r.upTo(kPadH - 1);
    }
    if (!r.ok || r.at != n) return false;
    out = m;
    return true;
}

} // namespace fx_feed
