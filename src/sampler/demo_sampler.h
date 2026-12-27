#pragma once

#include "sampler/system_sampler.h"

#include <QSet>

namespace freesbee::monitor {

// Deterministic offline FreeBSD 15.1 + ZFS + jails fixture used for --demo,
// smoke tests, and README screenshots.
class DemoSampler final : public SystemSampler {
public:
    DemoSampler();

    SystemSnapshot sample() override;
    ActionResult sendSignal(qint64 pid, qint64 startTime, bool forceStop) override;
    bool isDemo() const override { return true; }

private:
    int m_tick = 0;
    QSet<qint64> m_stoppedPids;
};

} // namespace freesbee::monitor
