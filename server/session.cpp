#include <asio.hpp>
#include <asio/ssl.hpp>
#include <cstdlib>
#include <functional>
#include <iostream>

#include "session.hpp"

using namespace asio;
using namespace asio::ip;
using namespace asio::ssl;
using namespace std;

Session::Session(tcp::socket socket, context& context):
				m_socket(move(socket), context)
{}

void Session::start()
{
	do_handshake();
}

void Session::do_handshake()
{
	auto self(shared_from_this());
	m_socket.async_handshake(
					stream_base::server, [this, self](const error_code& error) {
						if (!error) { do_read(); }
					});
}

void Session::do_read()
{
	auto self(shared_from_this());
	m_socket.async_read_some(
					buffer(m_data), [this, self](const error_code& ec, size_t length) {
						if (!ec) { do_write(length); }
					});
}

void Session::do_write(size_t length)
{
	auto self(shared_from_this());
	async_write(m_socket, buffer(m_data, length),
					[this, self](const error_code& ec, size_t /*length*/) {
						if (!ec) { do_read(); }
					});
}
