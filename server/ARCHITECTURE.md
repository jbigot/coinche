# server

`coincheserver`: an asio TLS server, for future network play. `Server` accepts connections
(certificate and key from `server.pem` in the working directory), one `Session` each. For now a
`Session` is the asio echo example: it sends back what it receives. No game logic yet.
