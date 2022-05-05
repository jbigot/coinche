#include <pybind11/pybind11.h>
#include <torch/extension.h>

#include "gengames.hpp"
#include "hands_storing.hpp"

using torch::Tensor;
using torch::jit::Module;

namespace py = pybind11;

namespace { namespace py_c {

static void gengames(Tensor hand_batches, Tensor expectations)
{
	py::gil_scoped_release release;
	return ::gengames(hand_batches, expectations);
}

static void gengames_nn(Tensor hand_batches, Tensor expectations, Module nn)
{
	py::gil_scoped_release release;
	return ::gengames_nn(hand_batches, expectations, nn);
}

static py::tuple game_shape()
{
	return py::make_tuple(NB_CARDS, HandsStoring::NB_CARDSETS, NB_CARDS);
}

static py::tuple result_shape()
{
	return py::make_tuple(NB_CARDS, Team::ALL.size());
}

}} // namespace ::py_c

PYBIND11_MODULE(_cxx, m)
{
	m.def("gengames", &py_c::gengames, "Generate game data");
	m.def("gengames_nn", &py_c::gengames_nn, "Generate game data");
	m.def("game_shape", &py_c::game_shape, "Shape of a tensor representing states of one game");
	m.def("result_shape",
			&py_c::result_shape,
			"Shape of a tensor representing the result of a game");
}
