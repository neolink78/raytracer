#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

#include "protocol/message.h"

// The messages of part 03 of the RFC (ADR 0026).

TEST_CASE("hello gives the version 1, the group and the login") {
    // nlohmann/json writes the fields in alphabetical order, without spaces.
    REQUIRE(helloMessage("rayban", "alice") ==
            R"({"group":"rayban","login":"alice","type":"hello","version":1})");
}

TEST_CASE("welcome is read with its id") {
    Message message = parseMessage(R"({"type": "welcome", "id": "7"})");

    REQUIRE(message.type == "welcome");
    REQUIRE(message.id == "7");
}

TEST_CASE("error is read with its reason") {
    Message message = parseMessage(R"({"type": "error", "reason": "unsupported version 2"})");

    REQUIRE(message.type == "error");
    REQUIRE(message.reason == "unsupported version 2");
}

TEST_CASE("Fields that the worker does not know are ignored") {
    Message message = parseMessage(R"({"type": "welcome", "id": "7", "motd": "hi"})");

    REQUIRE(message.id == "7");
}

TEST_CASE("Bytes that are not a JSON object are refused") {
    REQUIRE_THROWS_AS(parseMessage("hello"), std::runtime_error);
    REQUIRE_THROWS_AS(parseMessage(R"(["welcome"])"), std::runtime_error);
    REQUIRE_THROWS_AS(parseMessage("{}"), std::runtime_error);
    REQUIRE_THROWS_AS(parseMessage(R"({"type": 1})"), std::runtime_error);
}

TEST_CASE("A message type that the worker does not know is refused") {
    REQUIRE_THROWS_AS(parseMessage(R"({"type": "scene"})"), std::runtime_error);
}

TEST_CASE("welcome needs an id that is a non-empty string") {
    REQUIRE_THROWS_AS(parseMessage(R"({"type": "welcome"})"), std::runtime_error);
    REQUIRE_THROWS_AS(parseMessage(R"({"type": "welcome", "id": ""})"), std::runtime_error);
    REQUIRE_THROWS_AS(parseMessage(R"({"type": "welcome", "id": 7})"), std::runtime_error);
}

TEST_CASE("error needs a reason that is a non-empty string") {
    REQUIRE_THROWS_AS(parseMessage(R"({"type": "error"})"), std::runtime_error);
    REQUIRE_THROWS_AS(parseMessage(R"({"type": "error", "reason": ""})"), std::runtime_error);
}
