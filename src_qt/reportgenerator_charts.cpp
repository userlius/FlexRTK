/*****************************************************************
* @file:      reportgenerator_charts.cpp
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/

#include "reportgenerator.h"
#include "resultstatistics.h"

#include <QStandardItemModel>
#include <QPainter>
#include <QBrush>
#include <QPen>
#include <QFont>
#include <QColor>
#include <QtMath>
#include <QRectF>
#include <QPointF>

void ReportGenerator::renderQualityDistribution(QPainter &painter, QRect rect)
{
    if (!m_statistics) return;
    
    QMap<int, int> qualityDist = m_statistics->getQualityDistribution();
    if (qualityDist.isEmpty()) return;
    
    QMap<int, QColor> colors;
    colors[1] = QColor(255, 0, 0);
    colors[2] = QColor(255, 165, 0);
    colors[3] = QColor(255, 255, 0);
    colors[4] = QColor(0, 128, 0);
    colors[5] = QColor(0, 0, 255);
    
    QMap<int, QString> labels;
    labels[1] = "单点定位";
    labels[2] = "DGPS";
    labels[3] = "浮点解";
    labels[4] = "固定解";
    labels[5] = "单点解";
    
    bool onlySingleType = true;
    int nonZeroCount = 0;
    int nonZeroType = 0;
    
    for (auto it = qualityDist.begin(); it != qualityDist.end(); ++it) {
        if (it.value() > 0) {
            nonZeroCount++;
            nonZeroType = it.key();
        }
    }
    
    if (nonZeroCount != 1) {
        onlySingleType = false;
    }
    
    if (onlySingleType && nonZeroType == 5) {
        labels[5] = "单点解 (蓝色)";
    }
    
    renderPieChart(painter, rect, qualityDist, colors, labels, "定位质量分布");
}

void ReportGenerator::renderSatelliteDistribution(QPainter &painter, QRect rect)
{
    if (!m_statistics) return;
    
    QMap<int, int> satDist = m_statistics->getSatelliteDistribution();
    if (satDist.isEmpty()) return;
    
    QMap<int, int> orderedDist;
    QList<int> keys = satDist.keys();
    std::sort(keys.begin(), keys.end());
    for (int key : keys) {
        orderedDist[key] = satDist[key];
    }
    
    QMap<int, int> mergedDist;
    int totalPoints = 0;
    for (auto it = orderedDist.constBegin(); it != orderedDist.constEnd(); ++it) {
        if (it.key() < 5) {
            mergedDist[5] += it.value();
        } else if (it.key() > 20) {
            mergedDist[20] += it.value();
        } else {
            mergedDist[it.key()] = it.value();
        }
        totalPoints += it.value();
    }
    
    int chartWidth = rect.width();
    int chartHeight = rect.height() - 60;
    int chartBottom = rect.top() + chartHeight + 30;
    int chartLeft = rect.left() + 40;
    int chartRight = rect.left() + chartWidth - 20;
    
    QFont titleFont = painter.font();
    titleFont.setPointSize(12);
    titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.setPen(Qt::black);
    painter.drawText(QRect(rect.left(), rect.top(), chartWidth, 30), 
                    Qt::AlignCenter, "卫星数量分布");
    
    int maxCount = 0;
    for (auto it = mergedDist.constBegin(); it != mergedDist.constEnd(); ++it) {
        maxCount = qMax(maxCount, it.value());
    }
    
    painter.setPen(QPen(Qt::black, 1));
    painter.drawLine(chartLeft, chartBottom, chartRight, chartBottom);
    painter.drawLine(chartLeft, chartBottom, chartLeft, rect.top() + 30);
    
    QFont axisFont = painter.font();
    axisFont.setPointSize(8);
    painter.setFont(axisFont);
    
    int yTickCount = 5;
    for (int i = 0; i <= yTickCount; i++) {
        int y = chartBottom - i * chartHeight / yTickCount;
        int value = i * maxCount / yTickCount;
        painter.drawLine(chartLeft - 5, y, chartLeft, y);
        painter.drawText(QRect(rect.left(), y - 10, chartLeft - 8, 20), 
                        Qt::AlignRight | Qt::AlignVCenter, QString::number(value));
    }
    
    int numBars = mergedDist.size();
    int barWidth = qMax(10, (chartRight - chartLeft) / (numBars * 2));
    
    int barIndex = 0;
    for (auto it = mergedDist.constBegin(); it != mergedDist.constEnd(); ++it) {
        int x = chartLeft + barIndex * (barWidth * 2) + barWidth / 2;
        int height = (maxCount > 0) ? (it.value() * chartHeight / maxCount) : 0;
        
        if (it.value() > 0 && height < 5) height = 5;
        
        QRect barRect(x, chartBottom - height, barWidth, height);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(100, 149, 237));
        painter.drawRect(barRect);
        
        painter.setPen(QPen(Qt::darkBlue, 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(barRect);
        
        painter.setPen(Qt::black);
        painter.drawText(QRect(x - barWidth, chartBottom + 5, barWidth * 2, 20), 
                        Qt::AlignCenter, QString::number(it.key()));
        
        if (it.key() == 5 && mergedDist[5] > satDist.value(5)) {
            painter.drawText(QRect(x - barWidth, chartBottom + 20, barWidth * 2, 20), 
                            Qt::AlignCenter, "<5");
        } else if (it.key() == 20 && mergedDist[20] > satDist.value(20)) {
            painter.drawText(QRect(x - barWidth, chartBottom + 20, barWidth * 2, 20), 
                            Qt::AlignCenter, ">20");
        }
        
        barIndex++;
    }
    
    QFont labelFont = painter.font();
    labelFont.setPointSize(10);
    painter.setFont(labelFont);
    
    painter.drawText(QRect(chartLeft, chartBottom + 25, chartRight - chartLeft, 20), 
                    Qt::AlignCenter, "卫星数量");
    
    painter.save();
    painter.translate(rect.left() + 15, rect.top() + chartHeight / 2 + 30);
    painter.rotate(-90);
    painter.drawText(QRect(-chartHeight / 2, -15, chartHeight, 30), 
                    Qt::AlignCenter, "点数");
    painter.restore();
}

void ReportGenerator::renderPieChart(QPainter &painter, QRect rect, const QMap<int, int> &data, 
                                   const QMap<int, QColor> &colors, const QMap<int, QString> &labels, 
                                   const QString &title)
{
    QFont titleFont = painter.font();
    titleFont.setPointSize(16);
    titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.setPen(Qt::black);
    
    QRect titleRect = QRect(rect.left(), rect.top(), rect.width(), 40); 
    painter.drawText(titleRect, Qt::AlignCenter, title);
    
    int total = 0;
    for (auto it = data.begin(); it != data.end(); ++it) {
        total += it.value();
    }
    
    if (total == 0) return;
    
    int nonZeroItems = 0;
    for (auto it = data.begin(); it != data.end(); ++it) {
        if (it.value() > 0) nonZeroItems++;
    }
    
    int requiredLegendHeight = nonZeroItems * 40 + 100;
    int maxPieHeight = rect.height() - requiredLegendHeight - 50;
    int pieSize = qMin(rect.width() - 80, maxPieHeight);
    
    pieSize = qMax(150, pieSize);
    
    QRect pieRect(rect.left() + (rect.width() - pieSize) / 2, 
                 rect.top() + 50,
                 pieSize, pieSize);
    
    int startAngle = 0;
    
    if (nonZeroItems == 1) {
        auto it = data.begin();
        while (it != data.end() && it.value() == 0) ++it;
        
        if (it != data.end()) {
            QColor color = colors.value(it.key(), QColor(128, 128, 128));
            painter.setPen(Qt::black);
            painter.setBrush(color);
            painter.drawEllipse(pieRect);
        }
    } 
    else {
        for (auto it = data.begin(); it != data.end(); ++it) {
            if (it.value() == 0) continue;
            
            int spanAngle = 5760 * it.value() / total;
            QColor color = colors.value(it.key(), QColor(128, 128, 128));
            
            painter.setPen(Qt::black);
            painter.setBrush(color);
            painter.drawPie(pieRect, startAngle, spanAngle);
            
            startAngle += spanAngle;
        }
    }
    
    int legendY = pieRect.bottom() + 40;
    
    QFont legendTitleFont = painter.font();
    legendTitleFont.setPointSize(12);
    legendTitleFont.setBold(true);
    painter.setFont(legendTitleFont);
    painter.drawText(QRect(rect.left(), legendY, rect.width(), 25), 
                    Qt::AlignCenter, "图例");
    
    legendY += 40;
    
    QFont legendFont = painter.font();
    legendFont.setPointSize(10);
    legendFont.setBold(false);
    painter.setFont(legendFont);
    
    if (nonZeroItems == 1) {
        for (auto it = data.begin(); it != data.end(); ++it) {
            if (it.value() == 0) continue;
            
            QColor color = colors.value(it.key(), QColor(128, 128, 128));
            
            QRect colorRect(rect.left() + 20, legendY, 20, 20);
            
            painter.fillRect(colorRect, color);
            painter.setPen(Qt::black);
            painter.drawRect(colorRect);
            
            QString legendText = labels.value(it.key(), QString::number(it.key())) + 
                                QString(": %1 (100.0%)").arg(it.value());
            
            painter.drawText(QRect(rect.left() + 50, legendY, rect.width() - 60, 20), 
                            Qt::AlignLeft | Qt::AlignVCenter, legendText);
            
            break;
        }
    } 
    else {
        for (auto it = data.begin(); it != data.end(); ++it) {
            if (it.value() == 0) continue;
            
            QColor color = colors.value(it.key(), QColor(128, 128, 128));
            
            QRect colorRect(rect.left() + 20, legendY, 20, 20);
            
            painter.fillRect(colorRect, color);
            painter.setPen(Qt::black);
            painter.drawRect(colorRect);
            
            QString legendText = labels.value(it.key(), QString::number(it.key())) + 
                                QString(": %1 (%2%)").arg(it.value()).arg(100.0 * it.value() / total, 0, 'f', 1);
            
            painter.drawText(QRect(rect.left() + 50, legendY, rect.width() - 60, 20), 
                            Qt::AlignLeft | Qt::AlignVCenter, legendText);
            
            legendY += 40;
        }
    }
}

void ReportGenerator::renderLineChart(QPainter &painter, QRect rect, 
                                    const QVector<double> &xValues, 
                                    const QVector<double> &yValues,
                                    const QString &title, 
                                    const QString &xLabel, 
                                    const QString &yLabel,
                                    const QColor &lineColor)
{
    if (xValues.isEmpty() || yValues.isEmpty() || xValues.size() != yValues.size()) {
        return;
    }
    
    QFont titleFont = painter.font();
    titleFont.setPointSize(12);
    titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.setPen(Qt::black);
    painter.drawText(QRect(rect.left(), rect.top(), rect.width(), 30), 
                    Qt::AlignCenter, title);
    
    int chartWidth = rect.width();
    int chartHeight = rect.height() - 80;
    int chartBottom = rect.top() + chartHeight + 30;
    int chartLeft = rect.left() + 60;
    int chartRight = rect.left() + chartWidth - 20;
    int chartTop = rect.top() + 30;
    
    double xMin = xValues[0], xMax = xValues[0];
    double yMin = yValues[0], yMax = yValues[0];
    
    for (int i = 1; i < xValues.size(); i++) {
        xMin = qMin(xMin, xValues[i]);
        xMax = qMax(xMax, xValues[i]);
        yMin = qMin(yMin, yValues[i]);
        yMax = qMax(yMax, yValues[i]);
    }
    
    double yRange = yMax - yMin;
    yMin -= yRange * 0.05;
    yMax += yRange * 0.05;
    
    if (qFabs(yMax - yMin) < 0.000001) {
        yMin -= 1.0;
        yMax += 1.0;
    }
    
    painter.setPen(QPen(Qt::black, 1));
    painter.drawLine(chartLeft, chartBottom, chartRight, chartBottom);
    painter.drawLine(chartLeft, chartBottom, chartLeft, chartTop);
    
    QFont axisFont = painter.font();
    axisFont.setPointSize(8);
    painter.setFont(axisFont);
    
    int yTickCount = 5;
    int yLabelWidth = 50;
    
    for (int i = 0; i <= yTickCount; i++) {
        int y = chartBottom - i * chartHeight / yTickCount;
        double value = yMin + i * (yMax - yMin) / yTickCount;
        painter.drawLine(chartLeft - 5, y, chartLeft, y);
        
        painter.drawText(QRect(chartLeft - yLabelWidth - 5, y - 10, yLabelWidth, 20), 
                        Qt::AlignRight | Qt::AlignVCenter, QString::number(value, 'f', 1));
    }
    
    int maxXTicks = qMax(3, qMin(8, (chartRight - chartLeft) / 70));
    
    QVector<int> tickIndices;
    
    if (!xValues.isEmpty()) {
        tickIndices.append(0);
        
        double step = static_cast<double>(xValues.size() - 1) / (maxXTicks - 1);
        
        for (int i = 1; i < maxXTicks - 1; ++i) {
            int idx = qRound(i * step);
            if (idx > 0 && idx < xValues.size() - 1) {
                tickIndices.append(idx);
            }
        }
        
        if (xValues.size() > 1) {
            tickIndices.append(xValues.size() - 1);
        }
    }
    
    for (int idx : tickIndices) {
        double xRatio = (xValues[idx] - xMin) / (xMax - xMin);
        int x = chartLeft + xRatio * (chartRight - chartLeft);
        
        painter.drawLine(x, chartBottom, x, chartBottom + 5);
        
        QString valueText;
        if (xMax > 1000) {
            valueText = QString::number(static_cast<int>(xValues[idx]));
        } else if (xMax > 100) {
            valueText = QString::number(xValues[idx], 'f', 1);
        } else {
            valueText = QString::number(xValues[idx], 'f', 2);
        }
        
        QRectF textRect(x - 35, chartBottom + 5, 70, 20);
        painter.drawText(textRect, Qt::AlignCenter, valueText);
    }
    
    QFont labelFont = painter.font();
    labelFont.setPointSize(10);
    painter.setFont(labelFont);
    
    painter.drawText(QRect(chartLeft, chartBottom + 25, chartRight - chartLeft, 20), 
                    Qt::AlignCenter, xLabel);
    
    painter.save();
    painter.translate(rect.left() + 15, rect.top() + chartHeight / 2 + 30);
    painter.rotate(-90);
    painter.drawText(QRect(-chartHeight / 2, -15, chartHeight, 30), 
                    Qt::AlignCenter, yLabel);
    painter.restore();
    
    painter.setPen(QPen(lineColor, 2));
    
    QPointF prevPoint;
    bool first = true;
    
    QRectF chartArea(chartLeft, chartTop, chartRight - chartLeft, chartBottom - chartTop);
    
    for (int i = 0; i < xValues.size(); i++) {
        double xRatio = (xValues[i] - xMin) / (xMax - xMin);
        double yRatio = (yValues[i] - yMin) / (yMax - yMin);
        
        int x = chartLeft + xRatio * (chartRight - chartLeft);
        int y = chartBottom - yRatio * chartHeight;
        
        QPointF currentPoint(x, y);
        
        if (!first) {
            painter.drawLine(prevPoint, currentPoint);
        }
        
        prevPoint = currentPoint;
        first = false;
    }
} 