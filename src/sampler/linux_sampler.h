#pragma once

#include "sampler/system_sampler.h"

#include <QElapsedTimer>
#include <QHash>
#include <QVector>

namespace freesbee::monitor {

// Linux /proc sampler so developers on Linux workstations can run and test
// freesbee-monitor with live data.
class LinuxSampler final : public SystemSampler {
public:
    LinuxSampler();

    SystemSnapshot sample() override;
    ActionResult sendSignal(qint64 pid, qint64 startTime, bool forceStop) override;

private:
    struct CpuCounters {
        quint64 total = 0;
        quint64 active = 0;
        quint64 system = 0;
    };

    void loadStaticHostInfo();
    void sampleCpu(CpuSample &out, quint64 &totalCpuDelta);
    void sampleMemory(MemorySample &out, bool &hasZfsArc);
    void sampleNetwork(NetworkSample &out, double elapsedSec);
    void sampleFileSystems(QVector<FileSystemEntry> &out);
    void sampleProcesses(QVector<ProcessEntry> &out, quint64 totalCpuDelta);
    QString resolveUser(quint32 uid);

    HostInfo m_staticHost;
    bool m_hasPrevCpu = false;
    CpuCounters m_prevTotalCpu{};
    QVector<CpuCounters> m_prevPerCore;

    bool m_hasPrevNet = false;
    quint64 m_prevRxBytes = 0;
    quint64 m_prevTxBytes = 0;
    QString m_prevNetIf;
    QElapsedTimer m_netTimer;

    QHash<qint64, quint64> m_prevProcTicks;
    QHash<quint32, QString> m_userCache;
};

} // namespace freesbee::monitor
