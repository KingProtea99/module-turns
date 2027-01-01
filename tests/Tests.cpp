// Turns module tests: rules, loading and its problems, the registered system, the screen's values, the example.
#include "turns/sim/TurnSystem.h"
#include "turns/view/TurnsView.h"

#include "mealkit/core/Composition.h"
#include "mealkit/core/Hash.h"
#include "mealkit/platform/Paths.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <type_traits>

static int g_failed = 0;
#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            std::printf("%s(%d): FAIL %s\n", __FILE__, __LINE__, #x);                                                  \
            ++g_failed;                                                                                                \
        }                                                                                                              \
    } while (0)

using namespace turns;
namespace sys = mealkit::systems;

static_assert(std::is_trivially_copyable_v<Table> && !mealkit::reflect::hasStringField<Table>());

static void rules() {
    Tuning t;
    t.turnSeconds = 1;
    Table table;
    CHECK(!start(table, t) && join(table, 0, 5) && join(table, 2, 20) && join(table, 5, 10) && !join(table, 99) && !join(table, 0, 5));
    CHECK(start(table, t) && current(table) == 0 && table.round == 1);
    CHECK(end(table, t) && current(table) == 2 && end(table, t) && current(table) == 5 && end(table, t) && current(table) == 0 && table.round == 2);
    CHECK(skipNext(table, 2) && !skipNext(table, 2) && end(table, t) && current(table) == 5 && !table.skip);
    CHECK(extraTurn(table) && end(table, t) && current(table) == 5 && end(table, t) && current(table) == 0 && table.round == 3);
    reverse(table);
    CHECK(end(table, t) && current(table) == 5 && table.round == 4 && end(table, t) && current(table) == 2);
    u32 order[4];
    CHECK(upcoming(table, t, order, 4) == 4 && order[0] == 2 && order[1] == 0 && order[2] == 5 && current(table) == 2);
    reverse(table);
    u32 ran = 0;
    for (u32 i = 0; i < mealkit::reflect::tickRate(); ++i) ran += step(table, t) ? 1u : 0u;
    CHECK(ran == 1 && current(table) == 5);
    CHECK(leave(table, t, 5) && current(table) == 0 && !leave(table, t, 5) && stop(table) && !end(table, t));

    t.bySpeed = 1;
    join(table, 5, 10);
    CHECK(start(table, t) && current(table) == 2 && end(table, t) && current(table) == 5 && end(table, t) && current(table) == 0 && table.round == 1);
    CHECK(end(table, t) && current(table) == 2 && table.round == 2);
    // Skipping everyone still ends
    skipNext(table, 0);
    skipNext(table, 2);
    skipNext(table, 5);
    CHECK(end(table, t) && running(table) && !table.skip);
    TurnsVm vm;
    fill(vm, table, t, [](u32 seat) { return std::to_string(seat); });
    CHECK(vm.shown && vm.rowsCount == kShown && vm.rows[0].now && !vm.rows[1].now && vm.seconds == "1");
}

static void composed() {
    sys::Composition composition;
    std::vector<std::string> errors;
    CHECK(sys::parseComposition("@format compose 1\nkind Match\n  use turns\norder\n  turns\n", "game.compose", composition, errors));
    sys::Runner runner;
    sys::ComponentStore parts;
    CHECK(runner.setup(composition, {}, parts, errors));
    for (const std::string& e : errors) std::printf("%s\n", e.c_str());
    const auto act = [&](const char* action, float amount) { return runner.actMatch(parts, "turns", action, amount, 1, nullptr); };
    runner.clearEvents();
    CHECK(!act("start", 1) && act("join", 1) && act("join", 2) && act("speed", 2025) && act("start", 1));
    CHECK(runner.events().size() == 2);
    CHECK(act("end", 1) && act("skip", 1) && act("extra", 1) && act("reverse", 1) && act("leave", 2) && act("stop", 1) && !act("join", 0));
    const Turns* t = turnsOf(parts);
    CHECK(t && t->table.speed[1] == 0 && !t->table.current);
}

int main() {
    rules();
    composed();
    if (g_failed) {
        std::printf("%d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("turns tests passed\n");
    return 0;
}
