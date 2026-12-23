# engine

The rules and the game loop, with no player logic.

* `card.hpp`: `Suit`, `Value`, `Card` (one byte each), `CardSet` (32-bit mask), `CardList`
  (fixed-capacity list), `CardLess` (trick order for a trump).
* `game_info.hpp`: `Team`, `PlayerId`, `Bid`, `Contract`.
* `game_round.{hpp,cpp}`: the trick-play rules (`playable_set`, `winning_card`, `count_points`)
  and `GameRound`, the state of a round. `GameRound::play_turn` advances it one card at a time;
  searches use it.
* `game.hpp` + `game.cpp.hpp`: `GameEngine` (a `GameRound` that deals and advances by steps) and
  `Game<P>`, which runs auctions, then tricks, calling the four players' hooks at each step.
  `game.cpp.hpp` holds the template definitions: include it where a `Game` is instantiated.
* `player.hpp`: `Player`, the interface `Game<P>` expects of `P` (static: hooks are shadowed,
  not overridden).
* `traits_player.hpp`: `TraitsPlayer<A, B…>`, one player made of several (a player plus
  observers).
* `dynamic_player.{hpp,cpp}`: `DynamicPlayer`, a seat whose player type is set at run time.
* `range.hpp`: `views::iota`, standard or a fallback.

Two paths advance a round: `GameEngine` in real games, `GameRound::play_turn` in searches. A rule
change must keep both consistent.
