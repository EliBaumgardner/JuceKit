export module JuceKit.Core:CommandFifo;

import "JuceKit/JuceProcessor.h";
import "JuceKit/TrustedNonblocking.h";
import std;

/*
    CommandFifo carries ordered commands between one writer and one reader. When the reader falls
    behind, a full queue rejects the new command and preserves earlier ones. The writer can detect
    failure immediately and the reader can count missed commands, so an audio callback never has to
    wait for space. A command is plain data: a type whose copy could allocate does not compile.
*/

export namespace JuceKit
{

template <typename Command, int Capacity = 512>
class CommandFifo
{
public:

    static_assert(Capacity > 0);
    static_assert(std::is_trivially_copyable_v<Command>, "a command is copied on the audio thread, so copying it must not allocate");

    bool push(const Command& command) noexcept [[clang::nonblocking]]
    {
        TRUSTED_NONBLOCKING(const juce::AbstractFifo::ScopedWrite scope = fifo.write(1));

        if (scope.blockSize1 == 0) {
            droppedCount.fetch_add(1);

            return false;
        }

        buffer[static_cast<std::size_t>(scope.startIndex1)] = command;

        return true;
    }

    template <std::invocable<const Command&> ApplyCommand>
    void drain(ApplyCommand&& apply)
    {
        const juce::AbstractFifo::ScopedRead scope = fifo.read(fifo.getNumReady());

        scope.forEach([this, &apply](int readIndex) {
            const std::size_t index = static_cast<std::size_t>(readIndex);

            apply(buffer[index]);
        });
    }

    [[nodiscard]] bool hasPending() const noexcept { return fifo.getNumReady() > 0; }

    int takeDroppedCount() noexcept { return droppedCount.exchange(0); }

    static constexpr int capacity = Capacity;

private:

    static constexpr int storedCount = Capacity + 1;

    juce::AbstractFifo fifo { storedCount };

    std::array<Command, storedCount> buffer {};

    std::atomic<int> droppedCount { 0 };
};

}
