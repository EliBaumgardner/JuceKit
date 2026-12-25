export module JuceKit.Core:LatestJob;

import "JuceKit/JuceProcessor.h";
import std;

import :JobQueue;

/*
    LatestJob gives the editor the result of its most recent request to a JobQueue. When checking
    a script, runAfterPause waits for a break in typing so the computer need not check every
    keystroke. If an earlier check is still running, its result cannot replace the answer for the
    newer text.
*/

export namespace JuceKit
{

template <typename Input, typename Output>
class LatestJob : private juce::Timer
{
public:

    using Queue  = JobQueue<Input, Output>;
    using Ticket = typename Queue::Ticket;

    explicit LatestJob(Queue& queue)
        : queue(queue)
    {
    }

    ~LatestJob() override
    {
        stopTimer();
    }

    void run(Input input)
    {
        waitingForPause.reset();

        running = queue.request(std::move(input));

        startTimer(readyPollMs);

        if (onStarted != nullptr) {
            onStarted();
        }
    }

    void runAfterPause(Input input)
    {
        running.reset();

        waitingForPause = std::move(input);

        startTimer(pauseMs);
    }

    void cancel()
    {
        stopTimer();

        running.reset();
        waitingForPause.reset();
    }

    [[nodiscard]] bool isPending() const { return isTimerRunning(); }

    static constexpr int pauseMs     = 250;
    static constexpr int readyPollMs = 10;

    std::function<void()>                               onStarted;
    std::function<void(const std::shared_ptr<Ticket>&)> onFinished;

private:

    void timerCallback() override
    {
        if (waitingForPause.has_value()) {
            Input input = std::move(*waitingForPause);

            run(std::move(input));

            return;
        }

        if (running == nullptr || ! running->ready.load(std::memory_order_acquire)) {
            return;
        }

        const std::shared_ptr<Ticket> finished = std::move(running);

        stopTimer();

        if (onFinished != nullptr) {
            onFinished(finished);
        }
    }

    Queue& queue;

    std::optional<Input> waitingForPause;

    std::shared_ptr<Ticket> running;
};

}
