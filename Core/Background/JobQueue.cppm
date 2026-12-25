export module JuceKit.Core:JobQueue;

import "JuceKit/JuceProcessor.h";
import std;

/*
    JobQueue runs tasks one at a time on a background thread. A ticket holds the result once the
    worker marks it ready. Callers can share the latest ticket for equal inputs. When the last
    caller lets go, a long task can detect that its result is unwanted and stop early. This also
    matters at shutdown because destroying the queue waits for the worker to finish.
*/

export namespace JuceKit
{

template <typename Input, typename Output>
class JobQueue
{
public:

    struct Ticket;

    using IsAbandoned     = std::function<bool()>;
    using Work            = std::function<Output(const Input&, const IsAbandoned&)>;
    using DescribeFailure = std::function<Output(const juce::String& reason)>;

    JobQueue(Work work, DescribeFailure describeFailure)
        : work           (std::move(work)),
          describeFailure(std::move(describeFailure))
    {
    }

    ~JobQueue()
    {
        if (worker != nullptr) {
            worker->removeAllJobs(true, -1);
        }
    }

    [[nodiscard]] std::shared_ptr<Ticket> request(Input input)
    {
        std::shared_ptr<Ticket> ticket = recentTicket.lock();

        if constexpr (std::equality_comparable<Input>) {
            if (ticket != nullptr && ticket->input == input) {
                return ticket;
            }
        }

        if (worker == nullptr) {
            const auto options = juce::ThreadPoolOptions().withNumberOfThreads(threadCount).withThreadStackSizeBytes(stackBytes);

            worker = std::make_unique<juce::ThreadPool>(options);
        }

        ticket        = std::make_shared<Ticket>();
        ticket->input = std::move(input);

        recentTicket = ticket;

        worker->addJob([this, waiting = recentTicket] { run(waiting); });

        return ticket;
    }

    struct Ticket
    {
        Input  input {};
        Output output {};

        std::atomic<bool> ready { false };
    };

    std::weak_ptr<Ticket> recentTicket;

private:

    void run(const std::weak_ptr<Ticket>& waiting) const
    {
        const juce::ThreadPoolJob* const poolJob = juce::ThreadPoolJob::getCurrentThreadPoolJob();

        const IsAbandoned isAbandoned = [&waiting, poolJob] { return waiting.expired() || poolJob->shouldExit(); };

        std::shared_ptr<Ticket> ticket = waiting.lock();

        if (ticket == nullptr) {
            return;
        }

        const Input input = ticket->input;

        ticket.reset();

        Output output = runGuarded(input, isAbandoned);

        ticket = waiting.lock();

        if (ticket != nullptr) {
            ticket->output = std::move(output);

            ticket->ready.store(true, std::memory_order_release);
        }
    }

    Output runGuarded(const Input& input, const IsAbandoned& isAbandoned) const
    {
        try {
            return work(input, isAbandoned);
        }
        catch (const std::exception& error) {
            return describeFailure(error.what());
        }
        catch (...) {
            return describeFailure("an unknown error");
        }
    }

    static constexpr int threadCount = 1;

    static constexpr std::size_t stackBytes = 8u << 20;

    Work            work;
    DescribeFailure describeFailure;

    std::unique_ptr<juce::ThreadPool> worker;
};

}
