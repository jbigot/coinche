#pragma once

#include <cstdlib>
#include <functional>
#include <iostream>

#include <asio.hpp>
#include <asio/ssl.hpp>

#include "session.hpp"

using namespace asio;
using namespace asio::ip;
using namespace asio::ssl;
using namespace std;

class Server
{
	tcp::acceptor m_acceptor;

	context m_context;

  public:
	Server(io_context& io_context, unsigned short port);

  private:
	void do_accept();
};

int main(int, char*[]);
