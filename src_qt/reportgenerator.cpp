/*****************************************************************
* @file:      reportgenerator.cpp
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/

#include "reportgenerator.h"
#include "resultstatistics.h"

#include <QStandardItemModel>
#include <QPdfWriter>
#include <QPrinter>
#include <QPainter>
#include <QFontMetrics>
#include <QFont>
#include <QDateTime>
#include <QPainterPath>
#include <QApplication>
#include <QDir>
#include <QDebug>
#include <QImage>
#include <QList>
#include <QPointF>
#include <QRectF>
#include <QFileInfo>
#include <QtMath>
#include <QTextDocument>
#include <QTextCursor>
#include <QTextTable>
#include <QPageLayout>

ReportGenerator::ReportGenerator()
    : m_resultsModel(nullptr), m_statistics(nullptr)
{
}

void ReportGenerator::setDataSource(const QStandardItemModel *resultsModel, const ResultStatistics *statistics)
{
    m_resultsModel = resultsModel;
    m_statistics = statistics;
    prepareTrajectoryData();
}

void ReportGenerator::setConfig(const ReportConfig &config)
{
    m_config = config;
}

void ReportGenerator::prepareTrajectoryData()
{
    m_trajectoryPoints.clear();
    
    if (!m_resultsModel || m_resultsModel->rowCount() == 0) {
        return;
    }
    
    for (int row = 0; row < m_resultsModel->rowCount(); ++row) {
        QString dateStr = m_resultsModel->data(m_resultsModel->index(row, 0)).toString();
        QString timeStr = m_resultsModel->data(m_resultsModel->index(row, 1)).toString();
        double latitude = m_resultsModel->data(m_resultsModel->index(row, 2)).toDouble();
        double longitude = m_resultsModel->data(m_resultsModel->index(row, 3)).toDouble();
        double height = m_resultsModel->data(m_resultsModel->index(row, 4)).toDouble();
        double vEast = m_resultsModel->data(m_resultsModel->index(row, 7)).toDouble();
        double vNorth = m_resultsModel->data(m_resultsModel->index(row, 8)).toDouble();
        double vUp = m_resultsModel->data(m_resultsModel->index(row, 9)).toDouble();
        int quality = m_resultsModel->data(m_resultsModel->index(row, 10)).toInt();
        int satellites = m_resultsModel->data(m_resultsModel->index(row, 11)).toInt();
        
        QDateTime datetime = QDateTime::fromString(dateStr + " " + timeStr, "yyyy/MM/dd HH:mm:ss.zz");
        
        TrajectoryPoint point;
        point.datetime = datetime;
        point.latitude = latitude;
        point.longitude = longitude;
        point.height = height;
        point.vEast = vEast;
        point.vNorth = vNorth;
        point.vUp = vUp;
        point.quality = quality;
        point.satellites = satellites;
        
        m_trajectoryPoints.append(point);
    }
}

bool ReportGenerator::generateReport(QString *errorMessage)
{
    if (!m_resultsModel || !m_statistics || m_trajectoryPoints.isEmpty()) {
        if (errorMessage) {
            *errorMessage = "没有可用的数据来生成报告。";
        }
        return false;
    }
    
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(m_config.outputFilePath);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageOrientation(QPageLayout::Portrait);
    
    printer.setPageMargins(QMarginsF(30, 40, 30, 40), QPageLayout::Millimeter);
    
    printer.setResolution(300);
    
    QPainter painter;
    if (!painter.begin(&printer)) {
        if (errorMessage) {
            *errorMessage = "无法创建PDF文件：" + m_config.outputFilePath;
        }
        return false;
    }
    
    int pageIndex = 1;
    int totalPages = 5;
    
    if (m_config.includeHeightChart) totalPages++;
    if (m_config.includeSpeedChart) totalPages++;
    if (m_config.includeTrackMap) totalPages++;
    
    renderCoverPage(painter, pageIndex);
    
    if (pageIndex < totalPages) {
        printer.newPage();
    }
    
    renderSummaryPage(painter, pageIndex);
    
    if (pageIndex < totalPages) {
        printer.newPage();
    }
    
    renderStatisticsPage(painter, pageIndex);
    
    if (m_config.includeTrackMap) {
        if (pageIndex < totalPages) {
            printer.newPage();
        }
        renderTrackMapPage(painter, pageIndex);
    }
    
    if (m_config.includeHeightChart) {
        if (pageIndex < totalPages) {
            printer.newPage();
        }
        renderHeightProfilePage(painter, pageIndex);
    }
    
    if (m_config.includeSpeedChart) {
        if (pageIndex < totalPages) {
            printer.newPage();
        }
        renderSpeedProfilePage(painter, pageIndex);
    }
    
    painter.end();
    
    return true;
}

void ReportGenerator::renderCoverPage(QPainter &painter, int &pageIndex)
{
    QRect pageRect = painter.viewport();
    painter.fillRect(pageRect, Qt::white);
    
    painter.setPen(QPen(Qt::black, 2));
    painter.drawLine(QPoint(pageRect.left(), pageRect.top() + pageRect.height()/20), 
                    QPoint(pageRect.right(), pageRect.top() + pageRect.height()/20));
    painter.drawLine(QPoint(pageRect.left(), pageRect.bottom() - pageRect.height()/20), 
                    QPoint(pageRect.right(), pageRect.bottom() - pageRect.height()/20));
    
    int centerY = pageRect.top() + pageRect.height() / 2;
    int titleSpacing = pageRect.height() / 10;
    
    QFont titleFont = painter.font();
    titleFont.setPointSize(24);
    titleFont.setBold(true);
    painter.setFont(titleFont);
    
    QRect titleRect = QRect(pageRect.left() + 50, centerY - 3 * titleSpacing, 
                           pageRect.width() - 100, titleSpacing);
    painter.drawText(titleRect, Qt::AlignCenter, m_config.companyName);
    
    QFont reportTitleFont = painter.font();
    reportTitleFont.setPointSize(28);
    reportTitleFont.setBold(true);
    painter.setFont(reportTitleFont);
    
    QRect reportTitleRect = QRect(pageRect.left() + 50, centerY - titleSpacing, 
                                 pageRect.width() - 100, titleSpacing);
    painter.drawText(reportTitleRect, Qt::AlignCenter, "RTK精密定位处理报告");
    
    QFont projectFont = painter.font();
    projectFont.setPointSize(20);
    projectFont.setBold(false);
    painter.setFont(projectFont);
    
    QRect projectRect = QRect(pageRect.left() + 50, centerY + titleSpacing, 
                             pageRect.width() - 100, titleSpacing);
    painter.drawText(projectRect, Qt::AlignCenter, "项目名称：" + m_config.projectName);
    
    QFont dateFont = painter.font();
    dateFont.setPointSize(14);
    painter.setFont(dateFont);
    
    QRect dateRect = QRect(pageRect.left() + 50, pageRect.bottom() - 2 * titleSpacing, 
                          pageRect.width() - 100, titleSpacing / 2);
    painter.drawText(dateRect, Qt::AlignCenter, 
                    "报告生成日期：" + m_config.reportDate.toString("yyyy年MM月dd日"));
    
    pageIndex++;
}

void ReportGenerator::drawPageHeader(QPainter &painter, int pageIndex, const QString &title)
{
    QRect pageRect = painter.viewport();
    int headerHeight = pageRect.height() / 12;
    
    QRect headerRect = QRect(pageRect.left(), pageRect.top(), pageRect.width(), headerHeight);
    painter.fillRect(headerRect, QColor(240, 240, 240));
    painter.setPen(QPen(Qt::gray, 1));
    painter.drawRect(headerRect);
    
    QFont titleFont = painter.font();
    titleFont.setPointSize(14);
    titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.setPen(Qt::black);
    
    QRect titleRect = QRect(headerRect.left() + 20, headerRect.top(), 
                          headerRect.width() - 40, headerRect.height());
    painter.drawText(titleRect, Qt::AlignVCenter | Qt::AlignLeft, title);
    
    QFont pageFont = painter.font();
    pageFont.setPointSize(10);
    painter.setFont(pageFont);
    
    QString pageText = QString("第 %1 页").arg(pageIndex);
    QRect pageRect1 = QRect(headerRect.left(), headerRect.top(), 
                          headerRect.width() - 20, headerRect.height() / 2);
    painter.drawText(pageRect1, Qt::AlignVCenter | Qt::AlignRight, pageText);
    
    QString dateText = QDateTime::currentDateTime().toString("yyyy-MM-dd");
    QRect dateRect = QRect(headerRect.left(), headerRect.top() + headerRect.height() / 2, 
                          headerRect.width() - 20, headerRect.height() / 2);
    painter.drawText(dateRect, Qt::AlignVCenter | Qt::AlignRight, dateText);
}

void ReportGenerator::drawPageFooter(QPainter &painter, int pageIndex, int totalPages)
{
    QRect pageRect = painter.viewport();
    int footerHeight = pageRect.height() / 15;
    
    painter.setPen(QPen(Qt::gray, 1));
    painter.drawLine(pageRect.left(), pageRect.bottom() - footerHeight, 
                    pageRect.right(), pageRect.bottom() - footerHeight);
    
    QFont footerFont = painter.font();
    footerFont.setPointSize(9);
    painter.setFont(footerFont);
    
    QRect companyRect = QRect(pageRect.left() + 10, pageRect.bottom() - footerHeight, 
                             pageRect.width() - 20, footerHeight);
    painter.drawText(companyRect, Qt::AlignVCenter | Qt::AlignLeft, m_config.companyName);
    
    QString pageText = QString("%1 / %2").arg(pageIndex).arg(totalPages);
    QRect pageNumRect = QRect(pageRect.left() + 10, pageRect.bottom() - footerHeight, 
                             pageRect.width() - 20, footerHeight);
    painter.drawText(pageNumRect, Qt::AlignVCenter | Qt::AlignRight, pageText);
}

void ReportGenerator::renderSummaryPage(QPainter &painter, int &pageIndex)
{
    QRect pageRect = painter.viewport();
    
    drawPageHeader(painter, pageIndex, "RTK处理结果摘要");
    
    int headerHeight = pageRect.height() / 12;
    int footerHeight = pageRect.height() / 15;
    int contentHeight = pageRect.height() - headerHeight - footerHeight;
    
    int leftMargin = pageRect.width() / 15;
    int rightMargin = leftMargin;
    
    double totalParts = 9.0;
    int sectionHeight = static_cast<int>(contentHeight / totalParts);
    int sectionSpacing = sectionHeight / 2;
    
    int startY = headerHeight + sectionSpacing;
    int lineHeight = sectionHeight / 4;
    
    QFont sectionFont = painter.font();
    sectionFont.setPointSize(14);
    sectionFont.setBold(true);
    painter.setFont(sectionFont);
    painter.setPen(Qt::black);
    
    painter.drawText(QRect(leftMargin, startY, pageRect.width() - leftMargin - rightMargin, lineHeight), 
                    Qt::AlignLeft, "1. 基本信息");
    
    QFont contentFont = painter.font();
    contentFont.setPointSize(11);
    contentFont.setBold(false);
    painter.setFont(contentFont);
    
    startY += lineHeight + 10;
    
    QStringList basicInfo;
    basicInfo << QString("项目名称: %1").arg(m_config.projectName)
             << QString("数据点数: %1").arg(m_statistics->getTotalPoints())
             << QString("开始时间: %1").arg(m_trajectoryPoints.isEmpty() ? "未知" : m_trajectoryPoints.first().datetime.toString("yyyy-MM-dd HH:mm:ss"))
             << QString("结束时间: %1").arg(m_trajectoryPoints.isEmpty() ? "未知" : m_trajectoryPoints.last().datetime.toString("yyyy-MM-dd HH:mm:ss"))
             << QString("处理模式: %1").arg(m_statistics->getMotionStateString());
    
    for (int i = 0; i < basicInfo.size(); i++) {
        painter.drawText(QRect(leftMargin + 20, startY + i * lineHeight, 
                              pageRect.width() - leftMargin - rightMargin - 20, lineHeight), 
                        Qt::AlignLeft, basicInfo[i]);
    }
    
    startY += basicInfo.size() * lineHeight + sectionSpacing * 1.5;
    
    painter.setFont(sectionFont);
    painter.drawText(QRect(leftMargin, startY, pageRect.width() - leftMargin - rightMargin, lineHeight), 
                    Qt::AlignLeft, "2. 统计摘要");
    
    startY += lineHeight + 10;
    painter.setFont(contentFont);
    
    int totalPoints = m_statistics->getTotalPoints();
    int fixedPoints = m_statistics->getPointsByQuality(4);
    int floatPoints = m_statistics->getPointsByQuality(3);
    int singlePoints = m_statistics->getPointsByQuality(1);
    double fixedRate = m_statistics->getFixedRate();
    double floatRate = m_statistics->getFloatRate();
    double singleRate = m_statistics->getSingleRate();
    double meanHeight = m_statistics->getMeanHeight();
    double stdDevHeight = m_statistics->getStdDevHeight();
    double meanSpeed = m_statistics->getMeanSpeed();
    double maxSpeed = m_statistics->getMaxSpeed();
    double verticalSpeed = m_statistics->getVerticalSpeed();
    
    QString fixedRateStr = QString::number(fixedRate, 'f', 1);
    QString floatRateStr = QString::number(floatRate, 'f', 1);
    QString singleRateStr = QString::number(singleRate, 'f', 1);
    QString meanHeightStr = QString::number(meanHeight, 'f', 2);
    QString stdDevHeightStr = QString::number(stdDevHeight, 'f', 2);
    QString meanSpeedStr = QString::number(meanSpeed, 'f', 2);
    QString maxSpeedStr = QString::number(maxSpeed, 'f', 2);
    QString verticalSpeedStr = QString::number(verticalSpeed, 'f', 2);
    
    QStringList statsSummary;
    statsSummary << QString("定位点总数: %1").arg(totalPoints)
                << QString("固定解点数: %1 (%2%)").arg(fixedPoints).arg(fixedRateStr)
                << QString("浮点解点数: %1 (%2%)").arg(floatPoints).arg(floatRateStr)
                << QString("单点定位点数: %1 (%2%)").arg(singlePoints).arg(singleRateStr)
                << QString("平均高程: %1 米").arg(meanHeightStr)
                << QString("高程标准差: %1 米").arg(stdDevHeightStr)
                << QString("平均速度: %1 米/秒").arg(meanSpeedStr)
                << QString("最大速度: %1 米/秒").arg(maxSpeedStr)
                << QString("平均垂直速度: %1 米/秒").arg(verticalSpeedStr);
    
    int colWidth = (pageRect.width() - leftMargin - rightMargin - 40) / 2;
    int rowsPerCol = (statsSummary.size() + 1) / 2;
    
    for (int i = 0; i < statsSummary.size(); i++) {
        int col = i / rowsPerCol;
        int row = i % rowsPerCol;
        int xPos = leftMargin + 20 + col * (colWidth + 20);
        int yPos = startY + row * lineHeight;
        
        painter.drawText(QRect(xPos, yPos, colWidth, lineHeight), 
                        Qt::AlignLeft, statsSummary[i]);
    }
    
    startY += rowsPerCol * lineHeight + sectionSpacing * 1.5;
    
    painter.setFont(sectionFont);
    painter.drawText(QRect(leftMargin, startY, pageRect.width() - leftMargin - rightMargin, lineHeight), 
                    Qt::AlignLeft, "3. 报告内容");
    
    startY += lineHeight + 10;
    painter.setFont(contentFont);
    
    QStringList reportContent;
    reportContent << "本报告包含以下内容:"
                 << "- 定位质量分布统计"
                 << "- 卫星数量分布统计";
    
    if (m_config.includeTrackMap) {
        reportContent << "- 轨迹地图";
    }
    
    if (m_config.includeHeightChart) {
        reportContent << "- 高程变化图";
    }
    
    if (m_config.includeSpeedChart) {
        reportContent << "- 速度变化图";
    }
    
    for (int i = 0; i < reportContent.size(); i++) {
        painter.drawText(QRect(leftMargin + 20, startY + i * lineHeight, 
                              pageRect.width() - leftMargin - rightMargin - 20, lineHeight), 
                        Qt::AlignLeft, reportContent[i]);
    }
    
    drawPageFooter(painter, pageIndex, 6);
    
    pageIndex++;
}

void ReportGenerator::renderStatisticsPage(QPainter &painter, int &pageIndex)
{
    QRect pageRect = painter.viewport();
    
    drawPageHeader(painter, pageIndex, "定位质量统计");
    
    int headerHeight = pageRect.height() / 12;
    int footerHeight = pageRect.height() / 15;
    int contentHeight = pageRect.height() - headerHeight - footerHeight;
    
    int topMargin = headerHeight + contentHeight / 25;
    int leftMargin = pageRect.width() / 15;
    int rightMargin = leftMargin;
    
    int chartHeight = static_cast<int>(contentHeight * 0.55);
    int chartY = topMargin;
    
    int pieChartWidth = (pageRect.width() - leftMargin - rightMargin) / 2;
    int pieChartHeight = chartHeight;
    
    int tableY = chartY + chartHeight + contentHeight / 8;
    int tableHeight = static_cast<int>((pageRect.height() - footerHeight - tableY - contentHeight/12) * 0.9);
    
    if (m_config.includeQualityChart) {
        QRect chartRect(leftMargin, chartY, pieChartWidth, pieChartHeight);
        renderQualityDistribution(painter, chartRect);
    }
    
    if (m_config.includeSatelliteChart) {
        QRect chartRect(leftMargin + pieChartWidth + 10, chartY, 
                      pageRect.width() - leftMargin - rightMargin - pieChartWidth - 10, pieChartHeight);
        renderSatelliteDistribution(painter, chartRect);
    }
    
    QFont sectionFont = painter.font();
    sectionFont.setPointSize(14);
    sectionFont.setBold(true);
    painter.setFont(sectionFont);
    
    QRect titleRect(leftMargin, tableY, pageRect.width() - leftMargin - rightMargin, 50);
    painter.drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter, "定位质量详细分布");
    
    tableY += 60;
    
    QStringList headers;
    headers << "质量类型" << "点数" << "百分比" << "说明";
    
    QVector<QStringList> rows;
    
    QMap<int, int> qualityDist = m_statistics->getQualityDistribution();
    QMap<int, QString> qualityNames;
    qualityNames[1] = "单点定位";
    qualityNames[2] = "DGPS";
    qualityNames[3] = "浮点解";
    qualityNames[4] = "固定解";
    qualityNames[5] = "单点解";
    
    int totalPoints = m_statistics->getTotalPoints();
    
    for (auto it = qualityDist.begin(); it != qualityDist.end(); ++it) {
        QStringList row;
        row << qualityNames.value(it.key(), QString::number(it.key()))
            << QString::number(it.value())
            << QString::number(totalPoints > 0 ? (double)it.value() / totalPoints * 100.0 : 0.0, 'f', 1) + "%"
            << (it.key() == 4 ? "最高精度 mm-cm级" : (it.key() == 3 ? "较高精度 cm-dm级" : "较低精度 dm-m级"));
        rows.append(row);
    }
    
    int minRowHeight = 40;
    int minTableHeight = rows.size() * minRowHeight + 50;
    
    int actualTableHeight = qMax(minTableHeight, qMin(tableHeight, rows.size() * minRowHeight + 50));
    renderDataTable(painter, QRect(leftMargin, tableY, pageRect.width() - leftMargin - rightMargin, actualTableHeight), 
                   headers, rows);
    
    drawPageFooter(painter, pageIndex, 6);
    
    pageIndex++;
} 
