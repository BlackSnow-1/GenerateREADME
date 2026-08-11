//
// Created by HP on 2026/8/9.
//

#include "DataStatisticsWidget.h"
#include <QStringList>

// 极简复位：利用编译器生成的默认赋值操作符覆盖当前对象
void DataStatistics::reset() {
    *this = DataStatistics();
}

// （假设你需要这个辅助函数，因为原代码调用了它但未提供实现[cite: 1]）
QString DataStatisticsWidget::formatCount(const qint64 count) const {
    return QString::number(count); // 示例实现
}

DataStatisticsWidget::DataStatisticsWidget(QWidget *parent)
    : QGroupBox(QStringLiteral("数据验证"), parent) {
    // 布局代码保持不变[cite: 1]
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(8);

    QGridLayout *layout = new QGridLayout();
    layout->setHorizontalSpacing(12);
    layout->setVerticalSpacing(6);

    auto addRow = [&](int row, const QString &name, QLabel *&valueLabel) {
        QLabel *nameLabel = new QLabel(name, this);
        valueLabel = new QLabel("-", this);
        valueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        layout->addWidget(nameLabel, row, 0);
        layout->addWidget(valueLabel, row, 1);
    };

    // 初始化所有 Label[cite: 1]
    addRow(0, QStringLiteral("配置采样率"), m_configuredSampleRateLabel);
    addRow(1, QStringLiteral("服务端采样率"), m_serverSampleRateLabel);
    addRow(2, QStringLiteral("实测采样率"), m_detectedSampleRateLabel);
    addRow(3, QStringLiteral("缓存采样率"), m_effectiveSampleRateLabel);
    addRow(4, QStringLiteral("缓存容量"), m_cacheCapacityLabel);
    addRow(5, QStringLiteral("接收点数"), m_receivedLabel);
    addRow(6, QStringLiteral("理论间隔"), m_theoreticalIntervalLabel);
    addRow(7, QStringLiteral("平均间隔"), m_avgIntervalLabel);
    addRow(8, QStringLiteral("最大间隔"), m_maxIntervalLabel);
    addRow(9, QStringLiteral("最小间隔"), m_minIntervalLabel);
    addRow(10, QStringLiteral("丢点数量"), m_dropLabel);
    addRow(11, QStringLiteral("乱序数量"), m_outOfOrderLabel);
    addRow(12, QStringLiteral("时间回退"), m_rollbackLabel);
    addRow(13, QStringLiteral("每秒接收点数"), m_pointsPerSecondLabel);
    addRow(14, QStringLiteral("窗口绘制点数"), m_plotPointCountLabel);
    addRow(15, QStringLiteral("最近绘图耗时"), m_plotElapsedLabel);
    addRow(16, QStringLiteral("平均绘图耗时"), m_averagePlotElapsedLabel);
    addRow(17, QStringLiteral("通道数"), m_channelCountValueLabel);
    addRow(18, QStringLiteral("每秒数据包数"), m_packetsPerSecondLabel);
    addRow(19, QStringLiteral("总数据包数"), m_packetCountLabel);
    addRow(20, QStringLiteral("单包样本数"), m_packetSamplesLabel);
    addRow(21, QStringLiteral("丢包估算"), m_packetDropLabel);
    addRow(22, QStringLiteral("包乱序"), m_packetOutOfOrderLabel);
    addRow(23, QStringLiteral("网络延迟"), m_latencyLabel);
    addRow(24, QStringLiteral("界面刷新耗时"), m_refreshElapsedLabel);
    addRow(25, QStringLiteral("平均刷新耗时"), m_averageRefreshElapsedLabel);

    mainLayout->addLayout(layout);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setWordWrap(true);
    mainLayout->addWidget(m_statusLabel);



    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    m_resetButton = new QPushButton(QStringLiteral("重置统计"), this);
    connect(m_resetButton, &QPushButton::clicked, this, &DataStatisticsWidget::resetRequested);
    buttonLayout->addWidget(m_resetButton);
    mainLayout->addLayout(buttonLayout);

    // 提取魔术数字并使用新的结构体初始化[cite: 1]
    UiMetrics defaultMetrics;
    defaultMetrics.configuredSampleRate = 256;
    defaultMetrics.effectiveSampleRate = 256;
    defaultMetrics.cacheCapacity = 2560;

    updateStatistics(defaultMetrics, DataStatistics());
}

