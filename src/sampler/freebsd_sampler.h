#pragma once

#include "sampler/system_sampler.h"

#include <QElapsedTimer>
#include <QHash>
#include <QVector>
#include <array>

namespace freesbee::monitor {

class FreeBsdSampler final : public SystemSampler {
public:
    FreeBsdSampler();

    SystemSnapshot sample() override;
    ActionResult sendSignal(qint64 pid, qint64 startTime, bool forceStop) override;

private:
    static constexpr int kCpuStates = 5;
    using CpuTimes = std::array<quint64, kCpuStates>;

    void loadStaticHostInfo();
    void sampleCpu(CpuSample &out);
    void sampleMemory(MemorySample &out, bool &hasZfsArc);
    void sampleNetwork(NetworkSample &out, double elapsedSec);
    void sampleFileSystems(QVector<FileSystemEntry> &out);
    void sampleProcesses(QVector<ProcessEntry> &out, int &jailCount);
    QString resolveUser(quint32 uid);
    QString resolveJail(int jid);

    HostInfo m_staticHost;
    bool m_hasPrevCpu = false;
    CpuTimes m_prevTotalCpu{};
    QVector<CpuTimes> m_prevPerCoreCpu;

    bool m_hasPrevNet = false;
    quint64 m_prevRxBytes = 0;
    quint64 m_prevTxBytes = 0;
    QString m_prevNetIf;
    QElapsedTimer m_netTimer;

    QHash<quint32, QString> m_userCache;
};

} // namespace freesbee::monitor
