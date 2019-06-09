#include <cstdlib>
#include <functional>
#include <iostream>

#include <asio.hpp>
#include <asio/ssl.hpp>

#include "session.h"

using namespace asio;
using namespace asio::ip;
using namespace asio::ssl;
using namespace std;

class Server
{
	tcp::acceptor acceptor_;
	
	context context_;
	
public:
	Server( io_context& io_context, unsigned short port ):
			acceptor_( io_context, tcp::endpoint( tcp::v4(), port ) ),
		  context_( context::sslv23 )
	{
		context_.set_options(
		  context::default_workarounds
		  | context::no_sslv2
		  | context::single_dh_use );
		context_.use_certificate_chain_file( "server.pem" );
		context_.use_private_key_file( "server.pem", context::pem );

		do_accept();
	}

private:
	void do_accept()
	{
		acceptor_.async_accept(
		  [this]( const error_code& error, tcp::socket socket )
		{
			if ( !error )
			{
				make_shared<Session>( move( socket ), context_ )->start();
			}

			do_accept();
		} );
	}
	
};

int main( int argc, char* argv[] )
{
	try
	{
		if ( argc != 2 )
		{
			cerr << "Usage: server <port>\n";
			return 1;
		}

		io_context io_context;

		using namespace std; // For atoi.
		Server s( io_context, atoi( argv[1] ) );

		io_context.run();
	}
	catch ( exception& e )
	{
		cerr << "Exception: " << e.what() << "\n";
	}

	return 0;
}
