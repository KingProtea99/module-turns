#pragma once

#include "turns/sim/Turns.h"

#include "mealkit/core/Composition.h"

// The registered system (sim/TurnSystem.cpp, docs/index.md "Designer surface"): one turn order for the match
namespace turns {

// State of the registered system
MEALKIT_STRUCT(Turns) {
    MEALKIT_FIELD(Table, table, {}, "Table");
};

inline const Turns* turnsOf(const mealkit::systems::ComponentStore& parts, const char* kind = mealkit::systems::kMatchKind, u32 slot = 0) {
    return parts.find<Turns>(kind, slot, "turns");
}

} // namespace turns
