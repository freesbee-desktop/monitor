#include "monitor_controller.h"

#include <QLocale>
#include "monitor_format.h"

#include <QDesktopServices>
#include <QUrl>
#include <QVariantMap>

using namespace freesbee::monitor;

namespace {

void pushHistory(QVariantList &list, double value, int maxSize)
{
    list.append(value);
    while (list.size() > maxSize)
        list.removeFirst();
}

} // namespace

MonitorController::MonitorController(std::unique_ptr<SystemSampler> sampler,
                                     bool startDark,
                                     const QString &initialPage,
                                     QObject *parent)
    : QObject(parent)
    , m_sampler(std::move(sampler))
    , m_startDark(startDark)
    , m_initialPage(initialPage)
{
    m_timer.setInterval(m_refreshIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &MonitorController::takeSample);

    m_statusClearTimer.setSingleShot(true);
    m_statusClearTimer.setInterval(5000);
    connect(&m_statusClearTimer, &QTimer::timeout, this, &MonitorController::clearStatusMessage);

    // Pre-seed history buffers so charts draw immediately on first frame.
    if (m_sampler && m_sampler->isDemo()) {
        for (int i = 0; i < 30; ++i)
            takeSample();
    } else {
        for (int i = 0; i < kHistoryPoints; ++i) {
            m_cpuHistory.append(0.0);
            m_cpuSysHistory.append(0.0);
            m_netRxHistory.append(0.0);
            m_netTxHistory.append(0.0);
        }
        takeSample();
    }

    m_timer.start();
}

QString MonitorController::appVersion() const
{
    return QStringLiteral(MONITOR_VERSION);
}

void MonitorController::setPaused(bool paused)
{
    if (m_paused == paused)
        return;
    m_paused = paused;
    if (m_paused)
        m_timer.stop();
    else
        m_timer.start();
    emit pausedChanged();
}

void MonitorController::setRefreshIntervalMs(int ms)
{
    const int clamped = qBound(500, ms, 10000);
    if (m_refreshIntervalMs == clamped)
        return;
    m_refreshIntervalMs = clamped;
    m_timer.setInterval(clamped);
    emit refreshIntervalChanged();
}

QString MonitorController::uptimeText() const
{
    return formatUptime(m_snapshot.host.uptimeSeconds);
}

QString MonitorController::cpuPercentText() const
{
    return formatPercent(m_snapshot.cpu.totalPercent);
}

QString MonitorController::loadAverageText() const
{
    return QStringLiteral("%1 · %2 · %3")
        .arg(QLocale().toString(m_snapshot.cpu.load1, 'f', 2))
        .arg(QLocale().toString(m_snapshot.cpu.load5, 'f', 2))
        .arg(QLocale().toString(m_snapshot.cpu.load15, 'f', 2));
}

QString MonitorController::memorySummaryText() const
{
    return QStringLiteral("%1 / %2")
        .arg(formatBytes(m_snapshot.memory.usedBytes()), formatBytes(m_snapshot.memory.totalBytes));
}

QString MonitorController::swapSummaryText() const
{
    if (m_snapshot.memory.swapTotalBytes == 0)
        return tr("None");
    return QStringLiteral("%1 / %2")
        .arg(formatBytes(m_snapshot.memory.swapUsedBytes), formatBytes(m_snapshot.memory.swapTotalBytes));
}

double MonitorController::activeFraction() const
{
    if (m_snapshot.memory.totalBytes == 0)
        return 0.0;
    return qBound(0.0, static_cast<double>(m_snapshot.memory.activeBytes) /
                       static_cast<double>(m_snapshot.memory.totalBytes), 1.0);
}

double MonitorController::zfsArcFraction() const
{
    if (m_snapshot.memory.totalBytes == 0)
        return 0.0;
    return qBound(0.0, static_cast<double>(m_snapshot.memory.zfsArcBytes) /
                       static_cast<double>(m_snapshot.memory.totalBytes), 1.0);
}

double MonitorController::wiredFraction() const
{
    if (m_snapshot.memory.totalBytes == 0)
        return 0.0;
    return qBound(0.0, static_cast<double>(m_snapshot.memory.wiredBytes) /
                       static_cast<double>(m_snapshot.memory.totalBytes), 1.0);
}

