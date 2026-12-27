#include "sampler/freebsd_sampler.h"
#include "sampler/demo_sampler.h"
#include "monitor_format.h"

#include <QCoreApplication>
#include <QSet>

#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/resource.h>
#include <sys/mount.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <vm/vm_param.h>
#include <net/if.h>
#include <ifaddrs.h>
#include <jail.h>
#include <pwd.h>
#include <signal.h>
#include <unistd.h>

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <ctime>

namespace freesbee::monitor {

namespace {

template <typename T>
bool readSysctlValue(const char *name, T &out)
{
    size_t len = sizeof(T);
    return ::sysctlbyname(name, &out, &len, nullptr, 0) == 0 && len == sizeof(T);
}

qint64 startTimeOf(const struct kinfo_proc &kp)
{
    return static_cast<qint64>(kp.ki_start.tv_sec) * 1000000 + static_cast<qint64>(kp.ki_start.tv_usec);
}

QString readSysctlString(const char *name)
{
    size_t len = 0;
    if (::sysctlbyname(name, nullptr, &len, nullptr, 0) != 0 || len == 0 || len > 4096)
        return {};
    QByteArray buf(static_cast<int>(len), '\0');
    if (::sysctlbyname(name, buf.data(), &len, nullptr, 0) != 0)
        return {};
    return sanitizeText(QString::fromLocal8Bit(buf.constData()));
}

QString formatFreeBsdProcState(char stat)
{
    switch (stat) {
    case SRUN:   return QCoreApplication::translate("MonitorSampler", "Running");
    case SSLEEP: return QCoreApplication::translate("MonitorSampler", "Sleeping");
    case SSTOP:  return QCoreApplication::translate("MonitorSampler", "Stopped");
    case SZOMB:  return QCoreApplication::translate("MonitorSampler", "Zombie");
    case SIDL:   return QCoreApplication::translate("MonitorSampler", "Idle");
    case SWAIT:  return QCoreApplication::translate("MonitorSampler", "Waiting");
    case SLOCK:  return QCoreApplication::translate("MonitorSampler", "Locked");
    default:     return QCoreApplication::translate("MonitorSampler", "Unknown");
    }
}

bool isRelevantFsType(const QString &fsType)
{
    static const QSet<QString> ignored = {
        QStringLiteral("devfs"),
        QStringLiteral("procfs"),
        QStringLiteral("fdescfs"),
        QStringLiteral("linprocfs"),
        QStringLiteral("linsysfs"),
        QStringLiteral("autofs"),
        QStringLiteral("nullfs"),
    };
    return !ignored.contains(fsType);
}

} // namespace

FreeBsdSampler::FreeBsdSampler()
{
    loadStaticHostInfo();
    m_netTimer.start();
}

void FreeBsdSampler::loadStaticHostInfo()
{
    char hostBuf[256] = {};
    if (::gethostname(hostBuf, sizeof(hostBuf) - 1) == 0)
        m_staticHost.hostname = sanitizeText(QString::fromLocal8Bit(hostBuf));
    if (m_staticHost.hostname.isEmpty())
        m_staticHost.hostname = QStringLiteral("freebsd");

    const QString osType = readSysctlString("kern.ostype");
    const QString osRel = readSysctlString("kern.osrelease");
    m_staticHost.osRelease = (osType + QLatin1Char(' ') + osRel).trimmed();
    if (m_staticHost.osRelease.isEmpty())
        m_staticHost.osRelease = QStringLiteral("FreeBSD");

    int ncpu = 1;
    if (readSysctlValue("hw.ncpu", ncpu) && ncpu > 0)
        m_staticHost.coreCount = ncpu;

    QString model = readSysctlString("hw.model");
    if (model.size() > 32)
        model = model.left(32).trimmed();
    if (!model.isEmpty())
        m_staticHost.cpuModel = QCoreApplication::translate("MonitorSampler", "%1 · %2 cores")
                                    .arg(model).arg(m_staticHost.coreCount);
    else
        m_staticHost.cpuModel = QCoreApplication::translate("MonitorSampler", "%1 cores")
                                    .arg(m_staticHost.coreCount);
}

SystemSnapshot FreeBsdSampler::sample()
{
    SystemSnapshot snap;
    snap.host = m_staticHost;

    struct timeval boottime{};
    if (readSysctlValue("kern.boottime", boottime)) {
        const std::time_t now = std::time(nullptr);
        if (now > boottime.tv_sec)
            snap.host.uptimeSeconds = static_cast<quint64>(now - boottime.tv_sec);
    }

    const double elapsedSec = qMax(0.1, static_cast<double>(m_netTimer.restart()) / 1000.0);

    sampleCpu(snap.cpu);
    sampleMemory(snap.memory, snap.host.hasZfsArc);
    sampleNetwork(snap.network, elapsedSec);
    sampleFileSystems(snap.fileSystems);
    sampleProcesses(snap.processes, snap.host.jailCount);

    return snap;
}

void FreeBsdSampler::sampleCpu(CpuSample &out)
{
    double load[3] = {0.0, 0.0, 0.0};
    if (::getloadavg(load, 3) == 3) {
        out.load1 = load[0];
        out.load5 = load[1];
        out.load15 = load[2];
    }

    long cpTime[CPUSTATES] = {};
    size_t len = sizeof(cpTime);
    if (::sysctlbyname("kern.cp_time", cpTime, &len, nullptr, 0) == 0 && len == sizeof(cpTime)) {
        CpuTimes cur{};
        for (int i = 0; i < kCpuStates && i < CPUSTATES; ++i)
            cur[i] = static_cast<quint64>(qMax(0L, cpTime[i]));

        if (m_hasPrevCpu) {
            quint64 totalDelta = 0;
            for (int i = 0; i < kCpuStates; ++i) {
                if (cur[i] >= m_prevTotalCpu[i])
                    totalDelta += (cur[i] - m_prevTotalCpu[i]);
            }
            const quint64 idleDelta = cur[CP_IDLE] >= m_prevTotalCpu[CP_IDLE]
                ? (cur[CP_IDLE] - m_prevTotalCpu[CP_IDLE]) : 0;
            const quint64 sysDelta =
                (cur[CP_SYS] >= m_prevTotalCpu[CP_SYS] ? (cur[CP_SYS] - m_prevTotalCpu[CP_SYS]) : 0) +
                (cur[CP_INTR] >= m_prevTotalCpu[CP_INTR] ? (cur[CP_INTR] - m_prevTotalCpu[CP_INTR]) : 0);

            const quint64 activeDelta = totalDelta >= idleDelta ? (totalDelta - idleDelta) : 0;
            out.totalPercent = calculateCpuPercent(activeDelta, totalDelta);
            out.systemPercent = calculateCpuPercent(sysDelta, totalDelta);
        }
        m_prevTotalCpu = cur;
        m_hasPrevCpu = true;
    }

    size_t perCoreLen = 0;
    if (::sysctlbyname("kern.cp_times", nullptr, &perCoreLen, nullptr, 0) == 0 && perCoreLen > 0) {
        const size_t count = perCoreLen / sizeof(long);
        QVector<long> buf(static_cast<int>(count), 0);
        if (::sysctlbyname("kern.cp_times", buf.data(), &perCoreLen, nullptr, 0) == 0) {
            const int ncpu = static_cast<int>((perCoreLen / sizeof(long)) / CPUSTATES);
            QVector<CpuTimes> curCores(ncpu);
            out.perCorePercent.reserve(ncpu);

            for (int c = 0; c < ncpu; ++c) {
                for (int s = 0; s < kCpuStates && s < CPUSTATES; ++s)
                    curCores[c][s] = static_cast<quint64>(qMax(0L, buf[c * CPUSTATES + s]));

                if (c < m_prevPerCoreCpu.size()) {
                    quint64 totalDelta = 0;
                    for (int s = 0; s < kCpuStates; ++s) {
                        if (curCores[c][s] >= m_prevPerCoreCpu[c][s])
                            totalDelta += (curCores[c][s] - m_prevPerCoreCpu[c][s]);
                    }
                    const quint64 idleDelta = curCores[c][CP_IDLE] >= m_prevPerCoreCpu[c][CP_IDLE]
                        ? (curCores[c][CP_IDLE] - m_prevPerCoreCpu[c][CP_IDLE]) : 0;
                    const quint64 activeDelta = totalDelta >= idleDelta ? (totalDelta - idleDelta) : 0;
                    out.perCorePercent.append(calculateCpuPercent(activeDelta, totalDelta));
                } else {
                    out.perCorePercent.append(0.0);
                }
            }
            m_prevPerCoreCpu = curCores;
        }
    }
}

void FreeBsdSampler::sampleMemory(MemorySample &out, bool &hasZfsArc)
{
    int pageSizeInt = 4096;
    readSysctlValue("hw.pagesize", pageSizeInt);
    const quint64 pageSize = static_cast<quint64>(qMax(4096, pageSizeInt));

    unsigned long physMem = 0;
    readSysctlValue("hw.physmem", physMem);

    unsigned int pageCount = 0;
    unsigned int activePages = 0;
    unsigned int wirePages = 0;
    unsigned int freePages = 0;
    unsigned int inactivePages = 0;
    unsigned int laundryPages = 0;

    readSysctlValue("vm.stats.vm.v_page_count", pageCount);
    readSysctlValue("vm.stats.vm.v_active_count", activePages);
    readSysctlValue("vm.stats.vm.v_wire_count", wirePages);
    readSysctlValue("vm.stats.vm.v_free_count", freePages);
    readSysctlValue("vm.stats.vm.v_inactive_count", inactivePages);
    readSysctlValue("vm.stats.vm.v_laundry_count", laundryPages);

    const quint64 totalFromPages = static_cast<quint64>(pageCount) * pageSize;
    out.totalBytes = physMem > 0 ? static_cast<quint64>(physMem) : totalFromPages;

    quint64 arcBytes = 0;
    hasZfsArc = readSysctlValue("kstat.zfs.misc.arcstats.size", arcBytes) && arcBytes > 0;

    const quint64 rawWired = static_cast<quint64>(wirePages) * pageSize;
    out.zfsArcBytes = hasZfsArc ? qMin(arcBytes, out.totalBytes) : 0;
    // On FreeBSD, ZFS ARC is accounted inside wired pages; subtract to avoid double counting.
    out.wiredBytes = rawWired > out.zfsArcBytes ? (rawWired - out.zfsArcBytes) : 0;
    out.activeBytes = static_cast<quint64>(activePages + laundryPages) * pageSize;

    const quint64 accounted = out.activeBytes + out.zfsArcBytes + out.wiredBytes;
    const quint64 availFree = static_cast<quint64>(freePages + inactivePages) * pageSize;
    if (out.totalBytes > accounted)
        out.freeBytes = qMin(availFree, out.totalBytes - accounted);
    else
        out.freeBytes = 0;

    // Swap via vm.swap_info
    int mib[16] = {};
    size_t mibLen = 16;
    if (::sysctlnametomib("vm.swap_info", mib, &mibLen) == 0 && mibLen + 1 <= 16) {
        for (int n = 0; n < 16; ++n) {
            mib[mibLen] = n;
            struct xswdev xsw{};
            size_t xswLen = sizeof(xsw);
            if (::sysctl(mib, static_cast<u_int>(mibLen + 1), &xsw, &xswLen, nullptr, 0) != 0)
                break;
            if (xsw.xsw_version != XSWDEV_VERSION)
                break;
            out.swapTotalBytes += static_cast<quint64>(xsw.xsw_nblks) * pageSize;
            out.swapUsedBytes += static_cast<quint64>(xsw.xsw_used) * pageSize;
        }
    }
}

void FreeBsdSampler::sampleNetwork(NetworkSample &out, double elapsedSec)
{
    struct ifaddrs *ifap = nullptr;
    if (::getifaddrs(&ifap) != 0 || !ifap)
        return;

    QString bestName;
    quint64 bestRx = 0;
    quint64 bestTx = 0;
    quint64 bestTraffic = 0;

    for (struct ifaddrs *ifa = ifap; ifa != nullptr; ifa = ifa->ifa_next) {
        if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_LINK || !ifa->ifa_data)
            continue;
        if ((ifa->ifa_flags & IFF_LOOPBACK) != 0)
            continue;
        if ((ifa->ifa_flags & IFF_UP) == 0)
            continue;

        const QString name = sanitizeText(QString::fromLocal8Bit(ifa->ifa_name), 32);
        if (name.isEmpty() || name.startsWith(QStringLiteral("lo")))
            continue;

        const auto *ifd = static_cast<const struct if_data *>(ifa->ifa_data);
        const quint64 rx = static_cast<quint64>(ifd->ifi_ibytes);
        const quint64 tx = static_cast<quint64>(ifd->ifi_obytes);
        const quint64 traffic = rx + tx;

        if (bestName.isEmpty() || traffic > bestTraffic) {
            bestName = name;
            bestRx = rx;
            bestTx = tx;
            bestTraffic = traffic;
        }
    }
    ::freeifaddrs(ifap);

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

void FreeBsdSampler::sampleFileSystems(QVector<FileSystemEntry> &out)
{
    const int count = ::getfsstat(nullptr, 0, MNT_NOWAIT);
    if (count <= 0 || count > 65536)
        return;

    QVector<struct statfs> stats(count);
    const int actual = ::getfsstat(stats.data(),
        static_cast<long>(static_cast<size_t>(count) * sizeof(struct statfs)), MNT_NOWAIT);
    if (actual <= 0)
        return;

    out.reserve(actual);
    for (int i = 0; i < actual; ++i) {
        const struct statfs &st = stats[i];
        const QString fsType = sanitizeText(QString::fromLocal8Bit(st.f_fstypename), 32);
        if (!isRelevantFsType(fsType))
            continue;

        const quint64 bsize = static_cast<quint64>(st.f_bsize);
        const quint64 total = static_cast<quint64>(st.f_blocks) * bsize;
        if (total == 0)
            continue;

        const quint64 freeBytes = static_cast<quint64>(st.f_bfree) * bsize;
        const quint64 availBytes = st.f_bavail > 0 ? static_cast<quint64>(st.f_bavail) * bsize : 0;
        const quint64 usedBytes = total >= freeBytes ? (total - freeBytes) : 0;

        FileSystemEntry entry;
        entry.source = sanitizeText(QString::fromLocal8Bit(st.f_mntfromname), 128);
        entry.mountPoint = sanitizeText(QString::fromLocal8Bit(st.f_mntonname), 128);
        entry.fsType = fsType;
        entry.totalBytes = total;
        entry.usedBytes = usedBytes;
        entry.availableBytes = availBytes;
        out.append(entry);
    }
}

QString FreeBsdSampler::resolveUser(quint32 uid)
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

QString FreeBsdSampler::resolveJail(int jid)
{
    if (jid <= 0)
        return QStringLiteral("host");

    char *jname = ::jail_getname(jid);
    if (jname) {
        const QString clean = sanitizeText(QString::fromLocal8Bit(jname), 48);
        std::free(jname);
        if (!clean.isEmpty())
            return QStringLiteral("%1 (%2)").arg(clean).arg(jid);
    }
    return QStringLiteral("jail (%1)").arg(jid);
}

void FreeBsdSampler::sampleProcesses(QVector<ProcessEntry> &out, int &jailCount)
{
    int pageSizeInt = 4096;
    readSysctlValue("hw.pagesize", pageSizeInt);
    const quint64 pageSize = static_cast<quint64>(qMax(4096, pageSizeInt));
    const uid_t myUid = ::geteuid();

    int mib[3] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC};
    size_t len = 0;
    if (::sysctl(mib, 3, nullptr, &len, nullptr, 0) != 0 || len == 0)
        return;

