#include "monitor_format.h"
#include "sampler/demo_sampler.h"
#include "sampler/system_sampler.h"

#include <QLocale>
#include <cstdio>
#include <cstdlib>

#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

using namespace freesbee::monitor;

namespace {

int g_failures = 0;

void expect(bool cond, const char *msg)
{
    if (!cond) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_failures;
    }
}

void testFormatting()
{
    expect(formatBytes(0) == QStringLiteral("0 B"), "formatBytes(0)");
    expect(formatBytes(512) == QStringLiteral("512 B"), "formatBytes(512)");
    expect(formatBytes(2048) == QStringLiteral("2 KiB"), "formatBytes(2048)");
    expect(formatBytes(64ULL * 1024 * 1024) == QStringLiteral("64 MiB"), "formatBytes(64 MiB)");
    expect(formatBytes(static_cast<quint64>(18.4 * 1024 * 1024 * 1024)) == QStringLiteral("18.4 GiB"), "formatBytes(18.4 GiB)");
    expect(formatBytes(2ULL * 1024 * 1024 * 1024 * 1024) == QStringLiteral("2.00 TiB"), "formatBytes(2 TiB)");

    expect(formatRate(0.0) == QStringLiteral("0 B/s"), "formatRate(0)");
    expect(formatRate(-10.0) == QStringLiteral("0 B/s"), "formatRate(negative)");
    expect(formatRate(12.4 * 1024.0 * 1024.0) == QStringLiteral("12.4 MiB/s"), "formatRate(12.4 MiB/s)");

    expect(formatUptime(45) == QStringLiteral("1m"), "formatUptime(<1m)");
    expect(formatUptime(3 * 3600 + 42 * 60) == QStringLiteral("3h 42m"), "formatUptime(3h 42m)");
    expect(formatUptime(4 * 86400 + 12 * 3600 + 18 * 60) == QStringLiteral("4d 12h 18m"), "formatUptime(4d 12h 18m)");

    expect(formatPercent(28.44) == QStringLiteral("28.4%"), "formatPercent(28.44)");
    expect(formatPercent(150.0) == QStringLiteral("100.0%"), "formatPercent(clamped high)");
    expect(formatPercent(-5.0) == QStringLiteral("0.0%"), "formatPercent(clamped low)");
}

void testSanitizationAndCpuMath()
{
    const QString dirty = QStringLiteral("  bad\x1B[31m\nname\u202Etest\x07  ");
    const QString clean = sanitizeText(dirty);
    expect(!clean.contains(QLatin1Char('\x1B')), "sanitize strips ESC");
    expect(!clean.contains(QLatin1Char('\n')), "sanitize strips newline");
    expect(!clean.contains(QChar(0x202E)), "sanitize strips RLO bidi");
    expect(!clean.contains(QLatin1Char('\x07')), "sanitize strips BEL");

    expect(sanitizeText(QString(200, QLatin1Char('a')), 32).size() == 32, "sanitize respects maxLength");

    expect(calculateCpuPercent(0, 0) == 0.0, "calculateCpuPercent divide by zero");
    expect(calculateCpuPercent(25, 100) == 25.0, "calculateCpuPercent 25%");
    expect(calculateCpuPercent(200, 100) == 100.0, "calculateCpuPercent clamped");
}

void testProcessFilteringAndSorting()
{
    const QVector<ProcessEntry> procs = {
        {200, 1001, 0, 4, QStringLiteral("firefox"), QStringLiteral("jr"), QStringLiteral("host"), QStringLiteral("Running"), 14.5, 1000, true},
        {100, 770, 3, 2, QStringLiteral("postgres"), QStringLiteral("pgsql"), QStringLiteral("db-jail (3)"), QStringLiteral("Sleeping"), 2.0, 500, false},
        {300, 1001, 0, 1, QStringLiteral("clangd"), QStringLiteral("jr"), QStringLiteral("host"), QStringLiteral("Sleeping"), 4.2, 2000, true},
    };

    const auto mineOnly = filterAndSortProcesses(procs, {}, true, ProcessSortKey::Cpu, true);
    expect(mineOnly.size() == 2, "mineOnly filters foreign processes");
    expect(mineOnly[0].pid == 200 && mineOnly[1].pid == 300, "sorted by CPU descending");

    const auto byMem = filterAndSortProcesses(procs, {}, false, ProcessSortKey::Memory, true);
    expect(byMem.size() == 3 && byMem[0].pid == 300, "sorted by Memory descending");

    const auto byJail = filterAndSortProcesses(procs, QStringLiteral("db-jail"), false, ProcessSortKey::Name, false);
    expect(byJail.size() == 1 && byJail[0].pid == 100, "filter matches jail name");

    const auto byPid = filterAndSortProcesses(procs, QStringLiteral("300"), false, ProcessSortKey::Pid, false);
    expect(byPid.size() == 1 && byPid[0].name == QStringLiteral("clangd"), "filter matches PID");
}

