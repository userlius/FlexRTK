/*****************************************************************
* @file:      mapwidget.cpp
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#include "mainwindow.h"
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPainterPath>
#include <QDebug>
#include <QLabel>
#include <cmath>


MapWidget::MapWidget(QWidget *parent)
    : QWidget(parent)
    , m_qualityMask(0x1F) 
    , m_centerLat(0.0)
    , m_centerLon(0.0)
    , m_scale(1.0)
    , m_isDragging(false)
{
    
    setMouseTracking(true);
    
    setFocusPolicy(Qt::StrongFocus);
    
    setAutoFillBackground(true);
    setPalette(QPalette(Qt::white));
}

void MapWidget::setTrackData(const QList<PositionPoint> &trackData)
{
    
    m_trackData = trackData;
    
    
    if (!m_trackData.isEmpty()) {
        m_centerLat = m_trackData.first().latitude;
        m_centerLon = m_trackData.first().longitude;
        
        
        if (m_trackData.size() > 10000) {
            
            computeTrackBounds();
        }
    } else {
        
        qDebug() << "轨迹数据为空，保持现有显示状态";
    }
    
    update(); 
}

void MapWidget::clearTrack()
{
    m_trackData.clear();
    update(); 
}

void MapWidget::setFilterMask(int qualityMask)
{
    
    if (qualityMask == 0) {
        qualityMask = 0x1F; 
    }
    
    if (m_qualityMask != qualityMask) {
        m_qualityMask = qualityMask;
        update(); 
    }
}

void MapWidget::fitToTrack()
{
    if (m_trackData.isEmpty()) {
        return;
    }
    
    
    double minLat = 90.0, maxLat = -90.0;
    double minLon = 180.0, maxLon = -180.0;
    
    bool hasVisiblePoints = false;
    
    for (const PositionPoint &point : m_trackData) {
        
        bool isVisible = false;
        
        if ((point.quality == 1 && (m_qualityMask & 0x01)) || 
            (point.quality == 2 && (m_qualityMask & 0x02)) || 
            (point.quality == 3 && (m_qualityMask & 0x04)) || 
            (point.quality == 4 && (m_qualityMask & 0x08)) || // RTD/差分定位
            (point.quality == 5 && (m_qualityMask & 0x10))) { 
            
            minLat = qMin(minLat, point.latitude);
            maxLat = qMax(maxLat, point.latitude);
            minLon = qMin(minLon, point.longitude);
            maxLon = qMax(maxLon, point.longitude);
            
            hasVisiblePoints = true;
        }
    }
    
    if (!hasVisiblePoints) {
        return;
    }
    
    
    m_centerLat = (minLat + maxLat) / 2.0;
    m_centerLon = (minLon + maxLon) / 2.0;
    
    
    double latRange = maxLat - minLat;
    double lonRange = maxLon - minLon;
    
    
    double widgetRatio = (double)width() / height();
    double dataRatio = lonRange / latRange;
    
    if (dataRatio > widgetRatio) {
        
        m_scale = width() / (lonRange * 111000.0) * 0.8;
    } else {
        
        m_scale = height() / (latRange * 111000.0) * 0.8;
    }
    
    update(); 
}

QImage MapWidget::takeScreenshot()
{
    QImage image(size(), QImage::Format_ARGB32);
    image.fill(Qt::white);
    
    QPainter painter(&image);
    render(&painter);
    
    return image;
}

void MapWidget::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    
    QLinearGradient backgroundGradient(0, 0, width(), height());
    backgroundGradient.setColorAt(0.0, QColor(240, 248, 255)); 
    backgroundGradient.setColorAt(1.0, QColor(220, 237, 250)); 
    painter.fillRect(rect(), backgroundGradient);
    
    
    drawGrid(painter);
    
    
    drawTrack(painter);
    
    
    drawLegend(painter);
    
    
    if (!m_isDragging && m_lastMousePos.x() > 0) {
        drawCoordinateIndicator(painter, m_lastMousePos);
    }
}

void MapWidget::wheelEvent(QWheelEvent *event)
{
    
    double scaleFactor = event->angleDelta().y() > 0 ? 1.2 : 1.0 / 1.2;
    
    
    m_scale *= scaleFactor;
    
    
    m_scale = qMax(m_scale, 0.1);
    m_scale = qMin(m_scale, 100000.0);
    
    update();
}

void MapWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_isDragging = true;
        m_dragStartPos = event->pos();
        setCursor(Qt::ClosedHandCursor);
    }
}

void MapWidget::mouseMoveEvent(QMouseEvent *event)
{
    m_lastMousePos = event->pos();
    
    if (m_isDragging) {
        QPoint delta = event->pos() - m_dragStartPos;
        
        
        
        double latDelta = delta.y() / (m_scale * 111000.0);
        double lonDelta = -delta.x() / (m_scale * 111000.0 * cos(m_centerLat * M_PI / 180.0));
        
        
        m_centerLat += latDelta;
        m_centerLon += lonDelta;
        
        m_dragStartPos = event->pos();
        update();
    } else {
        
        update();
    }
}

void MapWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_isDragging = false;
        setCursor(Qt::ArrowCursor);
    }
}

QColor MapWidget::getColorForQuality(int quality) const
{
    
    switch (quality) {
        case 1:  return QColor(0, 176, 80);   
        case 2:  return QColor(255, 192, 0);  
        case 3:  return QColor(255, 0, 255);  
        case 4:  return QColor(0, 112, 192);  // RTD/差分定位 - 蓝色（原浮点解颜色）
        case 5:  return QColor(237, 28, 36);  
        default: return QColor(128, 128, 128); 
    }
}

QPointF MapWidget::geoToScreen(double lat, double lon) const
{
    
    double metersPerDegLat = 111000.0; 
    double metersPerDegLon = 111000.0 * cos(m_centerLat * M_PI / 180.0); 
    
    double pixelsPerMeter = m_scale;
    
    double x = width() / 2.0 + (lon - m_centerLon) * metersPerDegLon * pixelsPerMeter;
    double y = height() / 2.0 - (lat - m_centerLat) * metersPerDegLat * pixelsPerMeter;
    
    return QPointF(x, y);
}

void MapWidget::drawTrack(QPainter &painter)
{
    if (m_trackData.isEmpty()) {
        
        painter.setPen(Qt::gray);
        painter.drawText(rect(), Qt::AlignCenter, "没有轨迹数据");
        return;
    }
    
    painter.save();
    
    
    QPainterPath continuousPath;
    QList<QPointF> allVisiblePoints;
    QList<int> pointQualities;
    QList<QPair<double, double>> geoPoints; 
    
    
    bool isFirstPoint = true;
    
    for (int i = 0; i < m_trackData.size(); i++) {
        const PositionPoint &point = m_trackData[i];
        
        
        if ((point.quality == 1 && (m_qualityMask & 0x01)) || 
            (point.quality == 2 && (m_qualityMask & 0x02)) || 
            (point.quality == 3 && (m_qualityMask & 0x04)) || 
            (point.quality == 4 && (m_qualityMask & 0x08)) || // RTD/差分定位
            (point.quality == 5 && (m_qualityMask & 0x10))) { 
            
            QPointF screenPos = geoToScreen(point.latitude, point.longitude);
            allVisiblePoints.append(screenPos);
            pointQualities.append(point.quality);
            geoPoints.append(qMakePair(point.longitude, point.latitude));
            
            if (isFirstPoint) {
                continuousPath.moveTo(screenPos);
                isFirstPoint = false;
            } else {
                continuousPath.lineTo(screenPos);
            }
        }
    }
    
    
    if (allVisiblePoints.isEmpty()) {
        painter.restore();
        return;
    }
    
    
    for (int i = 1; i < allVisiblePoints.size(); i++) {
        QColor lineColor = getColorForQuality(pointQualities[i-1]);
        QPen pen(lineColor);
        pen.setWidth(2);
        painter.setPen(pen);
        
        
        QPointF p1 = allVisiblePoints[i-1];
        QPointF p2 = allVisiblePoints[i];
        painter.drawLine(p1, p2);
    }
    
    
    for (int i = 0; i < allVisiblePoints.size(); i++) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(getColorForQuality(pointQualities[i]));
        painter.drawEllipse(allVisiblePoints[i], 3, 3);
    }
    
    
    
    double totalDistanceMeters = 0.0;
    for (int i = 1; i < geoPoints.size(); i++) {
        double lon1 = geoPoints[i-1].first;
        double lat1 = geoPoints[i-1].second;
        double lon2 = geoPoints[i].first;
        double lat2 = geoPoints[i].second;
        
        
        double dlat = (lat2 - lat1) * M_PI / 180.0;
        double dlon = (lon2 - lon1) * M_PI / 180.0;
        double a = sin(dlat/2) * sin(dlat/2) + 
                  cos(lat1 * M_PI / 180.0) * cos(lat2 * M_PI / 180.0) * 
                  sin(dlon/2) * sin(dlon/2);
        double c = 2 * atan2(sqrt(a), sqrt(1-a));
        double distance = 6371000.0 * c; 
        
        totalDistanceMeters += distance;
    }
    
    
    
    double minArrowSpacing = 10.0;  
    double maxArrowSpacing = 100.0; 
    
    
    int targetArrowCount = 36; 
    double arrowSpacingMeters = totalDistanceMeters / targetArrowCount;
    
    
    arrowSpacingMeters = qMax(minArrowSpacing, qMin(maxArrowSpacing, arrowSpacingMeters));
    
    
    double startArrowDistance = qMin(arrowSpacingMeters * 0.3, 50.0); 
    double endArrowDistance = totalDistanceMeters - qMin(arrowSpacingMeters * 0.3, 50.0); 
    
    
    double currentDistanceMeters = 0.0;
    double nextArrowAtMeters = startArrowDistance; 
    
    
    struct ArrowInfo {
        QPointF from;
        QPointF to;
        QColor color;
    };
    QList<ArrowInfo> arrowsToDraw;
    
    
    for (int i = 1; i < geoPoints.size(); i++) {
        double lon1 = geoPoints[i-1].first;
        double lat1 = geoPoints[i-1].second;
        double lon2 = geoPoints[i].first;
        double lat2 = geoPoints[i].second;
        
        
        double dlat = (lat2 - lat1) * M_PI / 180.0;
        double dlon = (lon2 - lon1) * M_PI / 180.0;
        double a = sin(dlat/2) * sin(dlat/2) + 
                  cos(lat1 * M_PI / 180.0) * cos(lat2 * M_PI / 180.0) * 
                  sin(dlon/2) * sin(dlon/2);
        double c = 2 * atan2(sqrt(a), sqrt(1-a));
        double segmentDistance = 6371000.0 * c;
        
        
        double segmentStartDist = currentDistanceMeters;
        double segmentEndDist = currentDistanceMeters + segmentDistance;
        
        
        while (nextArrowAtMeters >= segmentStartDist && nextArrowAtMeters <= segmentEndDist) {
            
            double ratio = (nextArrowAtMeters - segmentStartDist) / segmentDistance;
            
            
            
            double arrowLon = lon1 + (lon2 - lon1) * ratio;
            double arrowLat = lat1 + (lat2 - lat1) * ratio;
            
            
            double lookAheadRatio = qMin(1.0, ratio + 0.1); 
            double nextLon = lon1 + (lon2 - lon1) * lookAheadRatio;
            double nextLat = lat1 + (lat2 - lat1) * lookAheadRatio;
            
            
            QPointF arrowPos = geoToScreen(arrowLat, arrowLon);
            QPointF nextPos = geoToScreen(nextLat, nextLon);
            
            
            QPointF from = arrowPos;
            QPointF to = nextPos;
            
            
            ArrowInfo arrow;
            arrow.from = from;
            arrow.to = to;
            arrow.color = getColorForQuality(pointQualities[i]);
            arrowsToDraw.append(arrow);
            
            
            nextArrowAtMeters += arrowSpacingMeters;
        }
        
        currentDistanceMeters += segmentDistance;
    }
    
    
    int minRequiredArrows = 4; 
    
    
    if (arrowsToDraw.size() < minRequiredArrows && allVisiblePoints.size() > 3) {
        
        arrowsToDraw.clear();
        
        
        int pointCount = allVisiblePoints.size();
        int step = qMax(1, pointCount / (minRequiredArrows + 1));
        
        // 分布在四个关键位置：轨迹起始、1/3处、2/3处和接近终点
        QList<int> keyPositions = {
            qMin(step, pointCount-2),
            qMin(pointCount/3, pointCount-2),
            qMin(pointCount*2/3, pointCount-2),
            qMax(1, pointCount-step)
        };
        
        for (int pos : keyPositions) {
            if (pos > 0 && pos < pointCount-1) {
                
                ArrowInfo arrow;
                arrow.from = allVisiblePoints[pos];
                arrow.to = allVisiblePoints[pos+1]; 
                arrow.color = getColorForQuality(pointQualities[pos]);
                arrowsToDraw.append(arrow);
            }
        }
    }
    
    
    for (const ArrowInfo &arrow : arrowsToDraw) {
        drawArrow(painter, arrow.from, arrow.to, arrow.color);
    }
    
    
    if (!allVisiblePoints.isEmpty()) {
        
        QPointF startPoint = allVisiblePoints.first();
        QColor startColor = QColor(0, 180, 0); 
        
        
        painter.setPen(QPen(Qt::black, 2));
        painter.setBrush(startColor);
        
        
        painter.drawLine(startPoint, QPointF(startPoint.x(), startPoint.y() - 24));
        
        
        QPolygonF startFlag;
        startFlag << QPointF(startPoint.x(), startPoint.y() - 24)
                 << QPointF(startPoint.x() + 16, startPoint.y() - 18)
                 << QPointF(startPoint.x(), startPoint.y() - 12);
        painter.drawPolygon(startFlag);
        
        
        painter.setPen(Qt::black);
        QFont font = painter.font();
        font.setBold(true);
        painter.setFont(font);
        QRectF startTextRect(startPoint.x() - 30, startPoint.y() - 40, 60, 20);
        painter.drawText(startTextRect, Qt::AlignCenter, "起点");
        
        
        QPointF endPoint = allVisiblePoints.last();
        QColor endColor = QColor(220, 0, 0); 
        
        
        painter.setPen(QPen(Qt::black, 2));
        painter.setBrush(endColor);
        painter.drawEllipse(endPoint, 8, 8);
        painter.setBrush(Qt::white);
        painter.drawEllipse(endPoint, 5, 5);
        painter.setBrush(endColor);
        painter.drawEllipse(endPoint, 2, 2);
        
        
        QRectF endTextRect(endPoint.x() - 30, endPoint.y() - 40, 60, 20);
        painter.drawText(endTextRect, Qt::AlignCenter, "终点");
    }
    
    painter.restore();
}


void MapWidget::drawArrow(QPainter &painter, const QPointF &from, const QPointF &to, const QColor &color)
{
    QPointF dir = to - from;
    qreal length = sqrt(dir.x() * dir.x() + dir.y() * dir.y());
        
    
    if (length < 0.001) return;
            
    
    dir = dir / length;
    
    
    qreal baseSize = 10.0; 
    
    qreal scaleFactor = qMin(1.2, qMax(0.8, 0.5 + 0.5 / qSqrt(m_scale)));
    qreal arrowSize = baseSize * scaleFactor;
    
    
    
    QPointF perpendicular(-dir.y(), dir.x());
    
    
    qreal offsetDistance = arrowSize * 1.2; 
    
    
    QPointF arrowBasePos = to + perpendicular * offsetDistance;
    
    
    QPointF arrowTip = arrowBasePos + dir * (arrowSize * 0.5);
    
    
    qreal wingLength = arrowSize * 0.99; 
    qreal wingWidth = arrowSize * 0.45;  
    
    
    QPointF arrowP1 = arrowTip - dir * wingLength + perpendicular * wingWidth;
    QPointF arrowP2 = arrowTip - dir * wingLength - perpendicular * wingWidth;
    
    
    QColor arrowColor = color;
    
    int h, s, l, a;
    arrowColor.getHsl(&h, &s, &l, &a);
    arrowColor.setHsl(h, qMin(255, (int)(s * 1.2)), qMin(255, l + 15), a);
    
    
    painter.setPen(QPen(QColor(0, 0, 0, 200), 1.0));
    painter.setBrush(arrowColor);
    
    QPolygonF arrowOutline;
    arrowOutline << arrowTip << arrowP1 << arrowP2;
    painter.drawPolygon(arrowOutline);
}


QPointF MapWidget::screenToGeo(int x, int y) const
{
    double metersPerDegLat = 111000.0; 
    double metersPerDegLon = 111000.0 * cos(m_centerLat * M_PI / 180.0); 
    
    double pixelsPerMeter = m_scale;
    
    double lon = m_centerLon + (x - width() / 2.0) / (metersPerDegLon * pixelsPerMeter);
    double lat = m_centerLat - (y - height() / 2.0) / (metersPerDegLat * pixelsPerMeter);
    
    return QPointF(lon, lat);
}

void MapWidget::drawGrid(QPainter &painter)
{
    
    double gridSizeMeters = 1000.0; 
    double pixelsPerMeter = m_scale;
    
    
    if (pixelsPerMeter * gridSizeMeters < 50) {
        gridSizeMeters = 10000.0; 
    }
    if (pixelsPerMeter * gridSizeMeters < 50) {
        gridSizeMeters = 100000.0; 
    }
    if (pixelsPerMeter * gridSizeMeters > 200) {
        gridSizeMeters = 100.0; 
    }
    if (pixelsPerMeter * gridSizeMeters > 200) {
        gridSizeMeters = 10.0; 
    }
    
    
    QPointF center = geoToScreen(m_centerLat, m_centerLon);
    
    
    int gridPixelSize = gridSizeMeters * pixelsPerMeter;
    int numLinesX = width() / gridPixelSize + 2;
    int numLinesY = height() / gridPixelSize + 2;
    
    
    int startX = center.x() - (numLinesX / 2) * gridPixelSize;
    int startY = center.y() - (numLinesY / 2) * gridPixelSize;
    
    
    painter.save();
    painter.setPen(QPen(QColor(180, 180, 220, 100), 1, Qt::DotLine));
    
    
    for (int i = 0; i < numLinesY; ++i) {
        int y = startY + i * gridPixelSize;
        painter.drawLine(0, y, width(), y);
    }
    
    
    for (int i = 0; i < numLinesX; ++i) {
        int x = startX + i * gridPixelSize;
        painter.drawLine(x, 0, x, height());
    }
    
    
    int scaleBarWidth = 100;
    double scaleBarMeters = scaleBarWidth / pixelsPerMeter;
    
    
    double roundedScale;
    if (scaleBarMeters < 1) {
        roundedScale = round(scaleBarMeters * 100) / 100;
    } else if (scaleBarMeters < 10) {
        roundedScale = round(scaleBarMeters * 10) / 10;
    } else if (scaleBarMeters < 100) {
        roundedScale = round(scaleBarMeters);
    } else if (scaleBarMeters < 1000) {
        roundedScale = round(scaleBarMeters / 10) * 10;
    } else {
        roundedScale = round(scaleBarMeters / 100) * 100;
    }
    
    
    scaleBarWidth = roundedScale * pixelsPerMeter;
    
    
    int margin = 20;
    QRect scaleBarRect(width() - scaleBarWidth - margin - 20, 
                      height() - margin - 40, 
                      scaleBarWidth + 40, 35);
    
    
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, 180));
    painter.drawRoundedRect(scaleBarRect, 8, 8);
    
    
    painter.setPen(QPen(QColor(60, 60, 100), 2));
    int barY = height() - margin - 15;
    painter.drawLine(width() - scaleBarWidth - margin - 10, barY, 
                    width() - margin - 10, barY);
    
    
    painter.drawLine(width() - scaleBarWidth - margin - 10, barY - 5, 
                    width() - scaleBarWidth - margin - 10, barY + 5);
    painter.drawLine(width() - margin - 10, barY - 5, 
                    width() - margin - 10, barY + 5);
    
    
    QString scaleText;
    if (roundedScale < 1000) {
        scaleText = QString("%1 米").arg(roundedScale);
    } else {
        scaleText = QString("%1 公里").arg(roundedScale / 1000);
    }
    
    painter.setPen(QColor(40, 40, 80));
    QFont scaleFont = painter.font();
    scaleFont.setBold(true);
    painter.setFont(scaleFont);
    painter.drawText(scaleBarRect, Qt::AlignCenter, scaleText);
    
    painter.restore();
}

void MapWidget::drawLegend(QPainter &painter)
{
    painter.save();
    
    
    QRect legendRect(10, 10, 75, 60);
    
    
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, 200));
    painter.drawRoundedRect(legendRect, 8, 8);
    
    
    painter.setPen(QPen(QColor(100, 100, 100, 120), 1));
    painter.drawRoundedRect(legendRect, 8, 8);
    
    
    QFont smallFont = painter.font();
    smallFont.setPointSize(smallFont.pointSize() * 0.85);
    painter.setFont(smallFont);
    
    
    painter.setPen(QColor(60, 60, 100));
    smallFont.setBold(true);
    painter.setFont(smallFont);
    painter.drawText(QRect(10, 10, 75, 10), Qt::AlignCenter, "轨迹图例");
    
    
    smallFont.setBold(false);
    painter.setFont(smallFont);
    
    
    int y = 22;
    int spacing = 8;
    int boxSize = 7;
    
    
    bool showAllTypes = m_trackData.isEmpty() || m_qualityMask == 0;
    
    
    if (showAllTypes || (m_qualityMask & 0x01)) {
        painter.setBrush(getColorForQuality(1));
        painter.setPen(Qt::NoPen);
        painter.drawRect(15, y, boxSize, boxSize);
        painter.setPen(QColor(60, 60, 100));
        painter.drawText(25, y + 7, "固定解");
        y += spacing;
    }
    
    
    if (showAllTypes || (m_qualityMask & 0x02)) {
        painter.setBrush(getColorForQuality(2));
        painter.setPen(Qt::NoPen);
        painter.drawRect(15, y, boxSize, boxSize);
        painter.setPen(QColor(60, 60, 100));
        painter.drawText(25, y + 7, "浮点解");
        y += spacing;
    }
    
    
    if (showAllTypes || (m_qualityMask & 0x04)) {
        painter.setBrush(getColorForQuality(3));
        painter.setPen(Qt::NoPen);
        painter.drawRect(15, y, boxSize, boxSize);
        painter.setPen(QColor(60, 60, 100));
        painter.drawText(25, y + 7, "SBAS");
        y += spacing;
    }
    
    // RTD/差分定位
    if (showAllTypes || (m_qualityMask & 0x08)) {
        painter.setBrush(getColorForQuality(4));
        painter.setPen(Qt::NoPen);
        painter.drawRect(15, y, boxSize, boxSize);
        painter.setPen(QColor(60, 60, 100));
        painter.drawText(25, y + 7, "RTD");
        y += spacing;
    }
    
    
    if (showAllTypes || (m_qualityMask & 0x10)) {
        painter.setBrush(getColorForQuality(5));
        painter.setPen(Qt::NoPen);
        painter.drawRect(15, y, boxSize, boxSize);
        painter.setPen(QColor(60, 60, 100));
        painter.drawText(25, y + 7, "单点");
        y += spacing;
    }
    
    painter.restore();
}


void MapWidget::computeTrackBounds()
{
    if (m_trackData.isEmpty()) {
        return;
    }
    
    m_minLat = 90.0;
    m_maxLat = -90.0;
    m_minLon = 180.0;
    m_maxLon = -180.0;
    
    for (const PositionPoint &point : m_trackData) {
        m_minLat = qMin(m_minLat, point.latitude);
        m_maxLat = qMax(m_maxLat, point.latitude);
        m_minLon = qMin(m_minLon, point.longitude);
        m_maxLon = qMax(m_maxLon, point.longitude);
    }
    
    
    m_centerLat = (m_minLat + m_maxLat) / 2.0;
    m_centerLon = (m_minLon + m_maxLon) / 2.0;
}


void MapWidget::drawCoordinateIndicator(QPainter &painter, const QPoint &pos)
{
    QPointF geoPos = screenToGeo(pos.x(), pos.y());
    
    QString coordText = QString("经度: %1° 纬度: %2°")
                        .arg(geoPos.x(), 0, 'f', 6)
                        .arg(geoPos.y(), 0, 'f', 6);
    
    
    QFontMetrics fm = painter.fontMetrics();
    int textWidth = fm.horizontalAdvance(coordText);
    int textHeight = fm.height();
    
    QRect textRect(10, height() - textHeight - 10, textWidth + 20, textHeight + 10);
    
    
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(40, 40, 40, 180));
    painter.drawRoundedRect(textRect, 5, 5);
    
    
    painter.setPen(Qt::white);
    painter.drawText(textRect, Qt::AlignCenter, coordText);
} 
