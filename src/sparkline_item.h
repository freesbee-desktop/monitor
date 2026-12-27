#pragma once

#include <QColor>
#include <QQuickPaintedItem>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class SparklineItem : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QVariantList primaryValues READ primaryValues WRITE setPrimaryValues NOTIFY dataChanged)
    Q_PROPERTY(QVariantList secondaryValues READ secondaryValues WRITE setSecondaryValues NOTIFY dataChanged)
    Q_PROPERTY(double maxValue READ maxValue WRITE setMaxValue NOTIFY appearanceChanged)
    Q_PROPERTY(bool autoScale READ autoScale WRITE setAutoScale NOTIFY appearanceChanged)
    Q_PROPERTY(QColor primaryColor READ primaryColor WRITE setPrimaryColor NOTIFY appearanceChanged)
    Q_PROPERTY(QColor secondaryColor READ secondaryColor WRITE setSecondaryColor NOTIFY appearanceChanged)
    Q_PROPERTY(QColor gridColor READ gridColor WRITE setGridColor NOTIFY appearanceChanged)

public:
    explicit SparklineItem(QQuickItem *parent = nullptr);

    QVariantList primaryValues() const { return m_primaryValues; }
    void setPrimaryValues(const QVariantList &values);

    QVariantList secondaryValues() const { return m_secondaryValues; }
    void setSecondaryValues(const QVariantList &values);

    double maxValue() const { return m_maxValue; }
    void setMaxValue(double maxValue);

    bool autoScale() const { return m_autoScale; }
    void setAutoScale(bool autoScale);

    QColor primaryColor() const { return m_primaryColor; }
    void setPrimaryColor(const QColor &color);

    QColor secondaryColor() const { return m_secondaryColor; }
    void setSecondaryColor(const QColor &color);

    QColor gridColor() const { return m_gridColor; }
    void setGridColor(const QColor &color);

    void paint(QPainter *painter) override;

signals:
    void dataChanged();
    void appearanceChanged();

private:
    QVariantList m_primaryValues;
    QVariantList m_secondaryValues;
    double m_maxValue = 100.0;
    bool m_autoScale = false;
    QColor m_primaryColor = QColor(QStringLiteral("#F5B700"));
    QColor m_secondaryColor = QColor(QStringLiteral("#64748B"));
    QColor m_gridColor = QColor(QStringLiteral("#243142"));
};
