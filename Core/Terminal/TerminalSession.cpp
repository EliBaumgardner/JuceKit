module JuceKit.Core;

namespace KitUI
{

TerminalSession::TerminalSession()
{
    pty.onOutput = [this] { triggerAsyncUpdate(); };

    pty.onExit = [this](int) {
        exited = true;

        triggerAsyncUpdate();
    };
}

TerminalSession::~TerminalSession()
{
    pty.stop();

    cancelPendingUpdate();
}

PtySession::StartResult TerminalSession::start(PtySession::Launch launch)
{
    PtySession::StartResult result = PtySession::StartResult::AlreadyRunning;

    if (pty.running) {
        return result;
    }

    pty.stop();

    exited = false;

    launch.rows    = emulator.rows;
    launch.columns = emulator.columns;
    result         = pty.start(launch);

    status = Status::Failed;

    if (result == PtySession::StartResult::Started) {
        emulator.reset();

        status           = Status::Running;
        workingDirectory = launch.workingDirectory;
    }

    if (onStatusChanged != nullptr) {
        onStatusChanged();
    }

    return result;
}

void TerminalSession::stop()
{
    pty.stop();

    const std::string unreadOutput = pty.takeOutput();

    cancelPendingUpdate();

    exited = false;

    if (status == Status::Running) {
        status = Status::Ended;

        if (onStatusChanged != nullptr) {
            onStatusChanged();
        }
    }
}

void TerminalSession::sendInput()
{
    const std::string pending = emulator.takeOutput();

    if (! pending.empty()) {
        pty.write(pending);
    }
}

void TerminalSession::handleAsyncUpdate()
{
    const std::string received = pty.takeOutput(outputSliceBytes);

    const bool moreWaiting = received.size() == outputSliceBytes;

    if (! received.empty()) {
        emulator.write(received);

        sendInput();
    }

    if (moreWaiting) {
        triggerAsyncUpdate();
    }

    if (! moreWaiting && exited.exchange(false) && status == Status::Running) {
        status = Status::Ended;

        if (onStatusChanged != nullptr) {
            onStatusChanged();
        }
    }

    if (emulator.damaged && onScreenChanged != nullptr) {
        emulator.damaged = false;

        onScreenChanged();
    }
}

}
