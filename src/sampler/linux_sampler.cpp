#include "sampler/linux_sampler.h"
#include "sampler/demo_sampler.h"
#include "monitor_format.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSet>
#include <QTextStream>

#include <sys/statvfs.h>
#include <pwd.h>
#include <signal.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>

namespace freesbee::monitor {

namespace {

QByteArray readProcFile(const QString &path)
{
    constexpr qint64 kMaxProcFileBytes = 1024 * 1024;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return f.read(kMaxProcFileBytes);
}

// Field 22 of /proc/<pid>/stat (start time in clock ticks since boot), or -1.
qint64 startTimeOfPid(qint64 pid)
{
    const QByteArray raw = readProcFile(QStringLiteral("/proc/%1/stat").arg(pid));
    const int closeParen = raw.lastIndexOf(')');
    if (closeParen < 0)
        return -1;
    const QList<QByteArray> fields = raw.mid(closeParen + 2).simplified().split(' ');
    if (fields.size() < 20)
        return -1;
    bool ok = false;
    const qint64 value = fields[19].toLongLong(&ok);
    return ok ? value : -1;
}

QString formatLinuxProcState(char c)
{
    switch (c) {
    case 'R': return QCoreApplication::translate("MonitorSampler", "Running");
    case 'S':
    case 'I': return QCoreApplication::translate("MonitorSampler", "Sleeping");
    case 'D': return QCoreApplication::translate("MonitorSampler", "Disk Sleep");
    case 'T':
    case 't': return QCoreApplication::translate("MonitorSampler", "Stopped");
    case 'Z': return QCoreApplication::translate("MonitorSampler", "Zombie");
    default:  return QCoreApplication::translate("MonitorSampler", "Unknown");
    }
}

bool isRelevantLinuxFs(const QString &fsType)
{
    static const QSet<QString> allowed = {
        QStringLiteral("zfs"),
        QStringLiteral("ext4"),
        QStringLiteral("ext3"),
        QStringLiteral("ext2"),
        QStringLiteral("btrfs"),
        QStringLiteral("xfs"),
        QStringLiteral("vfat"),
        QStringLiteral("exfat"),
        QStringLiteral("ntfs3"),
        QStringLiteral("tmpfs"),
        QStringLiteral("nfs"),
        QStringLiteral("nfs4"),
    };
    return allowed.contains(fsType);
}

} // namespace

LinuxSampler::LinuxSampler()
{
    loadStaticHostInfo();
    m_netTimer.start();
}

void LinuxSampler::loadStaticHostInfo()
{
    char hostBuf[256] = {};
    if (::gethostname(hostBuf, sizeof(hostBuf) - 1) == 0)
        m_staticHost.hostname = sanitizeText(QString::fromLocal8Bit(hostBuf));
    if (m_staticHost.hostname.isEmpty())
        m_staticHost.hostname = QStringLiteral("linux");

    const QString osReleaseData = QString::fromUtf8(readProcFile(QStringLiteral("/etc/os-release")));
    for (const QString &line : osReleaseData.split(QLatin1Char('\n'))) {
        if (line.startsWith(QStringLiteral("PRETTY_NAME="))) {
            QString val = line.mid(12).trimmed();
            if (val.startsWith(QLatin1Char('"')) && val.endsWith(QLatin1Char('"')) && val.size() >= 2)
                val = val.mid(1, val.size() - 2);
            m_staticHost.osRelease = sanitizeText(val, 48);
            break;
        }
    }
    if (m_staticHost.osRelease.isEmpty())
        m_staticHost.osRelease = QStringLiteral("Linux");

    const long ncpu = ::sysconf(_SC_NPROCESSORS_ONLN);
    m_staticHost.coreCount = static_cast<int>(ncpu > 0 ? ncpu : 1);

    const QString cpuInfo = QString::fromUtf8(readProcFile(QStringLiteral("/proc/cpuinfo")));
    QString model;
    for (const QString &line : cpuInfo.split(QLatin1Char('\n'))) {
        if (line.startsWith(QStringLiteral("model name"))) {
            const int colon = line.indexOf(QLatin1Char(':'));
            if (colon >= 0) {
                model = sanitizeText(line.mid(colon + 1), 30);
                break;
            }
        }
    }
    if (!model.isEmpty())
        m_staticHost.cpuModel = QCoreApplication::translate("MonitorSampler", "%1 · %2 cores")
                                    .arg(model).arg(m_staticHost.coreCount);
    else
        m_staticHost.cpuModel = QCoreApplication::translate("MonitorSampler", "%1 cores")
                                    .arg(m_staticHost.coreCount);
}

SystemSnapshot LinuxSampler::sample()
{
    SystemSnapshot snap;
    snap.host = m_staticHost;

    const QByteArray uptimeRaw = readProcFile(QStringLiteral("/proc/uptime"));
    const QList<QByteArray> upParts = uptimeRaw.trimmed().split(' ');
    if (!upParts.isEmpty())
        snap.host.uptimeSeconds = static_cast<quint64>(upParts.first().toDouble());

    const double elapsedSec = qMax(0.1, static_cast<double>(m_netTimer.restart()) / 1000.0);

    quint64 totalCpuDelta = 0;
    sampleCpu(snap.cpu, totalCpuDelta);
    sampleMemory(snap.memory, snap.host.hasZfsArc);
    sampleNetwork(snap.network, elapsedSec);
    sampleFileSystems(snap.fileSystems);
    sampleProcesses(snap.processes, totalCpuDelta);

    return snap;
}

void LinuxSampler::sampleCpu(CpuSample &out, quint64 &totalCpuDelta)
{
    const QByteArray loadRaw = readProcFile(QStringLiteral("/proc/loadavg"));
    const QList<QByteArray> loadParts = loadRaw.trimmed().split(' ');
    if (loadParts.size() >= 3) {
        out.load1 = loadParts[0].toDouble();
        out.load5 = loadParts[1].toDouble();
        out.load15 = loadParts[2].toDouble();
    }

    const QByteArray statRaw = readProcFile(QStringLiteral("/proc/stat"));
    QVector<CpuCounters> curCores;

    for (const QByteArray &line : statRaw.split('\n')) {
        if (!line.startsWith("cpu"))
            continue;
        const QList<QByteArray> parts = line.simplified().split(' ');
        if (parts.size() < 5)
            continue;

        const quint64 user = parts[1].toULongLong();
        const quint64 nice = parts[2].toULongLong();
        const quint64 sys = parts[3].toULongLong();
        const quint64 idle = parts[4].toULongLong();
        const quint64 iowait = parts.size() > 5 ? parts[5].toULongLong() : 0;
        const quint64 irq = parts.size() > 6 ? parts[6].toULongLong() : 0;
        const quint64 softirq = parts.size() > 7 ? parts[7].toULongLong() : 0;
        const quint64 steal = parts.size() > 8 ? parts[8].toULongLong() : 0;

        CpuCounters c;
        c.total = user + nice + sys + idle + iowait + irq + softirq + steal;
        c.system = sys + irq + softirq;
        c.active = c.total - idle - iowait;

        if (parts[0] == "cpu") {
            if (m_hasPrevCpu && c.total >= m_prevTotalCpu.total) {
                totalCpuDelta = c.total - m_prevTotalCpu.total;
                const quint64 activeDelta = c.active >= m_prevTotalCpu.active ? (c.active - m_prevTotalCpu.active) : 0;
                const quint64 sysDelta = c.system >= m_prevTotalCpu.system ? (c.system - m_prevTotalCpu.system) : 0;
                out.totalPercent = calculateCpuPercent(activeDelta, totalCpuDelta);
                out.systemPercent = calculateCpuPercent(sysDelta, totalCpuDelta);
            }
            m_prevTotalCpu = c;
            m_hasPrevCpu = true;
        } else {
            curCores.append(c);
        }
    }

    out.perCorePercent.reserve(curCores.size());
    for (int i = 0; i < curCores.size(); ++i) {
        if (i < m_prevPerCore.size() && curCores[i].total >= m_prevPerCore[i].total) {
            const quint64 tDelta = curCores[i].total - m_prevPerCore[i].total;
            const quint64 aDelta = curCores[i].active >= m_prevPerCore[i].active
                ? (curCores[i].active - m_prevPerCore[i].active) : 0;
            out.perCorePercent.append(calculateCpuPercent(aDelta, tDelta));
        } else {
            out.perCorePercent.append(0.0);
        }
    }
    m_prevPerCore = curCores;
}

void LinuxSampler::sampleMemory(MemorySample &out, bool &hasZfsArc)
{
    const QByteArray raw = readProcFile(QStringLiteral("/proc/meminfo"));
    QHash<QByteArray, quint64> kv;
    for (const QByteArray &line : raw.split('\n')) {
        const int colon = line.indexOf(':');
        if (colon <= 0)
            continue;
        const QByteArray key = line.left(colon).trimmed();
        const QList<QByteArray> vals = line.mid(colon + 1).simplified().split(' ');
        if (!vals.isEmpty())
            kv.insert(key, vals[0].toULongLong() * 1024ULL);
    }

    out.totalBytes = kv.value("MemTotal");
    const quint64 memAvailable = kv.value("MemAvailable", kv.value("MemFree"));
    const quint64 slab = kv.value("Slab");
    const quint64 swapTotal = kv.value("SwapTotal");
    const quint64 swapFree = kv.value("SwapFree");

    // Check ZFS ARC if ZFS on Linux is loaded.
    quint64 arcBytes = 0;
    const QByteArray arcRaw = readProcFile(QStringLiteral("/proc/spl/kstat/zfs/arcstats"));
    if (!arcRaw.isEmpty()) {
        for (const QByteArray &line : arcRaw.split('\n')) {
            if (line.startsWith("size ")) {
                const QList<QByteArray> parts = line.simplified().split(' ');
                if (parts.size() >= 3)
                    arcBytes = parts[2].toULongLong();
                break;
            }
        }
    }
    hasZfsArc = arcBytes > 0;
    out.zfsArcBytes = qMin(arcBytes, out.totalBytes);
    out.wiredBytes = slab > out.zfsArcBytes ? (slab - out.zfsArcBytes) : 0;
    out.freeBytes = qMin(memAvailable, out.totalBytes);

    const quint64 used = out.totalBytes > out.freeBytes ? (out.totalBytes - out.freeBytes) : 0;
    const quint64 kernelAndArc = out.zfsArcBytes + out.wiredBytes;
    out.activeBytes = used > kernelAndArc ? (used - kernelAndArc) : used;

    out.swapTotalBytes = swapTotal;
    out.swapUsedBytes = swapTotal > swapFree ? (swapTotal - swapFree) : 0;
}

void LinuxSampler::sampleNetwork(NetworkSample &out, double elapsedSec)
{
    const QByteArray raw = readProcFile(QStringLiteral("/proc/net/dev"));
    const QList<QByteArray> lines = raw.split('\n');

    QString bestName;
    quint64 bestRx = 0;
    quint64 bestTx = 0;
    quint64 bestTraffic = 0;

    for (int i = 2; i < lines.size(); ++i) {
        const int colon = lines[i].indexOf(':');
        if (colon <= 0)
            continue;
        const QString name = sanitizeText(QString::fromLocal8Bit(lines[i].left(colon)), 32);
        if (name.isEmpty() || name == QStringLiteral("lo"))
            continue;
        const QList<QByteArray> cols = lines[i].mid(colon + 1).simplified().split(' ');
        if (cols.size() < 10)
            continue;
        const quint64 rx = cols[0].toULongLong();
        const quint64 tx = cols[8].toULongLong();
        const quint64 traffic = rx + tx;
        if (bestName.isEmpty() || traffic > bestTraffic) {
            bestName = name;
            bestRx = rx;
            bestTx = tx;
            bestTraffic = traffic;
        }
    }

    if (bestName.isEmpty())
        return;

    out.primaryInterface = bestName;
    out.rxTotalBytes = bestRx;
    out.txTotalBytes = bestTx;

    if (m_hasPrevNet && m_prevNetIf == bestName) {
        const quint64 rxDelta = bestRx >= m_prevRxBytes ? (bestRx - m_prevRxBytes) : 0;
        const quint64 txDelta = bestTx >= m_prevTxBytes ? (bestTx - m_prevTxBytes) : 0;
        out.rxBytesPerSec = static_cast<double>(rxDelta) / elapsedSec;
        out.txBytesPerSec = static_cast<double>(txDelta) / elapsedSec;
    }

    m_prevNetIf = bestName;
    m_prevRxBytes = bestRx;
    m_prevTxBytes = bestTx;
    m_hasPrevNet = true;
}

void LinuxSampler::sampleFileSystems(QVector<FileSystemEntry> &out)
{
    const QByteArray raw = readProcFile(QStringLiteral("/proc/mounts"));
    QSet<QString> seenSources;

    for (const QByteArray &line : raw.split('\n')) {
        const QList<QByteArray> parts = line.split(' ');
        if (parts.size() < 3)
            continue;
        const QString fsType = sanitizeText(QString::fromLocal8Bit(parts[2]), 32);
        if (!isRelevantLinuxFs(fsType))
            continue;

        QString mountPoint = QString::fromLocal8Bit(parts[1]);
        mountPoint.replace(QStringLiteral("\\040"), QStringLiteral(" "));
        const QString source = sanitizeText(QString::fromLocal8Bit(parts[0]), 128);
        if (fsType == QStringLiteral("tmpfs") && mountPoint != QStringLiteral("/tmp"))
            continue;

        const QString key = fsType == QStringLiteral("tmpfs") ? mountPoint : source;
        if (seenSources.contains(key))
            continue;

        struct statvfs st{};
        if (::statvfs(mountPoint.toLocal8Bit().constData(), &st) != 0 || st.f_blocks == 0)
            continue;

        const quint64 frsize = static_cast<quint64>(st.f_frsize ? st.f_frsize : st.f_bsize);
        const quint64 total = static_cast<quint64>(st.f_blocks) * frsize;
        const quint64 freeBytes = static_cast<quint64>(st.f_bfree) * frsize;
        const quint64 availBytes = static_cast<quint64>(st.f_bavail) * frsize;
        const quint64 usedBytes = total >= freeBytes ? (total - freeBytes) : 0;

        FileSystemEntry entry;
        entry.source = source;
        entry.mountPoint = sanitizeText(mountPoint, 128);
        entry.fsType = fsType;
        entry.totalBytes = total;
        entry.usedBytes = usedBytes;
        entry.availableBytes = availBytes;
        out.append(entry);
        seenSources.insert(key);
    }
}

QString LinuxSampler::resolveUser(quint32 uid)
{
    auto it = m_userCache.constFind(uid);
    if (it != m_userCache.constEnd())
        return *it;

    struct passwd pwd{};
    struct passwd *result = nullptr;
    char buf[1024] = {};
    QString name;
    if (::getpwuid_r(static_cast<uid_t>(uid), &pwd, buf, sizeof(buf), &result) == 0 && result)
        name = sanitizeText(QString::fromLocal8Bit(pwd.pw_name), 32);
    if (name.isEmpty())
        name = QString::number(uid);

    m_userCache.insert(uid, name);
    return name;
}

void LinuxSampler::sampleProcesses(QVector<ProcessEntry> &out, quint64 totalCpuDelta)
{
    const uid_t myUid = ::geteuid();
    const qint64 myPid = static_cast<qint64>(::getpid());
    const QStringList entries = QDir(QStringLiteral("/proc")).entryList(QDir::Dirs | QDir::NoDotAndDotDot);

    QHash<qint64, quint64> nextTicks;
    out.reserve(entries.size());

    for (const QString &dirName : entries) {
        bool ok = false;
        const qint64 pid = dirName.toLongLong(&ok);
        if (!ok || pid <= 0)
            continue;

        const QByteArray statRaw = readProcFile(QStringLiteral("/proc/%1/stat").arg(pid));
        if (statRaw.isEmpty())
            continue;

        const int openParen = statRaw.indexOf('(');
        const int closeParen = statRaw.lastIndexOf(')');
        if (openParen < 0 || closeParen <= openParen)
            continue;

        const QString comm = sanitizeText(QString::fromLocal8Bit(statRaw.mid(openParen + 1, closeParen - openParen - 1)), 64);
        const QList<QByteArray> fields = statRaw.mid(closeParen + 2).simplified().split(' ');
        if (fields.size() < 20)
            continue;

        const char stateChar = fields[0].isEmpty() ? '?' : fields[0][0];
        const quint64 utime = fields[11].toULongLong();
        const quint64 stime = fields[12].toULongLong();
        const int threads = qMax(1, fields[17].toInt());
        const qint64 startTime = fields[19].toLongLong(); // field 22 of /proc/<pid>/stat
        const quint64 procTicks = utime + stime;
        nextTicks.insert(pid, procTicks);

        double cpuPct = 0.0;
        auto prevIt = m_prevProcTicks.constFind(pid);
        if (prevIt != m_prevProcTicks.constEnd() && totalCpuDelta > 0 && procTicks >= *prevIt) {
            const quint64 delta = procTicks - *prevIt;
            cpuPct = qBound(0.0,
                (static_cast<double>(delta) * 100.0 * static_cast<double>(m_staticHost.coreCount)) /
                    static_cast<double>(totalCpuDelta),
                100.0 * static_cast<double>(m_staticHost.coreCount));
        }

        quint32 uid = 0;
        quint64 rssBytes = 0;
        const QByteArray statusRaw = readProcFile(QStringLiteral("/proc/%1/status").arg(pid));
        for (const QByteArray &line : statusRaw.split('\n')) {
            if (line.startsWith("Uid:")) {
                const QList<QByteArray> uParts = line.mid(4).simplified().split(' ');
                if (!uParts.isEmpty())
                    uid = uParts[0].toUInt();
            } else if (line.startsWith("VmRSS:")) {
                const QList<QByteArray> rParts = line.mid(6).simplified().split(' ');
                if (!rParts.isEmpty())
                    rssBytes = rParts[0].toULongLong() * 1024ULL;
            }
        }

        ProcessEntry entry;
        entry.pid = pid;
        entry.uid = uid;
        entry.jid = 0;
        entry.threads = threads;
        entry.name = comm.isEmpty() ? QStringLiteral("pid-%1").arg(pid) : comm;
        entry.user = resolveUser(uid);
        entry.jailName = QStringLiteral("host");
        entry.state = formatLinuxProcState(stateChar);
        entry.cpuPercent = cpuPct;
        entry.rssBytes = rssBytes;
        entry.ownedByCurrentUser = (static_cast<uid_t>(uid) == myUid && pid > 1 && pid != myPid);
        entry.startTime = startTime;
        out.append(entry);
    }

    m_prevProcTicks = std::move(nextTicks);
}

ActionResult LinuxSampler::sendSignal(qint64 pid, qint64 startTime, bool forceStop)
{
    if (pid <= 1)
        return {false, QCoreApplication::translate("MonitorSampler", "System processes cannot be stopped.")};
    if (pid == static_cast<qint64>(::getpid()))
        return {false, QCoreApplication::translate("MonitorSampler", "System Monitor cannot stop itself.")};

    const QByteArray statusRaw = readProcFile(QStringLiteral("/proc/%1/status").arg(pid));
    if (statusRaw.isEmpty())
        return {false, QCoreApplication::translate("MonitorSampler", "Process %1 is no longer running.").arg(pid)};

    bool foundUid = false;
    uid_t procUid = static_cast<uid_t>(-1);
    for (const QByteArray &line : statusRaw.split('\n')) {
        if (line.startsWith("Uid:")) {
            const QList<QByteArray> parts = line.mid(4).simplified().split(' ');
            if (!parts.isEmpty()) {
                procUid = static_cast<uid_t>(parts[0].toUInt(&foundUid));
            }
            break;
        }
    }

    if (startTimeOfPid(pid) != startTime)
        return {false, QCoreApplication::translate("MonitorSampler", "Process %1 is no longer running.").arg(pid)};

    if (!foundUid || procUid != ::geteuid())
        return {false, QCoreApplication::translate("MonitorSampler", "You can only stop processes owned by your user.")};

    const int sig = forceStop ? SIGKILL : SIGTERM;
    if (::kill(static_cast<pid_t>(pid), sig) != 0)
        return {false, QCoreApplication::translate("MonitorSampler", "Could not signal process %1: %2.")
                           .arg(pid).arg(QString::fromLocal8Bit(std::strerror(errno)))};

    if (forceStop)
        return {true, QCoreApplication::translate("MonitorSampler", "Sent SIGKILL to process %1.").arg(pid)};
    return {true, QCoreApplication::translate("MonitorSampler", "Sent SIGTERM to process %1.").arg(pid)};
}

std::unique_ptr<SystemSampler> createPlatformSampler(bool demoMode)
{
    if (demoMode)
        return std::make_unique<DemoSampler>();
    return std::make_unique<LinuxSampler>();
}

} // namespace freesbee::monitor
