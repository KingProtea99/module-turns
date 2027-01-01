#pragma once

#include "turns/sim/TurnSystem.h"

#include <string>

// Turn order bar values for a view model (assets/ui/turn_bar.ui). Fill it every frame with fill().
namespace turns {

inline constexpr u32 kShown = 6;

MEALKIT_STRUCT(RowVm) {
    MEALKIT_FIELD(std::string, name, {}, "Player");
    MEALKIT_FIELD(bool, now, false, "Their turn");
};

MEALKIT_VIEWMODEL(TurnsVm) {
    MEALKIT_FIELD(bool, shown, false, "A game of turns is running");
    MEALKIT_FIELD(std::string, round, {}, "Round number");
    MEALKIT_FIELD(std::string, seconds, {}, "Seconds left (empty: no limit)");
    MEALKIT_LIST(RowVm, rows, kShown, "Who is up, now first");
};

// `name(seat)` gives the name to show
template <class Name>
inline void fill(TurnsVm& vm, const Table& table, const Tuning& tuning, Name&& name) {
    vm.shown = running(table);
    vm.round = vm.shown ? std::to_string(table.round) : std::string();
    const u32 rate = mealkit::reflect::tickRate();
    vm.seconds = vm.shown && table.left ? std::to_string((table.left + rate - 1) / rate) : std::string();
    u32 order[kShown];
    const u32 n = upcoming(table, tuning, order, kShown);
    vm.rowsCount = 0;
    for (u32 i = 0; i < n; ++i) {
        RowVm& row = vm.rows[vm.rowsCount++];
        row.name = name(order[i]);
        row.now = i == 0;
    }
}

} // namespace turns
