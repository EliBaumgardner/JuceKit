import "JuceKit/JuceInterface.h";
import "JuceKit/Catch2.h";
import JuceKit.Core;
import std;

static constexpr int waitMs = 5000;

TEST_CASE("stopping a terminal session that still holds unread output ends it at once, and the next program starts on a clear screen", "[terminal][pty]")
{
    KitUI::TerminalSession session;

    KitUI::PtySession::Launch printing;
    KitUI::PtySession::Launch next;

    printing.program   = "/bin/sh";
    printing.arguments = { "-c", "head -c 300000 /dev/zero | tr '\\000' x" };

    next.program   = "/bin/sh";
    next.arguments = { "-c", "echo ready; sleep 30" };

    REQUIRE(session.start(printing) == KitUI::PtySession::StartResult::Started);

    for (int attempt = 0; attempt < waitMs && session.pty.running; ++attempt) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    REQUIRE_FALSE(session.pty.running);

    session.stop();

    const KitUI::TerminalSession::Status statusAfterStop = session.status;

    const KitUI::PtySession::StartResult restarted = session.start(next);

    const bool shown = JuceKit::MessageLoop::pumpUntil([&session] { return session.emulator.rowText(0) == "ready"; }, waitMs);

    session.stop();

    CHECK(statusAfterStop == KitUI::TerminalSession::Status::Ended);
    CHECK(restarted == KitUI::PtySession::StartResult::Started);
    CHECK(shown);
}

TEST_CASE("where the clipboard keys are Control with Shift, a plain Control key reaches the program, so Control-C ends it", "[terminal][pty]")
{
    KitUI::TerminalSession session;
    KitUI::TerminalView    view(session);

    KitUI::PtySession::Launch waiting;

    const juce::ModifierKeys control      { juce::ModifierKeys::ctrlModifier };
    const juce::ModifierKeys controlShift { juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier };

    const juce::juce_wchar interruptCharacter = 3;

    const juce::KeyPress controlShiftC { 'C', controlShift, interruptCharacter };
    const juce::KeyPress controlC      { 'c', control, interruptCharacter };

    waiting.program   = "/bin/sh";
    waiting.arguments = { "-c", "echo ready; sleep 30" };

    view.clipboardModifiers = controlShift.getRawFlags();

    REQUIRE(session.start(waiting) == KitUI::PtySession::StartResult::Started);
    REQUIRE(JuceKit::MessageLoop::pumpUntil([&session] { return session.emulator.rowText(0) == "ready"; }, waitMs));

    const bool copyKeyTaken = view.keyPressed(controlShiftC);
    const bool runningAfter = session.pty.running;

    view.keyPressed(controlC);

    const bool ended = JuceKit::MessageLoop::pumpUntil([&session] { return ! session.pty.running; }, waitMs);

    session.stop();

    CHECK_FALSE(copyKeyTaken);
    CHECK(runningAfter);
    CHECK(ended);
}
