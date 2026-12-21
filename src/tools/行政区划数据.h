#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace areacodes {

// 一个地址码的一个历史版本。
struct RegionVersion {
    std::string code;      // 6 位地址码
    std::string name;      // 当时的短名，比如“东郊区”
    std::string fullName;  // 按当时上级拼好的全名，比如“天津市东郊区”
    int start = 0;         // 首个有效年份（含）
    int end = 0;           // 不再生效的年份（不含）；0 = 截至 2025 年快照仍在用
    char status = '?';     // A 在用；C 变更（同码续用的旧版）；R 已停用
};

struct RegionLookup {
    bool found = false;
    RegionVersion primary;                // 默认版本：在用的那个，否则最后一个
    std::vector<RegionVersion> versions;  // 该码的全部版本，按年份从早到晚
};

// 数据来源：yescallop/areacodes（CC0 1.0），1981–2025 年历史区划。
// 只给代码不带年份：优先取在用版本，否则取最后停用的版本。
RegionLookup Lookup(std::string_view code);

}  // namespace areacodes
