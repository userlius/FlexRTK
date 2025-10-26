/*****************************************************************
* @file:      mainwindow.h
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLibrary>
#include <QQueue>
#include <QMutex>
#include <QThread>
#include <QTimer>
#include <QCloseEvent>
#include <QSettings>
#include <QStandardItemModel>
#include <QRegularExpression>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QProgressDialog>

#include "mapwidget.h"
#include "resultstatistics.h"

class QDoubleSpinBox;
class QComboBox;
class QLineEdit;
class QGroupBox;
class QPushButton;
class QTextEdit;
class QLabel;
class QProgressBar;
class QRadioButton;
class QDockWidget;
class QTableView;

class ReportConfigDialog;
class BaseStationConfigDialog;

typedef void (*SetLogCallbackFunc)(void (*callback)(int, const char*));
typedef int (*RtkProcessFunc)(const char** filePaths, int pointMode, const double basePos[3], int useBLH);

class MainWindow;

class RtkWorker : public QObject
{
    Q_OBJECT
public:
    explicit RtkWorker(RtkProcessFunc rtkFunc, QObject *parent = nullptr);
    void setParameters(const QStringList &inputFilesList, int pointMode, const double basePos[3], int useBLH);
    void setAbort(bool abort) { m_abort = true; }

public slots:
    void process();

signals:
    void resultFileGenerated(const QString &filePath);
    void finished(const QString &outputFile);
    void error(const QString &errorMessage);
    void statusUpdate(const QString &message);

private:
    RtkProcessFunc m_rtkFunc;
    QStringList m_inputFiles;
    int m_pointMode;
    double m_baseStationPos[3];
    int m_use_blh_input;
    bool m_abort = false;
};

struct PositionPoint
{
    QDateTime time;
    double latitude;
    double longitude;
    double height;
    double velocityEast;
    double velocityNorth;
    double velocityUp;
    int quality;
    int satelliteCount;
};

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT
    
    friend class RtkWorker;
    
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    
    static void logCallback(int level, const char* message);
    
    void clearTrack();
    void addTrajectoryPoint(double lon, double lat, int quality);
    
protected:
    void closeEvent(QCloseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    
private slots:
    void onOpenFiles();
    void onSaveResults();
    void onExportTrajectory();
    void onStartProcess();
    void onStopProcess();
    void onConfigureBaseStation();
    void onClearLog();
    void onClearResults();
    void onLogFilterChanged();
    void onQualityFilterChanged();
    void onResultFileGenerated(const QString &filePath);
    void onZoomIn();
    void onZoomOut();
    void onZoomFit();
    void onAbout();
    void processPendingLogs();
    
    bool convertCnbFiles(QString &navFile, QString &roverFile, QString &baseFile);
    void updateProgressDialog(const QString &message, int value = -1);
    
    void onExportPdfReport();
    void onConfigureReportSettings();
    
    void processProgressUpdated(int progress);
    void processFinished(const QString &outputFile);
    void processError(const QString &errorMessage);
    
    void on_comboBoxDynamicsModel_activated(int index);
    void on_buttonBrowseNavFile_clicked();
    void on_buttonBrowseRoverFile_clicked();
    void on_buttonBrowseBaseFile_clicked();
    void on_buttonBrowseOutputDir_clicked();
    void on_buttonSaveConfig_clicked();
    void on_buttonLoadConfig_clicked();
    void on_actionSaveConfig_triggered();
    void on_actionLoadConfig_triggered();
    void on_actionStartProcess_triggered();
    void on_actionStopProcess_triggered();
    void on_buttonStartProcess_clicked();
    void on_startButton_clicked();
    void on_stopButton_clicked();
    void on_buttonClearLog_clicked();
    void on_clearLogButton_clicked();
    void on_buttonSaveLog_clicked();
    void on_buttonExportResults_clicked();
    void on_actionExportResults_triggered();
    void on_checkBoxFixed_clicked();
    void on_checkBoxFloat_clicked();
    void on_checkBoxDGPS_clicked();
    void on_checkBoxSingle_clicked();
    void on_buttonZoomFit_clicked();
    void on_zoomFitButton_clicked();
    void on_zoomInButton_clicked();
    void on_zoomOutButton_clicked();
    void on_clearResultsButton_clicked();
    void on_exportButton_clicked();
    void on_buttonScreenshot_clicked();
    void on_navBrowseBtn_clicked();
    void on_roverBrowseBtn_clicked();
    void on_baseBrowseBtn_clicked();
    void on_actionShowTrack_triggered();
    void on_comboBoxChartType_currentIndexChanged(int index);
    void on_buttonExportChart_clicked();
    void on_buttonExportPdfReport_clicked();
    void on_actionViewResults_triggered();
    void on_actionOptions_triggered();
    void on_actionHelp_triggered();
    void on_actionAbout_triggered();
    void on_actionExit_triggered();
    
private:
    void setupConnections();
    bool loadRtkDll();
    void appendLogMessage(int level, const QString &message);
    void updateUIState(bool isProcessing);
    bool loadResultFile(const QString &filePath);
    void updateStatistics();
    void loadSettings();
    void saveSettings();
    void setupReportButtons();
    
    void updateBaseStationUI();
    void updateBaseStationConfigInUI(const QString &name, bool isBlh, double x, double y, double z);
    
    bool processCnbFile(const QString &converterPath, const QString &filename, QString &outputFile);
    
    bool isFileAlreadyLoaded(const QString &filePath) const;
    
    Ui::MainWindow *ui;
    QString m_currentResultFile;
    QStandardItemModel *m_resultsModel;
    QVector<PositionPoint> m_positionData;
    ResultStatistics m_statistics;
    bool m_isProcessing;
    MapWidget *m_mapWidget;
    QPushButton *m_exportPdfButton;
    
    QString m_lastReportPath;
    QString m_projectName;
    QString m_companyName;
    
    QString m_currentBaseStationName;
    
    QLibrary *m_rtkDll;
    SetLogCallbackFunc m_setLogCallbackFunc;
    RtkProcessFunc m_rtkProcessFunc;
    
    QThread *m_workerThread;
    RtkWorker *m_worker;
    QTimer *m_logTimer;
    
    static MainWindow* s_instance;
    
    QProgressDialog *m_progressDialog;
    
    QDateTime m_lastLoadTime;
};

extern QQueue<QPair<int, QString>> g_logQueue;
extern QMutex g_logMutex;

#endif 
