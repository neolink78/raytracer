#include <catch2/catch_test_macros.hpp>

#include <stdexcept>
#include <string>

#include "net/connection.h"
#include "net/listener.h"
#include "protocol/frame.h"

// Part 03 of the RFC, rule 2: a 4-byte unsigned length, big-endian, then that many bytes (ADR 0026).

TEST_CASE("A frame is the length of the text in 4 bytes, then the text") {
    REQUIRE(encodeFrame("{}") == std::string("\0\0\0\x02{}", 6));
}

TEST_CASE("The RFC's hello of 68 bytes starts with 00 00 00 44") {
    std::string hello = R"({"type": "hello", "version": 1, "group": "rayban", "login": "alice"})";

    std::string frame = encodeFrame(hello);

    REQUIRE(frame.size() == 4 + 68);
    REQUIRE(frame.substr(0, 4) == std::string("\0\0\0\x44", 4));
    REQUIRE(frame.substr(4) == hello);
}

TEST_CASE("A length above 255 takes more than one byte, the largest first") {
    // 300 = 1 * 256 + 44, and 44 is 0x2C.
    std::string text(300, 'a');

    REQUIRE(encodeFrame(text).substr(0, 4) == std::string("\0\0\x01\x2C", 4));
}

TEST_CASE("An empty text cannot be sent") {
    REQUIRE_THROWS_AS(encodeFrame(""), std::runtime_error);
}

TEST_CASE("A length is read big-endian") {
    REQUIRE(readLength(std::string("\0\0\0\x44", 4)) == 68);
    REQUIRE(readLength(std::string("\0\0\x01\x2C", 4)) == 300);
}

TEST_CASE("A length of 64 MiB is accepted, one byte more is refused") {
    // 64 MiB = 67 108 864 = 0x04000000.
    REQUIRE(maxMessageLength == 67108864);
    REQUIRE(readLength(std::string("\x04\0\0\0", 4)) == 67108864);
    REQUIRE_THROWS_AS(readLength(std::string("\x04\0\0\x01", 4)), std::runtime_error);
    REQUIRE_THROWS_AS(readLength(std::string("\xFF\xFF\xFF\xFF", 4)), std::runtime_error);
}

TEST_CASE("A length of 0 is refused") {
    REQUIRE_THROWS_AS(readLength(std::string("\0\0\0\0", 4)), std::runtime_error);
}

TEST_CASE("A length is exactly 4 bytes") {
    REQUIRE_THROWS_AS(readLength(std::string("\0\0\x44", 3)), std::runtime_error);
}

TEST_CASE("A message is sent as a frame and received whole") {
    Listener listener;
    Connection worker("127.0.0.1", listener.port());
    Connection controller(listener.accept());

    sendFrame(worker, "{}");
    controller.send(encodeFrame(R"({"type": "welcome", "id": "7"})"));

    REQUIRE(controller.receive(6) == std::string("\0\0\0\x02{}", 6));
    REQUIRE(receiveFrame(worker) == R"({"type": "welcome", "id": "7"})");
}

TEST_CASE("A frame with a length of 0 is refused before reading on") {
    Listener listener;
    Connection worker("127.0.0.1", listener.port());
    Connection controller(listener.accept());

    controller.send(std::string("\0\0\0\0", 4));

    REQUIRE_THROWS_AS(receiveFrame(worker), std::runtime_error);
}
