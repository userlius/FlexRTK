/*****************************************************************
* @file:      reportgenerator_maps.cpp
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
#include <QPolygonF>
#include <QDateTime>
#include <QPainterPath>
#include <QPrinter>
#include <QFile>
#include <QImage>

void ReportGenerator::renderTrackMapPage(QPainter &painter, int &pageIndex)
{
    QRect pageRect = painter.viewport();
    
    drawPageHeader(painter, pageIndex, "轨迹地图");
    
    int headerHeight = pageRect.height() / 12;
    
    int originalWidth = pageRect.width() - 100;
    int originalHeight = pageRect.height() - 200;
    
    int newWidth = static_cast<int>(originalWidth * 2.0 / 3.0);
    int newHeight = static_cast<int>(originalHeight * 2.0 / 3.0);
    
    int mapLeft = pageRect.width() / 2 - newWidth / 2; 
    int mapTop = headerHeight + 80;
    
    QRect mapRect(mapLeft, mapTop, newWidth, newHeight);
    
    if (!m_config.trackMapImagePath.isEmpty() && QFile::exists(m_config.trackMapImagePath)) {
        QImage trackImage(m_config.trackMapImagePath);
        if (!trackImage.isNull()) {
            QImage scaledImage = trackImage.scaled(mapRect.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
            
            int x = mapRect.left() + (mapRect.width() - scaledImage.width()) / 2;
            int y = mapRect.top() + (mapRect.height() - scaledImage.height()) / 2;
            
            painter.drawImage(x, y, scaledImage);
            
            painter.setPen(QPen(Qt::black, 1));
            painter.setBrush(Qt::NoBrush);
            painter.drawRect(QRect(x, y, scaledImage.width(), scaledImage.height()));
            
            if (m_statistics) {
                int legendY = mapRect.bottom() + 20;
                int legendX = mapRect.left() + 50;
                int colorBoxSize = 15;
                
                QMap<int, QColor> qualityColors;
                qualityColors[1] = QColor(255, 0, 0);
                qualityColors[2] = QColor(255, 165, 0);
                qualityColors[3] = QColor(255, 255, 0);
                qualityColors[4] = QColor(0, 128, 0);
                qualityColors[5] = QColor(0, 0, 255);
                
                QMap<int, QString> qualityLabels;
                qualityLabels[1] = "单点定位";
                qualityLabels[2] = "DGPS";
                qualityLabels[3] = "浮点解";
                qualityLabels[4] = "固定解";
                qualityLabels[5] = "单点解";
                
                for (auto it = qualityColors.begin(); it != qualityColors.end(); ++it) {
                    if (m_statistics->getPointsByQuality(it.key()) == 0) {
                        continue;
                    }
                    
                    QRect colorRect(legendX, legendY, colorBoxSize, colorBoxSize);
                    painter.setBrush(it.value());
                    painter.setPen(Qt::black);
                    painter.drawRect(colorRect);
                    
                    QString label = qualityLabels.value(it.key(), QString::number(it.key()));
                    painter.drawText(QRect(legendX + colorBoxSize + 5, legendY, 150, colorBoxSize), 
                                    Qt::AlignLeft | Qt::AlignVCenter, label);
                    
                    legendX += 200;
                }
            }
        } else {
            renderTrackMap(painter, mapRect);
        }
    } else {
        renderTrackMap(painter, mapRect);
    }
    
    drawPageFooter(painter, pageIndex, 6);
    
    pageIndex++;
}

void ReportGenerator::renderHeightProfilePage(QPainter &painter, int &pageIndex)
{
    QRect pageRect = painter.viewport();
    
    drawPageHeader(painter, pageIndex, "高程变化曲线");
    
    if (m_trajectoryPoints.size() < 2) {
        QFont messageFont = painter.font();
        messageFont.setPointSize(12);
        painter.setFont(messageFont);
        painter.setPen(Qt::black);
        
        QRect messageRect(50, 150, pageRect.width() - 100, 100);
        painter.drawText(messageRect, Qt::AlignCenter, "没有足够的数据点来绘制高程变化曲线");
        
        drawPageFooter(painter, pageIndex, 6);
        pageIndex++;
        return;
    }
    
    QVector<double> timeValues;
    QVector<double> heightValues;
    
    QDateTime startTime = m_trajectoryPoints.first().datetime;
    
    for (const TrajectoryPoint &point : m_trajectoryPoints) {
        double timeOffset = startTime.msecsTo(point.datetime) / 1000.0;
        timeValues.append(timeOffset);
        heightValues.append(point.height);
    }
    
    int headerHeight = pageRect.height() / 12;
    
    int originalWidth = pageRect.width() - 100;
    int originalHeight = pageRect.height() - 200;
    
    int newWidth = static_cast<int>(originalWidth * 2.0 / 3.0);
    int newHeight = static_cast<int>(originalHeight * 2.0 / 3.0);
    
    int chartLeft = pageRect.width() / 2 - newWidth / 2;
    int chartTop = headerHeight + 80;
    
    QRect chartRect(chartLeft, chartTop, newWidth, newHeight);
    renderLineChart(painter, chartRect, timeValues, heightValues, 
                   "高程随时间变化", "时间 (秒)", "高程 (米)", QColor(0, 0, 255));
    
    drawPageFooter(painter, pageIndex, 6);
    
    pageIndex++;
}

void ReportGenerator::renderSpeedProfilePage(QPainter &painter, int &pageIndex)
{
    QRect pageRect = painter.viewport();
    
    drawPageHeader(painter, pageIndex, "速度变化曲线");
    
    if (m_trajectoryPoints.size() < 2) {
        QFont messageFont = painter.font();
        messageFont.setPointSize(12);
        painter.setFont(messageFont);
        painter.setPen(Qt::black);
        
        QRect messageRect(50, 150, pageRect.width() - 100, 100);
        painter.drawText(messageRect, Qt::AlignCenter, "没有足够的数据点来绘制速度变化曲线");
        
        drawPageFooter(painter, pageIndex, 6);
        pageIndex++;
        return;
    }
    
    QVector<double> timeValues;
    QVector<double> speedValues;
    
    QDateTime startTime = m_trajectoryPoints.first().datetime;
    
    for (const TrajectoryPoint &point : m_trajectoryPoints) {
        double timeOffset = startTime.msecsTo(point.datetime) / 1000.0;
        timeValues.append(timeOffset);
        
        double speed = std::sqrt(point.vEast * point.vEast + 
                                point.vNorth * point.vNorth + 
                                point.vUp * point.vUp);
        speedValues.append(speed);
    }
    
    int headerHeight = pageRect.height() / 12;
    
    int originalWidth = pageRect.width() - 100;
    int originalHeight = pageRect.height() - 200;
    
    int newWidth = static_cast<int>(originalWidth * 2.0 / 3.0);
    int newHeight = static_cast<int>(originalHeight * 2.0 / 3.0);
    
    int chartLeft = pageRect.width() / 2 - newWidth / 2;
    int chartTop = headerHeight + 80;
    
    QRect speedChartRect(chartLeft, chartTop, newWidth, newHeight);
    renderLineChart(painter, speedChartRect, timeValues, speedValues, 
                   "总速度随时间变化", "时间 (秒)", "速度 (米/秒)", QColor(0, 0, 255));
    
    drawPageFooter(painter, pageIndex, 6);
    
    pageIndex++;
} 