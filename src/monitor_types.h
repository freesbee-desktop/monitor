#pragma once

#include <QString>
#include <QVector>
#include <QtGlobal>

namespace freesbee::monitor {

struct HostInfo {
    QString hostname;
    QString osRelease;
    QString cpuModel;
    int coreCount = 1;
    quint64 uptimeSeconds = 0;
    int jailCount = 0;
    bool hasZfsArc = false;
};

struct CpuSample {
    double totalPercent = 0.0;
    double systemPercent = 0.0;
    QVector<double> perCorePercent;
    double load1 = 0.0;
    double load5 = 0.0;
    double load15 = 0.0;
};

struct MemorySample {
    quint64 totalBytes = 0;
    quint64 activeBytes = 0;
    quint64 zfsArcBytes = 0;
    quint64 wiredBytes = 0;
    quint64 freeBytes = 0;
    quint64 swapTotalBytes = 0;
    quint64 swapUsedBytes = 0;

    quint64 usedBytes() const {
        if (totalBytes <= freeBytes)
            return 0;
        return totalBytes - freeBytes;
    }
};

struct NetworkSample {
    QString primaryInterface;
    double rxBytesPerSec = 0.0;
    double txBytesPerSec = 0.0;
    quint64 rxTotalBytes = 0;
    quint64 txTotalBytes = 0;
};

struct FileSystemEntry {
    QString source;
    QString mountPoint;
    QString fsType;
    quint64 totalBytes = 0;
    quint64 usedBytes = 0;
    quint64 availableBytes = 0;

    double usedFraction() const {
        if (totalBytes == 0)
            return 0.0;
        return qBound(0.0, static_cast<double>(usedBytes) / static_cast<double>(totalBytes), 1.0);
    }
};

struct ProcessEntry {
    qint64 pid = 0;
    quint32 uid = 0;
    int jid = 0;
    int threads = 1;
    QString name;
    QString user;
    QString jailName;
    QString state;
    double cpuPercent = 0.0;
    quint64 rssBytes = 0;
    bool ownedByCurrentUser = false;
    // When the process started, in the platform's own units (microseconds on
    // FreeBSD, clock ticks since boot on Linux). Only compared for equality:
    // a PID with a different start time is a different process.
    qint64 startTime = 0;
};

struct SystemSnapshot {
    HostInfo host;
    CpuSample cpu;
    MemorySample memory;
    NetworkSample network;
    QVector<FileSystemEntry> fileSystems;
    QVector<ProcessEntry> processes;
};

struct ActionResult {
    bool ok = false;
    QString message;
};

enum class ProcessSortKey {
    Cpu,
    Memory,
    Name,
    Pid
};

} // namespace freesbee::monitor
