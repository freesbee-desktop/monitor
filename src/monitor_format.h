#pragma once

#include "monitor_types.h"

#include <QString>
#include <QVector>

namespace freesbee::monitor {

QString formatBytes(quint64 bytes);
QString formatRate(double bytesPerSec);
QString formatUptime(quint64 seconds);
QString formatPercent(double percent);
QString sanitizeText(const QString &raw, int maxLength = 128);
double calculateCpuPercent(quint64 activeDelta, quint64 totalDelta);

QVector<ProcessEntry> filterAndSortProcesses(
    const QVector<ProcessEntry> &processes,
    const QString &query,
    bool mineOnly,
    ProcessSortKey sortKey,
    bool descending);

} // namespace freesbee::monitor
