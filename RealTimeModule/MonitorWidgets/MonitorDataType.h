#pragma once

#include <string_view>
#include <optional>
#include <array>
#include <QStringList>
#include <QString>

class MonitorDataType {
public:
    // 内部普通枚举
    enum Value {
        Sample,         // 采样值 (原波形数据拆分)
        RMS,            // 有效值 (原波形数据拆分)
        Phase,          // 相量数据
        Power,          // 功率监视
        Differential,   // 差流监视
        Harmonic,       // 谐波监视
        Analog,         // 模拟量监视
        Digital,        // 开关量监视
        DeviceStatus    // 装置工况
    };

    // 默认构造函数 (将默认值设为 Sample)
    constexpr MonitorDataType(Value v = Sample) : m_value(v) {}

    // 【实例方法】返回用于 UI 显示的中文文本
    [[nodiscard]] constexpr std::string_view toDisplayString() const {
        switch (m_value) {
            case Sample:       return "采样值";
            case RMS:          return "有效值";
            case Phase:        return "相量数据";
            case Power:        return "功率监视";
            case Differential: return "差流监视";
            case Harmonic:     return "谐波监视";
            case Analog:       return "模拟量监视";
            case Digital:      return "开关量监视";
            case DeviceStatus: return "装置工况";
        }
        return "未知类型";
    }

    // 【静态方法】根据 UI 中文文本解析为枚举对象
    static std::optional<MonitorDataType> fromDisplayString(std::string_view str) {
        if (str == "采样值") return Sample;
        if (str == "有效值") return RMS;
        if (str == "相量数据") return Phase;
        if (str == "功率监视") return Power;
        if (str == "差流监视") return Differential;
        if (str == "谐波监视") return Harmonic;
        if (str == "模拟量监视") return Analog;
        if (str == "开关量监视") return Digital;
        if (str == "装置工况") return DeviceStatus;
        return std::nullopt;
    }

    [[nodiscard]] constexpr std::string_view toEnglishString() const {
        switch (m_value) {
            case Sample:       return "Sample";
            case RMS:          return "RMS";
            case Phase:        return "Phase";
            case Power:        return "Power";
            case Differential: return "Differential";
            case Harmonic:     return "Harmonic";
            case Analog:       return "Analog";
            case Digital:      return "Digital";
            case DeviceStatus: return "DeviceStatus";
        }
        return "Unknown";
    }

    // ---------- 新增：根据英文字符串解析为枚举对象 ----------
    static std::optional<MonitorDataType> fromEnglishString(std::string_view str) {
        // 转为小写字符串用于比较
        std::string lower(str);
        for (char& c : lower) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }

        if (lower == "sample")        return Sample;
        if (lower == "rms")           return RMS;
        if (lower == "phase")         return Phase;
        if (lower == "power")         return Power;
        if (lower == "differential")  return Differential;
        if (lower == "harmonic")      return Harmonic;
        if (lower == "analog")        return Analog;
        if (lower == "digital")       return Digital;
        if (lower == "devicestatus")  return DeviceStatus;
        return std::nullopt;
    }

    // ----------------- 集合与列表获取 -----------------

    // 【静态方法】获取包含所有枚举值的标准 C++ 数组 (支持范围 for 循环)
    // 注意：数组大小已更新为 9
    static constexpr std::array<Value, 9> allValues() {
        return {
            Sample, RMS, Phase, Power, Differential,
            Harmonic, Analog, Digital, DeviceStatus
        };
    }

    // 【静态方法】直接输出 Qt 原生的 QStringList，专门用于 UI 控件初始化
    static QStringList allDisplayStrings() {
        QStringList list;
        for (const Value val : allValues()) {
            list << QString::fromUtf8(MonitorDataType(val).toDisplayString().data());
        }
        return list;
    }

    // ------------------------------------------------------

    // 允许隐式转换为内部枚举
    constexpr operator Value() const { return m_value; }

private:
    Value m_value;
};