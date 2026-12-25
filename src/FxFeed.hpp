// SPDX-License-Identifier: GPL-3.0-or-later
//
// What a computer that shows this CrossPad is told about FX Pad (crosspad-gui
// twin/app_feed.h), as bytes. No LVGL: tests/ builds it on the host.
//
// What comes in is another program's: each decode checks the length, the
// version and every field, and one that is wrong drops the whole message.
#pragma once

#include "FxDef.hpp"

#include <cstddef>
#include <cstdint>

namespace fx_feed {

constexpr uint8_t kVersion = 1;
constexpr uint8_t kState = 'S', kMoving = 'M';
constexpr int kSources = 4, kOutputs = 3;   // cp_fx_src_t, cp_fx_out_t
constexpr int kTrail = 5;
constexpr int kPadW = 312, kPadH = 120;     // the XY surface, which the trail lies on

enum : uint8_t { kHold = 1, kLatch = 2, kSyncOn = 4, kFullWet = 8, kThru = 16, kMonoOn = 32, kPre = 64, kUsbRec = 128 };

/// What a hand decided.
struct State {
    uint8_t tab = 0, bank = 0, active = 0, esel = 0, ssel = 0;
    uint8_t flags = 0;
    uint8_t outs = 0, avail = 0;            // a bit each
    uint8_t send[kSources] = {};            // 0 .. 100
    uint32_t snap = 0, exp = 0, swap = 0;   // a bit per effect
    int8_t padfx[CP_FX_BANK] = {};          // the effect each pad started, -1 none
    uint8_t vel[CP_FX_COUNT] = {};          // 0 .. 127, each effect's WET
    uint16_t bpm10 = 0;                     // the top bar's tempo, 0 none
};

/// What a finger moves: the pads held and the XY point.
struct Moving {
    uint8_t nheld = 0;
    uint8_t held[CP_FX_SLOTS] = {}, vel[CP_FX_SLOTS] = {};
    uint16_t x = 0, y = 0;                  // 0 .. 65535 for 0 .. 1
    uint8_t tn = 0;
    uint16_t tx[kTrail] = {};
    uint8_t ty[kTrail] = {};
};

constexpr size_t kStateBytes = 2 + 6 + 2 + kSources + 12 + CP_FX_BANK + CP_FX_COUNT + 2;
constexpr size_t kMaxMoving = 2 + 1 + CP_FX_SLOTS * 2 + 4 + 1 + kTrail * 3;

size_t encodeState(const State& s, uint8_t* out);
size_t encodeMoving(const Moving& m, uint8_t* out);
/// False, @p out untouched, when the bytes are not one.
bool decodeState(const uint8_t* d, size_t n, State& out);
bool decodeMoving(const uint8_t* d, size_t n, Moving& out);

} // namespace fx_feed
