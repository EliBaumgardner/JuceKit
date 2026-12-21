#pragma once

#include <juce_events/juce_events.h>

#include "PtySession.h"
#include "TerminalEmulator.h"

#include <atomic>
#include <cstddef>
#include <functional>
#include <string>

/*
    A program running in a terminal, kept apart from any view of it: the pseudo-terminal it runs
    on, the screen its output draws and whether it has started, is running, has ended or could not
    start. TerminalSession::handleAsyncUpdate takes the program's output from PtySession on the
    message thread as it arrives, at most outputSliceBytes per update, scheduling another update
    while more waits so a flood of output never stalls the message thread. It draws the output into
    the screen whether or not a view is showing it, so a view that opens later finds the screen and
    its scrollback as the program left them, and the program keeps running when a view goes.
    Starting a new program resets the screen, so it begins on a blank primary screen with no
    scrollback, title or modes left by the one before.

    Whoever owns it decides how long the program may outlive its views; stopping, which the
    destructor also does, ends the program first. A TerminalView attaches to it to paint the screen
    and send the user's keys, and is told each time the screen changes; one other listener is told
    each time the status changes.
*/

namespace JuceKitUI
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
