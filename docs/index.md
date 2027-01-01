# Turn Order

Whose turn it is, for card, board and tactics games: in seat order or fastest first, with a time limit, skipped turns, extra turns and reversing. The module keeps the order; what a player may do on their turn is your game's rules.

- Version 0.1.1, engine 0.9.74 or later, requires the `sim` engine module
- State: `turns::Table`, one per match
- Code: `sim/Turns.h` (rules), `sim/TurnSystem.cpp` (registered system), `view/TurnsView.h` (turn order bar), `editor/Demo.cpp` (demo in the editor)

## Adding

```
tools\module.ps1 add -Project <your project> turns
```

## Designer surface

```
kind Match
  use turns
    turnSeconds 20
    bySpeed 0
order
  turns
```

| | Names |
|---|---|
| Events | `turn` (a row's amount is multiplied by the seat, from 1), `round` (by the round), `timeout` (by the seat that ran out) |
| Actions | `start`, `end`, `stop`, `extra`, `reverse`, and `join`, `leave`, `skip` (amount = seat from 1), `speed` (amount = seat x 1000 + speed) |

## From code

```cpp
#include "turns/sim/TurnSystem.h"
// in your WorldState
MEALKIT_FIELD(turns::Table, turns, {}, "Turns");

turns::join(state.turns, seat, speed);
turns::start(state.turns, tuning.turns);
turns::step(state.turns, tuning.turns);          // every tick: the time limit
if (turns::current(state.turns) == player) ...   // only they may act
turns::end(state.turns, tuning.turns);           // from their confirmed command
```

## The turn order bar

`assets/ui/turn_bar.ui` shows the round, who is up now and next, and the seconds left. Fill it with `turns::fill(vm, table, tuning, nameOfSeat)`.

## Version history

- 0.1.2: the game text in Japanese, Chinese (Simplified and Traditional), Spanish, French, German and Brazilian Portuguese (machine translated)
- 0.1.1: the turn order bar sits lower, clear of a clock at the top of the screen
- 0.1.0: first version
