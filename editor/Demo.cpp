// Four players taking turns, with skips, extra turns and speed order.
#include "turns/sim/Turns.h"

#include "mealkit/editor/ModuleDemo.h"

namespace {

using mealkit::u32;
using namespace turns;

constexpr const char* kPlayers[] = {"You", "Mira", "Juno", "Rin"};
constexpr u32 kSpeeds[] = {12, 18, 9, 15};
constexpr ImU32 kColors[] = {IM_COL32(90, 140, 240, 255), IM_COL32(226, 110, 150, 255), IM_COL32(90, 180, 130, 255), IM_COL32(230, 170, 70, 255)};

} // namespace

MEALKIT_MODULE_DEMO(turns_demo, "turns", "Take turns, skip a player and change the order") {
    static mealkit::editor::ModuleDemo demo = mealkit::editor::ModuleDemo::atGameRate();
    static Table table;
    static Tuning tuning;

    const u32 steps = demo.begin(window, "Whose turn it is, in seat or speed order, with a time limit. The order is game state.");
    if (demo.restarted()) {
        table = {};
        tuning = {};
        tuning.turnSeconds = 8;
        for (u32 s = 0; s < 4; ++s) join(table, s, kSpeeds[s]);
        start(table, tuning);
    }
    const auto now = [&] { demo.event("round %u: %s", table.round, kPlayers[current(table)]); };
    for (u32 i = 0; i < steps; ++i) {
        demo.nextTick();
        if (step(table, tuning)) {
            demo.event("time ran out");
            now();
        }
    }

    demo.beginMain();
    char words[96];
    std::snprintf(words, sizeof(words), "Round %u", table.round);
    demo.section(words);
    u32 order[6];
    const u32 n = upcoming(table, tuning, order, 6);
    const auto c = demo.canvas("##order", 0.0f, ImGui::GetFontSize() * 7.0f);
    const float cell = c.size.x / 6.0f;
    for (u32 i = 0; i < n; ++i) {
        const float x = cell * (static_cast<float>(i) + 0.5f), y = c.size.y * 0.42f, r = i ? 20.0f : 30.0f;
        c.draw->AddCircleFilled(c(x, y), r, kColors[order[i]]);
        const char* name = kPlayers[order[i]];
        c.draw->AddText(c(x - ImGui::CalcTextSize(name).x * 0.5f, y + 36.0f), ImGui::GetColorU32(i ? ImGuiCol_TextDisabled : ImGuiCol_Text), name);
    }
    demo.endCanvas(c);
    const u32 rate = mealkit::reflect::tickRate();
    if (current(table) == 0) std::snprintf(words, sizeof(words), "Your turn: %u s", (table.left + rate - 1) / rate);
    else std::snprintf(words, sizeof(words), "%s's turn: %u s", kPlayers[current(table)], (table.left + rate - 1) / rate);
    demo.bar(static_cast<float>(table.left) / static_cast<float>(tuning.turnSeconds * rate), words, ImGui::GetFontSize() * 1.6f);
    demo.endMain();

    demo.beginSide();
    demo.section("Do something");
    if (demo.button("End turn", -FLT_MIN) && end(table, tuning)) now();
    if (demo.button("Extra turn", -FLT_MIN) && extraTurn(table)) demo.event("%s gets another turn", kPlayers[current(table)]);
    if (demo.button("Skip Mira's next", -FLT_MIN) && skipNext(table, 1)) demo.event("Mira will be skipped");
    if (demo.button("Reverse the order", -FLT_MIN)) {
        reverse(table);
        demo.event("order reversed");
    }
    if (demo.button(tuning.bySpeed ? "Use seat order" : "Fastest first", -FLT_MIN)) {
        tuning.bySpeed ^= 1u;
        start(table, tuning);
        demo.event(tuning.bySpeed ? "new game: fastest first" : "new game: seat order");
    }
    demo.endSide();

    demo.lookFor({{"Skip Mira's next", "The bar shows the turn passing them by."}, {"Fastest first", "The order follows speed instead of seats."}});
    demo.events();
    demo.code("turns::end(state.turns, tuning.turns);  // from the current player's confirmed command\n"
              "turns::step(state.turns, tuning.turns); // every tick: the time limit");
}
