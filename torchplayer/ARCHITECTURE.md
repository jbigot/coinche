# torchplayer

The C++ side of the neural player, on libtorch.

* `tensorize.hpp`: turns a `GameRound` into a `[9][32]` state tensor, from the side of the player
  to move: 4 hands, 3 table slots, 2 teams' won cards; columns are suits × values, trump suit
  first (`card_id`).
* `hands_storing.{hpp,cpp}`: `HandsStoring`, an observer recording the state at each of its
  player's turns and, at the round's end, both teams' points as labels.
* `evalplayer.{hpp,cpp}`: `EvalPlayer`, plays the card whose resulting state a scripted network
  rates best for its team; bids like `RandomPlayer`.
* `gengames.{hpp,cpp}`: the batch entry points, parallel over OpenMP threads: `gengames` (random
  play), `gengames_nn` (self-play of a network), `eval_nn`, `eval_vs` (win ratios).
* `recorder.cpp`: a standalone executable generating random-play data to files.

Python reaches these through `pycoinche/_cxx.cpp`.
