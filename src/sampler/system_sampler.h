#pragma once

#include "monitor_types.h"

#include <memory>

namespace freesbee::monitor {

// Backend-agnostic interface for collecting host resource metrics and managing
// user-owned processes. Implementations exist for FreeBSD (sysctl/getfsstat),
// Linux (/proc/statvfs), and offline Demo mode (--demo).
class SystemSampler {
public:
    virtual ~SystemSampler() = default;

    virtual SystemSnapshot sample() = 0;
    // startTime is the ProcessEntry::startTime the user saw: when the PID now
    // belongs to a process that started at another time, the original process
    // has exited and its PID was reused, so nothing is sent.
    virtual ActionResult sendSignal(qint64 pid, qint64 startTime, bool forceStop) = 0;
    virtual bool isDemo() const { return false; }
};

std::unique_ptr<SystemSampler> createPlatformSampler(bool demoMode);

} // namespace freesbee::monitor
