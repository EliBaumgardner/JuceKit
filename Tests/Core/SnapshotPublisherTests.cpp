import "JuceKit/Catch2.h";
import "JuceKit/JuceProcessor.h";
import JuceKit.Core;
import std;

struct CountedSnapshot
{
    std::uint64_t generation = 0;

    std::shared_ptr<int> heldWhileAlive = std::make_shared<int>();
};

TEST_CASE("a snapshot replaced while the audio thread reads it lives until that block ends", "[jucekit][realtime]")
{
    JuceKit::SnapshotPublisher<CountedSnapshot> publisher;

    std::unique_ptr<CountedSnapshot> first  = std::make_unique<CountedSnapshot>();
    std::unique_ptr<CountedSnapshot> second = std::make_unique<CountedSnapshot>();

    const std::weak_ptr<int> firstAlive = first->heldWhileAlive;

    const CountedSnapshot* const firstAddress = first.get();

    publisher.publish(std::move(first));

    {
        const JuceKit::SnapshotPublisher<CountedSnapshot>::BlockScope block(publisher);

        REQUIRE(block.snapshot == firstAddress);

        publisher.publish(std::move(second));

        CHECK_FALSE(firstAlive.expired());
        CHECK(publisher.collectRetired());
        CHECK_FALSE(firstAlive.expired());
    }

    CHECK_FALSE(publisher.collectRetired());
    CHECK(firstAlive.expired());
}

TEST_CASE("a snapshot replaced between blocks is released at once and each published snapshot gets the next generation", "[jucekit][realtime]")
{
    JuceKit::SnapshotPublisher<CountedSnapshot> publisher;

    std::unique_ptr<CountedSnapshot> first  = std::make_unique<CountedSnapshot>();
    std::unique_ptr<CountedSnapshot> second = std::make_unique<CountedSnapshot>();

    const std::weak_ptr<int> firstAlive  = first->heldWhileAlive;
    const std::weak_ptr<int> secondAlive = second->heldWhileAlive;

    publisher.publish(std::move(first));

    {
        const JuceKit::SnapshotPublisher<CountedSnapshot>::BlockScope block(publisher);

        CHECK(block.snapshot->generation == 1);
    }

    publisher.publish(std::move(second));

    CHECK(firstAlive.expired());
    CHECK(publisher.published->generation == 2);

    publisher.withdraw();

    CHECK(secondAlive.expired());
    CHECK(publisher.published == nullptr);
}
