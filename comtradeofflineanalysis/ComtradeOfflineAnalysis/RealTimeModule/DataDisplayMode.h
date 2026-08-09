//
// Created by HP on 2026/8/9.
//

#ifndef COMTRADEOFFLINEANALYSIS_VALUETYPS_H
#define COMTRADEOFFLINEANALYSIS_VALUETYPS_H


#include <string_view>
#include <optional>

class DataDisplayMode {
public:
    // 将实际的枚举项定义为内部普通枚举
    enum Value {
        SampleValue,  // 采样值（默认）
        RmsValue      // 有效值
    };

    // 默认构造函数（默认设为采样值）
    constexpr DataDisplayMode(Value v = SampleValue) : m_value(v) {}

    // 【类内方法】实例方法：返回字符串
    [[nodiscard]] constexpr std::string_view toString() const {
        switch (m_value) {
            case SampleValue: return "SampleValue";
            case RmsValue:    return "RmsValue";
        }
        return "Unknown";
    }

    // 【类内方法】静态方法：根据字符串构造
    // 返回 std::optional 以安全处理传入非法字符串的情况
    [[nodiscard]] static std::optional<DataDisplayMode> fromString(const std::string_view str) {
        if (str == "SampleValue") return SampleValue;
        if (str == "RmsValue")    return RmsValue;
        return std::nullopt;
    }

    // 允许隐式转换为内部枚举，这样可以在 switch-case 语句中直接使用该对象
    constexpr operator Value() const { return m_value; }

private:
    Value m_value;
};

#endif //COMTRADEOFFLINEANALYSIS_VALUETYPS_H
