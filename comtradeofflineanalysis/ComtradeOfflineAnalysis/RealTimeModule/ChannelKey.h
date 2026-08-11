//
// Created by HP on 2026/8/7.
//

#ifndef COMTRADEOFFLINEANALYSIS_CHANNELKEY_H
#define COMTRADEOFFLINEANALYSIS_CHANNELKEY_H


#include <QSet>
#include <QDataStream>

// 通道唯一标识：由 type + id 组合确定（V2.0 协议）
struct ChannelKey {
    ChannelKey() = default;

    QString type; // "电流" / "电压" / "开关量"
    int id; // 通道编号（在同一 type 下唯一）

    bool operator<(const ChannelKey &other) const {
        if (type != other.type) return type < other.type;
        return id < other.id;
    }

    bool operator==(const ChannelKey &other) const {
        return type == other.type && id == other.id;
    }
};

// ChannelKey 的 qHash 特化（用于 QSet）
inline uint qHash(const ChannelKey &key, uint seed = 0) {
    return qHash(key.type, seed) ^ static_cast<uint>(key.id);
}

// ChannelKey 序列化（用于 QDataStream，QListWidgetItem UserRole）
inline QDataStream &operator<<(QDataStream &out, const ChannelKey &key) {
    out << key.type << key.id;
    return out;
}

inline QDataStream &operator>>(QDataStream &in, ChannelKey &key) {
    in >> key.type >> key.id;
    return in;
}
#endif //COMTRADEOFFLINEANALYSIS_CHANNELKEY_H
