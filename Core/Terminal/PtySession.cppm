export module JuceKit.Core:PtySession;

import std;

/*
    PtySession gives a running program a connection that behaves like a terminal window. The
    program can read keystrokes and respond to window size changes. If the output buffer fills,
    reading pauses until takeOutput makes room. Dropping part of a cursor movement command could
    put later text in the wrong place.

    Output and exit callbacks run on the reader thread. Hand window updates to the message thread.
*/

export namespace KitUI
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
