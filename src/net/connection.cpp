#include "net/connection.h"

#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <stdexcept>

Connection::Connection(const std::string& host, int port) : _socket(-1) {
    std::string where = host + ":" + std::to_string(port);

    addrinfo hints{};
    hints.ai_family = AF_UNSPEC; // IPv4 or IPv6
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* found = nullptr;
    int status = ::getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &found);
    if (status != 0) {
        throw std::runtime_error("cannot find " + host + ": " + ::gai_strerror(status));
    }

    // A name may have several addresses: the first one that answers is kept.
    std::string reason = "no address";
    for (addrinfo* address = found; address != nullptr; address = address->ai_next) {
        int candidate = ::socket(address->ai_family, address->ai_socktype, address->ai_protocol);
        if (candidate < 0) {
            reason = std::strerror(errno);
            continue;
        }
        if (::connect(candidate, address->ai_addr, address->ai_addrlen) == 0) {
            _socket = candidate;
            break;
        }
        reason = std::strerror(errno);
        ::close(candidate);
    }
    ::freeaddrinfo(found);

    if (_socket < 0) {
        throw std::runtime_error("cannot connect to " + where + ": " + reason);
    }
}

Connection::Connection(int socket) : _socket(socket) {}

Connection::~Connection() {
    if (_socket >= 0) {
        ::close(_socket);
    }
}

void Connection::send(const std::string& bytes) {
    std::size_t sent = 0;
    while (sent < bytes.size()) {
        // MSG_NOSIGNAL: writing to a closed connection gives an error, instead of a signal that
        // would kill the program.
        ssize_t count = ::send(_socket, bytes.data() + sent, bytes.size() - sent, MSG_NOSIGNAL);
        if (count < 0) {
            if (errno == EINTR) {
                continue;
            }
            throw std::runtime_error(std::string("cannot send: ") + std::strerror(errno));
        }
        sent += static_cast<std::size_t>(count);
    }
}

std::string Connection::receive(std::size_t count) {
    std::string bytes(count, '\0');
    std::size_t received = 0;
    // TCP may cut the bytes into several parts: read until they are all there.
    while (received < count) {
        ssize_t part = ::recv(_socket, bytes.data() + received, count - received, 0);
        if (part == 0) {
            throw std::runtime_error("the other side closed the connection");
        }
        if (part < 0) {
            if (errno == EINTR) {
                continue;
            }
            throw std::runtime_error(std::string("cannot receive: ") + std::strerror(errno));
        }
        received += static_cast<std::size_t>(part);
    }
    return bytes;
}
