import "JuceKit/Catch2.h";
import "JuceKit/JuceProcessor.h";
import JuceKit.Core;
import std;

static juce::String describeFailure(const juce::String& reason)
{
    return "failed: " + reason;
}

TEST_CASE("work that throws finishes its ticket with a described failure, whatever it throws", "[jucekit][background]")
{
    const auto work = [](const int& input, const std::function<bool()>&) -> juce::String {
        if (input == 0) {
            throw std::runtime_error("no input");
        }

        throw input;
    };

    JuceKit::JobQueue<int, juce::String> queue { work, describeFailure };

    const auto standard = queue.request(0);
    const auto other    = queue.request(1);

    REQUIRE(JuceKit::MessageLoop::pumpUntil([&other] { return other->ready.load(); }));

    CHECK(standard->output == "failed: no input");
    CHECK(other->output == "failed: an unknown error");
}

TEST_CASE("two requests for the same input share one piece of work", "[jucekit][background]")
{
    std::atomic<int> runs { 0 };

    const auto work = [&runs](const int& input, const std::function<bool()>&) {
        ++runs;

        return juce::String(input);
    };

    JuceKit::JobQueue<int, juce::String> queue { work, describeFailure };

    const auto first  = queue.request(7);
    const auto second = queue.request(7);

    REQUIRE(JuceKit::MessageLoop::pumpUntil([&second] { return second->ready.load(); }));

    CHECK(first == second);
    CHECK(runs.load() == 1);
}

TEST_CASE("only the newest request is reported, and a cancelled one never is", "[jucekit][background]")
{
    const auto work = [](const int& input, const std::function<bool()>&) { return juce::String(input); };

    JuceKit::JobQueue<int, juce::String> queue { work, describeFailure };

    JuceKit::LatestJob<int, juce::String> job { queue };

    std::vector<juce::String> reported;

    const std::vector<juce::String> expected { "2" };

    const auto finished = [&job] { return ! job.isPending(); };

    job.onFinished = [&reported](const auto& ticket) { reported.push_back(ticket->output); };

    job.run(1);
    job.run(2);

    REQUIRE(JuceKit::MessageLoop::pumpUntil(finished));

    CHECK(reported == expected);

    job.runAfterPause(3);
    job.cancel();

    CHECK_FALSE(job.isPending());

    CHECK(reported == expected);
}
