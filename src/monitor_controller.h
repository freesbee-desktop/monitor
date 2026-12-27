#pragma once

#include "monitor_types.h"
#include "sampler/system_sampler.h"

#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>
#include <memory>

class MonitorController final : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by main.cpp")

    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(bool demoMode READ demoMode CONSTANT)
    Q_PROPERTY(bool startDark READ startDark CONSTANT)
    Q_PROPERTY(QString initialPage READ initialPage CONSTANT)
    Q_PROPERTY(bool paused READ paused WRITE setPaused NOTIFY pausedChanged)
    Q_PROPERTY(int refreshIntervalMs READ refreshIntervalMs WRITE setRefreshIntervalMs NOTIFY refreshIntervalChanged)

    // Host metadata
    Q_PROPERTY(QString hostname READ hostname NOTIFY snapshotChanged)
    Q_PROPERTY(QString osRelease READ osRelease NOTIFY snapshotChanged)
    Q_PROPERTY(QString cpuModel READ cpuModel NOTIFY snapshotChanged)
    Q_PROPERTY(int coreCount READ coreCount NOTIFY snapshotChanged)
    Q_PROPERTY(QString uptimeText READ uptimeText NOTIFY snapshotChanged)
    Q_PROPERTY(int jailCount READ jailCount NOTIFY snapshotChanged)
    Q_PROPERTY(bool hasZfsArc READ hasZfsArc NOTIFY snapshotChanged)
    Q_PROPERTY(int processCount READ processCount NOTIFY snapshotChanged)

    // CPU
    Q_PROPERTY(double cpuPercent READ cpuPercent NOTIFY snapshotChanged)
    Q_PROPERTY(QString cpuPercentText READ cpuPercentText NOTIFY snapshotChanged)
    Q_PROPERTY(QString loadAverageText READ loadAverageText NOTIFY snapshotChanged)
    Q_PROPERTY(QVariantList perCoreUsage READ perCoreUsage NOTIFY snapshotChanged)
    Q_PROPERTY(QVariantList cpuHistory READ cpuHistory NOTIFY snapshotChanged)
    Q_PROPERTY(QVariantList cpuSystemHistory READ cpuSystemHistory NOTIFY snapshotChanged)

    // Memory & ZFS ARC
    Q_PROPERTY(QString memorySummaryText READ memorySummaryText NOTIFY snapshotChanged)
    Q_PROPERTY(QString swapSummaryText READ swapSummaryText NOTIFY snapshotChanged)
    Q_PROPERTY(double activeFraction READ activeFraction NOTIFY snapshotChanged)
    Q_PROPERTY(double zfsArcFraction READ zfsArcFraction NOTIFY snapshotChanged)
    Q_PROPERTY(double wiredFraction READ wiredFraction NOTIFY snapshotChanged)
    Q_PROPERTY(QString activeText READ activeText NOTIFY snapshotChanged)
    Q_PROPERTY(QString zfsArcText READ zfsArcText NOTIFY snapshotChanged)
    Q_PROPERTY(QString wiredText READ wiredText NOTIFY snapshotChanged)
    Q_PROPERTY(QString freeText READ freeText NOTIFY snapshotChanged)

    // Network
    Q_PROPERTY(QString networkInterface READ networkInterface NOTIFY snapshotChanged)
    Q_PROPERTY(QString networkRxRateText READ networkRxRateText NOTIFY snapshotChanged)
    Q_PROPERTY(QString networkTxRateText READ networkTxRateText NOTIFY snapshotChanged)
    Q_PROPERTY(QVariantList networkRxHistory READ networkRxHistory NOTIFY snapshotChanged)
    Q_PROPERTY(QVariantList networkTxHistory READ networkTxHistory NOTIFY snapshotChanged)

    // File systems
    Q_PROPERTY(QVariantList fileSystems READ fileSystems NOTIFY snapshotChanged)
    Q_PROPERTY(QVariantList summaryFileSystems READ summaryFileSystems NOTIFY snapshotChanged)
    Q_PROPERTY(bool hasZfsFileSystem READ hasZfsFileSystem NOTIFY snapshotChanged)

    // Processes
    Q_PROPERTY(QVariantList processes READ processes NOTIFY processesChanged)
    Q_PROPERTY(QString processFilter READ processFilter WRITE setProcessFilter NOTIFY processFilterChanged)
    Q_PROPERTY(bool showOnlyMyProcesses READ showOnlyMyProcesses WRITE setShowOnlyMyProcesses NOTIFY showOnlyMyProcessesChanged)
    Q_PROPERTY(QString sortColumn READ sortColumn NOTIFY sortChanged)
    Q_PROPERTY(bool sortDescending READ sortDescending NOTIFY sortChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(bool statusIsError READ statusIsError NOTIFY statusMessageChanged)

public:
    explicit MonitorController(std::unique_ptr<freesbee::monitor::SystemSampler> sampler,
                               bool startDark,
                               const QString &initialPage,
                               QObject *parent = nullptr);

    QString appVersion() const;
    bool demoMode() const { return m_sampler && m_sampler->isDemo(); }
    bool startDark() const { return m_startDark; }
    QString initialPage() const { return m_initialPage; }
    bool paused() const { return m_paused; }
    void setPaused(bool paused);
    int refreshIntervalMs() const { return m_refreshIntervalMs; }
    void setRefreshIntervalMs(int ms);

    QString hostname() const { return m_snapshot.host.hostname; }
    QString osRelease() const { return m_snapshot.host.osRelease; }
    QString cpuModel() const { return m_snapshot.host.cpuModel; }
    int coreCount() const { return m_snapshot.host.coreCount; }
    QString uptimeText() const;
    int jailCount() const { return m_snapshot.host.jailCount; }
    bool hasZfsArc() const { return m_snapshot.host.hasZfsArc; }
    int processCount() const { return m_snapshot.processes.size(); }

    double cpuPercent() const { return m_snapshot.cpu.totalPercent; }
    QString cpuPercentText() const;
    QString loadAverageText() const;
    QVariantList perCoreUsage() const { return m_perCoreUsage; }
    QVariantList cpuHistory() const { return m_cpuHistory; }
    QVariantList cpuSystemHistory() const { return m_cpuSysHistory; }

    QString memorySummaryText() const;
    QString swapSummaryText() const;
    double activeFraction() const;
    double zfsArcFraction() const;
    double wiredFraction() const;
    QString activeText() const;
    QString zfsArcText() const;
    QString wiredText() const;
    QString freeText() const;

    QString networkInterface() const;
    QString networkRxRateText() const;
    QString networkTxRateText() const;
    QVariantList networkRxHistory() const { return m_netRxHistory; }
    QVariantList networkTxHistory() const { return m_netTxHistory; }

    QVariantList fileSystems() const { return m_fileSystems; }
    QVariantList summaryFileSystems() const { return m_summaryFileSystems; }
    bool hasZfsFileSystem() const { return m_hasZfsFileSystem; }

    QVariantList processes() const { return m_filteredProcesses; }
    QString processFilter() const { return m_processFilter; }
    void setProcessFilter(const QString &filter);
    bool showOnlyMyProcesses() const { return m_showOnlyMyProcesses; }
    void setShowOnlyMyProcesses(bool mineOnly);
    QString sortColumn() const;
    bool sortDescending() const { return m_sortDescending; }
    QString statusMessage() const { return m_statusMessage; }
    bool statusIsError() const { return m_statusIsError; }

    Q_INVOKABLE void refreshNow();
    Q_INVOKABLE void togglePaused();
    Q_INVOKABLE void setSortColumn(const QString &column);
    // startTime is the process's "startTime" from the processes list.
    Q_INVOKABLE void endProcess(qint64 pid, qint64 startTime);
    Q_INVOKABLE void forceQuitProcess(qint64 pid, qint64 startTime);
    Q_INVOKABLE void clearStatusMessage();
    Q_INVOKABLE void openExternalUrl(const QString &url);

signals:
    void pausedChanged();
    void refreshIntervalChanged();
    void snapshotChanged();
    void processesChanged();
    void processFilterChanged();
    void showOnlyMyProcessesChanged();
    void sortChanged();
    void statusMessageChanged();

private:
    static constexpr int kHistoryPoints = 60;

    void takeSample();
    void rebuildProcessList();
    void rebuildFileSystems();
    void sendProcessSignal(qint64 pid, qint64 startTime, bool forceStop);
    void setStatus(const QString &msg, bool isError);

    std::unique_ptr<freesbee::monitor::SystemSampler> m_sampler;
    bool m_startDark = false;
    QString m_initialPage;
    bool m_paused = false;
    int m_refreshIntervalMs = 1000;

    QTimer m_timer;
    QTimer m_statusClearTimer;
    freesbee::monitor::SystemSnapshot m_snapshot;

    QVariantList m_cpuHistory;
    QVariantList m_cpuSysHistory;
    QVariantList m_netRxHistory;
    QVariantList m_netTxHistory;
    QVariantList m_perCoreUsage;
    QVariantList m_fileSystems;
    QVariantList m_summaryFileSystems;
    bool m_hasZfsFileSystem = false;

    QVariantList m_filteredProcesses;
    QString m_processFilter;
    bool m_showOnlyMyProcesses = false;
    freesbee::monitor::ProcessSortKey m_sortKey = freesbee::monitor::ProcessSortKey::Cpu;
    bool m_sortDescending = true;
    QString m_statusMessage;
    bool m_statusIsError = false;
};
