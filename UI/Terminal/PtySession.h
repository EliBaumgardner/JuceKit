#pragma once

#include <atomic>
#include <cstddef>
#include <functional>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

/*
    A shell, or any other program, running on its own pseudo-terminal, so it behaves as it would in
    a terminal window: it sees a real terminal, can draw full-screen programs and is told when the
    window changes size. The program's output is read on a background thread and kept until it is
    taken, with a callback each time more arrives and one when the program ends. When more than
    maximumPendingOutput bytes wait to be taken, the reader thread stops reading, so a program that
    prints faster than the screen draws is paused by its terminal instead of filling memory;
    PtySession::takeOutput wakes the reader again. PtySession::write never blocks: bytes the
    program has not read yet wait in the session, and the reader thread writes them to the program
    as it reads. Stopping hangs up
    on the program and its process group, asks them to end, forces them if they will not, and waits
    for the program, so no process is left behind. Its arguments and environment are built before
    the process splits, because the new process may not allocate before it starts the program
    while other threads hold locks. The program starts with default signal handling, an empty
    signal mask and none of the host's open files, and does not start at all when its working
    folder cannot be entered.

    It carries bytes only; TerminalEmulator works out what they show. It is macOS and POSIX only,
    and a host that forbids starting processes gets a result saying so rather than a crash. The
    callbacks run on the reader thread, so their receiver must hand the work to its own thread.
*/

namespace JuceKitUI
{

class PtySession
{
public:

    PtySession() = default;
    ~PtySession();

    struct Launch;
    enum class StartResult;

    StartResult start(const Launch& launch);

    void write (std::string_view bytes);
    void resize(int rowCount, int columnCount);
    void stop  ();

    std::string takeOutput(std::size_t maximumBytes = std::string::npos);

    PtySession           (const PtySession&) = delete;
    PtySession& operator=(const PtySession&) = delete;

    enum class StartResult { Started, AlreadyRunning, OpenFailed, ForkFailed };

    struct Launch
    {
        std::string program;
        std::string workingDirectory;

        std::vector<std::string>                         arguments;
        std::vector<std::pair<std::string, std::string>> environment;

        int rows    = 24;
        int columns = 80;
    };

    std::function<void()>    onOutput;
    std::function<void(int)> onExit;

    std::atomic<bool> running { false };

    int childId = -1;

private:

    void readUntilExit   ();
    void waitForChild    ();
    void terminateChild  ();
    void closeDescriptors();

    void wakeReader   ();
    void drainWakePipe();

    bool openWakePipe        ();
    bool handleMasterReadable();
    bool handleReadyEvents   (short masterEvents, short wakeEvents);
    bool flushInput          ();
    bool waitWhileRunning    (int timeoutMs) const;

    int wantedMasterEvents();
    int spawnChildProcess (const Launch& launch);

    static void runChildProcess(const Launch& launch, char* const* argumentPointers, char** environmentPointers, int descriptorLimit);

    static std::vector<std::string> mergeEnvironment(const Launch& launch);

    static constexpr int hangUpWaitMs             = 200;
    static constexpr int terminateWaitMs          = 500;
    static constexpr int pollIntervalMs           = 10;
    static constexpr int readBufferSize           = 4096;
    static constexpr int pipeDescriptorCount      = 2;
    static constexpr int pollDescriptorCount      = 2;
    static constexpr int extraArgumentSlots       = 2;
    static constexpr int invalidDescriptor        = -1;
    static constexpr int invalidProcessId         = -1;
    static constexpr int infinitePollTimeout      = -1;
    static constexpr int execFailedExitStatus     = 127;
    static constexpr int signalExitOffset         = 128;
    static constexpr int firstInheritedDescriptor = 3;
    static constexpr int maximumClosedDescriptors = 10240;

    static constexpr std::size_t maximumPendingOutput = 1u << 20;

    std::thread reader;

    std::mutex outputLock;
    std::mutex inputLock;

    std::string output;
    std::string pendingInput;

    std::atomic<bool> stopping { false };

    int masterDescriptor = -1;
    int wakeRead         = -1;
    int wakeWrite        = -1;
    int exitStatus       = 0;

    bool reaped = false;
};

}
