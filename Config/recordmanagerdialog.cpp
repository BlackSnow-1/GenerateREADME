#include "recordmanagerdialog.h"
#include "mainwindow.h"
#include "../Config/configmodel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QFileInfo>
#include <QDir>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QDebug>
#include <QCoreApplication>
#include <QSizePolicy>

namespace {

void configureTransientTableColumns(QTableWidget *table)
{
    QHeaderView *header = table->horizontalHeader();
    header->setStretchLastSection(false);
    header->setMinimumSectionSize(48);
    header->setSectionResizeMode(QHeaderView::Interactive);

    table->setColumnWidth(0, 55);
    table->setColumnWidth(1, 175);
    table->setColumnWidth(2, 90);
    table->setColumnWidth(4, 105);
    table->setColumnWidth(5, 110);
    header->setSectionResizeMode(3, QHeaderView::Stretch);
}

void configureSteadyTableColumns(QTableWidget *table)
{
    QHeaderView *header = table->horizontalHeader();
    header->setStretchLastSection(false);
    header->setMinimumSectionSize(48);
    header->setSectionResizeMode(QHeaderView::Interactive);

    table->setColumnWidth(0, 55);
    table->setColumnWidth(2, 105);
    table->setColumnWidth(3, 110);
    table->setColumnWidth(4, 175);
    header->setSectionResizeMode(1, QHeaderView::Stretch);
}

}

RecordManagerDialog::RecordManagerDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
    refreshTransient();
    refreshSteady();
}

// 获取录波文件存储的基础路径（从系统配置读取，空表示使用可执行文件所在目录）
static QString getRecordingsBasePath()
{
    ConfigModel model;
    if (model.loadSystemConfig(1)) {
        SystemConfigData config = model.systemConfig();
        QString customPath = config.comtradeFilePath.trimmed();
        if (!customPath.isEmpty()) {
            qDebug() << "Using custom recordings path:" << customPath;
            return customPath;
        }
    }
    QString defaultPath = QCoreApplication::applicationDirPath();
    qDebug() << "Using default recordings path (executable dir):" << defaultPath;
    return defaultPath;
}

