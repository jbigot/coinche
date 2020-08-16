#include "torchplayer.hpp"

using torch::Tensor;
using namespace std;
using namespace std::chrono;
using namespace torch;
namespace f {
using namespace torch::nn::functional;
}

int main()
{
	Tensor t = rand({1, 4, 99});
}
