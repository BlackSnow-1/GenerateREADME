//
// Created by HP on 2026/8/9.
//


#include "RealtimeRingBuffer.h"


void RealtimeRingBuffer::setCapacity(int capacity) {
    capacity = qMax(1, capacity);
    if (capacity == m_points.size()) {
        return;
    }

    QVector<RealtimeSamplePoint> ordered;
    ordered.reserve(qMin(m_count, capacity));
    for (int i = qMax(0, m_count - capacity); i < m_count; ++i) {
        ordered.append(m_points[(m_start + i) % m_points.size()]);
    }

    m_points = QVector<RealtimeSamplePoint>(capacity);
    m_start = 0;
    m_count = ordered.size();
    for (int i = 0; i < ordered.size(); ++i) {
        m_points[i] = ordered[i];
    }
}

void RealtimeRingBuffer::clear() {
    m_start = 0;
    m_count = 0;
}

void RealtimeRingBuffer::append(qint64 timestampUs, double value) {
    if (m_points.isEmpty()) {
        setCapacity(1);
    }

    int index = (m_start + m_count) % m_points.size();
    if (m_count == m_points.size()) {
        index = m_start;
        m_start = (m_start + 1) % m_points.size();
    } else {
        ++m_count;
    }
    RealtimeSamplePoint point;
    point.timestampUs = timestampUs;
    point.value = value;
    m_points[index] = point;
}

qint64 RealtimeRingBuffer::latestTimestampUs() const {
    if (m_count <= 0 || m_points.isEmpty()) {
        return 0;
    }
    const int index = (m_start + m_count - 1) % m_points.size();
    return m_points[index].timestampUs;
}

int RealtimeRingBuffer::countSince(double minEpochSec) const {
    int count = 0;
    for (int i = 0; i < m_count; ++i) {
        const RealtimeSamplePoint &point = m_points[(m_start + i) % m_points.size()];
        if (point.timestampUs / 1000000.0 >= minEpochSec) {
            ++count;
        }
    }
    return count;
}

void RealtimeRingBuffer::toVectors(double minEpochSec, QVector<double> &times, QVector<double> &values) const {
    times.clear();
    values.clear();
    times.reserve(m_count);
    values.reserve(m_count);

    for (int i = 0; i < m_count; ++i) {
        const RealtimeSamplePoint &point = m_points[(m_start + i) % m_points.size()];
        const double epochSec = point.timestampUs / 1000000.0;
        if (epochSec < minEpochSec) {
            continue;
        }
        times.append(epochSec);
        values.append(point.value);
    }
}