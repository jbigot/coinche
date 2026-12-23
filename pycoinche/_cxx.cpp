// pycoinche._cxx: the C++ engine, as seen from Python
//
// gengames(states, labels) fills states [rounds][32][9][32] (int8) and labels [rounds][32][2]
// (uint8) from rounds of random play; gengames_nn(states, labels, model, device) does the same
// with four EvalPlayers using a scripted model. eval_nn(rounds, model, device) returns the
// fraction of rounds won by a model pair against a random pair, eval_vs(rounds, m1, m2, device)
// that won by an m1 pair against an m2 pair. game_shape and result_shape are the per-round
// shapes. All release the GIL and run on OpenMP threads.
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
