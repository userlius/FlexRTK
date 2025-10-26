/*****************************************************************
* @file:      reportgenerator_utils.cpp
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
#include <QTextDocument>
#include <QTextTable>

void ReportGenerator::renderTrackMap(QPainter &painter, QRect rect)
{
    if (m_trajectoryPoints.isEmpty()) {
        QFont messageFont = painter.font();
        messageFont.setPointSize(12);
        painter.setFont(messageFont);
        painter.setPen(Qt::black);
        
        painter.drawText(rect, Qt::AlignCenter, "没有可用的轨迹数据");
        return;
    }
    
    painter.setPen(QPen(Qt::black, 1));
    painter.setBrush(QBrush(QColor(240, 240, 240)));
    painter.drawRect(rect);
    
    double minLon = m_trajectoryPoints.first().longitude;
    double maxLon = minLon;
    double minLat = m_trajectoryPoints.first().latitude;
    double maxLat = minLat;
    
    for (const TrajectoryPoint &point : m_trajectoryPoints) {
        minLon = qMin(minLon, point.longitude);
        maxLon = qMax(maxLon, point.longitude);
        minLat = qMin(minLat, point.latitude);
        maxLat = qMax(maxLat, point.latitude);
    }
    
    double lonRange = maxLon - minLon;
    double latRange = maxLat - minLat;
    
    minLon -= lonRange * 0.05;
    maxLon += lonRange * 0.05;
    minLat -= latRange * 0.05;
    maxLat += latRange * 0.05;
    
    if (lonRange < 0.0001) {
        minLon -= 0.0005;
        maxLon += 0.0005;
    }
    
    if (latRange < 0.0001) {
        minLat -= 0.0005;
        maxLat += 0.0005;
    }
    
    int mapWidth = rect.width() - 20;
    int mapHeight = rect.height() - 20;
    int mapLeft = rect.left() + 10;
    int mapTop = rect.top() + 10;
    
    auto lonToX = [=](double lon) -> int {
        return mapLeft + static_cast<int>((lon - minLon) / (maxLon - minLon) * mapWidth);
    };
    
    auto latToY = [=](double lat) -> int {
        return mapTop + mapHeight - static_cast<int>((lat - minLat) / (maxLat - minLat) * mapHeight);
    };
    
    painter.setPen(QPen(QColor(200, 200, 200), 1, Qt::DashLine));
    
    int lonGridCount = 5;
    for (int i = 0; i <= lonGridCount; i++) {
        double lon = minLon + i * (maxLon - minLon) / lonGridCount;
        int x = lonToX(lon);
        painter.drawLine(x, mapTop, x, mapTop + mapHeight);
        
        QString lonLabel = formatCoordinate(lon, false);
        QRect labelRect(x - 40, mapTop + mapHeight + 5, 80, 15);
        painter.drawText(labelRect, Qt::AlignCenter, lonLabel);
    }
    
    int latGridCount = 5;
    for (int i = 0; i <= latGridCount; i++) {
        double lat = minLat + i * (maxLat - minLat) / latGridCount;
        int y = latToY(lat);
        painter.drawLine(mapLeft, y, mapLeft + mapWidth, y);
        
        QString latLabel = formatCoordinate(lat, true);
        QRect labelRect(mapLeft - 60, y - 7, 55, 15);
        painter.drawText(labelRect, Qt::AlignRight | Qt::AlignVCenter, latLabel);
    }
    
    QMap<int, QColor> qualityColors;
    qualityColors[1] = QColor(255, 0, 0);
    qualityColors[2] = QColor(255, 165, 0);
    qualityColors[3] = QColor(255, 255, 0);
    qualityColors[4] = QColor(0, 128, 0);
    qualityColors[5] = QColor(0, 0, 255);
    
    QVector<QPointF> trackPoints;
    QVector<int> pointQualities;
    
    for (const TrajectoryPoint &point : m_trajectoryPoints) {
        int x = lonToX(point.longitude);
        int y = latToY(point.latitude);
        trackPoints.append(QPointF(x, y));
        pointQualities.append(point.quality);
    }
    
    if (m_trajectoryPoints.size() < 2) {
        if (!trackPoints.isEmpty()) {
            QPointF point = trackPoints.first();
            painter.setPen(Qt::NoPen);
            painter.setBrush(QBrush(qualityColors.value(pointQualities.first(), Qt::black)));
            painter.drawEllipse(point, 8, 8);
        }
    } else {
        painter.save();
        
        painter.setPen(QPen(Qt::red, 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        
        for (int i = 1; i < trackPoints.size(); i++) {
            QPointF p1 = trackPoints[i-1];
            QPointF p2 = trackPoints[i];
            painter.drawLine(p1, p2);
        }
        
        painter.setPen(QPen(Qt::red, 2));
        painter.setBrush(Qt::red);
        
        int arrowStep = qMax(1, trackPoints.size() / 20);
        for (int i = arrowStep; i < trackPoints.size(); i += arrowStep) {
            QPointF p1 = trackPoints[i-1];
            QPointF p2 = trackPoints[i];
            
            QPointF dir = p2 - p1;
            double len = std::sqrt(dir.x() * dir.x() + dir.y() * dir.y());
            
            if (len > 0) {
                dir /= len;
                
                QPointF normal(-dir.y(), dir.x());
                
                double arrowSize = 10.0;
                
                QPointF arrowHead = p2;
                QPointF arrowTail1 = p2 - dir * arrowSize + normal * arrowSize * 0.5;
                QPointF arrowTail2 = p2 - dir * arrowSize - normal * arrowSize * 0.5;
                
                QPolygonF arrow;
                arrow << arrowHead << arrowTail1 << arrowTail2;
                painter.drawPolygon(arrow);
            }
        }
        
        painter.restore();
    }
    
    if (!trackPoints.isEmpty()) {
        QPointF startPoint = trackPoints.first();
        
        painter.setPen(Qt::NoPen);
        painter.setBrush(QBrush(Qt::green));
        painter.drawEllipse(startPoint, 8, 8);
        
        painter.setPen(QPen(Qt::black, 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(startPoint, 8, 8);
        
        painter.drawText(QRect(startPoint.x() - 20, startPoint.y() - 25, 40, 20), Qt::AlignCenter, "起点");
        
        QPointF endPoint = trackPoints.last();
        
        painter.setPen(Qt::NoPen);
        painter.setBrush(QBrush(Qt::red));
        painter.drawEllipse(endPoint, 8, 8);
        
        painter.setPen(QPen(Qt::black, 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(endPoint, 8, 8);
        
        painter.drawText(QRect(endPoint.x() - 20, endPoint.y() - 25, 40, 20), Qt::AlignCenter, "终点");
    }
    
    double totalDistance = 0.0;
    
    for (int i = 1; i < m_trajectoryPoints.size(); i++) {
        const TrajectoryPoint &p1 = m_trajectoryPoints[i-1];
        const TrajectoryPoint &p2 = m_trajectoryPoints[i];
        
        double dlat = p2.latitude - p1.latitude;
        double dlon = p2.longitude - p1.longitude;
        
        double latMeters = dlat * 111000;
        double lonMeters = dlon * 111000 * std::cos(p1.latitude * M_PI / 180.0);
        
        double segmentDistance = std::sqrt(latMeters * latMeters + lonMeters * lonMeters);
        totalDistance += segmentDistance;
    }
    
    if (totalDistance > 0) {
        QString distanceStr = formatDistance(totalDistance);
        painter.setPen(Qt::black);
        painter.drawText(QRect(rect.right() - 150, rect.bottom() - 30, 140, 20), 
                         Qt::AlignRight, "总长度: " + distanceStr);
    }
}

void ReportGenerator::renderDataTable(QPainter &painter, QRect rect, const QStringList &headers, 
                                    const QVector<QStringList> &rows)
{
    if (headers.isEmpty() || rows.isEmpty()) {
        return;
    }
    
    int colCount = headers.size();
    int rowCount = rows.size() + 1;
    
    int cellWidth = rect.width() / colCount;
    int cellHeight = qMax(40, qMin(60, rect.height() / rowCount));
    
    QFont headerFont = painter.font();
    headerFont.setPointSize(11);
    headerFont.setBold(true);
    painter.setFont(headerFont);
    
    painter.setPen(Qt::black);
    painter.setBrush(QColor(230, 230, 230));
    
    for (int col = 0; col < colCount; col++) {
        QRect cellRect(rect.left() + col * cellWidth, rect.top(), cellWidth, cellHeight);
        painter.fillRect(cellRect, painter.brush());
        painter.drawRect(cellRect);
        painter.drawText(cellRect, Qt::AlignCenter, headers[col]);
    }
    
    QFont contentFont = painter.font();
    contentFont.setPointSize(10);
    contentFont.setBold(false);
    painter.setFont(contentFont);
    
    painter.setBrush(Qt::white);
    
    for (int row = 0; row < rows.size(); row++) {
        const QStringList &rowData = rows[row];
        
        for (int col = 0; col < qMin(colCount, rowData.size()); col++) {
            QRect cellRect(rect.left() + col * cellWidth, 
                          rect.top() + (row + 1) * cellHeight, 
                          cellWidth, cellHeight);
            
            painter.fillRect(cellRect, painter.brush());
            painter.drawRect(cellRect);
            painter.drawText(cellRect, Qt::AlignCenter, rowData[col]);
        }
    }
}

QString ReportGenerator::formatCoordinate(double value, bool isLatitude) const
{
    int degrees = static_cast<int>(value);
    double minutes = (value - degrees) * 60.0;
    
    return QString("%1°%2'").arg(degrees).arg(minutes, 0, 'f', 4);
}

QString ReportGenerator::formatDuration(int seconds) const
{
    int hours = seconds / 3600;
    int minutes = (seconds % 3600) / 60;
    int secs = seconds % 60;
    
    if (hours > 0) {
        return QString("%1时%2分%3秒").arg(hours).arg(minutes, 2, 10, QChar('0')).arg(secs, 2, 10, QChar('0'));
    } else {
        return QString("%1分%2秒").arg(minutes).arg(secs, 2, 10, QChar('0'));
    }
}

QString ReportGenerator::formatDistance(double meters) const
{
    if (meters >= 1000.0) {
        return QString::number(meters / 1000.0, 'f', 2) + " 公里";
    } else {
        return QString::number(meters, 'f', 2) + " 米";
    }
} 