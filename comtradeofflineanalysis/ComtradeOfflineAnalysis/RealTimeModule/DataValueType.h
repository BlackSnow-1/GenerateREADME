//
// Created by HP on 2026/8/9.
//

#ifndef COMTRADEOFFLINEANALYSIS_DATAVALUETYPE_H
#define COMTRADEOFFLINEANALYSIS_DATAVALUETYPE_H

#include <string_view>
#include <optional>

class DataValueType {
public:
    // 将实际的枚举项定义为内部普通枚举
    enum Value {
        Primary,   // 一次值
        Secondary  // 二次值
    };

    // 默认构造函数（默认设为一次值）
    constexpr DataValueType(Value v = Primary) : m_value(v) {}

    // 【类内方法】实例方法：返回字符串
    constexpr std::string_view toString() const {
        switch (m_value) {
            case Primary:   return "Primary";
            case Secondary: return "Secondary";
        }
        return "Unknown";
    }

    // 【类内方法】静态方法：根据字符串构造
    [[nodiscard]] static std::optional<DataValueType> fromString(const std::string_view str) {
        if (str == "Primary")   return Primary;
        if (str == "Secondary") return Secondary;
        return std::nullopt;
    }

    // 允许隐式转换为内部枚举
    constexpr operator Value() const { return m_value; }

private:
    Value m_value;
};


#endif //COMTRADEOFFLINEANALYSIS_DATAVALUETYPE_H
