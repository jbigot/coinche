#include "torchplayer.hpp"

using namespace std;
using namespace std::chrono;
using namespace torch;

namespace {

inline nn::RNNOptions auction_opts()
{
	/* Input:
	 * - my hidden cards: 32
	 * - auction made: 4p*4s*14 -> 224
	 */
	/* Output:
	 * - bid to make: 4s*14 -> 56
	 */
	nn::RNNOptions result(256, 56);
	return result;
}

inline nn::RNNOptions play_opts()
{
	/* Input:
	 * - my hidden cards: 32
	 * - auction made: 4p*4s*14 -> 224
	 */
	/* Output:
	 * - bid to make: 4s*14 -> 56
	 */
	// my hidden cards: 32
	// each played cards: 128
	// each won cards: 64
	// belote: 4
	// points: 2
	// current played card: 128
	nn::RNNOptions result(230, 173);
	return result;
}

} // namespace

TorchPlayer::TorchPlayer(PlayerId):
				m_auction_net(auction_opts()),
				m_play_net(play_opts())
{}

Bid TorchPlayer::do_bid(Auction prev) {}
