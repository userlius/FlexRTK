/*****************************************************************
* @file:      reportconfigdialog.cpp
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#include "reportconfigdialog.h"

#include <QLineEdit>
#include <QCheckBox>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QFileDialog>

ReportConfigDialog::ReportConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("PDF报告配置");
    setMinimumWidth(500);
    
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    
    QGroupBox *basicInfoGroup = new QGroupBox("基本信息", this);
    QFormLayout *basicInfoLayout = new QFormLayout(basicInfoGroup);
    
    m_projectNameEdit = new QLineEdit(this);
    m_projectNameEdit->setPlaceholderText("公众号");
    basicInfoLayout->addRow("项目名称:", m_projectNameEdit);
    
    m_companyNameEdit = new QLineEdit(this);
    m_companyNameEdit->setPlaceholderText("不知名的导航员");
    basicInfoLayout->addRow("公司名称:", m_companyNameEdit);
    
    m_reportDateEdit = new QDateTimeEdit(QDateTime::currentDateTime(), this);
    m_reportDateEdit->setCalendarPopup(true);
    basicInfoLayout->addRow("报告日期:", m_reportDateEdit);
    
    
    QHBoxLayout *pathLayout = new QHBoxLayout();
    m_outputPathEdit = new QLineEdit(this);
    QPushButton *browseButton = new QPushButton("浏览...", this);
    connect(browseButton, &QPushButton::clicked, this, &ReportConfigDialog::onBrowseOutputPath);
    
    pathLayout->addWidget(m_outputPathEdit);
    pathLayout->addWidget(browseButton);
    basicInfoLayout->addRow("输出文件:", pathLayout);
    
    mainLayout->addWidget(basicInfoGroup);
    
    
    QGroupBox *chartOptionsGroup = new QGroupBox("报告内容选项", this);
    QVBoxLayout *chartOptionsLayout = new QVBoxLayout(chartOptionsGroup);
    
    m_includeTrackMapCheck = new QCheckBox("包含轨迹页面", this);
    m_includeTrackMapCheck->setChecked(true);
    chartOptionsLayout->addWidget(m_includeTrackMapCheck);
    
    
    QHBoxLayout *customTrackLayout = new QHBoxLayout();
    m_useCustomTrackMapCheck = new QCheckBox("使用软件显示的完整轨迹地图（推荐）", this);
    m_useCustomTrackMapCheck->setChecked(true); 
    customTrackLayout->addWidget(m_useCustomTrackMapCheck);
    customTrackLayout->addSpacing(20);
    
    
    QHBoxLayout *trackMapPathLayout = new QHBoxLayout();
    trackMapPathLayout->addSpacing(20);
    
    m_trackMapImageEdit = new QLineEdit(this);
    m_browseTrackMapButton = new QPushButton("浏览...", this);
    connect(m_browseTrackMapButton, &QPushButton::clicked, this, &ReportConfigDialog::onBrowseTrackMapImage);
    
    trackMapPathLayout->addWidget(new QLabel("或选择自定义轨迹图片:"));
    trackMapPathLayout->addWidget(m_trackMapImageEdit);
    trackMapPathLayout->addWidget(m_browseTrackMapButton);
    
    
    chartOptionsLayout->addLayout(customTrackLayout);
    chartOptionsLayout->addLayout(trackMapPathLayout);
    
    
    m_trackMapImageEdit->setEnabled(true);
    m_browseTrackMapButton->setEnabled(true);
    
    
    connect(m_useCustomTrackMapCheck, &QCheckBox::toggled, this, &ReportConfigDialog::onCustomTrackMapToggled);
    
    
    connect(m_includeTrackMapCheck, &QCheckBox::toggled, [this](bool checked) {
        m_useCustomTrackMapCheck->setEnabled(checked);
        m_trackMapImageEdit->setEnabled(checked && m_useCustomTrackMapCheck->isChecked());
        m_browseTrackMapButton->setEnabled(checked && m_useCustomTrackMapCheck->isChecked());
    });
    
    m_includeQualityChartCheck = new QCheckBox("包含定位质量分布图", this);
    m_includeQualityChartCheck->setChecked(true);
    chartOptionsLayout->addWidget(m_includeQualityChartCheck);
    
    m_includeSatelliteChartCheck = new QCheckBox("包含卫星数量分布图", this);
    m_includeSatelliteChartCheck->setChecked(true);
    chartOptionsLayout->addWidget(m_includeSatelliteChartCheck);
    
    m_includeHeightChartCheck = new QCheckBox("包含高程变化曲线", this);
    m_includeHeightChartCheck->setChecked(true);
    chartOptionsLayout->addWidget(m_includeHeightChartCheck);
    
    m_includeSpeedChartCheck = new QCheckBox("包含速度变化曲线", this);
    m_includeSpeedChartCheck->setChecked(true);
    chartOptionsLayout->addWidget(m_includeSpeedChartCheck);
    
    mainLayout->addWidget(chartOptionsGroup);
    
    // 创建确定/取消按钮
    m_buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(m_buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    
    mainLayout->addWidget(m_buttonBox);
    
    
    m_projectNameEdit->setText("公众号");
    m_companyNameEdit->setText("不知名的导航员");
}

void ReportConfigDialog::onBrowseOutputPath()
{
    QString fileName = QFileDialog::getSaveFileName(this, "保存PDF报告",
                                                  QString(),
                                                  "PDF文件 (*.pdf);;所有文件 (*.*)");
    
    if (!fileName.isEmpty()) {
        m_outputPathEdit->setText(fileName);
    }
}

void ReportConfigDialog::onBrowseTrackMapImage()
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择轨迹地图图像",
                                                   QString(),
                                                   "图像文件 (*.png *.jpg *.jpeg *.bmp);;所有文件 (*.*)");
    
    if (!fileName.isEmpty()) {
        m_trackMapImageEdit->setText(fileName);
    }
}

void ReportConfigDialog::onCustomTrackMapToggled(bool checked)
{
    
    if (m_includeTrackMapCheck->isChecked()) {
        m_trackMapImageEdit->setEnabled(checked);
        m_browseTrackMapButton->setEnabled(checked);
        
        if (checked) {
            
            if (m_trackMapImageEdit->text().isEmpty()) {
                m_trackMapImageEdit->setPlaceholderText("未指定图片时将使用当前显示的轨迹");
            }
        } else {
            
            m_trackMapImageEdit->clear();
            m_trackMapImageEdit->setPlaceholderText("已禁用自定义轨迹图片选择");
        }
    } else {
        
        m_trackMapImageEdit->setEnabled(false);
        m_browseTrackMapButton->setEnabled(false);
    }
}

QString ReportConfigDialog::getProjectName() const
{
    return m_projectNameEdit->text();
}

QString ReportConfigDialog::getCompanyName() const
{
    return m_companyNameEdit->text();
}

QDateTime ReportConfigDialog::getReportDate() const
{
    return m_reportDateEdit->dateTime();
}

QString ReportConfigDialog::getOutputFilePath() const
{
    return m_outputPathEdit->text();
}

QString ReportConfigDialog::getTrackMapImagePath() const
{
    return m_useCustomTrackMapCheck->isChecked() ? m_trackMapImageEdit->text() : "";
}

bool ReportConfigDialog::useCustomTrackMap() const
{
    return m_useCustomTrackMapCheck->isChecked();
}

bool ReportConfigDialog::includeTrackMap() const
{
    return m_includeTrackMapCheck->isChecked();
}

bool ReportConfigDialog::includeQualityChart() const
{
    return m_includeQualityChartCheck->isChecked();
}

bool ReportConfigDialog::includeSatelliteChart() const
{
    return m_includeSatelliteChartCheck->isChecked();
}

bool ReportConfigDialog::includeHeightChart() const
{
    return m_includeHeightChartCheck->isChecked();
}

bool ReportConfigDialog::includeSpeedChart() const
{
    return m_includeSpeedChartCheck->isChecked();
}

void ReportConfigDialog::setProjectName(const QString &name)
{
    m_projectNameEdit->setText(name);
}

void ReportConfigDialog::setCompanyName(const QString &name)
{
    m_companyNameEdit->setText(name);
}

void ReportConfigDialog::setReportDate(const QDateTime &date)
{
    m_reportDateEdit->setDateTime(date);
}

void ReportConfigDialog::setOutputFilePath(const QString &path)
{
    m_outputPathEdit->setText(path);
}

void ReportConfigDialog::setTrackMapImagePath(const QString &path)
{
    if (!path.isEmpty()) {
        m_trackMapImageEdit->setText(path);
        m_useCustomTrackMapCheck->setChecked(true);
        onCustomTrackMapToggled(true);
    }
}

void ReportConfigDialog::setIncludeTrackMap(bool include)
{
    m_includeTrackMapCheck->setChecked(include);
}

void ReportConfigDialog::setIncludeQualityChart(bool include)
{
    m_includeQualityChartCheck->setChecked(include);
}

void ReportConfigDialog::setIncludeSatelliteChart(bool include)
{
    m_includeSatelliteChartCheck->setChecked(include);
}

void ReportConfigDialog::setIncludeHeightChart(bool include)
{
    m_includeHeightChartCheck->setChecked(include);
}

void ReportConfigDialog::setIncludeSpeedChart(bool include)
{
    m_includeSpeedChartCheck->setChecked(include);
}

void ReportConfigDialog::setUseCustomTrackMap(bool use)
{
    m_useCustomTrackMapCheck->setChecked(use);
    onCustomTrackMapToggled(use);
} 
