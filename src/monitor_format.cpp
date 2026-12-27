#include "monitor_format.h"

#include <QChar>
#include <QLocale>
#include <algorithm>
#include <cmath>

namespace freesbee::monitor {

// Numbers follow the default QLocale ("18.4 GiB" in English, "18,4 GiB" in
// Portuguese); the tests fix it to C.
QString formatBytes(quint64 bytes)
{
    constexpr double KiB = 1024.0;
    constexpr double MiB = KiB * 1024.0;
    constexpr double GiB = MiB * 1024.0;
    constexpr double TiB = GiB * 1024.0;

    const double v = static_cast<double>(bytes);
    if (v >= TiB)
        return QLocale().toString(v / TiB, 'f', 2) + QStringLiteral(" TiB");
    if (v >= GiB)
        return QLocale().toString(v / GiB, 'f', v >= 100.0 * GiB ? 0 : 1) + QStringLiteral(" GiB");
    if (v >= MiB)
        return QLocale().toString(v / MiB, 'f', v >= 10.0 * MiB ? 0 : 1) + QStringLiteral(" MiB");
    if (v >= KiB)
        return QLocale().toString(v / KiB, 'f', 0) + QStringLiteral(" KiB");
    return QLocale().toString(bytes) + QStringLiteral(" B");
}

QString formatRate(double bytesPerSec)
{
    if (!std::isfinite(bytesPerSec) || bytesPerSec <= 0.0)
        return QStringLiteral("0 B/s");

    constexpr double KiB = 1024.0;
    constexpr double MiB = KiB * 1024.0;
    constexpr double GiB = MiB * 1024.0;

    if (bytesPerSec >= GiB)
        return QLocale().toString(bytesPerSec / GiB, 'f', 2) + QStringLiteral(" GiB/s");
    if (bytesPerSec >= MiB)
        return QLocale().toString(bytesPerSec / MiB, 'f', 1) + QStringLiteral(" MiB/s");
    if (bytesPerSec >= KiB)
        return QLocale().toString(bytesPerSec / KiB, 'f', 0) + QStringLiteral(" KiB/s");
    return QLocale().toString(static_cast<quint64>(bytesPerSec)) + QStringLiteral(" B/s");
}

QString formatUptime(quint64 seconds)
{
    const quint64 days = seconds / 86400;
    const quint64 hours = (seconds % 86400) / 3600;
    const quint64 mins = (seconds % 3600) / 60;

    if (days > 0)
        return QStringLiteral("%1d %2h %3m").arg(days).arg(hours).arg(mins);
    if (hours > 0)
        return QStringLiteral("%1h %2m").arg(hours).arg(mins);
    return QStringLiteral("%1m").arg(qMax<quint64>(1, mins));
}

QString formatPercent(double percent)
{
    if (!std::isfinite(percent))
        return QStringLiteral("0.0%");
    const double clamped = qBound(0.0, percent, 100.0);
    return QLocale().toString(clamped, 'f', 1) + QLatin1Char('%');
}

QString sanitizeText(const QString &raw, int maxLength)
{
    QString out;
    out.reserve(qMin(raw.size(), maxLength));
    for (const QChar ch : raw) {
        if (out.size() >= maxLength)
            break;
        const ushort code = ch.unicode();
        if (code < 0x20 || code == 0x7F) {
            if (code == '\t' || code == '\n' || code == '\r')
                out.append(QLatin1Char(' '));
            continue;
        }
        // Strip bidirectional override characters.
        if ((code >= 0x202A && code <= 0x202E) || (code >= 0x2066 && code <= 0x2069))
            continue;
        out.append(ch);
    }
    return out.trimmed();
}

double calculateCpuPercent(quint64 activeDelta, quint64 totalDelta)
{
    if (totalDelta == 0)
        return 0.0;
    const double pct = (static_cast<double>(activeDelta) * 100.0) / static_cast<double>(totalDelta);
    return qBound(0.0, pct, 100.0);
}

QVector<ProcessEntry> filterAndSortProcesses(
    const QVector<ProcessEntry> &processes,
    const QString &query,
    bool mineOnly,
    ProcessSortKey sortKey,
    bool descending)
{
    const QString needle = query.trimmed().toLower();
    QVector<ProcessEntry> filtered;
    filtered.reserve(processes.size());

    for (const ProcessEntry &proc : processes) {
        if (mineOnly && !proc.ownedByCurrentUser)
            continue;
        if (!needle.isEmpty()) {
            const bool matches =
                proc.name.toLower().contains(needle) ||
                proc.user.toLower().contains(needle) ||
                proc.jailName.toLower().contains(needle) ||
                QString::number(proc.pid).contains(needle);
            if (!matches)
                continue;
        }
        filtered.append(proc);
    }

    std::stable_sort(filtered.begin(), filtered.end(),
        [sortKey, descending](const ProcessEntry &a, const ProcessEntry &b) {
            int cmp = 0;
            switch (sortKey) {
            case ProcessSortKey::Cpu:
                if (a.cpuPercent < b.cpuPercent) cmp = -1;
                else if (a.cpuPercent > b.cpuPercent) cmp = 1;
                else if (a.rssBytes != b.rssBytes) cmp = (a.rssBytes < b.rssBytes) ? -1 : 1;
                break;
            case ProcessSortKey::Memory:
                if (a.rssBytes < b.rssBytes) cmp = -1;
                else if (a.rssBytes > b.rssBytes) cmp = 1;
                break;
            case ProcessSortKey::Name:
                cmp = QString::compare(a.name, b.name, Qt::CaseInsensitive);
                break;
            case ProcessSortKey::Pid:
                if (a.pid < b.pid) cmp = -1;
                else if (a.pid > b.pid) cmp = 1;
                break;
            }
            if (cmp == 0)
                cmp = (a.pid < b.pid) ? -1 : (a.pid > b.pid ? 1 : 0);
            return descending ? (cmp > 0) : (cmp < 0);
        });

    return filtered;
}

} // namespace freesbee::monitor
