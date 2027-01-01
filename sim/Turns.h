#pragma once

#include "mealkit/core/Reflect.h"

// Turn order (docs/index.md): whose turn it is, in seat order or by speed, with a time limit, skips, extra turns and reversing.
// The state (Table) is integers only, so it hashes, snapshots and rolls back like any other field: one per match, in WorldState.
namespace turns {

using mealkit::u32;
using mealkit::u8;

inline constexpr u32 kMaxSeats = 16;
inline constexpr u32 kMaxSpeed = 999;
inline constexpr u32 kNone = 0xFFFFFFFFu;

MEALKIT_STRUCT(Tuning) {
    MEALKIT_FIELD(u32, turnSeconds, 30, "Seconds per turn (0: no limit)|range=0..600");
    MEALKIT_FIELD(u32, bySpeed, 0, "1: fastest first each round. 0: seat order|range=0..1");
};

MEALKIT_STRUCT(Table) {
    MEALKIT_ARRAY(u32, kMaxSeats, speed, "Speed per seat (0: empty)");
    MEALKIT_FIELD(u32, current, 0, "Seat + 1 whose turn it is (0: not running)");
    MEALKIT_FIELD(u32, round, 0, "Round, from 1");
    MEALKIT_FIELD(u32, left, 0, "Ticks left in the turn (0: no limit)");
    MEALKIT_FIELD(u32, acted, 0, "Seats that had their turn this round (speed order)");
    MEALKIT_FIELD(u32, skip, 0, "Seats that miss their next turn");
    MEALKIT_FIELD(u32, extra, 0, "Extra turns the current seat still has");
    MEALKIT_FIELD(u32, backwards, 0, "The order is reversed");
};

inline bool seated(const Table& t, u32 seat) { return seat < kMaxSeats && t.speed[seat]; }
inline bool running(const Table& t) { return t.current != 0; }
inline u32 current(const Table& t) { return t.current ? t.current - 1 : kNone; }

// Takes a seat, or changes the speed of one taken
inline bool join(Table& t, u32 seat, u32 speed = 10) {
    if (seat >= kMaxSeats || !speed) return false;
    const u32 value = speed > kMaxSpeed ? kMaxSpeed : speed;
    if (t.speed[seat] == value) return false;
    t.speed[seat] = value;
    return true;
}

namespace detail {

// The seat after `from` (kNone: at the start of a round). Starts a new round when the order comes around.
inline u32 next(Table& t, const Tuning& tuning, u32 from) {
    u32 count = 0;
    for (u32 s = 0; s < kMaxSeats; ++s) count += t.speed[s] ? 1u : 0u;
    if (!count) return kNone;
    // Every seat can be skipped once, so this ends
    for (u32 tries = 0; tries <= kMaxSeats * 2; ++tries) {
        u32 seat = kNone;
        if (tuning.bySpeed) {
            for (u32 s = 0; s < kMaxSeats; ++s)
                if (t.speed[s] && !((t.acted >> s) & 1u) && (seat == kNone || (t.backwards ? t.speed[s] < t.speed[seat] : t.speed[s] > t.speed[seat])))
                    seat = s;
            if (seat == kNone) {
                ++t.round;
                t.acted = 0;
                continue;
            }
            t.acted |= 1u << seat;
        } else {
            const u32 start = from == kNone ? (t.backwards ? 0u : kMaxSeats - 1) : from;
            for (u32 i = 1; i <= kMaxSeats && seat == kNone; ++i) {
                const u32 s = (start + (t.backwards ? kMaxSeats - i : i)) % kMaxSeats;
                if (t.speed[s]) seat = s;
            }
            if (from != kNone && (t.backwards ? seat >= from : seat <= from)) ++t.round;
        }
        if (!((t.skip >> seat) & 1u)) return seat;
        t.skip &= ~(1u << seat);
        from = seat;
    }
    return kNone;
}

inline void give(Table& t, const Tuning& tuning, u32 seat) {
    t.current = seat == kNone ? 0 : seat + 1;
    t.left = seat == kNone ? 0 : tuning.turnSeconds * mealkit::reflect::tickRate();
}

} // namespace detail

// Starts round 1. False when nobody sits.
inline bool start(Table& t, const Tuning& tuning) {
    t.round = 1;
    t.acted = t.skip = t.extra = t.backwards = 0;
    detail::give(t, tuning, detail::next(t, tuning, kNone));
    return running(t);
}

inline bool stop(Table& t) {
    if (!running(t)) return false;
    t.current = t.left = t.extra = 0;
    return true;
}

// Ends the turn and gives the next one
inline bool end(Table& t, const Tuning& tuning) {
    if (!running(t)) return false;
    const u32 seat = t.current - 1;
    if (t.extra && t.speed[seat]) {
        --t.extra;
        detail::give(t, tuning, seat);
        return true;
    }
    t.extra = 0;
    detail::give(t, tuning, detail::next(t, tuning, seat));
    return true;
}

// Empties a seat; if it was their turn, the next one begins
inline bool leave(Table& t, const Tuning& tuning, u32 seat) {
    if (!seated(t, seat)) return false;
    t.speed[seat] = 0;
    t.skip &= ~(1u << seat);
    if (t.current == seat + 1) {
        t.extra = 0;
        detail::give(t, tuning, detail::next(t, tuning, seat));
    }
    return true;
}

inline bool skipNext(Table& t, u32 seat) {
    if (!seated(t, seat) || ((t.skip >> seat) & 1u)) return false;
    t.skip |= 1u << seat;
    return true;
}

inline bool extraTurn(Table& t) {
    if (!running(t) || t.extra >= 8) return false;
    ++t.extra;
    return true;
}

inline void reverse(Table& t) { t.backwards ^= 1u; }

// Once per tick. True when the turn ran out of time (the next one has begun).
inline bool step(Table& t, const Tuning& tuning) {
    if (!running(t) || !t.left || --t.left) return false;
    return end(t, tuning);
}

// The current seat and who comes after, for a turn order bar. Returns how many were written.
inline u32 upcoming(const Table& t, const Tuning& tuning, u32* out, u32 capacity) {
    Table copy = t;
    u32 n = 0;
    while (n < capacity && running(copy)) {
        out[n++] = copy.current - 1;
        end(copy, tuning);
    }
    return n;
}

} // namespace turns
