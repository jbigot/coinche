# godot

A Godot 3 front-end (GDNative, built only with `WITH_GODOT`).

* C++ (`libgodotcoinche`): `GameView`, a Godot `Node` running an engine `Game` on its own
  thread. Its `GodotPlayer` seats wait for the interface to call `do_bid` / `do_play`; the
  interface reads the state through the registered getters (`hand`, `trick`, `game_score`…).
  `godot_lib.cpp` registers the class.
* Scenes and scripts: `Game.tscn` / `Game.gd` (table, dealing, turn handling), `PlayerDeck`
  (a hand), `Card` (one card, clickable), `GameRound.gd` (card points); `cards.png`, `back.png`.
