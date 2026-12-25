export module JuceKit.Core:TerminalSession;

import "JuceKit/JuceProcessor.h";
import std;

import :PtySession;
import :TerminalEmulator;

/*
    TerminalSession owns a running program and the text on its terminal screen. Hiding the view
    leaves the program running, so the user can close a panel and return to the same work.
    handleAsyncUpdate processes a portion of the output at a time to keep a busy program from
    delaying typing and drawing. Destroying the session stops the program.
*/

export namespace KitUI
{

class TerminalSession : private juce::AsyncUpdater
{
public:

    TerminalSession();
    ~TerminalSession() override;

    PtySession::StartResult start(PtySession::Launch launch);

    void stop     ();
    void sendInput();

    TerminalSession           (const TerminalSession&) = delete;
    TerminalSession& operator=(const TerminalSession&) = delete;

    enum class Status { NotStarted, Running, Ended, Failed };

    static constexpr int defaultRows    = 24;
    static constexpr int defaultColumns = 80;

    std::function<void()> onScreenChanged;
    std::function<void()> onStatusChanged;

    TerminalEmulator emulator { defaultRows, defaultColumns };
    PtySession       pty;

    std::string workingDirectory;

    Status status = Status::NotStarted;

private:

    void handleAsyncUpdate() override;

    static constexpr std::size_t outputSliceBytes = 64u << 10;

    std::atomic<bool> exited { false };
};

}
