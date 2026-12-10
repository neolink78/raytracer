#pragma once

#include <cstddef>
#include <string>

// One TCP connection, with POSIX sockets (ADR 0026). It closes its socket when it is destroyed,
// and cannot be copied. A failure, or a connection closed by the other side, throws
// std::runtime_error.
class Connection {
  public:
    // Connects to host (a name or an address) and port.
    Connection(const std::string& host, int port);
    // Takes an open socket, such as one given by accept.
    explicit Connection(int socket);
    ~Connection();
    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;

    // Sends all the bytes.
    void send(const std::string& bytes);
    // Waits until exactly count bytes have arrived, and gives them.
    std::string receive(std::size_t count);

  private:
    int _socket;
};
