#include "net/listener.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <stdexcept>

Listener::Listener() : _socket(::socket(AF_INET, SOCK_STREAM, 0)), _port(0) {
    if (_socket < 0) {
        throw std::runtime_error("listener: cannot open a socket");
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = 0; // the system chooses a free port
    socklen_t size = sizeof(address);
    if (::bind(_socket, reinterpret_cast<sockaddr*>(&address), size) != 0 ||
        ::listen(_socket, 4) != 0 ||
        ::getsockname(_socket, reinterpret_cast<sockaddr*>(&address), &size) != 0) {
        ::close(_socket);
        throw std::runtime_error("listener: cannot listen on 127.0.0.1");
    }
    _port = ntohs(address.sin_port);
}

Listener::~Listener() {
    ::close(_socket);
}

int Listener::port() const {
    return _port;
}

int Listener::accept() {
    int connection = ::accept(_socket, nullptr, nullptr);
    if (connection < 0) {
        throw std::runtime_error("listener: cannot accept a connection");
    }
    return connection;
}
