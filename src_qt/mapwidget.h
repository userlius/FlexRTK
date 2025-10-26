/*****************************************************************
* @file:      mapwidget.h
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#ifndef MAPWIDGET_H
#define MAPWIDGET_H

#include <QWidget>
#include <QDateTime>
#include <QList>
#include <QMap>
#include "mainwindow.h"

class QPainter;
class QMouseEvent;
class QWheelEvent;
class QPainterPath;

struct PositionPoint;

class MapWidget : public QWidget
{
    Q_OBJECT
    
public:
    explicit MapWidget(QWidget *parent = nullptr);
    
    void setTrackData(const QList<PositionPoint> &trackData);
    
    void clearTrack();
    
    void setFilterMask(int qualityMask);
    
    void fitToTrack();
    
    QImage takeScreenshot();
    
protected:
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    
private:
    QColor getColorForQuality(int quality) const;
    
    QPointF geoToScreen(double lat, double lon) const;
    
    QPointF screenToGeo(int x, int y) const;
    
    void drawTrack(QPainter &painter);
    void drawGrid(QPainter &painter);
    void drawLegend(QPainter &painter);
    void drawCoordinateIndicator(QPainter &painter, const QPoint &pos);
    
    void computeTrackBounds();
    
    void drawArrow(QPainter &painter, const QPointF &from, const QPointF &to, const QColor &color);
    
    QList<PositionPoint> m_trackData;
    
    int m_qualityMask;
    
    double m_centerLat;
    double m_centerLon;
    double m_scale;
    
    double m_minLat = 90.0;
    double m_maxLat = -90.0;
    double m_minLon = 180.0;
    double m_maxLon = -180.0;
    
    bool m_isDragging;
    QPoint m_lastMousePos;
    QPoint m_dragStartPos;
};

#endif 