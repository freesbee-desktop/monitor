#include "sampler/demo_sampler.h"

#include <QCoreApplication>
#include <cmath>

namespace freesbee::monitor {

namespace {

// A fixed start time per demo PID, so the PID-reuse check works in --demo too.
qint64 demoStartTime(qint64 pid)
{
    return 1798200000LL * 1000000 + pid;
}

} // namespace

namespace {
constexpr quint64 GiB = 1024ULL * 1024ULL * 1024ULL;
constexpr quint64 MiB = 1024ULL * 1024ULL;
constexpr quint64 TiB = 1024ULL * GiB;
}

DemoSampler::DemoSampler() = default;

SystemSnapshot DemoSampler::sample()
{
    ++m_tick;
    const double phase = static_cast<double>(m_tick) * 0.35;

    SystemSnapshot snap;
    snap.host.hostname = QStringLiteral("freebsd-ws");
    snap.host.osRelease = QStringLiteral("FreeBSD 15.1-RELEASE");
    snap.host.cpuModel = QCoreApplication::translate("MonitorSampler", "%1 · %2 cores")
                             .arg(QStringLiteral("AMD Ryzen 7")).arg(8);
    snap.host.coreCount = 8;
    snap.host.uptimeSeconds = 4ULL * 86400ULL + 12ULL * 3600ULL + 18ULL * 60ULL + static_cast<quint64>(m_tick);
    snap.host.jailCount = 2;
    snap.host.hasZfsArc = true;

    // Gentle deterministic wave around 28% total CPU.
    const double wave = std::sin(phase) * 5.5 + std::cos(phase * 0.5) * 3.0;
    snap.cpu.totalPercent = qBound(4.0, 28.4 + wave, 95.0);
    snap.cpu.systemPercent = qBound(1.0, snap.cpu.totalPercent * 0.28, 40.0);
    snap.cpu.load1 = 1.12 + std::sin(phase) * 0.14;
    snap.cpu.load5 = 0.94;
    snap.cpu.load15 = 0.81;

    static const double baseCores[8] = {42.0, 18.0, 35.0, 22.0, 51.0, 14.0, 29.0, 16.0};
    snap.cpu.perCorePercent.reserve(8);
    for (int i = 0; i < 8; ++i) {
        const double delta = std::sin(phase + static_cast<double>(i) * 0.9) * 6.0;
        snap.cpu.perCorePercent.append(qBound(2.0, baseCores[i] + delta, 98.0));
    }

    snap.memory.totalBytes = 32ULL * GiB;
    snap.memory.activeBytes = static_cast<quint64>(7.8 * static_cast<double>(GiB));
    snap.memory.zfsArcBytes = static_cast<quint64>(6.4 * static_cast<double>(GiB));
    snap.memory.wiredBytes = static_cast<quint64>(4.2 * static_cast<double>(GiB));
    snap.memory.freeBytes = snap.memory.totalBytes
        - snap.memory.activeBytes - snap.memory.zfsArcBytes - snap.memory.wiredBytes;
    snap.memory.swapTotalBytes = 4ULL * GiB;
    snap.memory.swapUsedBytes = 0;

    snap.network.primaryInterface = QStringLiteral("em0");
    snap.network.rxBytesPerSec = (12.4 + std::sin(phase * 0.8) * 3.2) * static_cast<double>(MiB);
    snap.network.txBytesPerSec = (1.8 + std::cos(phase * 0.6) * 0.5) * static_cast<double>(MiB);
    snap.network.rxTotalBytes = 14ULL * GiB + static_cast<quint64>(m_tick) * 12ULL * MiB;
    snap.network.txTotalBytes = 2ULL * GiB + static_cast<quint64>(m_tick) * 2ULL * MiB;

    snap.fileSystems = {
        {QStringLiteral("zroot/ROOT/default"), QStringLiteral("/"), QStringLiteral("zfs"),
         460ULL * GiB, static_cast<quint64>(48.2 * GiB), static_cast<quint64>(411.8 * GiB)},
        {QStringLiteral("zroot/usr/home"), QStringLiteral("/usr/home"), QStringLiteral("zfs"),
         460ULL * GiB, static_cast<quint64>(142.6 * GiB), static_cast<quint64>(317.4 * GiB)},
        {QStringLiteral("tank/media"), QStringLiteral("/tank/media"), QStringLiteral("zfs"),
         2ULL * TiB, static_cast<quint64>(1.42 * TiB), static_cast<quint64>(0.58 * TiB)},
        {QStringLiteral("zroot/var/log"), QStringLiteral("/var/log"), QStringLiteral("zfs"),
         460ULL * GiB, static_cast<quint64>(3.4 * GiB), static_cast<quint64>(456.6 * GiB)},
        {QStringLiteral("tmpfs"), QStringLiteral("/tmp"), QStringLiteral("tmpfs"),
         8ULL * GiB, static_cast<quint64>(420 * MiB), 8ULL * GiB - 420ULL * MiB},
    };

    const QString running = QCoreApplication::translate("MonitorSampler", "Running");
    const QString sleeping = QCoreApplication::translate("MonitorSampler", "Sleeping");

    const QVector<ProcessEntry> fixture = {
        {2819, 1001, 0, 18, QStringLiteral("firefox"), QStringLiteral("jr"), QStringLiteral("host"),
         running, qBound(0.5, 14.8 + std::sin(phase) * 1.4, 99.0),
         static_cast<quint64>(1.82 * GiB), true},
        {1402, 1001, 0, 6, QStringLiteral("freesbee-shell"), QStringLiteral("jr"), QStringLiteral("host"),
         running, qBound(0.2, 6.2 + std::cos(phase) * 0.6, 99.0),
         184ULL * MiB, true},
        {4108, 1001, 0, 8, QStringLiteral("clangd"), QStringLiteral("jr"), QStringLiteral("host"),
         sleeping, 4.1, 642ULL * MiB, true},
        {1184, 770, 3, 4, QStringLiteral("postgres"), QStringLiteral("pgsql"), QStringLiteral("db-jail (3)"),
         sleeping, 1.9, 312ULL * MiB, false},
        {0, 0, 0, 32, QStringLiteral("kernel"), QStringLiteral("root"), QStringLiteral("host"),
         running, 0.6, 0, false},
        {1092, 80, 2, 2, QStringLiteral("nginx"), QStringLiteral("www"), QStringLiteral("web-jail (2)"),
         sleeping, 0.4, 48ULL * MiB, false},
        {3910, 1001, 0, 3, QStringLiteral("freesbee-terminal"), QStringLiteral("jr"), QStringLiteral("host"),
         sleeping, 0.3, 64ULL * MiB, true},
        {2194, 1001, 0, 2, QStringLiteral("freesbee-weather"), QStringLiteral("jr"), QStringLiteral("host"),
         sleeping, 0.1, 42ULL * MiB, true},
        {892, 0, 0, 1, QStringLiteral("sshd"), QStringLiteral("root"), QStringLiteral("host"),
         sleeping, 0.0, 12ULL * MiB, false},
        {412, 0, 0, 1, QStringLiteral("zfs-stats"), QStringLiteral("root"), QStringLiteral("host"),
         sleeping, 0.0, 8ULL * MiB, false},
    };

    snap.processes.reserve(fixture.size());
    for (ProcessEntry p : fixture) {
        p.startTime = demoStartTime(p.pid);
        if (!m_stoppedPids.contains(p.pid))
            snap.processes.append(p);
    }

    return snap;
}

ActionResult DemoSampler::sendSignal(qint64 pid, qint64 startTime, bool forceStop)
{
    if (pid <= 1)
        return {false, QCoreApplication::translate("MonitorSampler", "System processes cannot be stopped.")};
    if (m_stoppedPids.contains(pid) || startTime != demoStartTime(pid))
        return {false, QCoreApplication::translate("MonitorSampler", "Process %1 is no longer running.").arg(pid)};
    if (pid == 1184 || pid == 1092 || pid == 892 || pid == 412)
        return {false, QCoreApplication::translate("MonitorSampler", "You can only stop processes owned by your user.")};

    m_stoppedPids.insert(pid);
    if (forceStop)
        return {true, QCoreApplication::translate("MonitorSampler", "Sent SIGKILL to demo process %1.").arg(pid)};
    return {true, QCoreApplication::translate("MonitorSampler", "Sent SIGTERM to demo process %1.").arg(pid)};
}

} // namespace freesbee::monitor
