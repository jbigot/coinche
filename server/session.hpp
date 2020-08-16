#pragma once

#include <asio.hpp>
#include <asio/ssl.hpp>
#include <cstdlib>
#include <functional>
#include <iostream>

using namespace asio;
using namespace asio::ip;
using namespace asio::ssl;
using namespace std;

class Session: public enable_shared_from_this<Session>
{
	stream<tcp::socket> m_socket;

	char m_data[1024];

  public:
	Session(tcp::socket socket, context& context);

	void start();

  private:
	void do_handshake();

	void do_read();

	void do_write(size_t length);
};