    // Add headroom for processes created between the two sysctl calls.
    constexpr size_t kMaxProcBuf = 64ULL * 1024ULL * 1024ULL;
    if (len > kMaxProcBuf)
        return;
    len = qMin(kMaxProcBuf, len + len / 8 + sizeof(struct kinfo_proc) * 16);
    QByteArray buf(static_cast<int>(len), '\0');
    if (::sysctl(mib, 3, buf.data(), &len, nullptr, 0) != 0)
        return;

    const int count = static_cast<int>(len / sizeof(struct kinfo_proc));
    const auto *procs = reinterpret_cast<const struct kinfo_proc *>(buf.constData());

    QSet<int> activeJails;
    QHash<int, QString> jailNameCache;
    out.reserve(count);

    for (int i = 0; i < count; ++i) {
        const struct kinfo_proc &kp = procs[i];
        ProcessEntry entry;
        entry.pid = static_cast<qint64>(kp.ki_pid);
        entry.uid = static_cast<quint32>(kp.ki_uid);
        entry.jid = kp.ki_jid;
        entry.threads = qMax(1, kp.ki_numthreads);
        entry.name = sanitizeText(QString::fromLocal8Bit(kp.ki_comm), 64);
        if (entry.name.isEmpty())
            entry.name = QStringLiteral("pid-%1").arg(entry.pid);
        entry.user = resolveUser(entry.uid);

        if (entry.jid > 0) {
            activeJails.insert(entry.jid);
            auto jit = jailNameCache.constFind(entry.jid);
            if (jit == jailNameCache.constEnd()) {
                const QString resolved = resolveJail(entry.jid);
                jailNameCache.insert(entry.jid, resolved);
                entry.jailName = resolved;
            } else {
                entry.jailName = *jit;
            }
        } else {
            entry.jailName = QStringLiteral("host");
        }

        entry.state = formatFreeBsdProcState(kp.ki_stat);
        entry.cpuPercent = qBound(0.0, (100.0 * static_cast<double>(kp.ki_pctcpu)) / static_cast<double>(FSCALE), 100.0 * m_staticHost.coreCount);
        entry.rssBytes = kp.ki_rssize > 0 ? static_cast<quint64>(kp.ki_rssize) * pageSize : 0;
        entry.ownedByCurrentUser = (kp.ki_uid == myUid && kp.ki_pid > 1 && kp.ki_pid != ::getpid());
        entry.startTime = startTimeOf(kp);
        out.append(entry);
    }

    jailCount = activeJails.size();
}

ActionResult FreeBsdSampler::sendSignal(qint64 pid, qint64 startTime, bool forceStop)
{
    if (pid <= 1)
        return {false, QCoreApplication::translate("MonitorSampler", "System processes cannot be stopped.")};
    if (pid == static_cast<qint64>(::getpid()))
        return {false, QCoreApplication::translate("MonitorSampler", "System Monitor cannot stop itself.")};

    // Re-verify process ownership directly with the kernel before signaling.
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PID, static_cast<int>(pid)};
    struct kinfo_proc kp{};
    size_t len = sizeof(kp);
    if (::sysctl(mib, 4, &kp, &len, nullptr, 0) != 0 || len < sizeof(kp) || startTimeOf(kp) != startTime)
        return {false, QCoreApplication::translate("MonitorSampler", "Process %1 is no longer running.").arg(pid)};

    if (kp.ki_uid != ::geteuid())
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
    return std::make_unique<FreeBsdSampler>();
}

} // namespace freesbee::monitor