void testDemoSampler()
{
    DemoSampler sampler;
    const SystemSnapshot snap = sampler.sample();

    expect(snap.host.hostname == QStringLiteral("freebsd-ws"), "demo host");
    expect(snap.host.hasZfsArc, "demo has ZFS ARC");
    expect(snap.host.jailCount == 2, "demo has 2 jails");
    expect(snap.cpu.perCorePercent.size() == 8, "demo has 8 cores");
    expect(snap.memory.totalBytes > 0 && snap.memory.zfsArcBytes > 0, "demo memory + ARC");
    expect(!snap.fileSystems.isEmpty(), "demo filesystems populated");
    expect(!snap.processes.isEmpty(), "demo processes populated");

    qint64 start2819 = 0;
    qint64 start892 = 0;
    for (const auto &p : snap.processes) {
        if (p.pid == 2819)
            start2819 = p.startTime;
        if (p.pid == 892)
            start892 = p.startTime;
    }
    expect(start2819 != 0, "demo processes have a start time");

    // Security policy: refuse system & foreign processes
    expect(!sampler.sendSignal(0, 0, false).ok, "refuse PID 0");
    expect(!sampler.sendSignal(1, 0, true).ok, "refuse PID 1");
    expect(!sampler.sendSignal(892, start892, false).ok, "refuse root-owned process");
    expect(!sampler.sendSignal(2819, start2819 + 1, false).ok, "refuse a reused PID (other start time)");

    // Allow own user process in demo mode
    const ActionResult okStop = sampler.sendSignal(2819, start2819, false);
    expect(okStop.ok, "allow stopping own demo process");
    const SystemSnapshot after = sampler.sample();
    bool stillPresent = false;
    for (const auto &p : after.processes) {
        if (p.pid == 2819)
            stillPresent = true;
    }
    expect(!stillPresent, "stopped demo process removed from snapshot");
}

// The real sampler of this platform, against real processes.
void testPlatformSignalBoundaries()
{
    const auto sampler = createPlatformSampler(false);
    expect(!sampler->sendSignal(0, 0, false).ok, "platform: refuse PID 0");
    expect(!sampler->sendSignal(1, 0, true).ok, "platform: refuse PID 1");
    expect(!sampler->sendSignal(::getpid(), 0, true).ok, "platform: refuse stopping itself");

    // A child of ours, owned by this user.
    const pid_t child = ::fork();
    if (child == 0) {
        ::sleep(30);
        ::_exit(0);
    }
    expect(child > 0, "fork a child process");
    if (child <= 0)
        return;

    const SystemSnapshot snap = sampler->sample();
    qint64 childStart = 0;
    bool childOwned = false;
    for (const auto &p : snap.processes) {
        if (p.pid == child) {
            childStart = p.startTime;
            childOwned = p.ownedByCurrentUser;
        }
    }
    expect(childStart != 0, "platform: child listed with a start time");
    expect(childOwned, "platform: child listed as ours");

    // The PID with another start time stands for a process that has exited.
    expect(!sampler->sendSignal(child, childStart + 1, false).ok, "platform: refuse a reused PID");
    int status = 0;
    expect(::waitpid(child, &status, WNOHANG) == 0, "platform: refused signal left the child running");

    expect(sampler->sendSignal(child, childStart, false).ok, "platform: stop our own child");
    expect(::waitpid(child, &status, 0) == child && WIFSIGNALED(status) && WTERMSIG(status) == SIGTERM,
           "platform: child ended by SIGTERM");

    // Another user's process (when there is one: CI may run everything as root).
    for (const auto &p : snap.processes) {
        if (p.pid > 1 && !p.ownedByCurrentUser && p.uid != static_cast<quint32>(::geteuid())) {
            expect(!sampler->sendSignal(p.pid, p.startTime, false).ok, "platform: refuse another user's process");
            break;
        }
    }
}

void testLocaleFormatting()
{
    QLocale::setDefault(QLocale(QLocale::Portuguese, QLocale::Brazil));
    expect(formatBytes(static_cast<quint64>(18.4 * 1024 * 1024 * 1024)) == QStringLiteral("18,4 GiB"), "pt_BR formatBytes");
    expect(formatPercent(28.44) == QStringLiteral("28,4%"), "pt_BR formatPercent");
    QLocale::setDefault(QLocale::c());
}

} // namespace

int main()
{
    QLocale::setDefault(QLocale::c());

    testFormatting();
    testSanitizationAndCpuMath();
    testProcessFilteringAndSorting();
    testDemoSampler();
    testPlatformSignalBoundaries();
    testLocaleFormatting();

    if (g_failures > 0) {
        std::fprintf(stderr, "%d test(s) failed.\n", g_failures);
        return EXIT_FAILURE;
    }
    std::printf("All monitor_core tests passed.\n");
    return EXIT_SUCCESS;
}
