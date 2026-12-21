#include "PtySession.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#if defined(__APPLE__)
#include <crt_externs.h>
#include <util.h>
#else
#include <pty.h>
#endif

namespace JuceKitUI
{

PtySession::~PtySession()
{
    stop();
}

PtySession::StartResult PtySession::start(const Launch& launch)
{
    int processId = invalidProcessId;

    if (running) {
        return StartResult::AlreadyRunning;
    }

    stop();

    if (! openWakePipe()) {
        return StartResult::OpenFailed;
    }

    processId = spawnChildProcess(launch);

    if (processId < 0) {
        closeDescriptors();

        return StartResult::ForkFailed;
    }

    fcntl(masterDescriptor, F_SETFD, FD_CLOEXEC);

    const int masterFlags      = fcntl(masterDescriptor, F_GETFL);
    const int nonBlockingFlags = masterFlags | O_NONBLOCK;

    fcntl(masterDescriptor, F_SETFL, nonBlockingFlags);

    childId    = processId;
    exitStatus = 0;
    reaped     = false;
    stopping   = false;
    running    = true;

    reader = std::thread(&PtySession::readUntilExit, this);

    return StartResult::Started;
}

void PtySession::write(std::string_view bytes)
{
    bool inputLeft = false;

    if (masterDescriptor < 0) {
        return;
    }

    {
        const std::lock_guard<std::mutex> lock(inputLock);

        pendingInput.append(bytes);

        inputLeft = flushInput();
    }

    if (inputLeft) {
        wakeReader();
    }
}

void PtySession::resize(int rowCount, int columnCount)
{
    const int clampedRows    = std::max(0, rowCount);
    const int clampedColumns = std::max(0, columnCount);

    const unsigned short rows    = static_cast<unsigned short>(clampedRows);
    const unsigned short columns = static_cast<unsigned short>(clampedColumns);

    struct winsize windowSize { rows, columns, 0, 0 };

    if (masterDescriptor < 0) {
        return;
    }

    ioctl(masterDescriptor, TIOCSWINSZ, &windowSize);
}

void PtySession::stop()
{
    terminateChild();

    stopping = true;

    wakeReader();

    if (reader.joinable()) {
        if (std::this_thread::get_id() != reader.get_id()) {
            reader.join();
        }
        else {
            reader.detach();
        }
    }

    if (! reaped) {
        waitForChild();
    }

    closeDescriptors();

    {
        const std::lock_guard<std::mutex> lock(inputLock);

        pendingInput.clear();
    }

    childId = invalidProcessId;
    running = false;
}

std::string PtySession::takeOutput(std::size_t maximumBytes)
{
    std::string taken;

    bool wasFull = false;

    {
        const std::lock_guard<std::mutex> lock(outputLock);

        const std::size_t takenCount = std::min(maximumBytes, output.size());

        wasFull = output.size() >= maximumPendingOutput;
        taken   = output.substr(0, takenCount);

        output.erase(0, takenCount);
    }

    if (wasFull) {
        wakeReader();
    }

    return taken;
}

void PtySession::readUntilExit()
{
    std::array<struct pollfd, pollDescriptorCount> descriptors { {
        { masterDescriptor, POLLIN, 0 },
        { wakeRead,         POLLIN, 0 }
    } };

    while (true) {
        const int wantedEvents = wantedMasterEvents();

        int readyCount = 0;

        short masterEvents = 0;
        short wakeEvents   = 0;

        descriptors[0].events  = static_cast<short>(wantedEvents);
        descriptors[0].revents = 0;
        descriptors[1].revents = 0;

        readyCount = poll(descriptors.data(), pollDescriptorCount, infinitePollTimeout);

        if (readyCount < 0 && errno == EINTR) {
            continue;
        }

        if (readyCount < 0) {
            return;
        }

        wakeEvents   = descriptors[1].revents;
        masterEvents = descriptors[0].revents;

        if (! handleReadyEvents(masterEvents, wakeEvents)) {
            return;
        }
    }
}

void PtySession::waitForChild()
{
    const pid_t processId = static_cast<pid_t>(childId);

    int status = 0;

    pid_t waitedId = invalidProcessId;

    if (reaped || childId <= 0) {
        return;
    }

    waitedId = waitpid(processId, &status, 0);

    while (waitedId < 0 && errno == EINTR) {
        waitedId = waitpid(processId, &status, 0);
    }

    if (waitedId == processId) {
        if (WIFEXITED(status)) {
            exitStatus = WEXITSTATUS(status);
        }
        else if (WIFSIGNALED(status)) {
            const int signalNumber   = WTERMSIG(status);
            const int signalExitCode = signalExitOffset + signalNumber;

            exitStatus = signalExitCode;
        }
    }

    reaped = true;
}

void PtySession::terminateChild()
{
    const pid_t processId    = static_cast<pid_t>(childId);
    const pid_t processGroup = -processId;

    bool stillRunning = true;

    if (childId <= 0 || ! running) {
        return;
    }

    kill(processGroup, SIGHUP);
    kill(processId, SIGHUP);

    stillRunning = waitWhileRunning(hangUpWaitMs);

    if (stillRunning) {
        kill(processGroup, SIGTERM);
        kill(processId, SIGTERM);

        stillRunning = waitWhileRunning(terminateWaitMs);
    }

    if (stillRunning) {
        kill(processGroup, SIGKILL);
        kill(processId, SIGKILL);
    }
}

void PtySession::closeDescriptors()
{
    if (masterDescriptor >= 0) {
        close(masterDescriptor);

        masterDescriptor = invalidDescriptor;
    }

    if (wakeRead >= 0) {
        close(wakeRead);

        wakeRead = invalidDescriptor;
    }

    if (wakeWrite >= 0) {
        close(wakeWrite);

        wakeWrite = invalidDescriptor;
    }
}

void PtySession::wakeReader()
{
    const char wakeSignal = 1;

    const std::size_t wakeByteCount = sizeof(wakeSignal);

    ssize_t written = 0;

    if (wakeWrite < 0) {
        return;
    }

    written = ::write(wakeWrite, &wakeSignal, wakeByteCount);

    while (written < 0 && errno == EINTR) {
        written = ::write(wakeWrite, &wakeSignal, wakeByteCount);
    }
}

void PtySession::drainWakePipe()
{
    std::array<char, readBufferSize> buffer;

    ssize_t bytesRead = read(wakeRead, buffer.data(), buffer.size());

    while (bytesRead > 0 || (bytesRead < 0 && errno == EINTR)) {
        bytesRead = read(wakeRead, buffer.data(), buffer.size());
    }
}

bool PtySession::openWakePipe()
{
    std::array<int, pipeDescriptorCount> pipeDescriptors { invalidDescriptor, invalidDescriptor };

    if (pipe(pipeDescriptors.data()) != 0) {
        return false;
    }

    wakeRead  = pipeDescriptors[0];
    wakeWrite = pipeDescriptors[1];

    fcntl(wakeRead, F_SETFD, FD_CLOEXEC);
    fcntl(wakeWrite, F_SETFD, FD_CLOEXEC);
    fcntl(wakeRead, F_SETFL, O_NONBLOCK);
    fcntl(wakeWrite, F_SETFL, O_NONBLOCK);

    return true;
}

bool PtySession::handleMasterReadable()
{
    std::array<char, readBufferSize> buffer;

    const ssize_t bytesRead = read(masterDescriptor, buffer.data(), buffer.size());

    if (bytesRead > 0) {
        const std::size_t byteCount = static_cast<std::size_t>(bytesRead);

        {
            const std::lock_guard<std::mutex> lock(outputLock);

            output.append(buffer.data(), byteCount);
        }

        if (onOutput) {
            onOutput();
        }

        return true;
    }

    if (bytesRead < 0 && (errno == EINTR || errno == EAGAIN)) {
        return true;
    }

    waitForChild();

    running = false;

    if (onExit) {
        onExit(exitStatus);
    }

    return false;
}

bool PtySession::handleReadyEvents(short masterEvents, short wakeEvents)
{
    const int masterReadEvents = POLLIN | POLLHUP | POLLERR | POLLNVAL;

    if ((wakeEvents & POLLIN) != 0) {
        drainWakePipe();
    }

    if (stopping) {
        return false;
    }

    if ((masterEvents & POLLOUT) != 0) {
        const std::lock_guard<std::mutex> lock(inputLock);

        flushInput();
    }

    return (masterEvents & masterReadEvents) == 0 || handleMasterReadable();
}

bool PtySession::flushInput()
{
    std::size_t bytesWritten = 0;

    while (bytesWritten < pendingInput.size()) {
        const char* const remainingData = pendingInput.data() + bytesWritten;

        const std::size_t remainingCount = pendingInput.size() - bytesWritten;

        const ssize_t written = ::write(masterDescriptor, remainingData, remainingCount);

        if (written > 0) {
            const std::size_t addedBytes = static_cast<std::size_t>(written);

            bytesWritten += addedBytes;
        }
        else if (written < 0 && errno == EAGAIN) {
            break;
        }
        else if (written == 0 || errno != EINTR) {
            bytesWritten = pendingInput.size();
        }
    }

    pendingInput.erase(0, bytesWritten);

    return ! pendingInput.empty();
}

bool PtySession::waitWhileRunning(int timeoutMs) const
{
    const std::chrono::steady_clock::time_point startTime = std::chrono::steady_clock::now();

    const std::chrono::milliseconds timeoutDuration(timeoutMs);
    const std::chrono::milliseconds pollDuration(pollIntervalMs);

    while (running) {
        const std::chrono::steady_clock::duration elapsed = std::chrono::steady_clock::now() - startTime;

        if (elapsed >= timeoutDuration) {
            break;
        }

        std::this_thread::sleep_for(pollDuration);
    }

    return running.load();
}

int PtySession::wantedMasterEvents()
{
    int events = 0;

    bool inputWaiting = false;
    bool outputFull   = false;

    {
        const std::lock_guard<std::mutex> lock(inputLock);

        inputWaiting = ! pendingInput.empty();
    }

    {
        const std::lock_guard<std::mutex> lock(outputLock);

        outputFull = output.size() >= maximumPendingOutput;
    }

    if (! outputFull) {
        events |= POLLIN;
    }

    if (inputWaiting) {
        events |= POLLOUT;
    }

    return events;
}

int PtySession::spawnChildProcess(const Launch& launch)
{
    const int safeRows    = std::max(0, launch.rows);
    const int safeColumns = std::max(0, launch.columns);

    const unsigned short rowCount    = static_cast<unsigned short>(safeRows);
    const unsigned short columnCount = static_cast<unsigned short>(safeColumns);

    const std::size_t extraSlots    = static_cast<std::size_t>(extraArgumentSlots);
    const std::size_t argumentSlots = launch.arguments.size() + extraSlots;

    const std::vector<std::string> environmentEntries = mergeEnvironment(launch);

    char* const programArgument = const_cast<char*>(launch.program.c_str());

    std::vector<char*> argumentPointers;
    std::vector<char*> environmentPointers;

    struct winsize windowSize { rowCount, columnCount, 0, 0 };

    struct rlimit descriptorLimits { 0, 0 };

    pid_t processId = invalidProcessId;

    getrlimit(RLIMIT_NOFILE, &descriptorLimits);

    const rlim_t closedLimit = std::min<rlim_t>(descriptorLimits.rlim_cur, maximumClosedDescriptors);

    const int descriptorLimit = static_cast<int>(closedLimit);

    argumentPointers.reserve(argumentSlots);
    argumentPointers.push_back(programArgument);

    for (const std::string& argument : launch.arguments) {
        char* const argumentPointer = const_cast<char*>(argument.c_str());

        argumentPointers.push_back(argumentPointer);
    }

    for (const std::string& entry : environmentEntries) {
        char* const entryPointer = const_cast<char*>(entry.c_str());

        environmentPointers.push_back(entryPointer);
    }

    argumentPointers.push_back(nullptr);
    environmentPointers.push_back(nullptr);

    processId = forkpty(&masterDescriptor, nullptr, nullptr, &windowSize);

    if (processId == 0) {
        runChildProcess(launch, argumentPointers.data(), environmentPointers.data(), descriptorLimit);
    }

    if (processId < 0) {
        masterDescriptor = invalidDescriptor;
    }

    return static_cast<int>(processId);
}

void PtySession::runChildProcess(const Launch& launch, char* const* argumentPointers, char** environmentPointers, int descriptorLimit)
{
#if defined(__APPLE__)
    char*** const processEnvironment = _NSGetEnviron();
#else
    char*** const processEnvironment = &environ;
#endif

    const bool changesDirectory = ! launch.workingDirectory.empty();

    struct sigaction defaultAction {};

    sigset_t emptyMask;

    defaultAction.sa_handler = SIG_DFL;

    sigemptyset(&defaultAction.sa_mask);
    sigemptyset(&emptyMask);

    for (int signalNumber = 1; signalNumber < NSIG; ++signalNumber) {
        sigaction(signalNumber, &defaultAction, nullptr);
    }

    sigprocmask(SIG_SETMASK, &emptyMask, nullptr);

    for (int descriptor = firstInheritedDescriptor; descriptor < descriptorLimit; ++descriptor) {
        close(descriptor);
    }

    if (changesDirectory && chdir(launch.workingDirectory.c_str()) != 0) {
        _exit(execFailedExitStatus);
    }

    *processEnvironment = environmentPointers;

    execvp(launch.program.c_str(), argumentPointers);

    _exit(execFailedExitStatus);
}

std::vector<std::string> PtySession::mergeEnvironment(const Launch& launch)
{
#if defined(__APPLE__)
    char** const currentEnvironment = *_NSGetEnviron();
#else
    char** const currentEnvironment = environ;
#endif

    std::vector<std::string> entries;

    for (char** entry = currentEnvironment; entry != nullptr && *entry != nullptr; ++entry) {
        const std::string text = *entry;

        const std::size_t separator = text.find('=');

        const std::string name = text.substr(0, separator);

        const bool overridden = std::any_of(launch.environment.begin(), launch.environment.end(), [&name](const std::pair<std::string, std::string>& variable) {
            return variable.first == name;
        });

        if (! overridden) {
            entries.push_back(text);
        }
    }

    for (const std::pair<std::string, std::string>& variable : launch.environment) {
        entries.push_back(variable.first + "=" + variable.second);
    }

    return entries;
}

}
