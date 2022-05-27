#include <pybind11/pybind11.h>

#include <torch/extension.h>
#include <torch/torch.h>

#include "gengames.hpp"
#include "hands_storing.hpp"

using torch::Tensor;
using torch::jit::script::Module;

namespace py = pybind11;

PYBIND11_MODULE(_cxx, m)
{
	m.def("gengames", &gengames, py::call_guard<py::gil_scoped_release>(), "Generate game data");
	m.def("gengames_nn",
			&gengames_nn,
			py::call_guard<py::gil_scoped_release>(),
			"Generate game data using NN player");
	m.def("eval_nn",
			&eval_nn,
			py::call_guard<py::gil_scoped_release>(),
			"Evaluate the win ratio of a NN");
	m.def("eval_vs",
			&eval_vs,
			py::call_guard<py::gil_scoped_release>(),
			"Evaluate the win ratio of a NN");
	m.attr("game_shape") = py::make_tuple(NB_CARDS, HandsStoring::NB_CARDSETS, NB_CARDS);
	m.attr("result_shape") = py::make_tuple(NB_CARDS, Team::ALL.size());
}
