#pragma once

#include <iostream>
#include <string>
#include <string_view>

// 去掉首尾空白（包括 Windows 输入里常见的 \r）。
inline std::string Trim(std::string_view text) {
    const auto isSpace = [](unsigned char ch) {
        return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '\v' || ch == '\f';
    };
    std::size_t begin = 0;
    while (begin < text.size() && isSpace(static_cast<unsigned char>(text[begin]))) {
        ++begin;
    }
    std::size_t end = text.size();
    while (end > begin && isSpace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return std::string(text.substr(begin, end - begin));
}

// 输出提示并读一整行。读不到（EOF）时返回 false。
inline bool ReadLine(const std::string& prompt, std::string& line) {
    std::cout << prompt << std::flush;
    if (!std::getline(std::cin, line)) {
        std::cout << '\n';
        return false;
    }
    line = Trim(line);
    return true;
}