void RecordManagerDialog::setupUI()
{
    setWindowTitle("录波文件管理");
    setWindowIcon(QIcon(":/res/Icon/File.ico"));
    resize(1000, 620);

    m_tabWidget = new QTabWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(m_tabWidget);
    setLayout(mainLayout);

    // ========== 暂态记录标签页 ==========
    QWidget *transientTab = new QWidget();
    QVBoxLayout *transientLayout = new QVBoxLayout(transientTab);

    // 筛选栏
    QHBoxLayout *filterLayout = new QHBoxLayout();
    filterLayout->addWidget(new QLabel("开始时间:"));
    m_startTimeTransient = new QDateTimeEdit();
    m_startTimeTransient->setCalendarPopup(true);
//    m_startTimeTransient->setDateTime(QDateTime::currentDateTime().addDays(-7));
    m_startTimeTransient->setDateTime(QDateTime::fromString("2020-01-01", "yyyy-MM-dd"));
    filterLayout->addWidget(m_startTimeTransient);

    filterLayout->addWidget(new QLabel("结束时间:"));
    m_endTimeTransient = new QDateTimeEdit();
    m_endTimeTransient->setCalendarPopup(true);
    m_endTimeTransient->setDateTime(QDateTime::currentDateTime());
    filterLayout->addWidget(m_endTimeTransient);

    filterLayout->addWidget(new QLabel("启动类型:"));
    m_triggerTypeCombo = new QComboBox();
    m_triggerTypeCombo->addItems({"全部", "手动启动", "自动触发", "未知"});
    filterLayout->addWidget(m_triggerTypeCombo);

    filterLayout->addWidget(new QLabel("文件名:"));
    m_nameFilter = new QLineEdit();
    m_nameFilter->setPlaceholderText("模糊搜索");
    m_nameFilter->setMinimumWidth(180);
    m_nameFilter->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    filterLayout->addWidget(m_nameFilter, 1);

    QPushButton *searchBtn = new QPushButton("查询");
    connect(searchBtn, &QPushButton::clicked, this, &RecordManagerDialog::refreshTransient);
    filterLayout->addWidget(searchBtn);
    QPushButton *refreshBtn = new QPushButton("刷新");
    connect(refreshBtn, &QPushButton::clicked, this, &RecordManagerDialog::refreshTransient);
    filterLayout->addWidget(refreshBtn);
    filterLayout->addStretch();
    transientLayout->addLayout(filterLayout);

    // 表格
    m_tableTransient = new QTableWidget();
    m_tableTransient->setColumnCount(6);
    m_tableTransient->setHorizontalHeaderLabels({"序号", "时刻", "启动类型", "文件名称", "持续时间(s)", "文件大小(KB)"});
    configureTransientTableColumns(m_tableTransient);
    m_tableTransient->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableTransient->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(m_tableTransient, &QTableWidget::doubleClicked, this, &RecordManagerDialog::onOpenFile);
    transientLayout->addWidget(m_tableTransient);

    // 操作按钮
    QHBoxLayout *btnLayout = new QHBoxLayout();
    QPushButton *openBtn = new QPushButton("打开分析");
    connect(openBtn, &QPushButton::clicked, this, &RecordManagerDialog::onOpenFile);
    QPushButton *deleteBtn = new QPushButton("删除");
    connect(deleteBtn, &QPushButton::clicked, this, &RecordManagerDialog::onDeleteFile);
    btnLayout->addWidget(openBtn);
    btnLayout->addWidget(deleteBtn);
    btnLayout->addStretch();
    transientLayout->addLayout(btnLayout);

    m_tabWidget->addTab(transientTab, "暂态记录");

    // ========== 稳态记录标签页 ==========
    QWidget *steadyTab = new QWidget();
    QVBoxLayout *steadyLayout = new QVBoxLayout(steadyTab);

    QHBoxLayout *steadyFilterLayout = new QHBoxLayout();
    steadyFilterLayout->addWidget(new QLabel("开始时间:"));
    m_startTimeSteady = new QDateTimeEdit();
    m_startTimeSteady->setCalendarPopup(true);
    m_startTimeSteady->setDateTime(QDateTime::fromString("2000-01-01", "yyyy-MM-dd"));
    steadyFilterLayout->addWidget(m_startTimeSteady);

    steadyFilterLayout->addWidget(new QLabel("结束时间:"));
    m_endTimeSteady = new QDateTimeEdit();
    m_endTimeSteady->setCalendarPopup(true);
    m_endTimeSteady->setDateTime(QDateTime::currentDateTime());
    steadyFilterLayout->addWidget(m_endTimeSteady);

    QPushButton *steadySearchBtn = new QPushButton("查询");
    connect(steadySearchBtn, &QPushButton::clicked, this, &RecordManagerDialog::refreshSteady);
    steadyFilterLayout->addWidget(steadySearchBtn);
    QPushButton *steadyRefreshBtn = new QPushButton("刷新");
    connect(steadyRefreshBtn, &QPushButton::clicked, this, &RecordManagerDialog::refreshSteady);
    steadyFilterLayout->addWidget(steadyRefreshBtn);
    steadyFilterLayout->addStretch();
    steadyLayout->addLayout(steadyFilterLayout);

    m_tableSteady = new QTableWidget();
    m_tableSteady->setColumnCount(5);
    m_tableSteady->setHorizontalHeaderLabels({"序号", "文件名描述", "持续时间(s)", "文件大小(KB)", "开始时间"});
    configureSteadyTableColumns(m_tableSteady);
    m_tableSteady->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableSteady->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(m_tableSteady, &QTableWidget::doubleClicked, this, &RecordManagerDialog::onOpenFile);
    steadyLayout->addWidget(m_tableSteady);

    QHBoxLayout *steadyBtnLayout = new QHBoxLayout();
    QPushButton *steadyOpenBtn = new QPushButton("打开分析");
    connect(steadyOpenBtn, &QPushButton::clicked, this, &RecordManagerDialog::onOpenFile);
    QPushButton *steadyDeleteBtn = new QPushButton("删除");
    connect(steadyDeleteBtn, &QPushButton::clicked, this, &RecordManagerDialog::onDeleteFile);
    steadyBtnLayout->addWidget(steadyOpenBtn);
    steadyBtnLayout->addWidget(steadyDeleteBtn);
    steadyBtnLayout->addStretch();
    steadyLayout->addLayout(steadyBtnLayout);

    m_tabWidget->addTab(steadyTab, "稳态记录");
}

