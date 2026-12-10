#include "protocol/frame.h"

#include <stdexcept>

std::string encodeFrame(const std::string& text) {
    if (text.empty() || text.size() > maxMessageLength) {
        throw std::runtime_error("a message must hold from 1 byte to 64 MiB, not " +
                                 std::to_string(text.size()));
    }
    std::uint32_t length = static_cast<std::uint32_t>(text.size());

    // Big-endian: the largest byte first.
    std::string frame;
    frame += static_cast<char>((length >> 24) & 0xFF);
    frame += static_cast<char>((length >> 16) & 0xFF);
    frame += static_cast<char>((length >> 8) & 0xFF);
    frame += static_cast<char>(length & 0xFF);
    return frame + text;
}

std::uint32_t readLength(const std::string& bytes) {
    if (bytes.size() != 4) {
        throw std::runtime_error("a length is 4 bytes, not " + std::to_string(bytes.size()));
    }

    std::uint32_t length = 0;
    for (char byte : bytes) {
        length = length * 256 + static_cast<unsigned char>(byte);
    }

    if (length == 0) {
        throw std::runtime_error("a message cannot be empty");
    }
    if (length > maxMessageLength) {
        throw std::runtime_error("a message of " + std::to_string(length) +
                                 " bytes is over 64 MiB");
    }
    return length;
}

void sendFrame(Connection& connection, const std::string& text) {
    connection.send(encodeFrame(text));
}

std::string receiveFrame(Connection& connection) {
    std::uint32_t length = readLength(connection.receive(4));
    return connection.receive(length);
}
