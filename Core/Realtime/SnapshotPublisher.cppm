export module JuceKit.Core:SnapshotPublisher;

import "JuceKit/JuceProcessor.h";
import std;

/*
    SnapshotPublisher lets the audio thread read one complete version of a data set for an entire
    block. The message thread assigns each new version a generation number so playback can recognise
    a replacement. If a block is still reading the old version, the publisher holds it until the
    block ends and releases it on the message thread. Publishing takes the version over for good,
    so no caller can change it afterwards, and `published` shows the version in force without
    letting it be replaced. Use the audio pointer only within the block.
*/

export namespace JuceKit
{

template <typename Snapshot>
class SnapshotPublisher : private juce::Timer
{
public:

    SnapshotPublisher() = default;

    ~SnapshotPublisher() override
    {
        stopTimer();
    }

    [[nodiscard]] const Snapshot* beginBlock() noexcept [[clang::nonblocking]]
    {
        blockEpoch.fetch_add(1, std::memory_order_seq_cst);

        return currentSnapshot.load(std::memory_order_seq_cst);
    }

    void endBlock() noexcept [[clang::nonblocking]]
    {
        blockEpoch.fetch_add(1, std::memory_order_seq_cst);
    }

    void publish(std::unique_ptr<Snapshot> snapshot)
    {
        static_assert(std::atomic<const Snapshot*>::is_always_lock_free, "the audio thread must be able to read the snapshot without a lock");

        snapshot->generation = ++snapshotGeneration;

        std::shared_ptr<const Snapshot> finished = std::move(snapshot);

        replacePublished(std::move(finished));
    }

    void withdraw()
    {
        replacePublished(nullptr);
    }

    bool collectRetired()
    {
        const std::uint64_t epoch = blockEpoch.load(std::memory_order_seq_cst);

        std::erase_if(retiredSnapshots, [epoch](const RetiredSnapshot& entry) { return epoch > entry.retiredAtEpoch; });

        return ! retiredSnapshots.empty();
    }

    struct BlockScope
    {
        explicit BlockScope(SnapshotPublisher& publisher) noexcept [[clang::nonblocking]]
            : publisher(publisher),
              snapshot (publisher.beginBlock())
        {
        }

        BlockScope           (const BlockScope&) = delete;
        BlockScope& operator=(const BlockScope&) = delete;

        ~BlockScope() noexcept [[clang::nonblocking]]
        {
            publisher.endBlock();
        }

        SnapshotPublisher& publisher;

        const Snapshot* const snapshot;
    };

    const std::shared_ptr<const Snapshot>& published { inForce };

private:

    void replacePublished(std::shared_ptr<const Snapshot> snapshot)
    {
        const Snapshot* const raw = snapshot.get();

        std::shared_ptr<const Snapshot> retired = std::exchange(inForce, std::move(snapshot));

        currentSnapshot.store(raw, std::memory_order_seq_cst);

        const std::uint64_t retiredAtEpoch = blockEpoch.load(std::memory_order_seq_cst);

        const bool audioThreadInsideBlock = retiredAtEpoch % 2 != 0;

        if (retired != nullptr && audioThreadInsideBlock) {
            retiredSnapshots.push_back({ std::move(retired), retiredAtEpoch });
        }

        if (collectRetired() && ! isTimerRunning()) {
            startTimer(retiredCheckMs);
        }
    }

    void timerCallback() override
    {
        if (! collectRetired()) {
            stopTimer();
        }
    }

    struct RetiredSnapshot
    {
        std::shared_ptr<const Snapshot> snapshot;

        std::uint64_t retiredAtEpoch = 0;
    };

    static constexpr int retiredCheckMs = 250;

    std::atomic<const Snapshot*> currentSnapshot { nullptr };
    std::atomic<std::uint64_t>   blockEpoch      { 0 };

    std::vector<RetiredSnapshot> retiredSnapshots;

    std::shared_ptr<const Snapshot> inForce;

    std::uint64_t snapshotGeneration = 0;
};

}
