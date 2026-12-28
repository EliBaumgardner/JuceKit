export module JuceKit.Core:TerminalSession;

import "JuceKit/JuceProcessor.h";
import std;

import :PtySession;
import :TerminalEmulator;

/*
    TerminalSession owns a running program and the terminal screen that shows its output. Its reader
    thread signals the message thread when bytes arrive. The message thread updates the screen in
    batches so a busy program leaves time for typing and drawing. Closing the view keeps the program
    running until the session ends. Stopping drops the output not yet shown, so the session has
    ended when stop returns and a new program can start at once on a clear screen.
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
