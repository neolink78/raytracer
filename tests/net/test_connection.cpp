#include <catch2/catch_test_macros.hpp>

#include <stdexcept>
#include <string>

#include "net/connection.h"
#include "net/listener.h"

// The connection is tested on 127.0.0.1: a waiting connection is accepted by the system before
// the test calls accept, so one thread is enough.

TEST_CASE("Bytes sent on one side are received on the other") {
    Listener listener;
    Connection worker("127.0.0.1", listener.port());
    Connection controller(listener.accept());

    worker.send("hello");
    controller.send(std::string("\0\x01", 2));

    REQUIRE(controller.receive(5) == "hello");
    REQUIRE(worker.receive(2) == std::string("\0\x01", 2));
}

TEST_CASE("Bytes sent in two parts are received as one") {
    Listener listener;
    Connection worker("127.0.0.1", listener.port());
    Connection controller(listener.accept());

    worker.send("hel");
    worker.send("lo");

    REQUIRE(controller.receive(5) == "hello");
}

TEST_CASE("Receiving from a connection closed by the other side throws") {
    Listener listener;
    Connection worker("127.0.0.1", listener.port());
    {
        Connection controller(listener.accept());
        controller.send("hi");
    }

    REQUIRE(worker.receive(2) == "hi");
    REQUIRE_THROWS_AS(worker.receive(1), std::runtime_error);
}

TEST_CASE("Connecting to a port where nothing listens throws") {
    int port = 0;
    {
        Listener listener;
        port = listener.port();
    }

    REQUIRE_THROWS_AS(Connection("127.0.0.1", port), std::runtime_error);
}
