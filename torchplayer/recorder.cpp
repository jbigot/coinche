#ifdef __cpp_lib_format
#include <format>
#endif
#include <iostream>
#include <string>
#include <vector>

#ifndef __cpp_lib_format
#include <fmt/core.h>
#include <fmt/ostream.h>
#endif

#include "gengames.hpp"
#include "hands_storing.hpp"

namespace ti = torch::indexing;
namespace td = torch::data;
namespace ch = std::chrono;

using torch::save;
using torch::Tensor;

namespace {

static long constexpr NB_TR_RNDS = 300000;
static long constexpr NB_TST_RNDS = 10000;
static long constexpr NB_ROUNDS = NB_TR_RNDS + NB_TST_RNDS;
static long constexpr TOTSIZE =
		NB_ROUNDS * NB_CARDS * HandsStoring::NB_CARDSETS * NB_CARDS * sizeof(double);

#ifdef __cpp_lib_format
namespace fmt = std;
#endif

template <bool binary = true>
static inline std::string ufmt(double num)
{
	static constexpr long THSD = binary ? 1024 : 1000;
	static constexpr auto YOTTA = binary ? "Yi" : "Y";
	using UnitType = std::array<char const* const, 8>;
	static constexpr auto UNITS = binary ? UnitType{"", "ki", "Mi", "Gi", "Ti", "Pi", "Ei", "Zi"} :
                                           UnitType{"", "k", "M", "G", "T", "P", "E", "Z"};
	for (auto const& unit: UNITS) {
		if (std::abs(num) < THSD) {
			return fmt::format("{:.3g}{}", num, unit);
		}
		num /= THSD;
	}
	return fmt::format("{:.3g}{}", num, YOTTA);
}

static inline double duration_since(auto start_time)
{
	return ch::duration_cast<ch::duration<double>>(ch::steady_clock::now() - start_time).count();
}

} // namespace

int main()
{
	fmt::print(std::cerr, "Starting Allocation[{}B]\n", ufmt(TOTSIZE));
	auto start_time = ch::steady_clock::now();

	Tensor hand_batches = torch::zeros({NB_ROUNDS, NB_CARDS, HandsStoring::NB_CARDSETS, NB_CARDS});
	Tensor expectations = torch::empty({NB_ROUNDS, NB_CARDS, Team::ALL.size()});

	double duration = duration_since(start_time);
	fmt::print(std::cerr, "Allocation => {:.3g}s ({}B/s)\n", duration, ufmt(TOTSIZE / duration));

	fmt::print(std::cerr, "Starting Generation[{}r]\n", ufmt<false>(NB_ROUNDS));
	start_time = ch::steady_clock::now();

	gengames(hand_batches, expectations);

	duration = duration_since(start_time);
	fmt::print(std::cerr,
			"Generation => {:.3g}s ({}r/s)\n",
			duration,
			ufmt<false>(NB_ROUNDS / duration));

	fmt::print(std::cerr, "Starting Output[{}B]\n", ufmt(TOTSIZE));
	start_time = ch::steady_clock::now();

	auto const tr_slice = ti::Slice(0, NB_TR_RNDS);
	save(std::vector({hand_batches.index({tr_slice}), expectations.index({tr_slice})}),
			"training-couples.pt");
	auto const tst_slice = ti::Slice(NB_TR_RNDS);
	save(std::vector({hand_batches.index({tst_slice}), expectations.index({tst_slice})}),
			"testing-couples.pt");

	duration = duration_since(start_time);
	fmt::print(std::cerr, "Output => {:.3g}s ({}B/s)\n", duration, ufmt(TOTSIZE / duration));
}
