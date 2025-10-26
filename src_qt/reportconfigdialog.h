/*****************************************************************
* @file:      reportconfigdialog.h
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#ifndef REPORTCONFIGDIALOG_H
#define REPORTCONFIGDIALOG_H

#include <QDialog>
#include <QDateTime>

class QLineEdit;
class QCheckBox;
class QDateTimeEdit;
class QDialogButtonBox;
class QPushButton;

class ReportConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ReportConfigDialog(QWidget *parent = nullptr);

    QString getProjectName() const;
    QString getCompanyName() const;
    QDateTime getReportDate() const;
    QString getOutputFilePath() const;
    QString getTrackMapImagePath() const;
    
    bool includeTrackMap() const;
    bool includeQualityChart() const;
    bool includeSatelliteChart() const;
    bool includeHeightChart() const;
    bool includeSpeedChart() const;
    bool useCustomTrackMap() const;
    
    void setProjectName(const QString &name);
    void setCompanyName(const QString &name);
    void setReportDate(const QDateTime &date);
    void setOutputFilePath(const QString &path);
    void setTrackMapImagePath(const QString &path);
    
    void setIncludeTrackMap(bool include);
    void setIncludeQualityChart(bool include);
    void setIncludeSatelliteChart(bool include);
    void setIncludeHeightChart(bool include);
    void setIncludeSpeedChart(bool include);
    void setUseCustomTrackMap(bool use);

private slots:
    void onBrowseOutputPath();
    void onBrowseTrackMapImage();
    void onCustomTrackMapToggled(bool checked);

private:
    QLineEdit *m_projectNameEdit;
    QLineEdit *m_companyNameEdit;
    QDateTimeEdit *m_reportDateEdit;
    QLineEdit *m_outputPathEdit;
    QLineEdit *m_trackMapImageEdit;
    
    QCheckBox *m_includeTrackMapCheck;
    QCheckBox *m_includeQualityChartCheck;
    QCheckBox *m_includeSatelliteChartCheck;
    QCheckBox *m_includeHeightChartCheck;
    QCheckBox *m_includeSpeedChartCheck;
    QCheckBox *m_useCustomTrackMapCheck;
    
    QPushButton *m_browseTrackMapButton;
    QDialogButtonBox *m_buttonBox;
};

#endif 