//
// Created by HP on 2026/8/16.
//

#pragma once

/**
 * 多核离屏渲染（Off-screen Rendering）架构实现思路
 *
 * 本模块旨在解决高频实时波形显示场景下，Qt 主线程因海量数据绘制导致的 CPU 跑满、界面假死以及反向阻塞底层数据泵的问题。
 *
 * 1. 核心破局点：离屏渲染 (Off-screen Rendering)
 * Qt 严禁在子线程中直接操作 UI 控件（如 QWidget、QCustomPlot）。但 Qt 允许在子线程中使用 QPainter 对 QImage 进行绘制。
 * 思路：将耗时的“坐标计算、极值抽稀、线段连接”等纯 CPU 计算密集型任务剥离到子线程。子线程 in后台画好一张透明背景的 QImage 后，主线程只负责极其轻量的“贴图（QPixmap）”操作。
 *
 * 2. 架构模型：“包工头”与“打工人”
 * 打工人 (RenderWorker)：一个纯粹的 QObject 类，被流放（moveToThread）到独立子线程中工作。它不关心业务逻辑，只负责接收坐标数据，埋头画图，画完交差（发射 imageReady 信号）。
 * 包工头 (OffscreenRenderManager)：对外的黑盒接口。它负责为每一个波形通道分配一个专属的 QThread 和 RenderWorker。UI 层只需要把数据快照扔给管理器，管理器会自动将任务跨线程派发。
 *
 * 3. 性能护城河：最新帧缓冲与等待机制
 * 在高频数据流下，如果画图速度稍慢，直接死等会导致主线程队列堵塞。
 * 思路：在 RenderWorker 中引入“最新帧暂存槽”与互斥锁。
 * - 当子线程正忙于渲染时，新来的渲染请求不会被丢弃，而是被暂存为“待处理的最新帧”。
 * - 子线程一旦完成当前帧绘制，会立即检查暂存槽，若有新帧则无缝开始渲染，确保画面永远连续且不丢帧。
 *
 * 4. 跨线程零拷贝优化 (Zero-Copy)
 * 主线程向子线程投递几十万个数据的 QVector<double> 数组时，利用 Qt 容器底层的隐式共享（Copy-On-Write, COW）机制。只要子线程不修改数组内容，跨线程传值就只是传递了一个指针（引用计数 +1），开销接近于零。
 */

#include <QObject>
#include <QThread>
#include <QMap>
#include <QImage>
#include <QColor>
#include <QVector>
#include <QPainter>
#include <QMutex>
#include <atomic>
#include "RealTimeModule/ChannelKey.h"

// 待渲染的数据包结构体
struct RenderPacket {
    int width = 0;
    int height = 0;
    QVector<double> times;
    QVector<double> vals;
    double xMin = 0, xMax = 0;
    double yMin = 0, yMax = 0;
    QColor color;
    bool isDigital = false;
    bool hasData = false;
};


class RenderWorker : public QObject {
    Q_OBJECT
public:
    explicit RenderWorker(ChannelKey key, QObject* parent = nullptr)
        : QObject(parent), m_key(key), m_isRendering(false) {}

public slots:
    void render(int width, int height,
                QVector<double> times, QVector<double> vals,
                double xMin, double xMax, double yMin, double yMax,
                QColor color, bool isDigital);

    signals:
        void imageReady(ChannelKey key, QImage image);

private:
    void processNextFrame();

    ChannelKey m_key;
    std::atomic<bool> m_isRendering;

    QMutex m_mutex;
    RenderPacket m_pendingPacket; // 暂存最新的一帧（等待渲染）
};


class OffscreenRenderManager : public QObject {
    Q_OBJECT
public:
    explicit OffscreenRenderManager(QObject* parent = nullptr);
    ~OffscreenRenderManager() override;

    void registerChannel(const ChannelKey& key);
    void unregisterChannel(const ChannelKey& key);
    void clearAll();

    void requestRender(const ChannelKey& key,
                       int width, int height,
                       const QVector<double>& times, const QVector<double>& vals,
                       double xMin, double xMax, double yMin, double yMax,
                       QColor color, bool isDigital);

    signals:
        void imageReady(ChannelKey key, QImage image);

private:
    QMap<ChannelKey, QThread*> m_threads;
    QMap<ChannelKey, RenderWorker*> m_workers;
};
