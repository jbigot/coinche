#include <pybind11/pybind11.h>
#include <torch/extension.h>
#include <torch/torch.h>

#include "gengames.hpp"
#include "hands_storing.hpp"

using torch::Tensor;
using torch::jit::script::Module;

namespace py = pybind11;

namespace { namespace py_c {

static void gengames(Tensor hand_batches, Tensor expectations)
{
	py::gil_scoped_release release;
	return ::gengames(hand_batches, expectations);
}

static void gengames_nn(Tensor hand_batches, Tensor expectations, Module nn, torch::Device dev)
{
	nn = nn.deepcopy();
	nn.eval();
// 	nn = torch::jit::optimize_for_inference(nn);
	nn = torch::jit::freeze(nn);
	nn.to(dev);
	{
		py::gil_scoped_release release;
		return ::gengames_nn(hand_batches, expectations, nn, dev);
	}
}

static double eval_nn(long nb_rounds, Module& nn, torch::Device dev)
{
	nn.eval();
// 	nn = torch::jit::optimize_for_inference(nn);
	nn = torch::jit::freeze(nn);
	nn.to(dev);
	{
		py::gil_scoped_release release;
		return ::eval_nn(nb_rounds, nn, dev);
	}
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
	m.def("gengames_nn", &py_c::gengames_nn, "Generate game data using NN player");
	m.def("eval_nn", &py_c::eval_nn, "Evaluate the win ratio of a NN");
	m.def("game_shape", &py_c::game_shape, "Shape of a tensor representing states of one game");
	m.def("result_shape",
			&py_c::result_shape,
			"Shape of a tensor representing the result of a game");
}
