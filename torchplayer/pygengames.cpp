#include <pybind11/pybind11.h>
#include <torch/extension.h>

#include "gengames.hpp"


void pygengames(torch::Tensor hand_batches, torch::Tensor expectations)
{
	py::gil_scoped_release release;
	return gengames(hand_batches, expectations);
}


PYBIND11_MODULE(pycoinche, m)
{
	m.def("gengames", &pygengames, "Generate game data");
	//   m.def("gengames_nn", &gengames_nn, "Generate game data");
}
