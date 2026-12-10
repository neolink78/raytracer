#include <catch2/catch_test_macros.hpp>

#include <sstream>
#include <stdexcept>
#include <string>

#include "net/connection.h"
#include "net/listener.h"
#include "protocol/frame.h"
#include "protocol/message.h"
#include "worker/worker.h"

// The worker of part 03 of the RFC (ADR 0026). The test plays the controller: what it sends
// waits in the connection until the worker reads it, so one thread is enough.

TEST_CASE("An address is a host and a port") {
    Address address = parseAddress("host.docker.internal:24601");

    REQUIRE(address.host == "host.docker.internal");
    REQUIRE(address.port == 24601);
}

TEST_CASE("The port is after the last colon") {
    Address address = parseAddress("a:b:1");

    REQUIRE(address.host == "a:b");
    REQUIRE(address.port == 1);
}

TEST_CASE("An address without a host or a port from 1 to 65535 is refused") {
    REQUIRE(parseAddress("localhost:65535").port == 65535);
    REQUIRE_THROWS_AS(parseAddress("localhost"), std::runtime_error);
    REQUIRE_THROWS_AS(parseAddress(":24600"), std::runtime_error);
    REQUIRE_THROWS_AS(parseAddress("localhost:"), std::runtime_error);
    REQUIRE_THROWS_AS(parseAddress("localhost:0"), std::runtime_error);
    REQUIRE_THROWS_AS(parseAddress("localhost:65536"), std::runtime_error);
    REQUIRE_THROWS_AS(parseAddress("localhost:24a"), std::runtime_error);
    REQUIRE_THROWS_AS(parseAddress("localhost:-1"), std::runtime_error);
    REQUIRE_THROWS_AS(parseAddress("localhost:+1"), std::runtime_error);
    REQUIRE_THROWS_AS(parseAddress("localhost:99999999999"), std::runtime_error);
}

TEST_CASE("The worker says hello first, and stops the session on error") {
    Listener listener;
    Connection worker("127.0.0.1", listener.port());
    Connection controller(listener.accept());
    controller.send(encodeFrame(R"({"type": "error", "reason": "unsupported version 1"})"));
    std::ostringstream log;

    serveOnce(worker, "rayban", "alice", log);

    REQUIRE(receiveFrame(controller) == helloMessage("rayban", "alice"));
    REQUIRE(log.str() == "error from the controller: unsupported version 1\n");
}

TEST_CASE("After welcome, the worker keeps the connection and reads on") {
    Listener listener;
    Connection worker("127.0.0.1", listener.port());
    Connection controller(listener.accept());
    controller.send(encodeFrame(R"({"type": "welcome", "id": "7"})"));
    controller.send(encodeFrame(R"({"type": "error", "reason": "full"})"));
    std::ostringstream log;

    serveOnce(worker, "rayban", "alice", log);

    REQUIRE(log.str() == "welcome, id 7\nerror from the controller: full\n");
}

TEST_CASE("A controller that closes the connection ends the session with an exception") {
    Listener listener;
    Connection worker("127.0.0.1", listener.port());
    {
        Connection controller(listener.accept());
        controller.send(encodeFrame(R"({"type": "welcome", "id": "7"})"));
    }
    std::ostringstream log;

    // Whether the welcome is read before the close depends on TCP: only the end is checked.
    REQUIRE_THROWS_AS(serveOnce(worker, "rayban", "alice", log), std::runtime_error);
}

TEST_CASE("A message the worker does not know ends the session with an exception") {
    Listener listener;
    Connection worker("127.0.0.1", listener.port());
    Connection controller(listener.accept());
    controller.send(encodeFrame(R"({"type": "scene"})"));
    std::ostringstream log;

    REQUIRE_THROWS_AS(serveOnce(worker, "rayban", "alice", log), std::runtime_error);
}

TEST_CASE("A length of 0 ends the session with an exception") {
    Listener listener;
    Connection worker("127.0.0.1", listener.port());
    Connection controller(listener.accept());
    controller.send(std::string("\0\0\0\0", 4));
    std::ostringstream log;

    REQUIRE_THROWS_AS(serveOnce(worker, "rayban", "alice", log), std::runtime_error);
}
