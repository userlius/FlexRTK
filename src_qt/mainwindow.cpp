/*****************************************************************
* @file:      mainwindow.cpp
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "reportgenerator.h"
#include "reportconfigdialog.h"
#include "basestationconfigdialog.h"

#include <QApplication>
#include <QCloseEvent>
#include <QMessageBox>
#include <QStyleFactory>
#include <QDesktopServices>
#include <QUrl>
#include <QFile>
#include <QTextStream>
#include <QFileInfo>
#include <QDateTime>
#include <QDir>
#include <QVector3D>
#include <QRadioButton>
#include <cmath>
#include <QFileDialog>
#include <QStandardPaths>
#include <QPixmap>
#include <QBarSet>
#include <QValueAxis>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QQueue>
#include <QPair>
#include <QRegularExpression>
#include <QCoreApplication>
#include <QDebug>
#include <QElapsedTimer>
#include <QIcon>
#include <QTabWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <QTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QDragEnterEvent>
#include <QMimeData>
#include <QSettings>
#include <QStandardItemModel>
#include <QTimer>
#include <QThread>
#include <QProgressDialog>
#include <QProcess>
#include <QSizePolicy>


QQueue<QPair<int, QString>> g_logQueue;
QMutex g_logMutex;


MainWindow* MainWindow::s_instance = nullptr;


RtkWorker::RtkWorker(RtkProcessFunc rtkFunc, QObject *parent)
    : QObject(parent), m_rtkFunc(rtkFunc), m_pointMode(1), m_use_blh_input(0)
{
    
    m_baseStationPos[0] = -2273225.633;
    m_baseStationPos[1] = 5012023.190;
    m_baseStationPos[2] = 3213012.310;
}

void RtkWorker::setParameters(const QStringList &inputFilesList, int pointMode, const double basePos[3], int useBLH)
{
    m_inputFiles = inputFilesList;
    m_pointMode = pointMode;
    m_baseStationPos[0] = basePos[0];
    m_baseStationPos[1] = basePos[1];
    m_baseStationPos[2] = basePos[2];
    m_use_blh_input = useBLH;
}

void RtkWorker::process()
{
    if (m_inputFiles.size() < 3 || !m_rtkFunc) {
        emit error("输入文件不足或RTK函数无效");
        emit finished("");  
        return;
    }

    
    QVector<QByteArray> filePathsData;
    QVector<const char*> filePaths;
    
    
    for (const QString &file : m_inputFiles) {
        filePathsData.append(file.toLocal8Bit());
        filePaths.append(filePathsData.last().constData());
    }

    
    emit statusUpdate(QString("开始处理文件：导航文件=%1，流动站文件=%2，基准站文件=%3")
                     .arg(m_inputFiles[0]).arg(m_inputFiles[1]).arg(m_inputFiles[2]));
    emit statusUpdate(QString("定位模式=%1，坐标系=%2").arg(m_pointMode).arg(m_use_blh_input ? "BLH" : "XYZ"));

    
    double basePos[3] = {
        m_baseStationPos[0],
        m_baseStationPos[1],
        m_baseStationPos[2]
    };

    
    if (m_abort) {
        emit error("处理被用户中止");
        emit finished("");
        return;
    }
    
    
    qDebug() << "即将调用RTK处理函数，文件数量: " << filePaths.size(); 
    for (int i = 0; i < filePaths.size(); ++i) {
        qDebug() << "文件" << i << ": " << filePaths[i];
    }
    qDebug() << "基站坐标: " << basePos[0] << ", " << basePos[1] << ", " << basePos[2];
    qDebug() << "定位模式: " << m_pointMode << ", 坐标系: " << (m_use_blh_input ? "BLH" : "XYZ");
    
    
    try {
        
        m_rtkFunc(filePaths.data(), m_pointMode, basePos, m_use_blh_input);
        qDebug() << "RTK处理函数已完成执行";
    } catch (const std::exception& e) {
        emit error(QString("RTK处理异常: %1").arg(e.what()));
        emit finished("");
        return;
    } catch (...) {
        emit error("RTK处理过程中发生未知异常");
        emit finished("");
        return;
    }

    
    if (m_abort) {
        emit error("处理被用户中止");
        emit finished("");
        return;
    }

    
    QFileInfo fileInfo(m_inputFiles[1]); 
    QString expectedResultFile = fileInfo.absolutePath() + "/" + fileInfo.completeBaseName() + ".txt";
    
    if (QFile::exists(expectedResultFile)) {
        emit resultFileGenerated(expectedResultFile);
        
        emit finished(expectedResultFile);
    } else {
        emit error("无法找到结果文件");
        emit finished("");
    }
}


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_rtkDll(nullptr)
    , m_setLogCallbackFunc(nullptr)
    , m_rtkProcessFunc(nullptr)
    , m_workerThread(nullptr)
    , m_worker(nullptr)
    , m_logTimer(nullptr)
    , m_isProcessing(false)
    , m_resultsModel(nullptr)
    , m_progressDialog(nullptr)
{
    ui->setupUi(this);
    s_instance = this;

    
    ui->viewToolBar->addSeparator();
    QWidget *spacerWidget = new QWidget();
    spacerWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->viewToolBar->addWidget(spacerWidget);
    
    QLabel *logoLabel = new QLabel();
    QPixmap logoPixmap(":/icons/flexrtk_heng.png");
    
    
    if (!logoPixmap.isNull()) {
        
        int targetHeight = 32;  
        if (logoPixmap.width() > 0 && logoPixmap.height() > 0) {
            
            int targetWidth = (logoPixmap.width() * targetHeight) / logoPixmap.height();
            logoPixmap = logoPixmap.scaled(targetWidth, targetHeight, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
    }
    
    logoLabel->setPixmap(logoPixmap);
    logoLabel->setContentsMargins(8, 0, 15, 0);
    ui->viewToolBar->addWidget(logoLabel);

    
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    
    
    setAcceptDrops(true);
    
    
    m_resultsModel = new QStandardItemModel(this);
    ui->resultsTable->setModel(m_resultsModel);
    ui->resultsTable->setAlternatingRowColors(true);
    ui->resultsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->resultsTable->setSortingEnabled(true);
    
    
    m_mapWidget = ui->mapWidget;
    
    
    ui->qualityFilterCombo->setItemData(0, 0);  
    ui->qualityFilterCombo->setItemData(1, 5);  
    ui->qualityFilterCombo->setItemData(2, 4);  // DGPS/RTD(4)
    ui->qualityFilterCombo->setItemData(3, 2);  
    ui->qualityFilterCombo->setItemData(4, 1);  
    ui->qualityFilterCombo->setItemData(5, 3);  
    
    
    // ui->pointModeCombo->clear(); 
    // ui->pointModeCombo->addItem("单点定位", 0); 
    // ui->pointModeCombo->addItem("RTK定位", 1);
    ui->pointModeCombo->setItemData(0, 0); // 设置"单点定位"的值为0
    ui->pointModeCombo->setItemData(1, 1); // 设置"RTK定位"的值为1
    ui->pointModeCombo->setCurrentIndex(1);  
    
    
    ui->logLevelCombo->setItemData(0, 0);
    ui->logLevelCombo->setItemData(1, 1);
    ui->logLevelCombo->setItemData(2, 2);
    ui->logLevelCombo->setItemData(3, 3);
    ui->logLevelCombo->setItemData(4, 4);
    
    
    ui->stopButton->setEnabled(false);
    ui->stopAction->setEnabled(false);
    
    
    setupConnections();
    
    
    loadRtkDll();
    
    
    loadSettings();
    
    
    m_logTimer = new QTimer(this);
    connect(m_logTimer, &QTimer::timeout, this, &MainWindow::processPendingLogs);
    m_logTimer->start(100); 
    
    
    updateUIState(false);
    
    
    appendLogMessage(1, "欢迎使用FlexRTK精密定位系统");
    appendLogMessage(1, "软件版本: v1.0.0");
    appendLogMessage(1, "请配置参数并选择输入文件开始处理");
    
    
    QPushButton* testLogButton = new QPushButton("测试DLL日志", this);
    ui->statusBar->addPermanentWidget(testLogButton);
    connect(testLogButton, &QPushButton::clicked, this, [this](){
        appendLogMessage(1, "正在测试DLL日志回调...");
        
        QTimer::singleShot(500, this, [this](){
            if (m_rtkProcessFunc) {
                
                try {
                    const char* dummyFiles[] = {"dummy1.txt", "dummy2.txt", "dummy3.txt"};
                    double dummyPos[] = {0, 0, 0};
                    m_rtkProcessFunc(dummyFiles, 99, dummyPos, 0);
                } catch (...) {
                    appendLogMessage(2, "测试过程中发生异常，但这是预期的行为");
                }
            } else {
                appendLogMessage(4, "无法测试DLL日志回调，RTK处理函数未加载");
            }
        });
    });
    
    
    int currentMode = ui->pointModeCombo->currentData().toInt();
    bool isRtkMode = (currentMode == 1);
    ui->baseFileEdit->setEnabled(isRtkMode);
    ui->baseBrowseBtn->setEnabled(isRtkMode);
    ui->baseStationGroup->setEnabled(isRtkMode); 
    
    
    setWindowTitle(tr("FlexRTK后处理精密定位系统"));
    
    
    updateBaseStationUI();
}

MainWindow::~MainWindow()
{
    
    saveSettings();
    
    
    if (m_logTimer) {
        m_logTimer->stop();
    }
    
    
    if (m_isProcessing && m_workerThread) {
        onStopProcess();
    }
    
    
    if (m_rtkDll) {
        delete m_rtkDll;
        m_rtkDll = nullptr;
    }
    
    
    if (m_progressDialog) {
        delete m_progressDialog;
        m_progressDialog = nullptr;
    }
    
    
    s_instance = nullptr;
    
    
    delete ui;
}

void MainWindow::setupConnections()
{
    
    connect(ui->openAction, &QAction::triggered, this, &MainWindow::onOpenFiles);
    connect(ui->saveResultsAction, &QAction::triggered, this, &MainWindow::onSaveResults);
    connect(ui->exportAction, &QAction::triggered, this, &MainWindow::onExportTrajectory);
    connect(ui->exportPdfAction, &QAction::triggered, this, &MainWindow::onExportPdfReport);
    connect(ui->exitAction, &QAction::triggered, this, &QWidget::close);
    
    
    connect(ui->startAction, &QAction::triggered, this, &MainWindow::onStartProcess);
    connect(ui->stopAction, &QAction::triggered, this, &MainWindow::onStopProcess);
    connect(ui->configAction, &QAction::triggered, this, &MainWindow::onConfigureBaseStation);
    
    
    connect(ui->zoomInAction, &QAction::triggered, this, &MainWindow::onZoomIn);
    connect(ui->zoomOutAction, &QAction::triggered, this, &MainWindow::onZoomOut);
    connect(ui->zoomFitAction, &QAction::triggered, this, &MainWindow::onZoomFit);
    
    
    connect(ui->aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
    
    
    connect(ui->startButton, &QPushButton::clicked, this, &MainWindow::onStartProcess);
    connect(ui->stopButton, &QPushButton::clicked, this, &MainWindow::onStopProcess);
    connect(ui->clearLogButton, &QPushButton::clicked, this, &MainWindow::onClearLog);
    connect(ui->clearResultsButton, &QPushButton::clicked, this, &MainWindow::onClearResults);
    connect(ui->exportButton, &QPushButton::clicked, this, &MainWindow::onExportTrajectory);
    
    
    connect(ui->zoomInButton, &QPushButton::clicked, this, &MainWindow::onZoomIn);
    connect(ui->zoomOutButton, &QPushButton::clicked, this, &MainWindow::onZoomOut);
    connect(ui->zoomFitButton, &QPushButton::clicked, this, &MainWindow::onZoomFit);
    
    
    connect(ui->navBrowseBtn, &QPushButton::clicked, this, &MainWindow::on_navBrowseBtn_clicked);
    connect(ui->roverBrowseBtn, &QPushButton::clicked, this, &MainWindow::on_roverBrowseBtn_clicked);
    connect(ui->baseBrowseBtn, &QPushButton::clicked, this, &MainWindow::on_baseBrowseBtn_clicked);
    
    
    connect(ui->xyzCoordRadio, &QRadioButton::toggled, [this](bool checked) {
        if (checked) {
            ui->baseXSpin->setValue(-2273225.633);
            ui->baseYSpin->setValue(5012023.190);
            ui->baseZSpin->setValue(3213012.310);
        }
    });
    
    connect(ui->blhCoordRadio, &QRadioButton::toggled, [this](bool checked) {
        if (checked) {
            ui->baseXSpin->setValue(30.0); 
            ui->baseYSpin->setValue(114.0); 
            ui->baseZSpin->setValue(100.0); 
        }
    });
    
    
    connect(ui->pointModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            [this](int index) {
        
        int modeValue = ui->pointModeCombo->itemData(index).toInt();
        
        
        bool isRtkMode = (modeValue == 1);
        ui->baseFileEdit->setEnabled(isRtkMode);
        ui->baseBrowseBtn->setEnabled(isRtkMode);
        ui->baseStationGroup->setEnabled(isRtkMode); 
        
        
        QString modeName = ui->pointModeCombo->currentText();
        appendLogMessage(1, QString("已切换到%1模式").arg(modeName));
    });
    
    
    connect(ui->cnbFormatRadio, &QRadioButton::toggled, [this](bool checked) {
        if (checked) {
            appendLogMessage(1, "已选择CNB格式，将在处理前自动转换为RINEX 3.04格式");
            
            
            QString converterPath = QCoreApplication::applicationDirPath() + "/third_party/RinexConvert.exe";
            if (!QFile::exists(converterPath)) {
                
                converterPath = QCoreApplication::applicationDirPath() + "/RinexConvert.exe";
                if (!QFile::exists(converterPath)) {
                    appendLogMessage(3, QString("警告：未找到转换程序，请确保RinexConvert.exe在third_party目录或应用程序目录中"));
                    QMessageBox::warning(this, "转换程序缺失", 
                        QString("未找到CNB格式转换程序RinexConvert.exe，请确保它在third_party目录或应用程序目录中。"));
                }
            }
            
            
            ui->navFileLabel->setText("导航文件(可选):");
            
            
            if (ui->navFileEdit->text().trimmed().isEmpty()) {
                ui->navFileEdit->setEnabled(false);
                ui->navBrowseBtn->setEnabled(false);
            } else {
                
                if (QMessageBox::Yes == QMessageBox::question(this, "CNB格式", 
                    "CNB格式下，导航文件是可选的，将自动从观测文件中提取。\n是否清空当前导航文件?", 
                    QMessageBox::Yes | QMessageBox::No)) {
                    ui->navFileEdit->clear();
                    ui->navFileEdit->setEnabled(false);
                    ui->navBrowseBtn->setEnabled(false);
                }
            }
        } else {
            
            ui->navFileLabel->setText("导航文件:");
            ui->navFileEdit->setEnabled(true);
            ui->navBrowseBtn->setEnabled(true);
        }
    });
    
    
    connect(ui->logLevelCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onLogFilterChanged);
    
    
    connect(ui->qualityFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onQualityFilterChanged);
    
    
    setupReportButtons();
}

bool MainWindow::loadRtkDll()
{
    
    QString dllPath = QCoreApplication::applicationDirPath() + "/rtk_dll.dll";
    m_rtkDll = new QLibrary(dllPath, this);
    
    if (!m_rtkDll->load()) {
        appendLogMessage(4, "无法从应用程序目录加载RTK DLL: " + m_rtkDll->errorString());
        
        
        delete m_rtkDll;
        dllPath = QCoreApplication::applicationDirPath() + "/dll/rtk_dll.dll";
        m_rtkDll = new QLibrary(dllPath, this);
        
        if (!m_rtkDll->load()) {
            appendLogMessage(4, "无法从dll子目录加载RTK DLL: " + m_rtkDll->errorString());
            
            
            delete m_rtkDll;
            m_rtkDll = new QLibrary("rtk_dll", this);
            
            if (!m_rtkDll->load()) {
                appendLogMessage(4, "加载RTK DLL失败: " + m_rtkDll->errorString());
                QMessageBox::critical(this, "错误", "无法加载RTK DLL，请确保rtk_dll.dll文件在程序目录或系统路径中。");
                return false;
            }
        }
    }
    
    appendLogMessage(1, "成功加载RTK DLL，路径: " + dllPath);
    
    
    m_setLogCallbackFunc = (SetLogCallbackFunc)m_rtkDll->resolve("rtk_set_log_callback");
    m_rtkProcessFunc = (RtkProcessFunc)m_rtkDll->resolve("rtk_process");
    
    if (m_setLogCallbackFunc && m_rtkProcessFunc) {
        appendLogMessage(1, "成功获取DLL函数指针");
        
        
        m_setLogCallbackFunc(MainWindow::logCallback);
        
        
        appendLogMessage(1, "已设置日志回调函数，请检查下一条日志是否来自DLL");
        
        return true;
    } else {
        appendLogMessage(4, "获取DLL函数指针失败");
        if (!m_setLogCallbackFunc) {
            appendLogMessage(4, "无法获取rtk_set_log_callback函数");
        }
        if (!m_rtkProcessFunc) {
            appendLogMessage(4, "无法获取rtk_process函数");
        }
    }
    
    return false;
}

void MainWindow::logCallback(int level, const char* message)
{
    
    QMutexLocker locker(&g_logMutex);
    if (message && *message) { 
        
        QString logMsg = QString("DLL日志: %1").arg(QString::fromUtf8(message));
        g_logQueue.enqueue(qMakePair(level, logMsg));
        
        
        qDebug() << "DLL日志 [" << level << "]: " << message;
    }
}

void MainWindow::processPendingLogs()
{
    QMutexLocker locker(&g_logMutex);
    
    if (!g_logQueue.isEmpty()) {
        
        qDebug() << "处理日志队列，当前队列大小: " << g_logQueue.size();
    }
    
    while (!g_logQueue.isEmpty()) {
        QPair<int, QString> logEntry = g_logQueue.dequeue();
        
        
        int currentFilterLevel = ui->logLevelCombo->currentData().toInt();
        
        
        
        if (currentFilterLevel == 0 || logEntry.first <= currentFilterLevel) {
            
            QString styleColor;
            QString levelName;
            
            switch (logEntry.first) {
                case 1: 
                    styleColor = "color: black";
                    levelName = "信息";
                    break;
                case 2: 
                    styleColor = "color: orange";
                    levelName = "警告";
                    break;
                case 3: 
                    styleColor = "color: blue";
                    levelName = "调试";
                    break;
                case 4: 
                    styleColor = "color: red; font-weight: bold";
                    levelName = "错误";
                    break;
                default:
                    styleColor = "color: gray";
                    levelName = "未知";
            }
            
            
            QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
            
            
            QString message = logEntry.second;
            
            
            QRegularExpression ansiColorRe("\\033\\[((?:\\d+;)*)(\\d+)m");
            QRegularExpression ansiResetRe("\\033\\[0m");
            
            
            QString originalStyleColor = styleColor;
            bool hasAnsiCodes = false;
            
            if (message.contains(ansiColorRe) || message.contains(ansiResetRe)) {
                hasAnsiCodes = true;
                QString processedMessage = QString("<span style='%1'>").arg(originalStyleColor);
                int lastPos = 0;
                
                QRegularExpressionMatchIterator i = ansiColorRe.globalMatch(message);
                while (i.hasNext()) {
                    QRegularExpressionMatch match = i.next();
                    
                    
                    processedMessage += message.mid(lastPos, match.capturedStart() - lastPos);
                    
                    
                    QString allCodes = match.captured(1) + match.captured(2);
                    QStringList codes = allCodes.split(';', Qt::SkipEmptyParts);
                    
                    
                    QStringList styleList;
                    bool hasBold = false;
                    QString colorStyle;
                    
                    for (const QString &codeStr : codes) {
                        int code = codeStr.toInt();
                        
                        
                        if (code == 1) {
                            hasBold = true;
                            styleList << "font-weight: bold";
                        }
                        
                        else if (code >= 30 && code <= 37) {
                            QString color;
                            switch (code) {
                                case 30: color = "black"; break;
                                case 31: color = "red"; break;
                                case 32: color = "green"; break;
                                case 33: color = "#CCCC00"; break; 
                                case 34: color = "blue"; break;
                                case 35: color = "magenta"; break;
                                case 36: color = "cyan"; break;
                                case 37: color = "lightgray"; break;
                            }
                            colorStyle = QString("color: %1").arg(color);
                        }
                    }
                    
                    
                    if (!colorStyle.isEmpty()) {
                        styleList << colorStyle;
                    }
                    
                    
                    if (!styleList.isEmpty()) {
                        QString spanStyle = styleList.join("; ");
                        processedMessage += QString("</span><span style='%1'>").arg(spanStyle);
                    }
                    
                    lastPos = match.capturedEnd();
                }
                
                
                QRegularExpressionMatchIterator resetI = ansiResetRe.globalMatch(message);
                while (resetI.hasNext()) {
                    QRegularExpressionMatch match = resetI.next();
                    
                    
                    int matchStart = match.capturedStart();
                    if (matchStart > lastPos) {
                        processedMessage += message.mid(lastPos, matchStart - lastPos);
                    }
                    
                    
                    processedMessage += QString("</span><span style='%1'>").arg(originalStyleColor);
                    
                    lastPos = match.capturedEnd();
                }
                
                
                processedMessage += message.mid(lastPos);
                processedMessage += "</span>";
                message = processedMessage;
            }
            
            
            QString htmlMessage;
            if (hasAnsiCodes) {
                
                htmlMessage = QString("<span style='%1'>[%2] %3: </span>%4")
                                 .arg(originalStyleColor)
                                 .arg(timestamp)
                                 .arg(levelName == "未知" ? "" : levelName)
                                 .arg(message);
            } else {
                
                htmlMessage = QString("<span style='%1'>[%2] %3%4</span>")
                                 .arg(styleColor)
                                 .arg(timestamp)
                                 .arg(levelName == "未知" ? "" : levelName + ": ")
                                 .arg(message);
            }
            
            
            ui->logTextEdit->append(htmlMessage);
            
            
            ui->logTextEdit->ensureCursorVisible();
            QApplication::processEvents();
        }
    }
}

void MainWindow::appendLogMessage(int level, const QString &message)
{
    
    QMutexLocker locker(&g_logMutex);
    g_logQueue.enqueue(qMakePair(level, message));
}

void MainWindow::updateUIState(bool isProcessing)
{
    
    Q_ASSERT(QThread::currentThread() == QApplication::instance()->thread());
    
    m_isProcessing = isProcessing;
    
    ui->startAction->setEnabled(!isProcessing);
    ui->stopAction->setEnabled(isProcessing);
    
    
    ui->startButton->setEnabled(!isProcessing);
    ui->stopButton->setEnabled(isProcessing);
    
    
    int modeValue = ui->pointModeCombo->currentData().toInt();
    bool isRtkMode = (modeValue == 1);
    
    ui->navBrowseBtn->setEnabled(!isProcessing);
    ui->roverBrowseBtn->setEnabled(!isProcessing);
    ui->baseBrowseBtn->setEnabled(!isProcessing && isRtkMode); 
    ui->navFileEdit->setEnabled(!isProcessing);
    ui->roverFileEdit->setEnabled(!isProcessing);
    ui->baseFileEdit->setEnabled(!isProcessing && isRtkMode); 
    ui->pointModeCombo->setEnabled(!isProcessing);
    ui->baseStationGroup->setEnabled(!isProcessing && isRtkMode); 
    
    
    if (isProcessing) {
        statusBar()->showMessage("处理中...");
    } else {
        statusBar()->showMessage("就绪");
    }
}

void MainWindow::loadSettings()
{
    QSettings settings(QApplication::organizationName(), QApplication::applicationName());
    
    
    ui->navFileEdit->setText(settings.value("navFile", "").toString());
    ui->roverFileEdit->setText(settings.value("roverFile", "").toString());
    ui->baseFileEdit->setText(settings.value("baseFile", "").toString());
    
    
    int pointMode = settings.value("pointMode", 1).toInt();
    
    int index = -1;
    for (int i = 0; i < ui->pointModeCombo->count(); i++) {
        if (ui->pointModeCombo->itemData(i).toInt() == pointMode) {
            index = i;
            break;
        }
    }
    
    if (index != -1) {
        ui->pointModeCombo->setCurrentIndex(index);
    } else {
        
        ui->pointModeCombo->setCurrentIndex(1);
    }
    
    
    int logLevel = settings.value("logLevel", 0).toInt();
    for (int i = 0; i < ui->logLevelCombo->count(); i++) {
        if (ui->logLevelCombo->itemData(i).toInt() == logLevel) {
            ui->logLevelCombo->setCurrentIndex(i);
            break;
        }
    }
    
    
    int qualityFilter = settings.value("qualityFilter", 0).toInt();
    for (int i = 0; i < ui->qualityFilterCombo->count(); i++) {
        if (ui->qualityFilterCombo->itemData(i).toInt() == qualityFilter) {
            ui->qualityFilterCombo->setCurrentIndex(i);
            break;
        }
    }
    
    
    bool useBlh = settings.value("useBlh", false).toBool();
    if (useBlh) {
        ui->blhCoordRadio->setChecked(true);
    } else {
        ui->xyzCoordRadio->setChecked(true);
    }
    
    ui->baseXSpin->setValue(settings.value("baseX", ui->baseXSpin->value()).toDouble());
    ui->baseYSpin->setValue(settings.value("baseY", ui->baseYSpin->value()).toDouble());
    ui->baseZSpin->setValue(settings.value("baseZ", ui->baseZSpin->value()).toDouble());
    
    
    m_currentBaseStationName = settings.value("CurrentBaseStationName", "").toString();
    
    
    ui->centralTabWidget->setCurrentIndex(settings.value("activeTab", 0).toInt());
}

void MainWindow::saveSettings()
{
    QSettings settings(QApplication::organizationName(), QApplication::applicationName());
    
    
    settings.setValue("navFile", ui->navFileEdit->text());
    settings.setValue("roverFile", ui->roverFileEdit->text());
    settings.setValue("baseFile", ui->baseFileEdit->text());
    
    
    int pointMode = ui->pointModeCombo->currentData().toInt();
    settings.setValue("pointMode", pointMode);
    
    
    int logLevel = ui->logLevelCombo->currentData().toInt();
    settings.setValue("logLevel", logLevel);
    
    
    int qualityFilter = ui->qualityFilterCombo->currentData().toInt();
    settings.setValue("qualityFilter", qualityFilter);
    
    
    settings.setValue("useBlh", ui->blhCoordRadio->isChecked());
    settings.setValue("baseX", ui->baseXSpin->value());
    settings.setValue("baseY", ui->baseYSpin->value());
    settings.setValue("baseZ", ui->baseZSpin->value());
    
    
    settings.setValue("CurrentBaseStationName", m_currentBaseStationName);
    
    
    settings.setValue("activeTab", ui->centralTabWidget->currentIndex());
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    
    if (m_isProcessing) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, 
            tr("正在处理"), 
            tr("RTK处理正在进行中，确定要退出吗？"),
            QMessageBox::Yes | QMessageBox::No
        );
            
        if (reply == QMessageBox::No) {
            event->ignore();
            return;
        }
    }
    
    
    if (m_worker) {
        m_worker->setAbort(true);
    }
    
    if (m_workerThread) {
        m_workerThread->quit();
        m_workerThread->wait(1000);
    }
    
    
    event->accept();
}

void MainWindow::onStartProcess()
{
    if (m_isProcessing) {
        appendLogMessage(2, "处理已在进行中，请等待完成或停止当前处理");
        return;
    }
    
    
    onClearResults();
    
    
    int modeValue = ui->pointModeCombo->currentData().toInt();
    bool isRtkMode = (modeValue == 1);
    
    
    QString navFile = ui->navFileEdit->text().trimmed();
    QString roverFile = ui->roverFileEdit->text().trimmed();
    QString baseFile = ui->baseFileEdit->text().trimmed();
    
    
    bool isCnbFormat = ui->cnbFormatRadio->isChecked();
    
    
    if (isCnbFormat) {
        
        if (roverFile.isEmpty() || (isRtkMode && baseFile.isEmpty())) {
            QMessageBox::warning(this, "输入错误", "CNB格式下，单点定位需要流动站文件，RTK定位需要流动站和基准站文件");
            return;
        }
        
        if (!ui->navFileEdit->isEnabled()) {
            navFile = "";
            appendLogMessage(1, "CNB格式下导航文件是可选的，已自动清空导航文件路径");
        }
    } else {
        
        if (navFile.isEmpty() || roverFile.isEmpty() || (isRtkMode && baseFile.isEmpty())) {
            QMessageBox::warning(this, "输入错误", "RINEX格式下，请选择所有必要的输入文件");
            return;
        }
        
        
        if (!QFile::exists(navFile)) {
            QMessageBox::warning(this, "文件错误", "导航文件不存在: " + navFile);
            return;
        }
    }
    
    
    if (!QFile::exists(roverFile)) {
        QMessageBox::warning(this, "文件错误", "流动站观测文件不存在: " + roverFile);
        return;
    }
    
    
    if (isRtkMode && !QFile::exists(baseFile)) {
        QMessageBox::warning(this, "文件错误", "基准站观测文件不存在: " + baseFile);
        return;
    }
    
    
    if (!isRtkMode && (baseFile.isEmpty() || !QFile::exists(baseFile))) {
        baseFile = roverFile; 
        appendLogMessage(1, "单点定位模式: 不需要基准站文件，将使用虚拟占位符");
    }
    
    
    if (isCnbFormat) {
        appendLogMessage(1, "检测到选择了CNB格式，将自动转换文件");
        QApplication::processEvents(); 
        
        // 转换CNB文件，转换成功后navFile/roverFile/baseFile会被更新为转换后的文件路径
        if (!convertCnbFiles(navFile, roverFile, baseFile)) {
            QMessageBox::critical(this, "转换错误", "CNB文件转换失败，请检查日志获取详细信息");
            return;
        }
        
        QApplication::processEvents(); 
    }
    
    
    QFileInfo navInfo(navFile);
    QFileInfo roverInfo(roverFile);
    QFileInfo baseInfo(baseFile);
    
    
    QString navExt = navInfo.suffix().toLower();
    if (!navExt.contains(QRegularExpression("(nav|n|p|g|hnav|\\d{2}[npgNPG])"))) {
        QApplication::processEvents(); 
        if (QMessageBox::No == QMessageBox::warning(this, "文件格式警告", 
            "导航文件扩展名不符合常规格式，可能不是有效的导航文件。\n"
            "常见的导航文件扩展名: .nav, .N, .P, .G, .hnav, .**n, .**p, .**g等\n\n"
            "当前文件: " + navFile + "\n\n"
            "是否仍要继续？", 
            QMessageBox::Yes | QMessageBox::No)) {
            return;
        }
        QApplication::processEvents(); 
    }
    
    
    QString roverExt = roverInfo.suffix().toLower();
    QString baseExt = baseInfo.suffix().toLower();
    QRegularExpression obsPattern("(obs|o|d|\\d{2}[oO]|gps|cnb)");
    
    if (!roverExt.contains(obsPattern)) {
        QApplication::processEvents(); 
        if (QMessageBox::No == QMessageBox::warning(this, "文件格式警告", 
            "流动站文件扩展名不符合常规格式，可能不是有效的观测文件。\n"
            "常见的观测文件扩展名: .obs, .O, .d, .**o, .**O, .gps, .cnb等\n\n"
            "当前文件: " + roverFile + "\n\n"
            "是否仍要继续？", 
            QMessageBox::Yes | QMessageBox::No)) {
            return;
        }
        QApplication::processEvents(); 
    }
    
    if (!baseExt.contains(obsPattern)) {
        QApplication::processEvents(); 
        if (QMessageBox::No == QMessageBox::warning(this, "文件格式警告", 
            "基准站文件扩展名不符合常规格式，可能不是有效的观测文件。\n"
            "常见的观测文件扩展名: .obs, .O, .d, .**o, .**O, .gps, .cnb等\n\n"
            "当前文件: " + baseFile + "\n\n"
            "是否仍要继续？", 
            QMessageBox::Yes | QMessageBox::No)) {
            return;
        }
        QApplication::processEvents(); 
    }
    
    
    if (m_workerThread) {
        
        if (m_worker) {
            m_worker->disconnect();
    }
        m_workerThread->disconnect();
    
        if (m_workerThread->isRunning()) {
            
    if (m_worker) {
                m_worker->setAbort(true);
            }
            
            m_workerThread->quit();
            
            if (!m_workerThread->wait(1000)) {
                
                appendLogMessage(3, "工作线程无法正常终止，正在强制终止");
                m_workerThread->terminate();
                m_workerThread->wait(); 
            }
        }
        
        
        m_worker = nullptr;
        
        
        delete m_workerThread;
        m_workerThread = nullptr;
    }
    else if (m_worker) {
        
        m_worker->disconnect();
        delete m_worker;
        m_worker = nullptr;
    }
    
    
    if (!m_rtkProcessFunc) {
        QMessageBox::critical(this, "错误", "RTK处理函数未加载，无法进行处理");
        return;
    }
    
    
    try {
    m_workerThread = new QThread();
    m_worker = new RtkWorker(m_rtkProcessFunc);
        
        
        m_worker->setParent(nullptr);
    m_worker->moveToThread(m_workerThread);
    
    
    connect(m_workerThread, &QThread::started, m_worker, &RtkWorker::process);
    connect(m_worker, &RtkWorker::finished, this, &MainWindow::processFinished);
    connect(m_worker, &RtkWorker::error, this, &MainWindow::processError);
    connect(m_worker, &RtkWorker::resultFileGenerated, this, &MainWindow::onResultFileGenerated);
        connect(m_worker, &RtkWorker::statusUpdate, this, [this](const QString &message) {
            appendLogMessage(1, message);
        });
        
        
        connect(m_worker, &RtkWorker::finished, m_worker, &QObject::deleteLater);
    connect(m_workerThread, &QThread::finished, m_worker, &QObject::deleteLater);
        connect(m_workerThread, &QThread::finished, m_workerThread, &QObject::deleteLater);
    
        
    QStringList inputFiles;
    inputFiles << navFile << roverFile << baseFile;
    
    
    double basePos[3] = {
        ui->baseXSpin->value(),
        ui->baseYSpin->value(),
        ui->baseZSpin->value()
    };
    
        
        int modeValue = ui->pointModeCombo->currentData().toInt();
        
        if (modeValue != 0 && modeValue != 1) {
            appendLogMessage(2, QString("警告：当前定位模式值(%1)超出DLL支持范围(0-1)，将使用默认RTK定位模式(1)").arg(modeValue));
            modeValue = 1; 
        }
        
        
        int useBlh = ui->blhCoordRadio->isChecked() ? 1 : 0;
        
        
        m_worker->setParameters(inputFiles, modeValue, basePos, useBlh);
    
    
    updateUIState(true);
    
    
    QDateTime startTime = QDateTime::currentDateTime();
    appendLogMessage(1, "开始处理 - " + startTime.toString("yyyy-MM-dd hh:mm:ss"));
    appendLogMessage(1, "导航文件: " + navFile);
    appendLogMessage(1, "流动站文件: " + roverFile);
    appendLogMessage(1, "基准站文件: " + baseFile);
        
        
        QString modeText = ui->pointModeCombo->currentText();
        appendLogMessage(1, QString("定位模式: %1 (值=%2)").arg(modeText).arg(modeValue));
    
    QString coordType = ui->blhCoordRadio->isChecked() ? "BLH" : "XYZ";
    appendLogMessage(1, QString("基准站位置 (%1): %2, %3, %4")
                  .arg(coordType)
                   .arg(ui->baseXSpin->value())
                   .arg(ui->baseYSpin->value())
                   .arg(ui->baseZSpin->value()));
    
        
        QApplication::processEvents();
        
        
    m_workerThread->start();
    }
    catch (const std::exception& e) {
        QMessageBox::critical(this, "错误", QString("创建处理线程失败: %1").arg(e.what()));
        
        if (m_worker) {
            delete m_worker;
            m_worker = nullptr;
        }
        if (m_workerThread) {
            delete m_workerThread;
            m_workerThread = nullptr;
        }
        updateUIState(false);
    }
}

void MainWindow::onStopProcess()
{
    if (!m_isProcessing) {
        return;
    }
    
    if (!m_workerThread || !m_worker) {
        
        updateUIState(false);
        return;
    }
    
    appendLogMessage(2, "用户中止了处理...");
    
    
    m_worker->setAbort(true);
    
    
    m_workerThread->quit();
    
    
    if (!m_workerThread->wait(5000)) { 
        appendLogMessage(3, "工作线程未能正常终止，强制终止...");
        m_workerThread->terminate();
        m_workerThread->wait();
    }
    
    
    
    m_worker = nullptr;
    m_workerThread = nullptr;
    
    
    updateUIState(false);
}

void MainWindow::processFinished(const QString &outputFile)
{
    
    Q_ASSERT(QThread::currentThread() == QApplication::instance()->thread());
    
    appendLogMessage(1, "处理完成");
    
    
    m_worker = nullptr;
    m_workerThread = nullptr;
    
    
    updateUIState(false);
    
    
    
    if (!outputFile.isEmpty() && outputFile != m_currentResultFile) {
        onResultFileGenerated(outputFile);
    }
}

void MainWindow::processError(const QString &errorMessage)
{
    
    Q_ASSERT(QThread::currentThread() == QApplication::instance()->thread());
    
    appendLogMessage(4, "处理错误: " + errorMessage);
    
    
    m_worker = nullptr;
    m_workerThread = nullptr;
    
    
    updateUIState(false);
    
    QMessageBox::critical(this, "处理错误", errorMessage);
}

void MainWindow::onResultFileGenerated(const QString &filePath)
{
    
    if (isFileAlreadyLoaded(filePath)) {
        appendLogMessage(1, "检测到结果文件已加载，跳过重复加载: " + filePath);
        return;
    }
    
    m_currentResultFile = filePath;
    appendLogMessage(1, "生成结果文件: " + filePath);
    
    
    if (!QFile::exists(filePath)) {
        appendLogMessage(4, "结果文件不存在: " + filePath);
        return;
    }
    
    
    QFile file(filePath);
    bool hasData = false;
    
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        bool dataStarted = false;
        int nonEmptyDataLines = 0;
        
        while (!in.atEnd() && nonEmptyDataLines < 1) {
            QString line = in.readLine();
            
            
            if (!dataStarted && line.contains("LocalDate") && line.contains("LocalTime")) {
                dataStarted = true;
                continue;
            }
            
            
            if (dataStarted) {
                QStringList fields = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
                if (fields.size() >= 14) {
                    nonEmptyDataLines++;
                    hasData = true;
                }
            }
        }
        file.close();
    }
    
    if (!hasData) {
        appendLogMessage(2, "警告: 结果文件无有效数据或为空: " + filePath);
        
        QMessageBox::warning(this, "数据加载警告", "结果文件无有效数据或为空，轨迹图和统计将保持不变。");
        return;
    }
    
    if (loadResultFile(filePath)) {
        appendLogMessage(1, "结果文件加载成功");
        
        m_lastLoadTime = QDateTime::currentDateTime();
    } else {
        appendLogMessage(4, "无法加载结果文件: " + filePath);
    }
}


bool MainWindow::isFileAlreadyLoaded(const QString &filePath) const
{
    
    if (filePath != m_currentResultFile) {
        return false;
    }
    
    
    if (m_statistics.getTotalPoints() == 0) {
        return false;
    }
    
    
    if (m_lastLoadTime.isValid() && m_lastLoadTime.secsTo(QDateTime::currentDateTime()) < 30) {
        return true;
    }
    
    return false;
}

bool MainWindow::loadResultFile(const QString &fileName)
{
    
    if (!QFile::exists(fileName)) {
        appendLogMessage(3, "结果文件不存在: " + fileName);
        return false;
    }
    
    appendLogMessage(1, "开始加载结果文件: " + fileName);
    QFileInfo fileInfo(fileName);
    qint64 fileSize = fileInfo.size();
    appendLogMessage(1, QString("文件大小: %1 KB").arg(fileSize / 1024));
    
    
    if (fileSize > 5 * 1024 * 1024) { 
        appendLogMessage(2, QString("检测到较大文件(%1 MB)，处理可能需要较长时间，请耐心等待...").arg(fileSize / (1024.0 * 1024.0), 0, 'f', 2));
    }
    
    
    m_resultsModel->removeRows(0, m_resultsModel->rowCount());
    m_positionData.clear();
    m_statistics.reset();
    m_mapWidget->clearTrack();  
    
    
    if (m_mapWidget) {
        m_mapWidget->setFilterMask(0x1F); 
        ui->qualityFilterCombo->setCurrentIndex(0); // 设置UI过滤器为"全部"
    }
    
    
    m_currentResultFile = fileName;
    
    
    QStringList headers = {"日期", "时间", "纬度", "经度", "高度", "东向速度", "北向速度", "上向速度", "定位质量", "卫星数", "PDOP"};
    m_resultsModel->setHorizontalHeaderLabels(headers);
    
    appendLogMessage(1, "正在打开结果文件...");
    
    QElapsedTimer timer;
    timer.start();
    
    
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        appendLogMessage(3, "无法打开结果文件: " + fileName);
        return false;
    }
    
    
    appendLogMessage(1, "正在统计文件行数...");
    QElapsedTimer lineCountTimer;
    lineCountTimer.start();
    
    int totalLines = 0;
    
    char buffer[65536];
    qint64 lineLength;
    
    while ((lineLength = file.readLine(buffer, sizeof(buffer))) > 0) {
            totalLines++;
            
            
            if (totalLines % 1000000 == 0) {
                appendLogMessage(1, QString("已统计 %1 行...").arg(totalLines));
                QApplication::processEvents(); 
            }
        }
    
        qint64 lineCountTimeMs = lineCountTimer.elapsed();
        appendLogMessage(1, QString("文件共有 %1 行数据，统计耗时 %2 秒").arg(totalLines).arg(lineCountTimeMs / 1000.0, 0, 'f', 1));
    
    
    file.seek(0);
    
    
    m_positionData.reserve(totalLines);
    m_resultsModel->setRowCount(totalLines);
    
    int rowCount = 0;
    int processedLines = 0;
    bool dataStarted = false;
    
    appendLogMessage(1, "开始解析数据...");
    appendLogMessage(2, "根据文件大小，此过程可能需要几分钟，请耐心等待...");
    
    
    int progressInterval;
    if (totalLines > 1000000) {
        progressInterval = totalLines / 10; 
    } else if (totalLines > 100000) {
        progressInterval = totalLines / 20; 
    } else {
        progressInterval = qMax(1, totalLines / 30); 
    }
    
    QElapsedTimer readTimer;
    readTimer.start();
    
    
    QTextStream in(&file);
    
    
    in.setAutoDetectUnicode(true);
    
    
    while (!in.atEnd()) {
        QString line = in.readLine();
        processedLines++;
        
        
        if (processedLines % progressInterval == 0) {
            double percent = (processedLines * 100.0 / totalLines);
            qint64 elapsedMs = readTimer.elapsed();
            double estimatedTotalSec = (elapsedMs / 1000.0) * totalLines / processedLines;
            double remainingSec = estimatedTotalSec - elapsedMs / 1000.0;
            
            appendLogMessage(1, QString("正在处理数据: %1/%2 行 (%3%), 已用时 %4 秒, 预计还需 %5 秒")
                            .arg(processedLines)
                            .arg(totalLines)
                            .arg(percent, 0, 'f', 1)
                            .arg(elapsedMs / 1000.0, 0, 'f', 1)
                            .arg(remainingSec > 0 ? remainingSec : 0, 0, 'f', 1));
                            
            QApplication::processEvents(); 
        }
        
        
        if (!dataStarted) {
            if (line.contains("LocalDate") && line.contains("LocalTime")) {
                dataStarted = true;
                appendLogMessage(1, "找到数据头，开始解析数据内容...");
                continue;  
            }
            continue;
        }
        
        
        QStringList fields = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        
        
        if (fields.size() >= 14) {
            
            QList<QStandardItem*> rowItems;
            for (int i = 0; i < headers.size(); ++i) {
                if (i < fields.size()) {
                    rowItems.append(new QStandardItem(fields[i]));
                } else {
                    rowItems.append(new QStandardItem(""));
                }
            }
            m_resultsModel->insertRow(rowCount, rowItems);
            
            
            double lat = fields[2].toDouble();
            double lon = fields[3].toDouble();
            double height = fields[4].toDouble();
            double vEast = fields[7].toDouble();
            double vNorth = fields[8].toDouble();
            double vUp = fields[9].toDouble();
            int quality = fields[10].toInt();
            int satellites = fields[11].toInt();
            
            
            m_statistics.addResult(lat, lon, height, vEast, vNorth, vUp, quality, satellites);
            
            
            PositionPoint point;
            point.time = QDateTime::fromString(fields[0] + " " + fields[1], "yyyy/MM/dd HH:mm:ss.zzz");
            point.latitude = lat;
            point.longitude = lon;
            point.height = height;
            point.velocityEast = vEast;
            point.velocityNorth = vNorth;
            point.velocityUp = vUp;
            point.quality = quality;
            point.satelliteCount = satellites;
            
            m_positionData.append(point);
            
            rowCount++;
        }
    }
    
    file.close();
    
    qint64 elapsedMs = timer.elapsed();
    appendLogMessage(1, QString("数据解析完成，共处理 %1 行有效数据，耗时 %2 秒").arg(rowCount).arg(elapsedMs / 1000.0, 0, 'f', 1));
    
    appendLogMessage(1, "正在更新轨迹显示...");
    
    if (!m_positionData.isEmpty()) {
        m_mapWidget->setTrackData(m_positionData);
        appendLogMessage(1, QString("轨迹数据已加载，共 %1 个点").arg(m_positionData.size()));
    }
    
    appendLogMessage(1, "正在更新统计信息...");
    
    updateStatistics();
    
    appendLogMessage(1, "正在调整地图视图...");
    
    m_mapWidget->fitToTrack();
    
    
    ui->centralTabWidget->setCurrentIndex(1);  
    
    appendLogMessage(1, QString("结果文件加载完成，总耗时 %1 秒").arg(timer.elapsed() / 1000.0, 0, 'f', 1));
    
    
    if (m_resultsModel && m_resultsModel->rowCount() > 0) {
        m_exportPdfButton->setEnabled(true);
    } else {
        m_exportPdfButton->setEnabled(false);
    }
    
    return true;
}

void MainWindow::updateStatistics()
{
    
    ui->totalPointsLabel->setText(QString::number(m_statistics.getTotalPoints()));
    ui->fixedPointsLabel->setText(QString::number(m_statistics.getPointsByQuality(1)));
    ui->floatPointsLabel->setText(QString::number(m_statistics.getPointsByQuality(2)));
    ui->singlePointsLabel->setText(QString::number(m_statistics.getPointsByQuality(5)));
    
    
    ui->fixedRateLabel->setText(QString("%1%").arg(m_statistics.getFixedRate(), 0, 'f', 1));
    ui->floatRateLabel->setText(QString("%1%").arg(m_statistics.getFloatRate(), 0, 'f', 1));
    ui->singleRateLabel->setText(QString("%1%").arg(m_statistics.getSingleRate(), 0, 'f', 1));
    
    
    ui->meanSpeedLabel->setText(QString("%1 m/s").arg(m_statistics.getMeanSpeed(), 0, 'f', 3));
    ui->maxSpeedLabel->setText(QString("%1 m/s").arg(m_statistics.getMaxSpeed(), 0, 'f', 3));
    ui->vertSpeedLabel->setText(QString("%1 m/s").arg(m_statistics.getVerticalSpeed(), 0, 'f', 3));
    ui->motionStateLabel->setText(m_statistics.getMotionStateString());
    
    
    if (m_statistics.getMotionState() == MotionState::FLYING) {
        ui->motionStateLabel->setStyleSheet("color: #9900cc; font-weight: bold; background-color: #f0e6ff;");
    } else if (m_statistics.getMotionState() == MotionState::GROUND) {
        ui->motionStateLabel->setStyleSheet("color: #006600; font-weight: bold; background-color: #e6ffe6;");
    } else {
        ui->motionStateLabel->setStyleSheet("color: #9900cc; font-weight: bold;");
    }
    
    
    ui->meanHeightLabel->setText(QString("%1 m").arg(m_statistics.getMeanHeight(), 0, 'f', 3));
    ui->stdHeightLabel->setText(QString("%1 m").arg(m_statistics.getStdDevHeight(), 0, 'f', 3));
}

void MainWindow::onOpenFiles()
{
    QFileDialog dialog(this, "选择输入文件");
    dialog.setFileMode(QFileDialog::ExistingFiles);
    dialog.setNameFilter("GNSS文件 (*.??[OoPpNnGg] *.*[OoPpNnGg] *.obs *.nav *.gps *.cnb);;所有文件 (*.*)");
    
    if (dialog.exec()) {
        QStringList files = dialog.selectedFiles();
        if (files.isEmpty()) {
            return;
        }
        
        
        for (const QString &file : files) {
            QFileInfo info(file);
            QString suffix = info.suffix().toLower();
            
            if (suffix.endsWith('p')) {
                ui->navFileEdit->setText(file);
            } else if (suffix.endsWith('o')) {
                
                if (info.fileName().contains("base", Qt::CaseInsensitive)) {
                    ui->baseFileEdit->setText(file);
                } else {
                    ui->roverFileEdit->setText(file);
                }
            }
        }
    }
}

void MainWindow::onSaveResults()
{
    if (m_currentResultFile.isEmpty() || m_statistics.getTotalPoints() == 0) {
        QMessageBox::warning(this, "保存错误", "没有可保存的结果数据。");
        return;
    }
    
    QString fileName = QFileDialog::getSaveFileName(this, "保存结果文件",
                                                  QFileInfo(m_currentResultFile).path(),
                                                  "文本文件 (*.txt);;CSV文件 (*.csv);;所有文件 (*.*)");
    
    if (fileName.isEmpty()) {
        return;
    }
    
    QFile inputFile(m_currentResultFile);
    if (!inputFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "保存错误", "无法读取原始结果文件。");
        inputFile.close();
        return;
    }
    
    QFile outputFile(fileName);
    if (!outputFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "保存错误", "无法创建输出文件。");
        inputFile.close();
        return;
    }
    
    QTextStream in(&inputFile);
    QTextStream out(&outputFile);
    
    
    while (!in.atEnd()) {
        out << in.readLine() << "\n";
    }
    
    inputFile.close();
    outputFile.close();
    
    appendLogMessage(1, "结果已保存到: " + fileName);
}

void MainWindow::onExportTrajectory()
{
    if (m_statistics.getTotalPoints() == 0) {
        QMessageBox::warning(this, "导出错误", "没有可导出的轨迹数据。");
        return;
    }
    
    QString fileName = QFileDialog::getSaveFileName(this, "导出轨迹",
                                                  QFileInfo(m_currentResultFile).path(),
                                                  "CSV文件 (*.csv);;KML文件 (*.kml);;所有文件 (*.*)");
    
    if (fileName.isEmpty()) {
        return;
    }
    
    QFileInfo fileInfo(fileName);
    QString extension = fileInfo.suffix().toLower();
    
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "导出错误", "无法创建输出文件。");
        return;
    }
    
    QTextStream out(&file);
    
    
    if (extension == "kml") {
        
        out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
        out << "<kml xmlns=\"http://www.opengis.net/kml/2.2\">\n";
        out << "<Document>\n";
        out << "  <name>RTK轨迹</name>\n";
        out << "  <description>Flex RTK精密定位系统导出的轨迹</description>\n";
        
        
        QMap<int, QString> qualityColors;
        qualityColors[1] = "ff0000ff"; 
        qualityColors[2] = "ff00a5ff"; 
        qualityColors[3] = "ff00ffff"; 
        qualityColors[4] = "ff008000"; 
        qualityColors[5] = "ffff0000"; 
        
        for (auto it = qualityColors.begin(); it != qualityColors.end(); ++it) {
            out << "  <Style id=\"quality" << it.key() << "\">\n";
            out << "    <IconStyle>\n";
            out << "      <color>" << it.value() << "</color>\n";
            out << "      <scale>0.8</scale>\n";
            out << "      <Icon>\n";
            out << "        <href>http://maps.google.com/mapfiles/kml/shapes/placemark_circle.png</href>\n";
            out << "      </Icon>\n";
            out << "    </IconStyle>\n";
            out << "  </Style>\n";
        }
        
        
        for (int row = 0; row < m_resultsModel->rowCount(); ++row) {
            QString date = m_resultsModel->data(m_resultsModel->index(row, 0)).toString();
            QString time = m_resultsModel->data(m_resultsModel->index(row, 1)).toString();
            double lat = m_resultsModel->data(m_resultsModel->index(row, 2)).toDouble();
            double lon = m_resultsModel->data(m_resultsModel->index(row, 3)).toDouble();
            double height = m_resultsModel->data(m_resultsModel->index(row, 4)).toDouble();
            int quality = m_resultsModel->data(m_resultsModel->index(row, 10)).toInt();
            
            out << "  <Placemark>\n";
            out << "    <name>点 " << (row + 1) << "</name>\n";
            out << "    <description>时间: " << date << " " << time
                << "\n纬度: " << lat
                << "\n经度: " << lon
                << "\n高程: " << height
                << "\n质量: " << quality
                << "</description>\n";
            out << "    <styleUrl>#quality" << quality << "</styleUrl>\n";
            out << "    <Point>\n";
            out << "      <coordinates>" << lon << "," << lat << "," << height << "</coordinates>\n";
            out << "    </Point>\n";
            out << "  </Placemark>\n";
        }
        
        out << "</Document>\n";
        out << "</kml>\n";
    } else {
        
        out << "日期,时间,纬度,经度,高程,北坐标,东坐标,东向速度,北向速度,垂直速度,定位质量,卫星数,GPS时间,GPS周\n";
        
        for (int row = 0; row < m_resultsModel->rowCount(); ++row) {
            QStringList rowData;
            for (int col = 0; col < m_resultsModel->columnCount(); ++col) {
                rowData << m_resultsModel->data(m_resultsModel->index(row, col)).toString();
            }
            out << rowData.join(",") << "\n";
        }
    }
    
    file.close();
    appendLogMessage(1, "轨迹已导出到: " + fileName);
}

void MainWindow::onConfigureBaseStation()
{
    BaseStationConfigDialog dialog(this);
    
    
    dialog.setCurrentCoordinate(
        ui->blhCoordRadio->isChecked(),
        ui->baseXSpin->value(),
        ui->baseYSpin->value(),
        ui->baseZSpin->value()
    );
    
    
    if (dialog.exec() == QDialog::Accepted) {
        // 如果用户选择了"关闭对话框后更新主界面"选项
        
        bool isBlh;
        double x, y, z;
        dialog.getSelectedCoordinate(isBlh, x, y, z);
        
        
        QString stationName = dialog.getSelectedName();
        if (!stationName.isEmpty()) {
            m_currentBaseStationName = stationName;
        }
        
        
        updateBaseStationConfigInUI(m_currentBaseStationName, isBlh, x, y, z);
        
        
        statusBar()->showMessage(QString("已应用基准站配置: %1").arg(m_currentBaseStationName.isEmpty() ? "当前配置" : m_currentBaseStationName), 3000);
    }
}

void MainWindow::updateBaseStationUI()
{
    
    
    QLabel *baseStationNameLabel = new QLabel(ui->baseStationGroup);
    baseStationNameLabel->setObjectName("baseStationNameLabel");
    baseStationNameLabel->setText(QString("当前配置: %1").arg(m_currentBaseStationName.isEmpty() ? "当前配置" : m_currentBaseStationName));
    baseStationNameLabel->setStyleSheet("color: blue; font-weight: bold;");
    
    
    QLayout *layout = ui->baseStationGroup->layout();
    if (layout) {
        dynamic_cast<QVBoxLayout*>(layout)->insertWidget(0, baseStationNameLabel);
    }
    
    
    QPushButton *configButton = new QPushButton("管理", ui->baseStationGroup);
    configButton->setObjectName("baseStationConfigButton");
    configButton->setToolTip("管理基准站坐标配置");
    configButton->setMaximumWidth(60);
    
    
    if (ui->coordTypeLayout) {
        ui->coordTypeLayout->addWidget(configButton);
    }
    
    
    connect(configButton, &QPushButton::clicked, this, &MainWindow::onConfigureBaseStation);
}

void MainWindow::updateBaseStationConfigInUI(const QString &name, bool isBlh, double x, double y, double z)
{
    
    if (isBlh) {
        ui->blhCoordRadio->setChecked(true);
    } else {
        ui->xyzCoordRadio->setChecked(true);
    }
    
    
    ui->baseXSpin->setValue(x);
    ui->baseYSpin->setValue(y);
    ui->baseZSpin->setValue(z);
    
    
    QLabel *nameLabel = findChild<QLabel*>("baseStationNameLabel");
    if (nameLabel) {
        nameLabel->setText(QString("当前配置: %1").arg(name.isEmpty() ? "当前配置" : name));
    }
    
    
    QSettings settings(QApplication::organizationName(), QApplication::applicationName());
    settings.setValue("CurrentBaseStationName", name);
}

void MainWindow::onClearLog()
{
    ui->logTextEdit->clear();
}

void MainWindow::onClearResults()
{
    
    if (QThread::currentThread() != QApplication::instance()->thread()) {
        QMetaObject::invokeMethod(this, "onClearResults", Qt::BlockingQueuedConnection);
        return;
    }
    
    m_resultsModel->clear();
    m_resultsModel->setHorizontalHeaderLabels(QStringList() << "日期" << "时间" << "纬度" << "经度" << "高程" << "北坐标" << "东坐标"
                                         << "东向速度" << "北向速度" << "垂直速度" << "定位质量" << "卫星数" << "GPS时间" << "GPS周");
    m_mapWidget->clearTrack();
    m_statistics.reset();
    m_positionData.clear();
    m_currentResultFile.clear();
    
    updateStatistics();
    
    appendLogMessage(1, "结果已清除");
    
    
    m_exportPdfButton->setEnabled(false);
}

void MainWindow::onLogFilterChanged()
{
    
    ui->logTextEdit->clear();
    
    
    appendLogMessage(1, "欢迎使用Flex RTK精密定位系统");
    appendLogMessage(1, "软件版本: v1.0.0");
    appendLogMessage(1, "请配置参数并选择输入文件开始处理");
}

void MainWindow::onQualityFilterChanged()
{
    int qualityFilter = ui->qualityFilterCombo->currentData().toInt();
    
    
    if (m_mapWidget) {
        int filterMask = 0;
        
        
        if (qualityFilter == 0) { 
            filterMask = 0x1F; 
        } else if (qualityFilter == 5) { 
            filterMask = 0x10; 
        } else if (qualityFilter == 4) { 
            filterMask = 0x08; 
        } else if (qualityFilter == 3) { 
            filterMask = 0x04; 
        } else if (qualityFilter == 2) { 
            filterMask = 0x02; 
        } else if (qualityFilter == 1) { 
            filterMask = 0x01; 
        }
        
        m_mapWidget->setFilterMask(filterMask);
        
        
        if (m_resultsModel) {
            
        }
    }
}

void MainWindow::onZoomIn()
{
    
}

void MainWindow::onZoomOut()
{
    
}

void MainWindow::onZoomFit()
{
    m_mapWidget->fitToTrack();
}

void MainWindow::onAbout()
{
    
    QDialog aboutDialog(this);
    aboutDialog.setWindowTitle("关于 FlexRTK");
    aboutDialog.setFixedSize(600, 480);
    aboutDialog.setWindowIcon(QIcon(":/icons/flexrtkk.png"));
    
    
    QVBoxLayout *mainLayout = new QVBoxLayout(&aboutDialog);
    
    
    QHBoxLayout *headerLayout = new QHBoxLayout();
    QLabel *logoLabel = new QLabel();
    logoLabel->setFixedSize(100, 50);
    logoLabel->setPixmap(QPixmap(":/icons/flexrtk_heng.png").scaled(100, 50, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logoLabel->setAlignment(Qt::AlignCenter);
    
    
    QLabel *titleLabel = new QLabel();
    titleLabel->setText("<h1 style='color:#2E64FE;'>FlexRTK</h1>"
                      "<h3 style='color:#5e5e5e;'>灵活的高精度RTK定位解决方案</h3>"
                      "<p style='margin-top:5px;'>版本 1.0.0 (Build 20251010)</p>");
    
    headerLayout->addWidget(logoLabel);
    headerLayout->addWidget(titleLabel, 1);
    mainLayout->addLayout(headerLayout);
    
    
    QFrame *line = new QFrame();
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(line);
    
    
    QTabWidget *tabWidget = new QTabWidget();
    
    
    QWidget *aboutTab = new QWidget();
    QVBoxLayout *aboutLayout = new QVBoxLayout(aboutTab);
    
    QLabel *aboutContent = new QLabel(aboutTab);
    aboutContent->setWordWrap(true);
    aboutContent->setOpenExternalLinks(true);
    aboutContent->setText(
        "<p><b>FlexRTK</b> 是一款开源的高精度实时动态(RTK)全球卫星导航定位解算软件。</p>"
        "<p>本软件支持多种GNSS系统，包括GPS、GLONASS、北斗、Galileo等，并提供完整的数据处理、可视化和分析功能。</p>"
        "<p><b>主要功能：</b></p>"
        "<ul>"
        "<li>支持多种GNSS观测数据处理</li>"
        "<li>精确的RTK定位算法</li>"
        "<li>实时轨迹绘制与分析</li>"
        "<li>多种坐标系支持与转换</li>"
        "<li>解算结果导出与报告生成</li>"
        "</ul>"
        "<p><b>开发者信息：</b>Huichao Liu (刘慧超) <a href='mailto:1376542071@qq.com'>1376542071@qq.com</a></p>"
        "<p><b>微信公众号：</b>不知名的导航员</p>"
        "<p>项目开源发布，欢迎贡献和反馈。</p>"
    );
    
    aboutLayout->addWidget(aboutContent);
    aboutLayout->addStretch();
    
    
    QWidget *disclaimerTab = new QWidget();
    QVBoxLayout *disclaimerLayout = new QVBoxLayout(disclaimerTab);
    
    QTextEdit *disclaimerText = new QTextEdit(disclaimerTab);
    disclaimerText->setReadOnly(true);
    disclaimerText->setText(
        "开源许可证\n\n"
        "本软件为开源软件，发布于GitHub及其他开源平台。\n\n"
        "免责声明\n\n"
        "1. 本软件提供\"按原样\"提供，不附带任何明示或暗示的保证。\n"
        "2. 开发者对因使用本软件而造成的任何直接或间接损失不承担责任。\n"
        "3. 本软件用于教学、科研和商业用途，用户自行承担使用风险。\n"
        "4. 使用本软件前，请确保您了解并同意本免责声明的所有内容。\n"
        "5. 禁止将本软件用于任何非法目的。\n"
        "6. 本软件基于开源社区资源开发，遵循相应的开源许可证协议。\n"
        "7. 本软件不对数据处理结果的准确性做出任何保证。\n"
        "8. 在使用本软件进行关键任务前，请进行充分的测试和验证。\n\n"
        "用户使用本软件即表示接受本免责声明的全部内容。"
    );
    
    disclaimerLayout->addWidget(disclaimerText);
    
    
    QWidget *specsTab = new QWidget();
    QVBoxLayout *specsLayout = new QVBoxLayout(specsTab);
    
    QLabel *specsContent = new QLabel(specsTab);
    specsContent->setWordWrap(true);
    specsContent->setText(
        "<p><b>技术规格</b></p>"
        "<p><b>支持的GNSS系统：</b> GPS, GLONASS, BeiDou, Galileo, QZSS, IRNSS</p>"
        "<p><b>定位精度：</b></p>"
        "<ul>"
        "<li>静态测量：水平 ±(2.5mm + 0.5ppm)，垂直 ±(5mm + 0.5ppm)</li>"
        "<li>动态测量：水平 ±(8mm + 1ppm)，垂直 ±(15mm + 1ppm)</li>"
        "</ul>"
        "<p><b>数据处理能力：</b> 支持长基线、复杂地形、高频率观测数据</p>"
        "<p><b>支持格式：</b> RINEX 2.x/3.x, RTCM 2.x/3.x, NMEA 0183</p>"
        "<p><b>坐标系统：</b> WGS84, CGCS2000, ITRF及各地方坐标系</p>"
        "<p><b>系统要求：</b> Windows 10/11, 4GB RAM, 1GB磁盘空间</p>"
    );
    
    specsLayout->addWidget(specsContent);
    specsLayout->addStretch();
    
    
    tabWidget->addTab(aboutTab, "产品信息");
    tabWidget->addTab(specsTab, "技术规格");
    tabWidget->addTab(disclaimerTab, "声明与许可");
    
    mainLayout->addWidget(tabWidget);
    
    
    QLabel *copyrightLabel = new QLabel();
    copyrightLabel->setText("<p style='color:#5e5e5e; text-align:center;'>"
                         "© 2025 FlexRTK Open Source Project.<br>"
                         "开源发布于GitHub平台</p>");
    copyrightLabel->setAlignment(Qt::AlignCenter);
    
    mainLayout->addWidget(copyrightLabel);
    
    
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    QPushButton *okButton = new QPushButton("确定");
    okButton->setFixedWidth(100);
    buttonLayout->addStretch();
    buttonLayout->addWidget(okButton);
    buttonLayout->addStretch();
    
    mainLayout->addLayout(buttonLayout);
    
    
    QObject::connect(okButton, &QPushButton::clicked, &aboutDialog, &QDialog::accept);
    
    
    aboutDialog.exec();
}

void MainWindow::on_comboBoxDynamicsModel_activated(int index)
{

}

void MainWindow::clearTrack()
{
    m_mapWidget->clearTrack();
}

void MainWindow::addTrajectoryPoint(double lon, double lat, int quality)
{
    PositionPoint point;
    point.longitude = lon;
    point.latitude = lat;
    point.quality = quality;
    m_positionData.append(point);
    m_mapWidget->setTrackData(m_positionData);
}


void MainWindow::on_buttonBrowseNavFile_clicked() {
    onOpenFiles();
}

void MainWindow::on_buttonBrowseRoverFile_clicked() {
    QString file = QFileDialog::getOpenFileName(this, "选择流动站观测文件", 
                                              QString(), "观测文件 (*.???O *.???o);;所有文件 (*.*)");
    if (!file.isEmpty()) {
        ui->roverFileEdit->setText(file);
    }
}

void MainWindow::on_buttonBrowseBaseFile_clicked() {
    QString file = QFileDialog::getOpenFileName(this, "选择基准站观测文件", 
                                              QString(), "观测文件 (*.???O *.???o);;所有文件 (*.*)");
    if (!file.isEmpty()) {
        ui->baseFileEdit->setText(file);
    }
}

void MainWindow::on_buttonBrowseOutputDir_clicked() {
    QString dir = QFileDialog::getExistingDirectory(this, "选择输出目录", QString());
    if (!dir.isEmpty()) {
        
    }
}

void MainWindow::on_buttonSaveConfig_clicked() {
    
}

void MainWindow::on_buttonLoadConfig_clicked() {
    
}

void MainWindow::on_actionSaveConfig_triggered() {
    on_buttonSaveConfig_clicked();
}

void MainWindow::on_actionLoadConfig_triggered() {
    on_buttonLoadConfig_clicked();
}

void MainWindow::on_buttonStartProcess_clicked()
{
    
    onStartProcess();
}

void MainWindow::on_actionStartProcess_triggered() {
    onStartProcess();
}

void MainWindow::on_actionStopProcess_triggered() {
    onStopProcess();
}

void MainWindow::on_buttonClearLog_clicked()
{
    
    onClearLog();
}

void MainWindow::on_buttonSaveLog_clicked() {
    
}

void MainWindow::on_buttonExportResults_clicked() {
    onExportTrajectory();
}

void MainWindow::on_actionExportResults_triggered() {
    onExportTrajectory();
}

void MainWindow::on_checkBoxFixed_clicked() {
    updateStatistics();
}

void MainWindow::on_checkBoxFloat_clicked() {
    updateStatistics();
}

void MainWindow::on_checkBoxDGPS_clicked() {
    updateStatistics();
}

void MainWindow::on_checkBoxSingle_clicked() {
    updateStatistics();
}

void MainWindow::on_buttonZoomFit_clicked()
{
    
    onZoomFit();
}

void MainWindow::on_buttonScreenshot_clicked() {
    
}

void MainWindow::on_actionShowTrack_triggered() {
    
}

void MainWindow::on_comboBoxChartType_currentIndexChanged(int index) {
    
}

void MainWindow::on_buttonExportChart_clicked() {
    
}

void MainWindow::on_actionViewResults_triggered() {
    
}

void MainWindow::on_actionOptions_triggered() {
    
}

void MainWindow::on_actionHelp_triggered() {
    
}

void MainWindow::on_actionAbout_triggered() {
    onAbout();
}

void MainWindow::on_actionExit_triggered() {
    close();
}

void MainWindow::processProgressUpdated(int progress)
{
    
    statusBar()->showMessage(QString("处理中... %1%").arg(progress));
}

void MainWindow::on_startButton_clicked()
{
    
    onStartProcess();
}

void MainWindow::on_zoomFitButton_clicked()
{
    
    onZoomFit();
}

void MainWindow::on_clearLogButton_clicked()
{
    
    onClearLog();
}

void MainWindow::on_stopButton_clicked()
{
    
    onStopProcess();
}

void MainWindow::on_zoomInButton_clicked()
{
    
    onZoomIn();
}

void MainWindow::on_zoomOutButton_clicked()
{
    
    onZoomOut();
}

void MainWindow::on_clearResultsButton_clicked()
{
    
    onClearResults();
}

void MainWindow::on_exportButton_clicked()
{
    
    onExportTrajectory();
}

void MainWindow::on_navBrowseBtn_clicked()
{
    QString file = QFileDialog::getOpenFileName(this, "选择导航文件", 
                                          QString(), 
                                          "导航文件 (*.nav *.??[NnPpGg] *.*[NPGnpg]);;所有文件 (*.*)");
    if (!file.isEmpty()) {
        ui->navFileEdit->setText(file);
        appendLogMessage(1, QString("已选择导航文件: %1").arg(file));
    }
}

void MainWindow::on_roverBrowseBtn_clicked()
{
    QString file = QFileDialog::getOpenFileName(this, "选择流动站观测文件", 
                                          QString(), 
                                          "观测文件 (*.obs *.??[Oo] *.*[Oo] *.d *.gps *.cnb);;所有文件 (*.*)");
    if (!file.isEmpty()) {
        ui->roverFileEdit->setText(file);
        appendLogMessage(1, QString("已选择流动站观测文件: %1").arg(file));
    }
}

void MainWindow::on_baseBrowseBtn_clicked()
{
    QString file = QFileDialog::getOpenFileName(this, "选择基准站观测文件", 
                                          QString(), 
                                          "观测文件 (*.obs *.??[Oo] *.*[Oo] *.d *.gps *.cnb);;所有文件 (*.*)");
    if (!file.isEmpty()) {
        ui->baseFileEdit->setText(file);
        appendLogMessage(1, QString("已选择基准站观测文件: %1").arg(file));
    }
}


void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    
    if (event->mimeData()->hasUrls() && !m_isProcessing) {
        event->acceptProposedAction();
    }
}

void MainWindow::dropEvent(QDropEvent *event)
{
    if (m_isProcessing) {
        return; 
    }

    const QList<QUrl> urls = event->mimeData()->urls();
    if (urls.isEmpty()) {
        return;
    }

    
    QWidget *focusWidget = QApplication::focusWidget();
    QLineEdit *targetEdit = nullptr;
    QPoint dropPosition = event->position().toPoint();

    
    if (ui->navFileEdit->geometry().contains(dropPosition)) {
        
        if (ui->cnbFormatRadio->isChecked() && !ui->navFileEdit->isEnabled()) {
            QMessageBox::information(this, "CNB格式", 
                "CNB格式下，导航文件是可选的，已被禁用。\n如需添加导航文件，请先切换到RINEX格式。");
            return;
        }
        targetEdit = ui->navFileEdit;
    } else if (ui->roverFileEdit->geometry().contains(dropPosition)) {
        targetEdit = ui->roverFileEdit;
    } else if (ui->baseFileEdit->geometry().contains(dropPosition)) {
        targetEdit = ui->baseFileEdit;
    } else if (focusWidget == ui->navFileEdit && ui->navFileEdit->isEnabled()) {
        targetEdit = ui->navFileEdit;
    } else if (focusWidget == ui->roverFileEdit) {
        targetEdit = ui->roverFileEdit;
    } else if (focusWidget == ui->baseFileEdit) {
        targetEdit = ui->baseFileEdit;
    }

    
    if (targetEdit) {
        if (!urls.isEmpty()) {
            QString filePath = urls.first().toLocalFile();
            targetEdit->setText(filePath);
            
            
            QFileInfo fileInfo(filePath);
            if (fileInfo.suffix().toLower() == "cnb") {
                bool oldState = ui->cnbFormatRadio->isChecked();
                ui->cnbFormatRadio->setChecked(true);
                
                
                if (!oldState && targetEdit == ui->navFileEdit) {
                    
                    QTimer::singleShot(100, this, [this, filePath]() {
                        if (ui->cnbFormatRadio->isChecked() && !ui->navFileEdit->isEnabled()) {
                            appendLogMessage(2, QString("CNB格式下导航文件是可选的，但您拖入了文件: %1").arg(filePath));
                        }
                    });
                }
            }
            
            appendLogMessage(1, QString("已将文件 %1 设置为 %2")
                .arg(urls.first().toLocalFile())
                .arg(targetEdit == ui->navFileEdit ? "导航文件" : 
                    (targetEdit == ui->roverFileEdit ? "流动站文件" : "基准站文件")));
        }
    } 
    
    else if (urls.size() > 1) {
        
        bool navAssigned = false;
        bool roverAssigned = false;
        bool baseAssigned = false;
        bool hasCnbFile = false;
        
        
        for (const QUrl &url : urls) {
            QString filePath = url.toLocalFile();
            QFileInfo fileInfo(filePath);
            QString suffix = fileInfo.suffix().toLower();
            QString filename = fileInfo.fileName().toLower();
            
            
            if (suffix == "cnb") {
                hasCnbFile = true;
            }
            
            
            if (!navAssigned && (suffix.endsWith('p') || suffix.endsWith('n'))) {
                
                if (ui->cnbFormatRadio->isChecked() && !ui->navFileEdit->isEnabled()) {
                    appendLogMessage(2, QString("CNB格式下导航文件是可选的，忽略文件: %1").arg(filePath));
                } else {
                    ui->navFileEdit->setText(filePath);
                    navAssigned = true;
                    appendLogMessage(1, QString("已将文件 %1 识别为导航文件").arg(filePath));
                }
            }
            
            else if (suffix == "cnb") {
                
                if (!navAssigned && (filename.contains("nav") || filename.contains("eph"))) {
                    
                    if (ui->cnbFormatRadio->isChecked() && !ui->navFileEdit->isEnabled()) {
                        appendLogMessage(2, QString("CNB格式下导航文件是可选的，忽略文件: %1").arg(filePath));
                    } else {
                        ui->navFileEdit->setText(filePath);
                        navAssigned = true;
                        appendLogMessage(1, QString("已将CNB文件 %1 识别为导航文件").arg(filePath));
                    }
                }
                
                else if (!baseAssigned && (filename.contains("base") || filename.contains("ref"))) {
                    ui->baseFileEdit->setText(filePath);
                    baseAssigned = true;
                    appendLogMessage(1, QString("已将CNB文件 %1 识别为基准站文件").arg(filePath));
                }
                else if (!roverAssigned && (filename.contains("rover") || filename.contains("mov"))) {
                    ui->roverFileEdit->setText(filePath);
                    roverAssigned = true;
                    appendLogMessage(1, QString("已将CNB文件 %1 识别为流动站文件").arg(filePath));
                }
                
                else if (!roverAssigned) {
                    ui->roverFileEdit->setText(filePath);
                    roverAssigned = true;
                    appendLogMessage(1, QString("已将CNB文件 %1 分配为流动站文件").arg(filePath));
                }
                else if (!baseAssigned) {
                    ui->baseFileEdit->setText(filePath);
                    baseAssigned = true;
                    appendLogMessage(1, QString("已将CNB文件 %1 分配为基准站文件").arg(filePath));
                }
                else if (!navAssigned && ui->navFileEdit->isEnabled()) {
                    ui->navFileEdit->setText(filePath);
                    navAssigned = true;
                    appendLogMessage(1, QString("已将CNB文件 %1 分配为导航文件").arg(filePath));
                }
            }
        }
        
        
        if (hasCnbFile) {
            bool oldState = ui->cnbFormatRadio->isChecked();
            ui->cnbFormatRadio->setChecked(true);
            
            
            if (!oldState && navAssigned) {
                
                QTimer::singleShot(100, this, [this]() {
                    if (ui->cnbFormatRadio->isChecked() && !ui->navFileEdit->isEnabled() && !ui->navFileEdit->text().isEmpty()) {
                        appendLogMessage(2, "CNB格式下导航文件是可选的，但您已分配了导航文件");
                    }
                });
            }
        }
    }
    
    else if (urls.size() == 1) {
        QString filePath = urls.first().toLocalFile();
        QFileInfo fileInfo(filePath);
        QString suffix = fileInfo.suffix().toLower();
        
        if (suffix.endsWith('p') || suffix.endsWith('n')) {
            
            if (ui->cnbFormatRadio->isChecked() && !ui->navFileEdit->isEnabled()) {
                QMessageBox::information(this, "CNB格式", 
                    "CNB格式下，导航文件是可选的，已被禁用。\n如需添加导航文件，请先切换到RINEX格式。");
                return;
            }
            ui->navFileEdit->setText(filePath);
            appendLogMessage(1, QString("已将文件 %1 识别为导航文件").arg(filePath));
        }
        else if (suffix.endsWith('o')) {
            
            QMessageBox msgBox(this);
            msgBox.setWindowTitle("选择文件类型");
            msgBox.setText(QString("文件 %1 是观测文件，请选择其类型:").arg(filePath));
            QPushButton *roverButton = msgBox.addButton("流动站文件", QMessageBox::ActionRole);
            QPushButton *baseButton = msgBox.addButton("基准站文件", QMessageBox::ActionRole);
            msgBox.addButton(QMessageBox::Cancel);
            
            msgBox.exec();
            
            if (msgBox.clickedButton() == roverButton) {
                ui->roverFileEdit->setText(filePath);
                appendLogMessage(1, QString("已将文件 %1 设置为流动站文件").arg(filePath));
            }
            else if (msgBox.clickedButton() == baseButton) {
                ui->baseFileEdit->setText(filePath);
                appendLogMessage(1, QString("已将文件 %1 设置为基准站文件").arg(filePath));
            }
        }
        else if (suffix == "cnb") {
            
            bool oldState = ui->cnbFormatRadio->isChecked();
            ui->cnbFormatRadio->setChecked(true);
            
            
            QMessageBox msgBox(this);
            msgBox.setWindowTitle("选择CNB文件类型");
            msgBox.setText(QString("已选择CNB格式。请选择文件 %1 的类型:").arg(filePath));
            QPushButton *roverButton = msgBox.addButton("流动站文件", QMessageBox::ActionRole);
            QPushButton *baseButton = msgBox.addButton("基准站文件", QMessageBox::ActionRole);
            
            
            QPushButton *navButton = nullptr;
            if (ui->navFileEdit->isEnabled()) {
                navButton = msgBox.addButton("导航文件", QMessageBox::ActionRole);
            }
            
            msgBox.addButton(QMessageBox::Cancel);
            
            msgBox.exec();
            
            if (msgBox.clickedButton() == roverButton) {
                ui->roverFileEdit->setText(filePath);
                appendLogMessage(1, QString("已将CNB文件 %1 设置为流动站文件").arg(filePath));
            }
            else if (msgBox.clickedButton() == baseButton) {
                ui->baseFileEdit->setText(filePath);
                appendLogMessage(1, QString("已将CNB文件 %1 设置为基准站文件").arg(filePath));
            }
            else if (navButton != nullptr && msgBox.clickedButton() == navButton) {
                ui->navFileEdit->setText(filePath);
                appendLogMessage(1, QString("已将CNB文件 %1 设置为导航文件").arg(filePath));
            }
        }
        else {
            
            QMessageBox msgBox(this);
            msgBox.setWindowTitle("选择文件类型");
            msgBox.setText(QString("无法自动识别文件 %1 的类型，请选择:").arg(filePath));
            
            
            QPushButton *navButton = nullptr;
            if (ui->navFileEdit->isEnabled()) {
                navButton = msgBox.addButton("导航文件", QMessageBox::ActionRole);
            }
            
            QPushButton *roverButton = msgBox.addButton("流动站文件", QMessageBox::ActionRole);
            QPushButton *baseButton = msgBox.addButton("基准站文件", QMessageBox::ActionRole);
            msgBox.addButton(QMessageBox::Cancel);
            
            msgBox.exec();
            
            if (navButton != nullptr && msgBox.clickedButton() == navButton) {
                ui->navFileEdit->setText(filePath);
                appendLogMessage(1, QString("已将文件 %1 设置为导航文件").arg(filePath));
            }
            else if (msgBox.clickedButton() == roverButton) {
                ui->roverFileEdit->setText(filePath);
                appendLogMessage(1, QString("已将文件 %1 设置为流动站文件").arg(filePath));
            }
            else if (msgBox.clickedButton() == baseButton) {
                ui->baseFileEdit->setText(filePath);
                appendLogMessage(1, QString("已将文件 %1 设置为基准站文件").arg(filePath));
            }
        }
    }

    event->acceptProposedAction();
}


void MainWindow::setupReportButtons()
{
    
    m_exportPdfButton = ui->buttonExportPdfReport;
    m_exportPdfButton->setEnabled(false);
    
    
    connect(m_exportPdfButton, &QPushButton::clicked, this, &MainWindow::onExportPdfReport);
}


void MainWindow::on_buttonExportPdfReport_clicked()
{
    onExportPdfReport();
}


void MainWindow::onConfigureReportSettings()
{
    ReportConfigDialog configDialog(this);
    
    
    configDialog.setProjectName(m_projectName);
    configDialog.setCompanyName(m_companyName);
    
    
    QString outputPath;
    if (!m_currentResultFile.isEmpty()) {
        QFileInfo fileInfo(m_currentResultFile);
        outputPath = fileInfo.absolutePath() + "/" + fileInfo.completeBaseName() + ".pdf";
    } else if (!m_lastReportPath.isEmpty()) {
        outputPath = m_lastReportPath;
    }
    
    if (!outputPath.isEmpty()) {
        configDialog.setOutputFilePath(outputPath);
    }
    
    
    if (configDialog.exec() == QDialog::Accepted) {
        m_projectName = configDialog.getProjectName();
        m_companyName = configDialog.getCompanyName();
    }
}


void MainWindow::onExportPdfReport()
{
    
    if (m_statistics.getTotalPoints() == 0 || m_resultsModel->rowCount() == 0) {
        QMessageBox::warning(this, "导出错误", "没有可用的数据来生成报告。");
        return;
    }
    
    
    ReportConfigDialog configDialog(this);
    
    
    configDialog.setProjectName(m_projectName.isEmpty() ? "微信公众号" : m_projectName);
    configDialog.setCompanyName(m_companyName.isEmpty() ? "不知名的导航员" : m_companyName);
    
    
    QString defaultOutputPath;
    if (!m_currentResultFile.isEmpty()) {
        QFileInfo fileInfo(m_currentResultFile);
        defaultOutputPath = fileInfo.absolutePath() + "/" + fileInfo.completeBaseName() + ".pdf";
    } else if (!m_lastReportPath.isEmpty()) {
        defaultOutputPath = m_lastReportPath;
    }
    
    if (!defaultOutputPath.isEmpty()) {
        configDialog.setOutputFilePath(defaultOutputPath);
    }
    
    
    if (configDialog.exec() != QDialog::Accepted) {
        return;
    }
    
    
    QString outputFilePath = configDialog.getOutputFilePath();
    if (outputFilePath.isEmpty()) {
        QMessageBox::warning(this, "导出错误", "请指定输出文件路径。");
        return;
    }
    
    
    m_projectName = configDialog.getProjectName();
    m_companyName = configDialog.getCompanyName();
    m_lastReportPath = outputFilePath;
    
    
    ReportConfig config;
    config.projectName = m_projectName;
    config.companyName = m_companyName;
    config.reportDate = configDialog.getReportDate();
    config.outputFilePath = outputFilePath;
    config.includeTrackMap = configDialog.includeTrackMap();
    config.includeQualityChart = configDialog.includeQualityChart();
    config.includeSatelliteChart = configDialog.includeSatelliteChart();
    config.includeHeightChart = configDialog.includeHeightChart();
    config.includeSpeedChart = configDialog.includeSpeedChart();
    
    
    if (config.includeTrackMap && configDialog.useCustomTrackMap()) {
        
        QString tempImagePath;
        
        if (!configDialog.getTrackMapImagePath().isEmpty()) {
            
            tempImagePath = configDialog.getTrackMapImagePath();
            appendLogMessage(1, "使用自定义轨迹图片: " + tempImagePath);
        } else {
            
            QFileInfo outputFileInfo(outputFilePath);
            tempImagePath = outputFileInfo.absolutePath() + "/" + 
                           outputFileInfo.completeBaseName() + "_track_map.png";
            
            
            if (m_mapWidget) {
                
                QImage mapScreenshot = m_mapWidget->takeScreenshot();
                
                
                if (mapScreenshot.save(tempImagePath, "PNG")) {
                    appendLogMessage(1, "已保存轨迹地图截图: " + tempImagePath);
                } else {
                    appendLogMessage(2, "无法保存轨迹地图截图，将使用默认轨迹图");
                    tempImagePath = ""; 
                }
            } else {
                appendLogMessage(2, "地图控件不可用，将使用默认轨迹图");
                tempImagePath = "";
            }
        }
        
        if (!tempImagePath.isEmpty()) {
            config.trackMapImagePath = tempImagePath;
        }
    } else if (!config.includeTrackMap) {
        
        int response = QMessageBox::question(this, "轨迹页面", 
                                        "您已选择不包含轨迹页面，可能会导致轨迹信息丢失。\n是否继续？",
                                        QMessageBox::Yes | QMessageBox::No,
                                        QMessageBox::No);
        if (response == QMessageBox::No) {
            return; 
        }
    }
    
    
    ReportGenerator reportGenerator;
    reportGenerator.setDataSource(m_resultsModel, &m_statistics);
    reportGenerator.setConfig(config);
    
    
    QString errorMessage;
    if (!reportGenerator.generateReport(&errorMessage)) {
        QMessageBox::critical(this, "报告生成失败", "无法生成PDF报告: " + errorMessage);
        return;
    }
    
    
    QMessageBox::information(this, "报告生成成功", 
                            "PDF报告已成功生成，保存至:\n" + outputFilePath);
    
    
    appendLogMessage(1, "PDF报告已生成: " + outputFilePath);
    
    
    int response = QMessageBox::question(this, "打开PDF", 
                                    "是否立即打开生成的PDF文件？",
                                    QMessageBox::Yes | QMessageBox::No,
                                    QMessageBox::Yes);
    if (response == QMessageBox::Yes) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(outputFilePath));
    }
}


bool MainWindow::processCnbFile(const QString &converterPath, const QString &filename, QString &outputFile)
{
    appendLogMessage(1, QString("开始处理CNB文件: %1").arg(filename));
    
    QFileInfo fileInfo(filename);
    if (!fileInfo.exists()) {
        appendLogMessage(3, QString("文件不存在: %1").arg(filename));
        return false;
    }
    
    
    if (fileInfo.suffix().toLower() != "cnb") {
        appendLogMessage(3, QString("文件不是CNB格式: %1").arg(filename));
        return false;
    }
    
    
    QFileInfo converterInfo(converterPath);
    if (!converterInfo.exists() || !converterInfo.isExecutable()) {
        appendLogMessage(3, QString("转换程序不存在或不可执行: %1").arg(converterPath));
        return false;
    }
    
    
    QString cmdFilePath = QDir::tempPath() + "/input_commands.txt";
    QFile cmdFile(cmdFilePath);
    if (!cmdFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        appendLogMessage(3, QString("无法创建临时命令文件: %1").arg(cmdFilePath));
        return false;
    }
    
    
    QTextStream out(&cmdFile);
    out << filename << "\n";      
    out << "2\n";                 
    out << "7\n";                 
    out << "0.0\n";               
    out << "0\n";                 
    out << "0\n";                 
    out << "1\n";                 
    cmdFile.close();

    appendLogMessage(1, QString("命令文件已创建: %1").arg(cmdFilePath));
    
    
    if (!m_progressDialog) {
        m_progressDialog = new QProgressDialog("正在准备转换...", "取消", 0, 0, this);
        m_progressDialog->setWindowTitle("CNB文件转换");
        m_progressDialog->setWindowModality(Qt::WindowModal);
        m_progressDialog->setMinimumDuration(0); 
        m_progressDialog->setMinimumWidth(500);
        m_progressDialog->setAutoClose(false);
        m_progressDialog->setAutoReset(false);
        
        
        connect(m_progressDialog, &QProgressDialog::canceled, [this]() {
            appendLogMessage(2, "用户取消了文件转换");
        });
    }
    
    m_progressDialog->setLabelText(QString("正在转换CNB文件:\n%1").arg(filename));
    m_progressDialog->show();
    
    QApplication::processEvents();
    
    
    QString baseFileName = fileInfo.completeBaseName();
    QString dirPath = fileInfo.absolutePath();
    
    
    QProcess *process = new QProcess(this);
    
    
    process->setWorkingDirectory(fileInfo.absolutePath());
    
    
    process->setStandardInputFile(cmdFilePath);
    
    
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, process, dirPath, baseFileName, cmdFilePath, filename, &outputFile](int exitCode, QProcess::ExitStatus exitStatus) {
                
        
        QFile::remove(cmdFilePath);
        
        
        if (exitStatus == QProcess::CrashExit || exitCode != 0) {
            QString errorMsg = QString("转换进程异常退出，代码: %1").arg(exitCode);
            QByteArray errorOutput = process->readAllStandardError();
            if (!errorOutput.isEmpty()) {
                errorMsg += "\n错误信息: " + QString::fromUtf8(errorOutput);
            }
            appendLogMessage(3, errorMsg);
            
            if (m_progressDialog) {
                m_progressDialog->close();
                m_progressDialog = nullptr;
            }
            
            process->deleteLater();
            outputFile = "";
            return;
        }
        
        
        QDir dir(dirPath);
        QStringList obsFiles = dir.entryList(QStringList() << baseFileName + ".*O", QDir::Files);
        QStringList navFiles = dir.entryList(QStringList() << baseFileName + ".*P", QDir::Files);
        
        QString observationFileName;
        QString navigationFileName;
        
        if (!obsFiles.isEmpty()) {
            observationFileName = dirPath + "/" + obsFiles.first();
        }
        
        if (!navFiles.isEmpty()) {
            navigationFileName = dirPath + "/" + navFiles.first();
        }
        
        if (m_progressDialog) {
            m_progressDialog->close();
            m_progressDialog = nullptr;
        }
        
        
        bool obsFileExists = !observationFileName.isEmpty() && QFile::exists(observationFileName);
        
        if (!obsFileExists) {
            appendLogMessage(3, QString("找不到转换后的观测文件，期望格式: %1.*O").arg(baseFileName));
            process->deleteLater();
            outputFile = "";
            return;
        }
        
        
        outputFile = observationFileName;
        
        appendLogMessage(1, QString("CNB文件转换成功: %1 -> %2").arg(filename, outputFile));
        if (!navigationFileName.isEmpty() && QFile::exists(navigationFileName)) {
             appendLogMessage(1, QString("同时生成了导航文件: %1").arg(navigationFileName));
        }
        
        process->deleteLater();
    });
    
    
    QTimer *updateTimer = new QTimer(this);
    QElapsedTimer elapsedTimer;
    elapsedTimer.start();
    
    qint64 lastObsSize = 0;
    qint64 lastNavSize = 0;
    qint64 lastUpdateTime = 0;
    
    connect(updateTimer, &QTimer::timeout, this, [=, &lastObsSize, &lastNavSize, &lastUpdateTime, &elapsedTimer]() mutable {
        if (!m_progressDialog || process->state() == QProcess::NotRunning) {
            updateTimer->stop();
            updateTimer->deleteLater();
            return;
        }
        
        
        QDir dir(dirPath);
        QStringList obsFiles = dir.entryList(QStringList() << baseFileName + ".*O", QDir::Files);
        QStringList navFiles = dir.entryList(QStringList() << baseFileName + ".*P", QDir::Files);
        
        QString observationFileName;
        QString navigationFileName;
        
        if (!obsFiles.isEmpty()) {
            observationFileName = dirPath + "/" + obsFiles.first();
        }
        
        if (!navFiles.isEmpty()) {
            navigationFileName = dirPath + "/" + navFiles.first();
        }
        
        
        bool obsExists = !observationFileName.isEmpty() && QFileInfo(observationFileName).exists();
        bool navExists = !navigationFileName.isEmpty() && QFileInfo(navigationFileName).exists();
        
        qint64 currentTime = elapsedTimer.elapsed();
        qint64 obsSize = obsExists ? QFileInfo(observationFileName).size() : 0;
        qint64 navSize = navExists ? QFileInfo(navigationFileName).size() : 0;
        
        QString statusText;
        
        if (obsExists || navExists) {
            
            double obsSpeedKBps = 0;
            double navSpeedKBps = 0;
            
            if (currentTime > lastUpdateTime && lastUpdateTime > 0) {
                double timeElapsedSec = (currentTime - lastUpdateTime) / 1000.0;
                if (obsExists && lastObsSize > 0) {
                    obsSpeedKBps = (obsSize - lastObsSize) / timeElapsedSec / 1024.0;
                }
                if (navExists && lastNavSize > 0) {
                    navSpeedKBps = (navSize - lastNavSize) / timeElapsedSec / 1024.0;
                }
            }
            
            
            statusText = QString("正在转换CNB文件: %1\n").arg(fileInfo.fileName());
            statusText += QString("已用时间: %1 秒\n").arg(currentTime / 1000.0, 0, 'f', 1);
            
            if (obsExists) {
                QString obsUnit = "B";
                double obsDisplaySize = obsSize;
                if (obsSize > 1024*1024) {
                    obsUnit = "MB";
                    obsDisplaySize = obsSize / (1024.0 * 1024.0);
                } else if (obsSize > 1024) {
                    obsUnit = "KB";
                    obsDisplaySize = obsSize / 1024.0;
                }
                
                QFileInfo obsFileInfo(observationFileName);
                statusText += QString("观测文件(%1): %2 %3").arg(obsFileInfo.suffix()).arg(obsDisplaySize, 0, 'f', 2).arg(obsUnit);
                if (obsSpeedKBps > 0) {
                    if (obsSpeedKBps > 1024) {
                        statusText += QString(" (速度: %1 MB/s)\n").arg(obsSpeedKBps/1024.0, 0, 'f', 2);
                    } else {
                        statusText += QString(" (速度: %1 KB/s)\n").arg(obsSpeedKBps, 0, 'f', 2);
                    }
                } else {
                    statusText += "\n";
                }
            }
            
            if (navExists) {
                QString navUnit = "B";
                double navDisplaySize = navSize;
                if (navSize > 1024*1024) {
                    navUnit = "MB";
                    navDisplaySize = navSize / (1024.0 * 1024.0);
                } else if (navSize > 1024) {
                    navUnit = "KB";
                    navDisplaySize = navSize / 1024.0;
                }
                
                QFileInfo navFileInfo(navigationFileName);
                statusText += QString("导航文件(%1): %2 %3").arg(navFileInfo.suffix()).arg(navDisplaySize, 0, 'f', 2).arg(navUnit);
                if (navSpeedKBps > 0) {
                    if (navSpeedKBps > 1024) {
                        statusText += QString(" (速度: %1 MB/s)\n").arg(navSpeedKBps/1024.0, 0, 'f', 2);
                    } else {
                        statusText += QString(" (速度: %1 KB/s)\n").arg(navSpeedKBps, 0, 'f', 2);
                    }
                } else {
                    statusText += "\n";
                }
            }
        } else {
            
            statusText = QString("正在转换CNB文件: %1\n").arg(fileInfo.fileName());
            statusText += QString("已用时间: %1 秒\n").arg(currentTime / 1000.0, 0, 'f', 1);
            statusText += "等待文件生成中...";
        }
        
        
        m_progressDialog->setLabelText(statusText);
        
        
        lastObsSize = obsSize;
        lastNavSize = navSize;
        lastUpdateTime = currentTime;
    });
    
    
    appendLogMessage(1, QString("启动转换程序: %1").arg(converterPath));
    process->start(converterPath);
    
    if (!process->waitForStarted(5000)) {
        appendLogMessage(3, QString("启动转换程序失败: %1").arg(process->errorString()));
        if (m_progressDialog) {
            m_progressDialog->close();
            m_progressDialog = nullptr;
        }
        QFile::remove(cmdFilePath);
        delete process;
        return false;
    }
    
    
    updateTimer->start(200);
    
    
    
    
    
    return true;
}


void MainWindow::updateProgressDialog(const QString &message, int value)
{
    
    if (QThread::currentThread() != QApplication::instance()->thread()) {
        
        QMetaObject::invokeMethod(this, "updateProgressDialog", 
                                 Qt::QueuedConnection,
                                 Q_ARG(QString, message),
                                 Q_ARG(int, value));
        return;
    }
    
    
    if (!m_progressDialog) {
        
        if (value < 0) {
            m_progressDialog = new QProgressDialog("处理中...", "取消", 0, 0, this);
        } else {
            m_progressDialog = new QProgressDialog("处理中...", "取消", 0, 100, this);
        }
        m_progressDialog->setWindowTitle("文件处理");
        m_progressDialog->setWindowModality(Qt::WindowModal);
        m_progressDialog->setMinimumDuration(0); 
        m_progressDialog->setMinimumWidth(400);
        m_progressDialog->setAutoClose(false);
        m_progressDialog->setAutoReset(false);
    } else {
        
        if (value < 0 && m_progressDialog->maximum() != 0) {
            m_progressDialog->setMaximum(0); 
        } else if (value >= 0 && m_progressDialog->maximum() == 0) {
            m_progressDialog->setMaximum(100); 
        }
    }
    
    m_progressDialog->setLabelText(message);
    
    if (value >= 0) {
        
        m_progressDialog->setValue(value);
    } else {
        
        
    }
    
    
    m_progressDialog->show();
    QApplication::processEvents();
}


bool MainWindow::convertCnbFiles(QString &navFile, QString &roverFile, QString &baseFile)
{
    
    bool isCnbFormat = ui->cnbFormatRadio->isChecked();
    if (!isCnbFormat) {
        return true; 
    }
    
    
    QFileInfo navInfo(navFile);
    QFileInfo roverInfo(roverFile);
    QFileInfo baseInfo(baseFile);
    
    bool needConversion = false;
    
    
    if (!navFile.isEmpty() && navInfo.suffix().toLower() == "cnb") {
        needConversion = true;
    }
    if (roverInfo.suffix().toLower() == "cnb") {
        needConversion = true;
    }
    if (!baseFile.isEmpty() && baseInfo.suffix().toLower() == "cnb") {
        needConversion = true;
    }
    
    if (!needConversion) {
        appendLogMessage(2, "选择了CNB格式但没有CNB文件需要转换，跳过转换");
        return true;
    }
    
    
    QString converterPath = QCoreApplication::applicationDirPath() + "/third_party/RinexConvert.exe";
    if (!QFile::exists(converterPath)) {
        
        converterPath = QCoreApplication::applicationDirPath() + "/RinexConvert.exe";
        if (!QFile::exists(converterPath)) {
            appendLogMessage(3, QString("转换程序不存在: %1").arg(converterPath));
            return false;
        }
    }
    
    appendLogMessage(1, QString("使用转换程序: %1").arg(converterPath));
    
    
    QString convertedRoverFile;
    
    
    int modeValue = ui->pointModeCombo->currentData().toInt();
    bool isRtkMode = (modeValue == 1);
    
    
    if (roverInfo.suffix().toLower() == "cnb") {
        QApplication::processEvents(); 
        if (!processCnbFile(converterPath, roverFile, convertedRoverFile)) {
            appendLogMessage(3, "流动站文件转换失败");
            return false;
        }
        
        
        QElapsedTimer waitTimer;
        waitTimer.start();
        
        while (convertedRoverFile.isEmpty() && waitTimer.elapsed() < 21600000) { 
            QApplication::processEvents();
            QThread::msleep(100);
        }
        
        if (convertedRoverFile.isEmpty()) {
            appendLogMessage(3, "流动站文件转换超时或失败");
            return false;
        }
        
        roverFile = convertedRoverFile;
        appendLogMessage(1, QString("使用转换后的流动站文件: %1").arg(roverFile));
        QApplication::processEvents(); 
        
        
        if (navFile.isEmpty() || navInfo.suffix().toLower() != "cnb" || !isRtkMode) {
            
            QDir dir(roverInfo.absolutePath());
            QStringList navFiles = dir.entryList(QStringList() << roverInfo.completeBaseName() + ".*P", QDir::Files);
            
            if (!navFiles.isEmpty()) {
                QString pFile = roverInfo.absolutePath() + "/" + navFiles.first();
                navFile = pFile;
                appendLogMessage(1, QString("使用流动站CNB文件生成的导航文件: %1").arg(pFile));
            } else {
                
                appendLogMessage(2, QString("找不到转换后的导航文件，尝试使用观测文件中的导航数据"));
            }
        }
    }
    
    
    if (!isRtkMode) {
        return true;
    }
    
    
    QString convertedBaseFile;
    if (!baseFile.isEmpty() && baseInfo.suffix().toLower() == "cnb") {
        QApplication::processEvents(); 
        if (!processCnbFile(converterPath, baseFile, convertedBaseFile)) {
            appendLogMessage(3, "基准站文件转换失败");
            return false;
        }
        
        
        QElapsedTimer waitTimer;
        waitTimer.start();
        
        while (convertedBaseFile.isEmpty() && waitTimer.elapsed() < 21600000) { 
            QApplication::processEvents();
            QThread::msleep(100);
        }
        
        if (convertedBaseFile.isEmpty()) {
            appendLogMessage(3, "基准站文件转换超时或失败");
            return false;
        }
        
        baseFile = convertedBaseFile;
        appendLogMessage(1, QString("使用转换后的基准站文件: %1").arg(baseFile));
        QApplication::processEvents(); 
    }
    
    return true;
}


