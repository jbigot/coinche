#include <pybind11/pybind11.h>
#include <torch/extension.h>

#include "gengames.hpp"
#include "hands_storing.hpp"

namespace py = pybind11;
namespace t = torch;
namespace tjit = t::jit;

void pygengames(t::Tensor hand_batches, t::Tensor expectations)
{
	py::gil_scoped_release release;
	return gengames(hand_batches, expectations);
}

void pygengames_nn(t::Tensor hand_batches, t::Tensor expectations, tjit::Module nn)
{
	py::gil_scoped_release release;
	return gengames_nn(hand_batches, expectations, nn);
}

py::tuple pyinput_shape()
{
	return py::make_tuple(NB_CARDS, HandsStoring::NB_CARDSETS, NB_CARDS);
}

py::tuple pyoutput_shape()
{
// 	return py::make_tuple(NB_CARDS, Teams::ALL.size());
}


PYBIND11_MODULE(pycoinche, m)
{
	m.def("gengames", &pygengames, "Generate game data");
	m.def("gengames_nn", &gengames_nn, "Generate game data");
}