QString MonitorController::activeText() const { return formatBytes(m_snapshot.memory.activeBytes); }
QString MonitorController::zfsArcText() const { return formatBytes(m_snapshot.memory.zfsArcBytes); }
QString MonitorController::wiredText() const { return formatBytes(m_snapshot.memory.wiredBytes); }
QString MonitorController::freeText() const { return formatBytes(m_snapshot.memory.freeBytes); }

QString MonitorController::networkInterface() const
{
    return m_snapshot.network.primaryInterface.isEmpty()
        ? QStringLiteral("—")
        : m_snapshot.network.primaryInterface;
}

QString MonitorController::networkRxRateText() const
{
    return formatRate(m_snapshot.network.rxBytesPerSec);
}

QString MonitorController::networkTxRateText() const
{
    return formatRate(m_snapshot.network.txBytesPerSec);
}

void MonitorController::setProcessFilter(const QString &filter)
{
    if (m_processFilter == filter)
        return;
    m_processFilter = filter;
    emit processFilterChanged();
    rebuildProcessList();
}

void MonitorController::setShowOnlyMyProcesses(bool mineOnly)
{
    if (m_showOnlyMyProcesses == mineOnly)
        return;
    m_showOnlyMyProcesses = mineOnly;
    emit showOnlyMyProcessesChanged();
    rebuildProcessList();
}

QString MonitorController::sortColumn() const
{
    switch (m_sortKey) {
    case ProcessSortKey::Cpu:    return QStringLiteral("cpu");
    case ProcessSortKey::Memory: return QStringLiteral("memory");
    case ProcessSortKey::Name:   return QStringLiteral("name");
    case ProcessSortKey::Pid:    return QStringLiteral("pid");
    }
    return QStringLiteral("cpu");
}

void MonitorController::setSortColumn(const QString &column)
{
    ProcessSortKey nextKey = m_sortKey;
    if (column == QStringLiteral("cpu")) nextKey = ProcessSortKey::Cpu;
    else if (column == QStringLiteral("memory")) nextKey = ProcessSortKey::Memory;
    else if (column == QStringLiteral("name")) nextKey = ProcessSortKey::Name;
    else if (column == QStringLiteral("pid")) nextKey = ProcessSortKey::Pid;

    if (nextKey == m_sortKey) {
        m_sortDescending = !m_sortDescending;
    } else {
        m_sortKey = nextKey;
        m_sortDescending = (nextKey == ProcessSortKey::Cpu || nextKey == ProcessSortKey::Memory);
    }

    emit sortChanged();
    rebuildProcessList();
}

void MonitorController::refreshNow()
{
    takeSample();
}

void MonitorController::togglePaused()
{
    setPaused(!m_paused);
}

void MonitorController::endProcess(qint64 pid, qint64 startTime)
{
    sendProcessSignal(pid, startTime, false);
}

void MonitorController::forceQuitProcess(qint64 pid, qint64 startTime)
{
    sendProcessSignal(pid, startTime, true);
}

void MonitorController::sendProcessSignal(qint64 pid, qint64 startTime, bool forceStop)
{
    if (!m_sampler)
        return;
    const ActionResult res = m_sampler->sendSignal(pid, startTime, forceStop);
    setStatus(res.message, !res.ok);
    if (res.ok)
        takeSample();
}

void MonitorController::setStatus(const QString &msg, bool isError)
{
    m_statusMessage = msg;
    m_statusIsError = isError;
    emit statusMessageChanged();
    if (!msg.isEmpty())
        m_statusClearTimer.start();
}

void MonitorController::clearStatusMessage()
{
    if (m_statusMessage.isEmpty())
        return;
    m_statusMessage.clear();
    m_statusIsError = false;
    emit statusMessageChanged();
}

void MonitorController::openExternalUrl(const QString &url)
{
    const QUrl parsed(url);
    if (!parsed.isValid()
        || parsed.scheme() != QStringLiteral("https")
        || parsed.host().isEmpty()
        || !parsed.userInfo().isEmpty()) {
        return;
    }
    QDesktopServices::openUrl(parsed);
}

