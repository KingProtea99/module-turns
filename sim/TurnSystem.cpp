// Registers turns for module composition (docs/index.md "Designer surface")
#include "turns/sim/TurnSystem.h"

#include "mealkit/core/SystemRegistry.h"

namespace turns {

using mealkit::f32;
using mealkit::systems::Components;
using mealkit::systems::Context;
using mealkit::systems::kNoObject;

namespace {

enum Event : u32 { kTurn, kRound, kTimeout };
enum Action : u32 { kJoin, kLeave, kStart, kEnd, kSkip, kExtra, kReverse, kStop, kSpeed };

// Tells what changed since `before`. `turn` carries the seat from 1, `round` the round.
void tell(Context& c, const Table& before, const Table& after, u32 slot, bool passed) {
    if (after.round > before.round) c.emit(kRound, slot, kNoObject, static_cast<f32>(after.round));
    if (after.current && (passed || after.current != before.current || after.round != before.round))
        c.emit(kTurn, slot, kNoObject, static_cast<f32>(after.current));
}

void stepAll(Context& c, Components<Turns> all) {
    all.forEach([&](Turns& t, u32 slot) {
        const Table before = t.table;
        if (!step(t.table, c.tuningAs<Tuning>())) return;
        c.emit(kTimeout, slot, kNoObject, static_cast<f32>(before.current));
        tell(c, before, t.table, slot, true);
    });
}

// The amount is a seat from 1 (join, leave, skip). speed: the amount is seat * 1000 + speed.
bool act(Context& c, Turns& t, u32 slot, u32 action, f32 amount) {
    const Tuning& tuning = c.tuningAs<Tuning>();
    const Table before = t.table;
    const bool whole = amount >= 1.0f && amount < 100000.0f; // const-ok: above seat * 1000 + speed
    const u32 n = whole ? static_cast<u32>(amount) : 0;
    bool done = false, passed = false;
    switch (action) {
    case kJoin: done = n && join(t.table, n - 1); break;
    case kSpeed: done = n >= 1000 && join(t.table, n / 1000 - 1, n % 1000); break;
    case kLeave: done = n && leave(t.table, tuning, n - 1); break;
    case kSkip: done = n && skipNext(t.table, n - 1); break;
    case kStart: done = passed = start(t.table, tuning); break;
    case kEnd: done = passed = end(t.table, tuning); break;
    case kExtra: done = extraTurn(t.table); break;
    case kStop: done = stop(t.table); break;
    case kReverse:
        reverse(t.table);
        done = true;
        break;
    default: break;
    }
    if (action == kStart && done) c.emit(kRound, slot, kNoObject, 1.0f);
    if (done) tell(c, action == kStart ? t.table : before, t.table, slot, passed);
    return done;
}

} // namespace

MEALKIT_SYSTEM(turns, "turns") {
    system.match = true;
    system.component<Turns>();
    system.tuningType<Tuning>();
    system.events = {"turn", "round", "timeout"};
    system.actions = {"join", "leave", "start", "end", "skip", "extra", "reverse", "stop", "speed"};
    system.onStep<Turns, &stepAll>();
    system.onAct<Turns, &act>();
}

} // namespace turns
