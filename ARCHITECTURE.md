# Architecture

A coinche engine in C++, players for it (hand-written and neural), and the Python code that
trains the neural one by self-play.

| Directory | Role | Depends on |
|---|---|---|
| `engine/` | Cards, rules, game loop, player interface | — |
| `players/` | Hand-written players and observers | `engine/` |
| `torchplayer/` | Game states as tensors, the neural player, data generation | `engine/`, `players/`, libtorch |
| `pycoinche/` | Python package: training scripts, nets, and `_cxx`, the C++ side as an extension | all of the above, PyTorch |
| `server/` | TLS server skeleton, meant for network play | asio, OpenSSL |
| `godot/` | Godot 3 front-end | `engine/`, godot-cpp |
| `vendor/` | Submodules: asio, fmt, godot-cpp, pytorch | — |

Top-level executables: `random_console_game` (a game between random and Monte-Carlo players,
printed), `combinatory_eval` (measures how many plays a round allows). The `*.ruche.sh` scripts
run the trainers as Slurm jobs on the Ruche cluster.

Builds: CMake (`./compile`) for the C++ libraries and executables; `setup.py` for the Python
package, which compiles the engine sources it needs into `_cxx` itself.
