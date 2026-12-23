# players

Players and observers for `Game<P>`, as `Player` subclasses (see `engine/player.hpp`).

* Players (they bid and play):
  * `RandomPlayer`: random bids (weighted), random legal cards.
  * `MonteCarloPlayer`: for each legal card, plays the round out at random many times (it sees
    every hand) and picks the card winning most often; bids like `RandomPlayer`.
  * `MinimaxPlayer`: alpha-beta search to the end of the round on full information;
    `evaluate()` is usable on its own. Bids like `RandomPlayer`.
  * `ConsolePlayer`: asks a human on the terminal.
* Observers, to combine with a player in a `TraitsPlayer`:
  * `Printing`: prints the game as it goes.
  * `HandCounting`, `WinCounting`, `FrequencyCounting`: count playable cards, won rounds, rounds
    per second.

`random_player.hpp` instantiates `Game<RandomPlayer>`, which `MonteCarloPlayer` uses for its
simulations.
