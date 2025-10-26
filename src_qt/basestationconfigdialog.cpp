/*****************************************************************
* @file:      basestationconfigdialog.cpp
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#include "basestationconfigdialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QRadioButton>
#include <QPushButton>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QSettings>
#include <QMessageBox>
#include <QCheckBox>
#include <QApplication>

BaseStationConfigDialog::BaseStationConfigDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUi();
    loadSavedStations();
    updateStationsList();
    
    
    m_xyzRadio->setChecked(true);
    onCoordinateTypeChanged(false);
}

BaseStationConfigDialog::~BaseStationConfigDialog()
{
    
    saveStations();
}

void BaseStationConfigDialog::setupUi()
{
    setWindowTitle("基准站配置管理");
    setMinimumWidth(500);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    
    QGroupBox *stationSelectionGroup = new QGroupBox("选择基准站", this);
    QHBoxLayout *stationSelectionLayout = new QHBoxLayout(stationSelectionGroup);
    
    m_stationsCombo = new QComboBox(stationSelectionGroup);
    stationSelectionLayout->addWidget(new QLabel("已保存基准站:"));
    stationSelectionLayout->addWidget(m_stationsCombo, 1);
    
    
    QGroupBox *nameGroup = new QGroupBox("基准站名称", this);
    QHBoxLayout *nameLayout = new QHBoxLayout(nameGroup);
    
    m_nameEdit = new QLineEdit(nameGroup);
    m_nameEdit->setPlaceholderText("请输入基准站名称");
    nameLayout->addWidget(m_nameEdit);
    
    
    QGroupBox *coordSystemGroup = new QGroupBox("坐标系统", this);
    QHBoxLayout *coordSystemLayout = new QHBoxLayout(coordSystemGroup);
    
    m_xyzRadio = new QRadioButton("XYZ坐标系", coordSystemGroup);
    m_blhRadio = new QRadioButton("BLH坐标系", coordSystemGroup);
    
    coordSystemLayout->addWidget(m_xyzRadio);
    coordSystemLayout->addWidget(m_blhRadio);
    
    
    QGroupBox *coordGroup = new QGroupBox("坐标值", this);
    QGridLayout *coordLayout = new QGridLayout(coordGroup);
    
    QLabel *xLabel = new QLabel("X / 纬度:", coordGroup);
    QLabel *yLabel = new QLabel("Y / 经度:", coordGroup);
    QLabel *zLabel = new QLabel("Z / 高度:", coordGroup);
    
    m_xSpin = new QDoubleSpinBox(coordGroup);
    m_ySpin = new QDoubleSpinBox(coordGroup);
    m_zSpin = new QDoubleSpinBox(coordGroup);
    
    
    m_xSpin->setDecimals(12);
    m_ySpin->setDecimals(12);
    m_zSpin->setDecimals(12);
    
    coordLayout->addWidget(xLabel, 0, 0);
    coordLayout->addWidget(m_xSpin, 0, 1);
    coordLayout->addWidget(yLabel, 1, 0);
    coordLayout->addWidget(m_ySpin, 1, 1);
    coordLayout->addWidget(zLabel, 2, 0);
    coordLayout->addWidget(m_zSpin, 2, 1);
    
    
    QHBoxLayout *buttonsLayout = new QHBoxLayout();
    
    m_saveButton = new QPushButton("保存");
    m_deleteButton = new QPushButton("删除");
    m_applyButton = new QPushButton("应用到当前");
    
    m_updateCurrentCheck = new QCheckBox("关闭对话框后更新主界面", this);
    m_updateCurrentCheck->setChecked(true);
    
    buttonsLayout->addWidget(m_saveButton);
    buttonsLayout->addWidget(m_deleteButton);
    buttonsLayout->addWidget(m_applyButton);
    
    
    QDialogButtonBox *dialogButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    
    
    mainLayout->addWidget(stationSelectionGroup);
    mainLayout->addWidget(nameGroup);
    mainLayout->addWidget(coordSystemGroup);
    mainLayout->addWidget(coordGroup);
    mainLayout->addLayout(buttonsLayout);
    mainLayout->addWidget(m_updateCurrentCheck);
    mainLayout->addWidget(dialogButtons);
    
    
    connect(m_xyzRadio, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) onCoordinateTypeChanged(false);
    });
    
    connect(m_blhRadio, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) onCoordinateTypeChanged(true);
    });
    
    connect(m_stationsCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &BaseStationConfigDialog::onStationSelectionChanged);
    
    connect(m_saveButton, &QPushButton::clicked, this, &BaseStationConfigDialog::onSaveButtonClicked);
    connect(m_deleteButton, &QPushButton::clicked, this, &BaseStationConfigDialog::onDeleteButtonClicked);
    connect(m_applyButton, &QPushButton::clicked, this, &BaseStationConfigDialog::onApplyButtonClicked);
    
    connect(dialogButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(dialogButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void BaseStationConfigDialog::loadSavedStations()
{
    
    QSettings settings(QApplication::organizationName(), QApplication::applicationName());
    
    settings.beginGroup("BaseStations");
    
    int count = settings.beginReadArray("Stations");
    for (int i = 0; i < count && i < MAX_STATIONS; ++i) {
        settings.setArrayIndex(i);
        
        BaseStationCoordinate station;
        station.name = settings.value("Name", QString("基准站 %1").arg(i + 1)).toString();
        station.isBlh = settings.value("IsBlh", false).toBool();
        station.x = settings.value("X", 0.0).toDouble();
        station.y = settings.value("Y", 0.0).toDouble();
        station.z = settings.value("Z", 0.0).toDouble();
        
        m_stations.append(station);
    }
    settings.endArray();
    
    
    int currentIndex = settings.value("CurrentStationIndex", 0).toInt();
    
    settings.endGroup();
    
    
    if (currentIndex >= 0 && currentIndex < m_stations.size()) {
        m_stationsCombo->setCurrentIndex(currentIndex);
    }
}

void BaseStationConfigDialog::saveStations()
{
    
    QSettings settings(QApplication::organizationName(), QApplication::applicationName());
    
    settings.beginGroup("BaseStations");
    
    settings.beginWriteArray("Stations", m_stations.size());
    for (int i = 0; i < m_stations.size(); ++i) {
        settings.setArrayIndex(i);
        
        const BaseStationCoordinate &station = m_stations[i];
        settings.setValue("Name", station.name);
        settings.setValue("IsBlh", station.isBlh);
        settings.setValue("X", station.x);
        settings.setValue("Y", station.y);
        settings.setValue("Z", station.z);
    }
    settings.endArray();
    
    
    settings.setValue("CurrentStationIndex", m_stationsCombo->currentIndex());
    
    settings.endGroup();
}

void BaseStationConfigDialog::updateStationsList()
{
    
    m_stationsCombo->blockSignals(true);
    
    
    m_stationsCombo->clear();
    
    // 总是添加"当前配置"作为第一项
    m_stationsCombo->addItem("当前配置");
    
    
    for (const BaseStationCoordinate &station : m_stations) {
        m_stationsCombo->addItem(station.name);
    }
    
    // 如果尚未达到最大站点数量，添加"新建基准站"选项
    if (m_stations.size() < MAX_STATIONS) {
        m_stationsCombo->addItem("+ 新建基准站");
    }
    
    
    m_stationsCombo->blockSignals(false);
    
    
    m_deleteButton->setEnabled(m_stationsCombo->currentIndex() > 0 && m_stationsCombo->currentIndex() <= m_stations.size());
}

void BaseStationConfigDialog::onCoordinateTypeChanged(bool isBlh)
{
    
    setupRanges(isBlh);
}

void BaseStationConfigDialog::setupRanges(bool isBlh)
{
    if (isBlh) {
        
        m_xSpin->setRange(-90, 90);
        m_ySpin->setRange(-180, 180);
        m_zSpin->setRange(-1000, 10000);
    } else {
        
        m_xSpin->setRange(-10000000, 10000000);
        m_ySpin->setRange(-10000000, 10000000);
        m_zSpin->setRange(-10000000, 10000000);
    }
}

void BaseStationConfigDialog::onSaveButtonClicked()
{
    QString name = m_nameEdit->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, "错误", "请输入基准站名称");
        return;
    }
    
    bool isBlh = m_blhRadio->isChecked();
    double x = m_xSpin->value();
    double y = m_ySpin->value();
    double z = m_zSpin->value();
    
    int currentIndex = m_stationsCombo->currentIndex();
    
    
    if (currentIndex == m_stationsCombo->count() - 1 && m_stations.size() < MAX_STATIONS) {
        
        BaseStationCoordinate newStation(name, isBlh, x, y, z);
        m_stations.append(newStation);
    } 
    
    else if (currentIndex > 0 && currentIndex <= m_stations.size()) {
        
        m_stations[currentIndex - 1].name = name;
        m_stations[currentIndex - 1].isBlh = isBlh;
        m_stations[currentIndex - 1].x = x;
        m_stations[currentIndex - 1].y = y;
        m_stations[currentIndex - 1].z = z;
    }
    
    
    updateStationsList();
    
    
    if (currentIndex == m_stationsCombo->count() - 1 && m_stations.size() <= MAX_STATIONS) {
        m_stationsCombo->setCurrentIndex(m_stations.size());
    } else {
        m_stationsCombo->setCurrentIndex(currentIndex);
    }
    
    
    saveStations();
    
    QMessageBox::information(this, "保存成功", "基准站设置已保存");
}

void BaseStationConfigDialog::onDeleteButtonClicked()
{
    int currentIndex = m_stationsCombo->currentIndex();
    
    
    if (currentIndex <= 0 || currentIndex > m_stations.size()) {
        return;
    }
    
    
    if (QMessageBox::question(this, "确认删除", 
                             QString("确定要删除基准站 \"%1\" 吗?").arg(m_stations[currentIndex - 1].name),
                             QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
        
        
        m_stations.remove(currentIndex - 1);
        
        
        updateStationsList();
        
        // 选择"当前配置"
        m_stationsCombo->setCurrentIndex(0);
        
        
        saveStations();
    }
}

void BaseStationConfigDialog::onApplyButtonClicked()
{
    int currentIndex = m_stationsCombo->currentIndex();
    
    
    if (currentIndex <= 0 || currentIndex > m_stations.size()) {
        return;
    }
    
    
    const BaseStationCoordinate &station = m_stations[currentIndex - 1];
    
    m_nameEdit->setText(station.name);
    
    if (station.isBlh) {
        m_blhRadio->setChecked(true);
    } else {
        m_xyzRadio->setChecked(true);
    }
    
    m_xSpin->setValue(station.x);
    m_ySpin->setValue(station.y);
    m_zSpin->setValue(station.z);
}

void BaseStationConfigDialog::onStationSelectionChanged(int index)
{
    
    if (index == 0) {
        // "当前配置"项
        m_nameEdit->clear();
        m_deleteButton->setEnabled(false);
    } 
    else if (index > 0 && index <= m_stations.size()) {
        
        const BaseStationCoordinate &station = m_stations[index - 1];
        
        m_nameEdit->setText(station.name);
        
        if (station.isBlh) {
            m_blhRadio->setChecked(true);
        } else {
            m_xyzRadio->setChecked(true);
        }
        
        m_xSpin->setValue(station.x);
        m_ySpin->setValue(station.y);
        m_zSpin->setValue(station.z);
        
        m_deleteButton->setEnabled(true);
    } 
    else if (index == m_stationsCombo->count() - 1 && m_stations.size() < MAX_STATIONS) {
        // "新建基准站"项
        m_nameEdit->clear();
        m_nameEdit->setFocus();
        m_deleteButton->setEnabled(false);
    }
}

void BaseStationConfigDialog::setCurrentCoordinate(bool isBlh, double x, double y, double z)
{
    
    if (isBlh) {
        m_blhRadio->setChecked(true);
    } else {
        m_xyzRadio->setChecked(true);
    }
    
    m_xSpin->setValue(x);
    m_ySpin->setValue(y);
    m_zSpin->setValue(z);
}

void BaseStationConfigDialog::getSelectedCoordinate(bool &isBlh, double &x, double &y, double &z) const
{
    isBlh = m_blhRadio->isChecked();
    x = m_xSpin->value();
    y = m_ySpin->value();
    z = m_zSpin->value();
}

QString BaseStationConfigDialog::getSelectedName() const
{
    return m_nameEdit->text().trimmed();
} 