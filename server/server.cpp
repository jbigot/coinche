#include <cstdlib>
#include <functional>
#include <iostream>

#include <asio.hpp>
#include <asio/ssl.hpp>

#include "server.hpp"

using namespace asio;
using namespace asio::ip;
using namespace asio::ssl;
using namespace std;

Server::Server(io_context& io_context, unsigned short port)
		: m_acceptor(io_context, tcp::endpoint(tcp::v4(), port))
		, m_context(context::sslv23)
{
	m_context.set_options(context::default_workarounds | context::no_sslv2
						  | context::single_dh_use);
	m_context.use_certificate_chain_file("server.pem");
	m_context.use_private_key_file("server.pem", context::pem);

	do_accept();
}

void Server::do_accept()
{
	m_acceptor.async_accept(
			[this](const error_code& error, tcp::socket socket) {
				if (!error) {
					make_shared<Session>(move(socket), m_context)->start();
				}

				do_accept();
			});
}

int main(int argc, char* argv[])
{
	try {
		if (argc != 2) {
			cerr << "Usage: server <port>\n";
			return 1;
		}

		io_context io_context;

		using namespace std; // For atoi.
		Server s(io_context, atoi(argv[1]));

		io_context.run();
	} catch (exception& e) {
		cerr << "Exception: " << e.what() << "\n";
	}

	return 0;
}