// 解析 cfg 文件基本信息（不依赖 getline，使用 QTextStream）
static bool parseCfgBasicInfo(const QString &cfgPath, QDateTime &startTime, double &durationSec, qint64 &totalSizeKB, QString &triggerType)
{
    QFile file(cfgPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
       qDebug() << "1";
         return false;
    }

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);

    // 跳过第一行（站名,记录设备,修改年份）
    QString line = stream.readLine();
    if (line.isNull()) {
        file.close();
         qDebug() << "2";
        return false;
    }
    // 通道数行（第二行,总通道数,模拟通道数,数字通道数）
    line = stream.readLine();
    if (line.isNull()) {
        file.close();
            qDebug() << "3";
        return false;
    }
    QStringList parts = line.split(',');
    if (parts.size() < 3) {
        file.close();
        return false;
    }
    // 提取数字部分（去掉末尾的 A/D 等字母）
    int chnA = QString(parts[1]).remove(QRegularExpression("\\D")).toInt();
    int chnD = QString(parts[2]).remove(QRegularExpression("\\D")).toInt();

    // 跳过模拟通道和数字通道
    for (int i = 0; i < chnA + chnD; ++i) {
        if (stream.readLine().isNull()) {
            file.close();
                qDebug() << "4";
            return false;
        }
    }
    // 线路频率
    line = stream.readLine();
    if (line.isNull()) {
        file.close();
         qDebug() << "5";
        return false;
    }
    double lineFreq = line.toDouble();
    // 频率数量
    line = stream.readLine();
    if (line.isNull()) {
        file.close();
         qDebug() << "6";
        return false;
    }
    int freqNum = line.toInt();
    int totalSections = 0;
    if (freqNum > 0) {
        for (int i = 0; i < freqNum; ++i) {
            line = stream.readLine();
            if (line.isNull()) { file.close(); return false; }
            QStringList freqParts = line.split(',');
            if (freqParts.size() < 2) { file.close(); return false; }
            int num = freqParts[1].toInt();
            totalSections += num;
        }
        // 正常情况：下一行是时间
        line = stream.readLine();
    } else {
        // freqNum == 0：尝试读取可能的 "0,点数" 行
        line = stream.readLine();
        if (!line.isNull() && line.contains(',')) {
            QStringList parts = line.split(',');
            if (parts.size() >= 2) {
                bool ok;
                int num = parts[1].toInt(&ok);
                if (ok) totalSections = num;
            }
        }
        // 设置默认采样率（根据实际设备修改，例如 800 Hz）
        double sampleRate = 800.0;
        durationSec = totalSections / sampleRate;
        // 再下一行是时间
        line = stream.readLine();
    }
    if (line.isNull()) {
        file.close();
        return false;
    }
    QString timeStr = line.trimmed();
    file.close();

    // 解析时间
    startTime = parseComtradeTime(timeStr);
    if (!startTime.isValid()) {
        qDebug() << "7";
        return false;
    }

    // 如果 freqNum > 0，重新计算持续时间（使用更精确的采样率）
    if (freqNum > 0) {
        file.open(QIODevice::ReadOnly | QIODevice::Text);
        QTextStream stream2(&file);
        stream.setEncoding(QStringConverter::Utf8);
        // 跳过前几行到频率段
        stream2.readLine(); // 第1行
        stream2.readLine(); // 第2行
        for (int i = 0; i < chnA + chnD; ++i) stream2.readLine();
        stream2.readLine(); // 线路频率
        stream2.readLine(); // 频率数量
        // 读取第一段频率
        line = stream2.readLine();
        file.close();
        if (!line.isEmpty()) {
            QStringList parts2 = line.split(',');
            if (parts2.size() >= 1) {
                int freq = parts2[0].toInt();
                if (freq > 0) {
                    durationSec = static_cast<double>(totalSections) / freq;
                } else {
                    durationSec = static_cast<double>(totalSections) / 800.0;
                }
            } else {
                durationSec = static_cast<double>(totalSections) / 800.0;
            }
        } else {
            durationSec = static_cast<double>(totalSections) / 800.0;
        }
    }

    // 文件大小
    QFileInfo cfgInfo(cfgPath);
    QString datPath = cfgPath.left(cfgPath.size() - 4) + ".dat";
    QFileInfo datInfo(datPath);
    totalSizeKB = (cfgInfo.size() + datInfo.size()) / 1024;

    // 启动类型：从文件名中提取
    QString fileName = cfgInfo.fileName();
    if (fileName.contains("_manual", Qt::CaseInsensitive))
        triggerType = "手动启动";
    else if (fileName.contains("_auto", Qt::CaseInsensitive))
        triggerType = "自动触发";
    else
        triggerType = "未知";

    return true;
}

