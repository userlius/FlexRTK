/*****************************************************************
* @file:      reportgenerator.h
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#ifndef REPORTGENERATOR_H
#define REPORTGENERATOR_H

#include <QString>
#include <QVector>
#include <QMap>
#include <QDateTime>
#include <QPainter>
#include <QPrinter>
#include <QPageSize>

class ResultStatistics;
class QStandardItemModel;

struct TrajectoryPoint {
    QDateTime datetime;
    double latitude;
    double longitude;
    double height;
    double vEast;
    double vNorth;
    double vUp;
    int quality;
    int satellites;
};

struct ReportConfig {
    QString projectName;
    QString companyName;
    QDateTime reportDate;
    QString outputFilePath;
    QString headerInfo;
    QString comments;
    bool includeTrackMap;
    bool includeQualityChart;
    bool includeSatelliteChart;
    bool includeHeightChart;
    bool includeSpeedChart;
    QString trackMapImagePath;
    
    ReportConfig() :
        projectName("公众号"),
        companyName("不知名的导航员"),
        reportDate(QDateTime::currentDateTime()),
        outputFilePath(""),
        headerInfo(""),
        comments(""),
        includeTrackMap(true),
        includeQualityChart(true),
        includeSatelliteChart(true),
        includeHeightChart(true),
        includeSpeedChart(true),
        trackMapImagePath("")
    {}
};

class ReportGenerator
{
public:
    ReportGenerator();
    
    void setDataSource(const QStandardItemModel *resultsModel, const ResultStatistics *statistics);
    
    void setConfig(const ReportConfig &config);
    
    bool generateReport(QString *errorMessage = nullptr);
    
private:
    const QStandardItemModel *m_resultsModel;
    const ResultStatistics *m_statistics;
    QVector<TrajectoryPoint> m_trajectoryPoints;
    ReportConfig m_config;
    
    void renderCoverPage(QPainter &painter, int &pageIndex);
    void renderSummaryPage(QPainter &painter, int &pageIndex);
    void renderStatisticsPage(QPainter &painter, int &pageIndex);
    void renderQualityDistribution(QPainter &painter, QRect rect);
    void renderSatelliteDistribution(QPainter &painter, QRect rect);
    void renderTrackMapPage(QPainter &painter, int &pageIndex);
    void renderHeightProfilePage(QPainter &painter, int &pageIndex);
    void renderSpeedProfilePage(QPainter &painter, int &pageIndex);
    
    void prepareTrajectoryData();
    void drawPageHeader(QPainter &painter, int pageIndex, const QString &title);
    void drawPageFooter(QPainter &painter, int pageIndex, int totalPages);
    void renderPieChart(QPainter &painter, QRect rect, const QMap<int, int> &data, 
                        const QMap<int, QColor> &colors, const QMap<int, QString> &labels, 
                        const QString &title);
    void renderLineChart(QPainter &painter, QRect rect, 
                       const QVector<double> &xValues, 
                       const QVector<double> &yValues,
                       const QString &title, 
                       const QString &xLabel, 
                       const QString &yLabel,
                       const QColor &lineColor);
    void renderScatterPlot(QPainter &painter, QRect rect, 
                           const QVector<double> &xValues, 
                           const QVector<double> &yValues,
                           const QVector<int> &categories,
                           const QMap<int, QColor> &categoryColors,
                           const QString &title, 
                           const QString &xLabel, 
                           const QString &yLabel);
    void renderTrackMap(QPainter &painter, QRect rect);
    void renderDataTable(QPainter &painter, QRect rect, const QStringList &headers, 
                        const QVector<QStringList> &rows);
    
    QString formatDuration(int seconds) const;
    QString formatDistance(double meters) const;
    QString formatCoordinate(double value, bool isLatitude) const;
};

#endif 