void DataStatisticsWidget::updateStatistics(const UiMetrics &metrics, const DataStatistics &stats) const {
    // 计算指标部分保持不变[cite: 1]
    const double theoreticalMs = metrics.effectiveSampleRate > 0 ? 1000.0 / metrics.effectiveSampleRate : 0.0;
    const double avgMs = stats.intervalCount > 0 ? (stats.intervalSumUs / stats.intervalCount) / 1000.0 : 0.0;
    const double minMs = stats.intervalCount > 0 ? stats.minIntervalUs / 1000.0 : 0.0;
    const double maxMs = stats.intervalCount > 0 ? stats.maxIntervalUs / 1000.0 : 0.0;
    const double avgPacketSamples = stats.packetCount > 0
                                        ? static_cast<double>(stats.packetSampleCountSum) / stats.packetCount
                                        : 0.0;
    const double avgLatencyMs = stats.latencyCount > 0
                                    ? stats.latencySumMs / stats.latencyCount
                                    : 0.0;

    // 移除冗余的空指针检查，代码更清爽
    m_configuredSampleRateLabel->setText(QStringLiteral("%1 Hz").arg(metrics.configuredSampleRate));
    m_serverSampleRateLabel->setText(metrics.serverSampleRate > 0
                                         ? QStringLiteral("%1 Hz").arg(metrics.serverSampleRate)
                                         : QStringLiteral("-"));
    m_detectedSampleRateLabel->setText(metrics.detectedSampleRate > 0
                                           ? QStringLiteral("%1 Hz").arg(metrics.detectedSampleRate)
                                           : QStringLiteral("-"));
    m_effectiveSampleRateLabel->setText(QStringLiteral("%1 Hz").arg(metrics.effectiveSampleRate));

    m_channelCountValueLabel->setText(QString::number(metrics.channelCount));
    m_pointsPerSecondLabel->setText(QStringLiteral("%1 点/秒").arg(formatCount(metrics.pointsPerSecond)));
    m_packetsPerSecondLabel->setText(QStringLiteral("%1 包/秒").arg(formatCount(metrics.packetsPerSecond)));
    m_packetCountLabel->setText(formatCount(stats.packetCount));

    m_packetSamplesLabel->setText(stats.packetCount > 0
                                      ? QStringLiteral("最近 %1 / 平均 %2 / 最大 %3")
                                      .arg(stats.lastPacketSampleCount)
                                      .arg(avgPacketSamples, 0, 'f', 1)
                                      .arg(stats.maxPacketSampleCount)
                                      : QStringLiteral("-"));

    m_plotPointCountLabel->setText(formatCount(metrics.plottedPointCount));
    m_plotElapsedLabel->setText(QStringLiteral("%1 ms").arg(metrics.lastPlotElapsedMs, 0, 'f', 2));
    m_averagePlotElapsedLabel->setText(QStringLiteral("%1 ms").arg(metrics.averagePlotElapsedMs, 0, 'f', 2));
    m_refreshElapsedLabel->setText(QStringLiteral("%1 ms").arg(metrics.lastRefreshElapsedMs, 0, 'f', 2));
    m_averageRefreshElapsedLabel->setText(QStringLiteral("%1 ms").arg(metrics.averageRefreshElapsedMs, 0, 'f', 2));

    m_cacheCapacityLabel->setText(QStringLiteral("%1 点/通道").arg(formatCount(metrics.cacheCapacity)));
    m_receivedLabel->setText(formatCount(stats.receivedPoints));
    m_theoreticalIntervalLabel->setText(QStringLiteral("%1 ms").arg(theoreticalMs, 0, 'f', 5));
    m_avgIntervalLabel->setText(stats.intervalCount > 0
                                    ? QStringLiteral("%1 ms").arg(avgMs, 0, 'f', 5)
                                    : QStringLiteral("-"));
    m_maxIntervalLabel->setText(stats.intervalCount > 0
                                    ? QStringLiteral("%1 ms").arg(maxMs, 0, 'f', 5)
                                    : QStringLiteral("-"));
    m_minIntervalLabel->setText(stats.intervalCount > 0
                                    ? QStringLiteral("%1 ms").arg(minMs, 0, 'f', 5)
                                    : QStringLiteral("-"));
    m_dropLabel->setText(QString::number(stats.droppedPoints));
    m_packetDropLabel->setText(QString::number(stats.droppedPackets));
    m_packetOutOfOrderLabel->setText(QString::number(stats.outOfOrderPackets));
    m_outOfOrderLabel->setText(QString::number(stats.outOfOrderPoints));
    m_rollbackLabel->setText(QString::number(stats.timeRollbackPoints));

    m_latencyLabel->setText(stats.latencyCount > 0
                                ? QStringLiteral("最近 %1 ms / 平均 %2 ms / 最大 %3 ms")
                                .arg(stats.lastLatencyMs, 0, 'f', 1)
                                .arg(avgLatencyMs, 0, 'f', 1)
                                .arg(stats.maxLatencyMs, 0, 'f', 1)
                                : QStringLiteral("-"));

    // 状态提示逻辑保持不变[cite: 1]
    QStringList statusItems;
    if (metrics.serverSampleRate > 0 && qAbs(metrics.serverSampleRate - metrics.configuredSampleRate) > qMax(
            1, metrics.configuredSampleRate / 20)) {
        statusItems.append(QStringLiteral("服务端采样率与配置采样率不一致，客户端已按 %1 Hz 扩展缓存。").arg(metrics.effectiveSampleRate));
    }
    if (metrics.detectedSampleRate > 0 && qAbs(metrics.detectedSampleRate - metrics.configuredSampleRate) > qMax(
            1, metrics.configuredSampleRate / 20)) {
        statusItems.append(QStringLiteral("实测采样率与配置采样率不一致，客户端已按 %1 Hz 扩展缓存。").arg(metrics.effectiveSampleRate));
    }
    if (statusItems.isEmpty()) {
        statusItems.append(QStringLiteral("采样率匹配状态正常。"));
    }
    if (stats.estimatedTimestampPoints > 0) {
        statusItems.append(QStringLiteral("服务端未给出逐点时间戳的点数: %1；这部分只能按帧采样率估算。")
            .arg(formatCount(stats.estimatedTimestampPoints)));
    }
    if (stats.serverTimestampPoints == 0 && stats.receivedPoints > 0) {
        statusItems.append(QStringLiteral("当前没有服务端逐点时间戳，不能严谨证明服务端真实采样率。"));
    }
    m_statusLabel->setText(statusItems.join(QStringLiteral("\n")));
}
