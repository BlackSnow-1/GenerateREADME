//
// Created by HP on 2026/8/9.
//

#ifndef COMTRADEOFFLINEANALYSIS_REALTIMERINGBUFFER_H
#define COMTRADEOFFLINEANALYSIS_REALTIMERINGBUFFER_H

#include  <QVector>


struct RealtimeSamplePoint {
    qint64 timestampUs = 0;
    double value = 0.0;
};

class RealtimeRingBuffer
{
public:
    void setCapacity(int capacity);
    void clear();
    void append(qint64 timestampUs, double value);
    [[nodiscard]] int size() const { return m_count; }
    [[nodiscard]] bool isEmpty() const { return m_count == 0; }
    [[nodiscard]] qint64 latestTimestampUs() const;
    [[nodiscard]] int countSince(double minEpochSec) const;
    void toVectors(double minEpochSec, QVector<double> &times, QVector<double> &values) const;

private:
    QVector<RealtimeSamplePoint> m_points;
    int m_start = 0;
    int m_count = 0;
};

#endif //COMTRADEOFFLINEANALYSIS_REALTIMERINGBUFFER_H
