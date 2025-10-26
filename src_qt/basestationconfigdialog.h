/*****************************************************************
* @file:      basestationconfigdialog.h
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#ifndef BASESTATIONCONFIGDIALOG_H
#define BASESTATIONCONFIGDIALOG_H

#include <QDialog>
#include <QVector>
#include <QString>

class QComboBox;
class QLineEdit;
class QDoubleSpinBox;
class QRadioButton;
class QPushButton;
class QTabWidget;
class QWidget;
class QCheckBox;

struct BaseStationCoordinate {
    QString name;
    bool isBlh;
    double x;
    double y;
    double z;

    BaseStationCoordinate() : name(""), isBlh(false), x(0.0), y(0.0), z(0.0) {}
    
    BaseStationCoordinate(const QString &n, bool blh, double xCoord, double yCoord, double zCoord)
        : name(n), isBlh(blh), x(xCoord), y(yCoord), z(zCoord) {}
};

class BaseStationConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit BaseStationConfigDialog(QWidget *parent = nullptr);
    ~BaseStationConfigDialog();

    void setCurrentCoordinate(bool isBlh, double x, double y, double z);
    
    void getSelectedCoordinate(bool &isBlh, double &x, double &y, double &z) const;
    
    QString getSelectedName() const;

private slots:
    void onCoordinateTypeChanged(bool isBlh);
    void onSaveButtonClicked();
    void onDeleteButtonClicked();
    void onApplyButtonClicked();
    void onStationSelectionChanged(int index);
    
private:
    void setupUi();
    void loadSavedStations();
    void saveStations();
    void updateStationsList();
    void setupRanges(bool isBlh);

    QComboBox *m_stationsCombo;
    QLineEdit *m_nameEdit;
    QRadioButton *m_xyzRadio;
    QRadioButton *m_blhRadio;
    QDoubleSpinBox *m_xSpin;
    QDoubleSpinBox *m_ySpin;
    QDoubleSpinBox *m_zSpin;
    QPushButton *m_saveButton;
    QPushButton *m_deleteButton;
    QPushButton *m_applyButton;
    QCheckBox *m_updateCurrentCheck;

    QVector<BaseStationCoordinate> m_stations;
    
    static const int MAX_STATIONS = 5;
};

#endif 