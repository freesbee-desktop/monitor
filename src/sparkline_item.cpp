#include "sparkline_item.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <cmath>

SparklineItem::SparklineItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    setRenderTarget(QQuickPaintedItem::FramebufferObject);
}

void SparklineItem::setPrimaryValues(const QVariantList &values)
{
    m_primaryValues = values;
    emit dataChanged();
    update();
}

void SparklineItem::setSecondaryValues(const QVariantList &values)
{
    m_secondaryValues = values;
    emit dataChanged();
    update();
}

void SparklineItem::setMaxValue(double maxValue)
{
    if (qFuzzyCompare(m_maxValue, maxValue) || maxValue <= 0.0)
        return;
    m_maxValue = maxValue;
    emit appearanceChanged();
    update();
}

void SparklineItem::setAutoScale(bool autoScale)
{
    if (m_autoScale == autoScale)
        return;
    m_autoScale = autoScale;
    emit appearanceChanged();
    update();
}

void SparklineItem::setPrimaryColor(const QColor &color)
{
    if (m_primaryColor == color)
        return;
    m_primaryColor = color;
    emit appearanceChanged();
    update();
}

void SparklineItem::setSecondaryColor(const QColor &color)
{
    if (m_secondaryColor == color)
        return;
    m_secondaryColor = color;
    emit appearanceChanged();
    update();
}

void SparklineItem::setGridColor(const QColor &color)
{
    if (m_gridColor == color)
        return;
    m_gridColor = color;
    emit appearanceChanged();
    update();
}

void SparklineItem::paint(QPainter *painter)
{
    const qreal w = width();
    const qreal h = height();
    if (w < 4.0 || h < 4.0)
        return;

    painter->setRenderHint(QPainter::Antialiasing, true);

    const qreal topPad = 3.0;
    const qreal bottomPad = 2.0;
    const qreal plotH = h - topPad - bottomPad;
    if (plotH <= 2.0)
        return;

    // Horizontal gridlines at 0%, 50%, 100%
    painter->setPen(QPen(m_gridColor, 1.0));
    painter->drawLine(QPointF(0.0, topPad), QPointF(w, topPad));
    painter->drawLine(QPointF(0.0, topPad + plotH * 0.5), QPointF(w, topPad + plotH * 0.5));
    painter->drawLine(QPointF(0.0, topPad + plotH), QPointF(w, topPad + plotH));

    double ceiling = m_maxValue;
    if (m_autoScale) {
        double peak = 0.0;
        for (const QVariant &v : m_primaryValues)
            peak = qMax(peak, v.toDouble());
        for (const QVariant &v : m_secondaryValues)
            peak = qMax(peak, v.toDouble());
        ceiling = qMax(peak * 1.18, m_maxValue);
    }
    if (!std::isfinite(ceiling) || ceiling <= 0.0)
        ceiling = 100.0;

    auto buildLinePath = [&](const QVariantList &vals) -> QPainterPath {
        QPainterPath path;
        const int n = vals.size();
        if (n < 2)
            return path;

        for (int i = 0; i < n; ++i) {
            const double val = qBound(0.0, vals[i].toDouble(), ceiling);
            const qreal x = (static_cast<qreal>(i) / static_cast<qreal>(n - 1)) * w;
            const qreal y = topPad + plotH * (1.0 - (val / ceiling));
            if (i == 0)
                path.moveTo(x, y);
            else
                path.lineTo(x, y);
        }
        return path;
    };

    // Secondary series (drawn behind primary)
    if (m_secondaryValues.size() >= 2 && m_secondaryColor.alpha() > 0) {
        const QPainterPath secLine = buildLinePath(m_secondaryValues);
        QColor secStroke = m_secondaryColor;
        secStroke.setAlphaF(0.75);
        painter->setPen(QPen(secStroke, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(secLine);
    }

    // Primary series with subtle vertical gradient fill
    if (m_primaryValues.size() >= 2) {
        const QPainterPath linePath = buildLinePath(m_primaryValues);
        QPainterPath fillPath = linePath;
        fillPath.lineTo(w, topPad + plotH);
        fillPath.lineTo(0.0, topPad + plotH);
        fillPath.closeSubpath();

        QLinearGradient grad(0.0, topPad, 0.0, topPad + plotH);
        QColor topFill = m_primaryColor;
        topFill.setAlphaF(0.24);
        QColor botFill = m_primaryColor;
        botFill.setAlphaF(0.02);
        grad.setColorAt(0.0, topFill);
        grad.setColorAt(1.0, botFill);

        painter->setPen(Qt::NoPen);
        painter->setBrush(grad);
        painter->drawPath(fillPath);

        painter->setPen(QPen(m_primaryColor, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(linePath);
    }
}
