//
// Created by HP on 2026/8/9.
//

#pragma once

#include <QWidget>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>
#include <QPushButton>

struct DataStatistics {
    void reset();

    qint64 receivedPoints = 0;
    qint64 packetCount = 0;
    qint64 droppedPackets = 0;
    qint64 outOfOrderPackets = 0;
    qint64 packetSampleCountSum = 0;
    qint64 serverTimestampPoints = 0;
    qint64 estimatedTimestampPoints = 0;
    qint64 droppedPoints = 0;
    qint64 outOfOrderPoints = 0;
    qint64 timeRollbackPoints = 0;
    qint64 intervalCount = 0;
    qint64 latencyCount = 0;
    int lastPacketSampleCount = 0;
    int maxPacketSampleCount = 0;
    double intervalSumUs = 0.0;
    double minIntervalUs = 0.0;
    double maxIntervalUs = 0.0;
    double lastLatencyMs = 0.0;
    double latencySumMs = 0.0;
    double maxLatencyMs = 0.0;
};


class DataStatisticsWidget : public QGroupBox
{
    Q_OBJECT
public:
    explicit DataStatisticsWidget(QWidget *parent = nullptr);
    void updateStatistics(int configuredSampleRate,
                          int serverSampleRate,
                          int detectedSampleRate,
                          int effectiveSampleRate,
                          int cacheCapacity,
                          int pointsPerSecond,
                          int packetsPerSecond,
                          int channelCount,
                          int plottedPointCount,
                          double lastPlotElapsedMs,
                          double averagePlotElapsedMs,
                          double lastRefreshElapsedMs,
                          double averageRefreshElapsedMs,
                          const DataStatistics &stats);

signals:
    void resetRequested();

private:
    QLabel *m_configuredSampleRateLabel = nullptr;
    QLabel *m_serverSampleRateLabel = nullptr;
    QLabel *m_detectedSampleRateLabel = nullptr;
    QLabel *m_effectiveSampleRateLabel = nullptr;
    QLabel *m_cacheCapacityLabel = nullptr;
    QLabel *m_channelCountValueLabel = nullptr;
    QLabel *m_pointsPerSecondLabel = nullptr;
    QLabel *m_packetsPerSecondLabel = nullptr;
    QLabel *m_packetCountLabel = nullptr;
    QLabel *m_packetSamplesLabel = nullptr;
    QLabel *m_plotPointCountLabel = nullptr;
    QLabel *m_plotElapsedLabel = nullptr;
    QLabel *m_averagePlotElapsedLabel = nullptr;
    QLabel *m_refreshElapsedLabel = nullptr;
    QLabel *m_averageRefreshElapsedLabel = nullptr;
    QLabel *m_receivedLabel = nullptr;
    QLabel *m_theoreticalIntervalLabel = nullptr;
    QLabel *m_avgIntervalLabel = nullptr;
    QLabel *m_maxIntervalLabel = nullptr;
    QLabel *m_minIntervalLabel = nullptr;
    QLabel *m_dropLabel = nullptr;
    QLabel *m_packetDropLabel = nullptr;
    QLabel *m_packetOutOfOrderLabel = nullptr;
    QLabel *m_outOfOrderLabel = nullptr;
    QLabel *m_rollbackLabel = nullptr;
    QLabel *m_latencyLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_resetButton = nullptr;
};