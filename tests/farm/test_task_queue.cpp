#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <chrono>
#include <thread>

#include "farm/task_queue.h"

TEST_CASE("Tiles are taken in order") {
    TaskQueue queue(3);
    int id = -1;

    REQUIRE(queue.take(id));
    REQUIRE(id == 0);
    REQUIRE(queue.take(id));
    REQUIRE(id == 1);
}

TEST_CASE("A tile given back is the next one taken") {
    TaskQueue queue(3);
    int id = -1;
    queue.take(id);
    queue.take(id);

    queue.giveBack(0);

    REQUIRE(queue.take(id));
    REQUIRE(id == 0);
}

TEST_CASE("A tile counts once, even if two results come in") {
    TaskQueue queue(2);
    int id = -1;
    queue.take(id);

    REQUIRE(queue.complete(0));
    REQUIRE_FALSE(queue.complete(0));
    REQUIRE(queue.done() == 1);
    REQUIRE(queue.total() == 2);
}

TEST_CASE("A done tile given back isn't rendered again") {
    TaskQueue queue(2);
    int id = -1;
    queue.take(id);
    queue.complete(0);

    queue.giveBack(0);

    REQUIRE(queue.take(id));
    REQUIRE(id == 1);
}

TEST_CASE("Once every tile is done, take returns false and the queue is finished") {
    TaskQueue queue(1);
    int id = -1;
    queue.take(id);
    REQUIRE_FALSE(queue.finished());

    queue.complete(0);

    REQUIRE(queue.finished());
    REQUIRE_FALSE(queue.take(id));
}

TEST_CASE("A worker waiting for a tile gets the one another worker lost") {
    TaskQueue queue(1);
    int first = -1;
    queue.take(first);

    int second = -1;
    bool taken = false;
    std::atomic<bool> returned = false;
    std::thread waiting([&] {
        taken = queue.take(second);
        returned = true;
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    CHECK_FALSE(returned);

    queue.giveBack(first);
    waiting.join();

    REQUIRE(taken);
    REQUIRE(second == 0);
}

TEST_CASE("A worker waiting for a tile stops waiting when the last tile is done") {
    TaskQueue queue(1);
    int first = -1;
    queue.take(first);

    int second = -1;
    bool taken = true;
    std::atomic<bool> returned = false;
    std::thread waiting([&] {
        taken = queue.take(second);
        returned = true;
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    CHECK_FALSE(returned);

    queue.complete(first);
    waiting.join();

    REQUIRE_FALSE(taken);
}

TEST_CASE("A result for a tile that doesn't exist is refused") {
    TaskQueue queue(2);

    REQUIRE_FALSE(queue.complete(-1));
    REQUIRE_FALSE(queue.complete(2));
    REQUIRE(queue.done() == 0);
}

TEST_CASE("Giving back a tile that doesn't exist changes nothing") {
    TaskQueue queue(1);
    int id = -1;

    queue.giveBack(-1);
    queue.giveBack(1);

    REQUIRE(queue.take(id));
    REQUIRE(id == 0);
}

TEST_CASE("A tile given back twice is rendered once more, not twice") {
    TaskQueue queue(2);
    int id = -1;
    queue.take(id);

    queue.giveBack(0);
    queue.giveBack(0);

    REQUIRE(queue.take(id));
    REQUIRE(id == 0);
    REQUIRE(queue.take(id));
    REQUIRE(id == 1);
}

TEST_CASE("A tile whose late result came in while it waited again isn't rendered again") {
    TaskQueue queue(2);
    int id = -1;
    queue.take(id);
    queue.giveBack(0);

    REQUIRE(queue.complete(0));

    REQUIRE(queue.take(id));
    REQUIRE(id == 1);
}
