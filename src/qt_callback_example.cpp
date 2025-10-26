/*****************************************************************
* @file:      qt_callback_example.cpp
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#include <QApplication>
#include <QMainWindow>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLibrary>
#include <QDebug>
#include <QLabel>
#include <QThread>
#include <QMutex>
#include <QMetaObject>
#include <QQueue>
#include <QTimer>

#include "rtk_dll_interface.h"

// 定义函数指针类型
typedef void (*SetLogCallbackFunc)(LogCallback);
typedef void (*RtkProcessFunc)(const char* inputFiles[], int pointMode, const double baseStationPos[3], int use_blh_input);

// 全局日志队列和互斥锁
QQueue<QPair<int, QString>> g_logQueue;
QMutex g_logMutex;

// 前向声明
class RtkWorker;

class LogWindow : public QMainWindow {
    Q_OBJECT
public:
    LogWindow(QWidget *parent = nullptr) : QMainWindow(parent) {
        // 创建界面元素
        m_logTextEdit = new QTextEdit(this);
        m_logTextEdit->setReadOnly(true);
        m_logTextEdit->setLineWrapMode(QTextEdit::WidgetWidth);
        
        m_startButton = new QPushButton("开始RTK处理", this);
        m_clearButton = new QPushButton("清除日志", this);
        
        m_statusLabel = new QLabel("状态: 等待开始", this);
        
        // 创建布局
        QVBoxLayout *layout = new QVBoxLayout;
        layout->addWidget(m_logTextEdit);
        
        QHBoxLayout *buttonLayout = new QHBoxLayout;
        buttonLayout->addWidget(m_startButton);
        buttonLayout->addWidget(m_clearButton);
        layout->addLayout(buttonLayout);
        
        layout->addWidget(m_statusLabel);
        
        QWidget *centralWidget = new QWidget(this);
        centralWidget->setLayout(layout);
        setCentralWidget(centralWidget);
        
        // 连接信号和槽
        connect(m_startButton, &QPushButton::clicked, this, &LogWindow::onStartButtonClicked);
        connect(m_clearButton, &QPushButton::clicked, m_logTextEdit, &QTextEdit::clear);
        
        // 设置窗口
        resize(800, 600);
        setWindowTitle("RTK DLL 日志窗口");
        
        // 加载DLL
        loadRtkDll();
    }
    
    // 添加日志方法，可从任何线程调用
    void addLogMessage(int level, const QString &message) {
        // 使用QMetaObject::invokeMethod确保在主线程处理
        QMetaObject::invokeMethod(this, "appendLogToTextEdit", 
                                Qt::QueuedConnection,
                                Q_ARG(int, level), 
                                Q_ARG(QString, message));
    }

public slots:
    // 在UI线程中实际添加日志
    void appendLogToTextEdit(int level, const QString &message) {
        QString levelPrefix;
        QString colorStyle;
        
        // 根据日志级别设置颜色
        switch(level) {
            case 1: // 信息
                levelPrefix = "[信息] ";
                colorStyle = "color: black;";
                break;
            case 2: // 警告
                levelPrefix = "[警告] ";
                colorStyle = "color: orange;";
                break;
            case 3: // 调试
                levelPrefix = "[调试] ";
                colorStyle = "color: blue;";
                break;
            case 4: // 错误
                levelPrefix = "[错误] ";
                colorStyle = "color: red;";
                break;
            default:
                levelPrefix = "[其他] ";
                colorStyle = "color: gray;";
        }
        
        // 添加带样式的文本
        m_logTextEdit->append(QString("<span style='%1'>%2%3</span>")
                             .arg(colorStyle)
                             .arg(levelPrefix)
                             .arg(message));
    }
    
    void processPendingLogs() {
        QMutexLocker locker(&g_logMutex);
        while (!g_logQueue.isEmpty()) {
            QPair<int, QString> logItem = g_logQueue.dequeue();
            addLogMessage(logItem.first, logItem.second);
        }
    }

private slots:
    void onStartButtonClicked() {
        if (!m_rtkProcessFunc || !m_setLogCallbackFunc) {
            addLogMessage(4, "DLL加载失败，无法启动RTK处理");
            return;
        }
        
        m_startButton->setEnabled(false);
        m_statusLabel->setText("状态: 正在处理...");
        
        // 创建并启动RTK处理线程
        QThread *workerThread = new QThread();
        RtkWorker *worker = new RtkWorker(m_rtkProcessFunc);
        worker->moveToThread(workerThread);
        
        connect(workerThread, &QThread::started, worker, &RtkWorker::process);
        connect(worker, &RtkWorker::finished, this, &LogWindow::onProcessFinished);
        connect(worker, &RtkWorker::finished, worker, &QObject::deleteLater);
        connect(workerThread, &QThread::finished, workerThread, &QObject::deleteLater);
        
        // 创建定时器处理日志队列
        QTimer *logTimer = new QTimer(this);
        connect(logTimer, &QTimer::timeout, this, &LogWindow::processPendingLogs);
        logTimer->start(100); // 每100ms处理一次日志
        
        // 启动线程
        workerThread->start();
    }
    
    void onProcessFinished() {
        m_startButton->setEnabled(true);
        m_statusLabel->setText("状态: 处理完成");
    }

private:
    void loadRtkDll() {
        QLibrary rtkDll("rtk_dll");
        
        if (rtkDll.load()) {
            addLogMessage(1, "成功加载RTK DLL");
            
            // 获取函数指针
            m_setLogCallbackFunc = (SetLogCallbackFunc)rtkDll.resolve("rtk_set_log_callback");
            m_rtkProcessFunc = (RtkProcessFunc)rtkDll.resolve("rtk_process");
            
            if (m_setLogCallbackFunc && m_rtkProcessFunc) {
                addLogMessage(1, "成功获取函数指针");
                
                // 设置日志回调
                m_setLogCallbackFunc(logCallback);
            } else {
                addLogMessage(4, "获取函数指针失败");
            }
        } else {
            addLogMessage(4, "加载RTK DLL失败: " + rtkDll.errorString());
        }
    }
    
    // 静态回调函数
    static void logCallback(int level, const char* message) {
        QMutexLocker locker(&g_logMutex);
        g_logQueue.enqueue(qMakePair(level, QString::fromUtf8(message)));
    }
    
    QTextEdit *m_logTextEdit;
    QPushButton *m_startButton;
    QPushButton *m_clearButton;
    QLabel *m_statusLabel;
    
    SetLogCallbackFunc m_setLogCallbackFunc = nullptr;
    RtkProcessFunc m_rtkProcessFunc = nullptr;
};

// RTK处理工作线程
class RtkWorker : public QObject {
    Q_OBJECT
public:
    RtkWorker(RtkProcessFunc rtkFunc) : m_rtkFunc(rtkFunc) {}
    
public slots:
    void process() {
        // 配置RTK处理参数
        const char* inputFiles[] = {
            "../../input/20220309gnss/JM803/jm803-01.22P",
            "../../input/20220309gnss/JM803/jm803-01.22O",
            "../../input/20220309gnss/base/alloy/02210680.22o"
        };
        
        int pointMode = 3;
        double baseStationPos[3] = {-2273225.633, 5012023.190, 3213012.310};
        int use_blh_input = 0;
        
        // 调用RTK处理
        m_rtkFunc(inputFiles, pointMode, baseStationPos, use_blh_input);
        
        emit finished();
    }
    
signals:
    void finished();
    
private:
    RtkProcessFunc m_rtkFunc;
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    LogWindow window;
    window.show();
    
    return app.exec();
}

#include "qt_callback_example.moc" 