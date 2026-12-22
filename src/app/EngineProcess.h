#pragma once

#include <chrono>
#include <thread>

#include <wil/resource.h>

// Runs the engine and starts it again when it stops without Stop() being called.
class EngineProcess
{
public:
    EngineProcess() = default;
    ~EngineProcess() { Stop(); }

    EngineProcess(const EngineProcess&) = delete;
    EngineProcess& operator=(const EngineProcess&) = delete;

    void Start();
    void Stop();

private:
    void Watch();
    bool WaitForOtherEngine();
    bool WaitForStop(std::chrono::milliseconds timeout) const;

    // Only the watch thread uses this while it runs.
    wil::unique_process_handle m_process;
    wil::unique_event_nothrow m_stopEvent;
    std::thread m_watchThread;
};