// 解析 COMTRADE 时间字符串
QDateTime parseComtradeTime(const QString &timeStr)
{
    QString t = timeStr.trimmed();
    QStringList parts = t.split(',');
    if (parts.size() < 2)
        return QDateTime();
    QString datePart = parts[0];
    QString timePart = parts[1];

    // 处理毫秒：截取前3位
    if (timePart.contains('.')) {
        int dotPos = timePart.indexOf('.');
        QString ms = timePart.mid(dotPos + 1);
        if (ms.length() > 3) ms = ms.left(3);
        timePart = timePart.left(dotPos) + "." + ms;
    }

    // 尝试直接解析原始格式（不替换斜杠）
    QDateTime dt = QDateTime::fromString(datePart + " " + timePart, "dd/MM/yyyy HH:mm:ss.zzz");
    if (dt.isValid()) return dt;

    // 尝试替换斜杠为短横后的格式
    QString datePart2 = datePart;
    datePart2.replace('/', '-');
    dt = QDateTime::fromString(datePart2 + " " + timePart, "dd-MM-yyyy HH:mm:ss.zzz");
    if (dt.isValid()) return dt;

    // 尝试 yyyy-MM-dd 格式（常见）
    dt = QDateTime::fromString(datePart2 + " " + timePart, "yyyy-MM-dd HH:mm:ss.zzz");
    if (dt.isValid()) return dt;

    // 尝试无分隔符格式
    dt = QDateTime::fromString(datePart + " " + timePart, "yyyyMMdd HH:mm:ss.zzz");
    if (dt.isValid()) return dt;

    return QDateTime();
}

void RecordManagerDialog::refreshTransient()
{
    loadRecords(true);
}

void RecordManagerDialog::refreshSteady()
{
    loadRecords(false);
}

