#include "tools/身份证信息工具.h"

#include "控制台.h"
#include "tools/行政区划数据.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace idcard {
namespace {

// GB 11643-1999 规定的加权因子和校验码映射。
constexpr int kWeights[17] = {7, 9, 10, 5, 8, 4, 2, 1, 6, 3, 7, 9, 10, 5, 8, 4, 2};
constexpr char kCheckCodes[] = "10X98765432";

bool AllDigits(std::string_view text) {
    if (text.empty()) return false;
    for (const char ch : text) {
        if (ch < '0' || ch > '9') return false;
    }
    return true;
}

int ToInt(std::string_view text) {
    int value = 0;
    for (const char ch : text) {
        value = value * 10 + (ch - '0');
    }
    return value;
}

bool IsLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int DaysInMonth(int year, int month) {
    static constexpr int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && IsLeapYear(year)) return 29;
    return kDays[month - 1];
}

std::string PeriodText(int start, int end) {
    // end 是“不再生效的第一年”；0 表示 2025 年快照里还在用。
    const std::string last = end == 0 ? std::string("至今") : std::to_string(end - 1);
    return std::to_string(start) + "–" + last;
}

std::string VersionsText(const std::vector<areacodes::RegionVersion>& versions) {
    std::string out;
    for (const auto& version : versions) {
        if (!out.empty()) out += " → ";
        out += version.fullName + "（" + PeriodText(version.start, version.end) + "）";
    }
    return out;
}

void PrintAddress(std::string_view addressCode) {
    std::cout << "  地址码（第 1–6 位）：" << addressCode << " → ";
    const areacodes::RegionLookup region = areacodes::Lookup(addressCode);
    if (!region.found) {
        std::cout << "未收录（可能是测试号码、非标准码，或超出 1981–2025 年数据范围）\n";
        return;
    }

    std::cout << region.primary.fullName << '\n';
    if (region.primary.status == 'R') {
        std::cout << "          状态：已停用（最后使用到 " << region.primary.end - 1 << " 年）\n";
    }
    if (region.versions.size() > 1) {
        std::cout << "          沿革：" << VersionsText(region.versions) << '\n';
    }
}

void PrintBirthDate(std::string_view birth) {
    const int year = ToInt(birth.substr(0, 4));
    const int month = ToInt(birth.substr(4, 2));
    const int day = ToInt(birth.substr(6, 2));
    const std::string shown = std::string(birth.substr(0, 4)) + "-" +
                              std::string(birth.substr(4, 2)) + "-" +
                              std::string(birth.substr(6, 2));

    std::string problem;
    if (year < 1900) {
        problem = "年份超出可解释范围（不支持 1900 年以前）";
    } else if (month < 1 || month > 12) {
        problem = "月份应在 01–12 之间";
    } else if (day < 1 || day > DaysInMonth(year, month)) {
        problem = "这一天不存在（" + std::to_string(year) + " 年 " +
                  std::to_string(month) + " 月只有 " +
                  std::to_string(DaysInMonth(year, month)) + " 天）";
    } else {
        SYSTEMTIME today{};
        GetLocalTime(&today);
        const int todayYear = static_cast<int>(today.wYear);
        const int todayMonth = static_cast<int>(today.wMonth);
        const int todayDay = static_cast<int>(today.wDay);
        const bool future =
            year > todayYear ||
            (year == todayYear && (month > todayMonth ||
                                   (month == todayMonth && day > todayDay)));
        if (future) {
            problem = "出生日期晚于今天";
        } else {
            int age = todayYear - year;
            if (todayMonth < month || (todayMonth == month && todayDay < day)) {
                --age;
            }
            std::cout << "  出生日期（第 7–14 位）：" << shown << "（周岁 " << age << " 岁）\n";
            return;
        }
    }
    std::cout << "  出生日期（第 7–14 位）：" << shown << " → 无效：" << problem << '\n';
}

void PrintSequenceAndGender(std::string_view input17) {
    const std::string_view sequence = input17.substr(14, 3);
    const int genderDigit = input17[16] - '0';
    std::cout << "  顺序码（第 15–17 位）：" << sequence << " → 第 17 位是 " << genderDigit
              << (genderDigit % 2 == 0 ? "（偶数）→ 女\n" : "（奇数）→ 男\n");
}

void PrintIdInfo(std::string_view digits17) {
    // 第 1–6 位地址码；第 7–14 位出生日期；第 15–17 位顺序码（第 17 位定性别）。
    PrintAddress(digits17.substr(0, 6));
    PrintBirthDate(digits17.substr(6, 8));
    PrintSequenceAndGender(digits17);
}

}  // namespace

char ComputeCheckDigit(std::string_view id17) {
    int sum = 0;
    for (std::size_t i = 0; i < 17; ++i) {
        sum += (id17[i] - '0') * kWeights[i];
    }
    return kCheckCodes[sum % 11];
}

int Run() {
    std::cout << "\n【身份证信息工具】\n"
              << "输入 17 位或 18 位身份证号，解读地址码、出生日期、性别和校验码。\n"
              << "地址码对照 1981–2025 年历史区划数据（yescallop/areacodes，CC0）；\n"
              << "它是户籍登记信息，不代表现在的居住地，也不能当作号码真伪的最终证明。\n"
              << "输入 0 返回主菜单。\n\n";

    for (;;) {
        std::string input;
        if (!ReadLine("请输入号码：", input)) return 0;
        if (input == "0") return 0;
        if (input.empty()) {
            std::cout << "  还没输入，再来一次。\n\n";
            continue;
        }

        if (input.size() != 17 && input.size() != 18) {
            std::cout << "  位数不对：应该是 17 位（算校验码）或 18 位（检查并解读）。\n\n";
            continue;
        }

        const std::string_view digits17(input.data(), 17);
        if (!AllDigits(digits17)) {
            std::cout << "  前 17 位应该全是数字。\n\n";
            continue;
        }

        if (input.size() == 18) {
            char last = input[17];
            if (last == 'x') last = 'X';
            if (!((last >= '0' && last <= '9') || last == 'X')) {
                std::cout << "  第 18 位只能是数字或 X。\n\n";
                continue;
            }
            PrintIdInfo(digits17);
            const char expected = ComputeCheckDigit(digits17);
            std::cout << "  校验码（第 18 位）：" << last << " → ";
            if (last == expected) {
                std::cout << "校验通过\n";
            } else {
                std::cout << "校验不通过（按前 17 位算，应为 " << expected << "）\n";
            }
        } else {
            PrintIdInfo(digits17);
            const char expected = ComputeCheckDigit(digits17);
            std::cout << "  校验码（第 18 位）：未输入 → 按前 17 位算出 " << expected << "\n"
                      << "  完整号码：" << input << expected << '\n';
        }
        std::cout << '\n';
    }
}

}  // namespace idcard
