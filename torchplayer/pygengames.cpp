#include <torch/extension.h>

#include "gengames.hpp"

PYBIND11_MODULE(pycoinche, m) {
  m.def("gengames", &gengames, "Generate game data");
  m.def("gengames_nn", &gengames_nn, "Generate game data");
}