void MonitorController::takeSample()
{
    if (!m_sampler)
        return;

    m_snapshot = m_sampler->sample();

    pushHistory(m_cpuHistory, m_snapshot.cpu.totalPercent, kHistoryPoints);
    pushHistory(m_cpuSysHistory, m_snapshot.cpu.systemPercent, kHistoryPoints);
    pushHistory(m_netRxHistory, m_snapshot.network.rxBytesPerSec / 1024.0, kHistoryPoints);
    pushHistory(m_netTxHistory, m_snapshot.network.txBytesPerSec / 1024.0, kHistoryPoints);

    m_perCoreUsage.clear();
    const int shownCores = m_snapshot.cpu.perCorePercent.size();
    m_perCoreUsage.reserve(shownCores);
    for (int i = 0; i < shownCores; ++i) {
        const double pct = m_snapshot.cpu.perCorePercent[i];
        QVariantMap item;
        item.insert(QStringLiteral("label"), QStringLiteral("C%1").arg(i));
        item.insert(QStringLiteral("percent"), pct);
        item.insert(QStringLiteral("percentText"), QStringLiteral("%1%").arg(qRound(pct)));
        m_perCoreUsage.append(item);
    }

    rebuildFileSystems();
    rebuildProcessList();
    emit snapshotChanged();
}

void MonitorController::rebuildFileSystems()
{
    m_fileSystems.clear();
    m_summaryFileSystems.clear();
    m_hasZfsFileSystem = false;

    for (const FileSystemEntry &fs : m_snapshot.fileSystems) {
        if (fs.fsType == QStringLiteral("zfs"))
            m_hasZfsFileSystem = true;

        QVariantMap item;
        item.insert(QStringLiteral("source"), fs.source);
        item.insert(QStringLiteral("mountPoint"), fs.mountPoint);
        item.insert(QStringLiteral("fsType"), fs.fsType.toUpper());
        item.insert(QStringLiteral("usedText"), formatBytes(fs.usedBytes));
        item.insert(QStringLiteral("totalText"), formatBytes(fs.totalBytes));
        item.insert(QStringLiteral("availableText"), formatBytes(fs.availableBytes));
        item.insert(QStringLiteral("usageSummary"),
                    QStringLiteral("%1 / %2").arg(formatBytes(fs.usedBytes), formatBytes(fs.totalBytes)));
        item.insert(QStringLiteral("usedFraction"), fs.usedFraction());
        item.insert(QStringLiteral("percentText"), QStringLiteral("%1%").arg(qRound(fs.usedFraction() * 100.0)));
        m_fileSystems.append(item);

        if (m_summaryFileSystems.size() < 3)
            m_summaryFileSystems.append(item);
    }
}

void MonitorController::rebuildProcessList()
{
    const QVector<ProcessEntry> sorted = filterAndSortProcesses(
        m_snapshot.processes,
        m_processFilter,
        m_showOnlyMyProcesses,
        m_sortKey,
        m_sortDescending);

    m_filteredProcesses.clear();
    m_filteredProcesses.reserve(sorted.size());
    for (const ProcessEntry &proc : sorted) {
        QVariantMap item;
        item.insert(QStringLiteral("pid"), proc.pid);
        item.insert(QStringLiteral("name"), proc.name);
        item.insert(QStringLiteral("user"), proc.user);
        item.insert(QStringLiteral("jid"), proc.jid);
        item.insert(QStringLiteral("jailName"), proc.jailName);
        item.insert(QStringLiteral("inJail"), proc.jid > 0);
        item.insert(QStringLiteral("state"), proc.state);
        item.insert(QStringLiteral("threads"), proc.threads);
        item.insert(QStringLiteral("cpuPercent"), proc.cpuPercent);
        item.insert(QStringLiteral("cpuText"), formatPercent(proc.cpuPercent));
        item.insert(QStringLiteral("memoryText"), proc.rssBytes > 0 ? formatBytes(proc.rssBytes) : QStringLiteral("—"));
        item.insert(QStringLiteral("owned"), proc.ownedByCurrentUser);
        item.insert(QStringLiteral("startTime"), proc.startTime);
        m_filteredProcesses.append(item);
    }

    emit processesChanged();
}