void RecordManagerDialog::loadRecords(bool isTransient)
{
    QString subDir = isTransient ? "Transient" : "Steady";
    QString dirPath = getRecordingsBasePath() + "/Recordings/" + subDir;
    qDebug() << "Scanning directory:" << dirPath;
    QDir dir(dirPath);
    if (!dir.exists()) {
        qDebug() << "Directory does NOT exist!";
                // 可选：尝试创建目录
        dir.mkpath(".");
        if (isTransient) m_tableTransient->setRowCount(0);
        else m_tableSteady->setRowCount(0);
        return;
    }
    QStringList filters;
    filters << "*.cfg";
    QFileInfoList cfgFiles = dir.entryInfoList(filters, QDir::Files);

    QDateTime startFilter, endFilter;
    QString triggerFilter;
    QString nameFilter;
    if (isTransient) {
        startFilter = m_startTimeTransient->dateTime();
        endFilter = m_endTimeTransient->dateTime();
        triggerFilter = m_triggerTypeCombo->currentText();
        nameFilter = m_nameFilter->text().trimmed();
    } else {
        startFilter = m_startTimeSteady->dateTime();
        endFilter = m_endTimeSteady->dateTime();
    }

    QList<QMap<QString, QVariant>> records;
    for (const QFileInfo &cfgInfo : cfgFiles) {
        QString cfgPath = cfgInfo.absoluteFilePath();
        QDateTime startTime;
        double durationSec = 0;
        qint64 totalSizeKB = 0;
        QString triggerType;
        qDebug() << "Trying to parse:" << cfgPath;
        if (!parseCfgBasicInfo(cfgPath, startTime, durationSec, totalSizeKB, triggerType))
        {
            qDebug() << "  -> parse failed";
            continue;
        }
        qDebug() << "  -> startTime=" << startTime << "duration=" << durationSec << "trigger=" << triggerType;
        if (!startTime.isValid()) continue;
        if (startTime < startFilter || startTime > endFilter) continue;
        if (isTransient) {
            if (triggerFilter != "全部" && triggerType != triggerFilter) continue;
            if (!nameFilter.isEmpty() && !cfgInfo.fileName().contains(nameFilter, Qt::CaseInsensitive)) continue;
        }
        QMap<QString, QVariant> rec;
        rec["fileName"] = cfgInfo.fileName();
        rec["filePath"] = cfgPath;
        rec["startTime"] = startTime;
        rec["duration"] = durationSec;
        rec["sizeKB"] = totalSizeKB;
        if (isTransient) rec["triggerType"] = triggerType;
        records.append(rec);
    }

    std::sort(records.begin(), records.end(),
              [](const QMap<QString, QVariant> &a, const QMap<QString, QVariant> &b) {
                  return a["startTime"].toDateTime() > b["startTime"].toDateTime();
              });

    QTableWidget *table = isTransient ? m_tableTransient : m_tableSteady;
    table->setRowCount(records.size());
    for (int i = 0; i < records.size(); ++i) {
        const auto &rec = records[i];
        table->setItem(i, 0, new QTableWidgetItem(QString::number(i+1)));
        table->setItem(i, 1, new QTableWidgetItem(rec["startTime"].toDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz")));
        if (isTransient) {
            table->setItem(i, 2, new QTableWidgetItem(rec["triggerType"].toString()));
            table->setItem(i, 3, new QTableWidgetItem(rec["fileName"].toString()));
            table->setItem(i, 4, new QTableWidgetItem(QString::number(rec["duration"].toDouble(), 'f', 3)));
            table->setItem(i, 5, new QTableWidgetItem(QString::number(rec["sizeKB"].toInt())));
            table->item(i, 3)->setData(Qt::UserRole, rec["filePath"].toString());
        } else {
            table->setItem(i, 1, new QTableWidgetItem(rec["fileName"].toString()));
            table->setItem(i, 2, new QTableWidgetItem(QString::number(rec["duration"].toDouble(), 'f', 3)));
            table->setItem(i, 3, new QTableWidgetItem(QString::number(rec["sizeKB"].toInt())));
            table->setItem(i, 4, new QTableWidgetItem(rec["startTime"].toDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz")));
            table->item(i, 1)->setData(Qt::UserRole, rec["filePath"].toString());
        }
    }
}

void RecordManagerDialog::onOpenFile()
{
    QTableWidget *table = nullptr;
    if (m_tabWidget->currentIndex() == 0)
        table = m_tableTransient;
    else
        table = m_tableSteady;
    int row = table->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "提示", "请先选中一行记录");
        return;
    }
    QString cfgPath;
    if (m_tabWidget->currentIndex() == 0)
        cfgPath = table->item(row, 3)->data(Qt::UserRole).toString();
    else
        cfgPath = table->item(row, 1)->data(Qt::UserRole).toString();
    if (cfgPath.isEmpty() || !QFile::exists(cfgPath)) {
        QMessageBox::warning(this, "错误", "文件不存在: " + cfgPath);
        return;
    }
    // 调用主窗口打开文件
    MainWindow *mw = qobject_cast<MainWindow*>(parent());
    if (!mw) {
        mw = qobject_cast<MainWindow*>(window());
    }
    if (mw) {
        QString fileName = cfgPath.left(cfgPath.size() - 4);
        mw->openExternalFile(fileName);  // 需要主窗口提供公共接口
    } else {
        QMessageBox::warning(this, "错误", "无法找到主窗口");
    }
}

void RecordManagerDialog::onDeleteFile()
{
    QTableWidget *table = nullptr;
    if (m_tabWidget->currentIndex() == 0)
        table = m_tableTransient;
    else
        table = m_tableSteady;
    int row = table->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "提示", "请先选中一行记录");
        return;
    }
    QString cfgPath;
    if (m_tabWidget->currentIndex() == 0)
        cfgPath = table->item(row, 3)->data(Qt::UserRole).toString();
    else
        cfgPath = table->item(row, 1)->data(Qt::UserRole).toString();
    if (cfgPath.isEmpty()) return;

    QMessageBox::StandardButton reply = QMessageBox::question(this, "确认删除",
        QString("确定要删除录波文件吗？\n%1\n及其对应的.dat文件").arg(cfgPath),
        QMessageBox::Yes | QMessageBox::No);
    if (reply != QMessageBox::Yes) return;

    QString datPath = cfgPath.left(cfgPath.size() - 4) + ".dat";
    bool ok = QFile::remove(cfgPath);
    if (QFile::exists(datPath))
        ok = QFile::remove(datPath) && ok;
    if (ok) {
        QMessageBox::information(this, "成功", "文件已删除");
        if (m_tabWidget->currentIndex() == 0)
            refreshTransient();
        else
            refreshSteady();
    } else {
        QMessageBox::warning(this, "错误", "删除文件失败");
    }
}
