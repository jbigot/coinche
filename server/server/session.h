#include <cstdlib>
#include <functional>
#include <iostream>
#include <asio.hpp>
#include <asio/ssl.hpp>

using namespace asio;
using namespace asio::ip;
using namespace asio::ssl;
using namespace std;

class Session:
		public enable_shared_from_this<Session>
{
public:
	Session( tcp::socket socket, context& context )
		: socket_( move( socket ), context )
	{
	}

	void start()
	{
		do_handshake();
	}

private:
	void do_handshake()
	{
		auto self( shared_from_this() );
		socket_.async_handshake( stream_base::server,
		                         [this, self]( const error_code& error )
		{
			if ( !error )
			{
				do_read();
			}
		} );
	}

	void do_read()
	{
		auto self( shared_from_this() );
		socket_.async_read_some( buffer( data_ ),
		                         [this, self]( const error_code& ec, size_t length )
		{
			if ( !ec )
			{
				do_write( length );
			}
		} );
	}

	void do_write( size_t length )
	{
		auto self( shared_from_this() );
		async_write( socket_, buffer( data_, length ),
		             [this, self]( const error_code& ec,
		                           size_t /*length*/ )
		{
			if ( !ec )
			{
				do_read();
			}
		} );
	}

	stream<tcp::socket> socket_;
	char data_[1024];
};


