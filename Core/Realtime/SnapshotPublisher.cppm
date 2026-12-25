export module JuceKit.Core:SnapshotPublisher;

import "JuceKit/JuceProcessor.h";
import std;

/*
    SnapshotPublisher hands the audio thread a complete version of the plugin's data, called a
    snapshot. A newer version can arrive while playback is reading the previous one. The audio
    thread holds a BlockScope throughout that read, letting the message thread release the old
    version only when it is no longer in use. Do not change data after publishing it.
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

    void publish(std::shared_ptr<Snapshot> snapshot)
    {
        static_assert(std::atomic<const Snapshot*>::is_always_lock_free, "the audio thread must be able to read the snapshot without a lock");

        snapshot->generation = ++snapshotGeneration;

        replacePublished(std::move(snapshot));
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

    std::shared_ptr<const Snapshot> published;

private:

    void replacePublished(std::shared_ptr<const Snapshot> snapshot)
    {
        const Snapshot* const raw = snapshot.get();

        std::shared_ptr<const Snapshot> retired = std::exchange(published, std::move(snapshot));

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

    std::uint64_t snapshotGeneration = 0;
};

}
