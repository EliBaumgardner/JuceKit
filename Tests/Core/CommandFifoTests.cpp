import "JuceKit/Catch2.h";
import "JuceKit/JuceProcessor.h";
import JuceKit.Core;
import std;

TEST_CASE("a command queue holds exactly its capacity, refuses the next command and counts what it lost", "[jucekit][realtime]")
{
    constexpr int capacity = 4;

    JuceKit::CommandFifo<int, capacity> queue;

    std::vector<int> received;

    const std::vector<int> expected { 0, 1, 2, 3 };

    for (int command = 0; command < capacity; ++command) {
        REQUIRE(queue.push(command));
    }

    CHECK_FALSE(queue.push(capacity));
    CHECK_FALSE(queue.push(capacity));

    queue.drain([&received](int command) { received.push_back(command); });

    CHECK(received == expected);
    CHECK(queue.takeDroppedCount() == 2);
    CHECK(queue.takeDroppedCount() == 0);
    CHECK(queue.push(capacity));
}
