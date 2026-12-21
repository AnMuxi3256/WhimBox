#pragma once

#include <string_view>
#include <vector>

// 一个工具 = 菜单上的一行 + 一个入口函数。
// 加新工具：在 tools/ 里写好入口，再回到 工具注册.cpp 的注册表里加一行。
struct Tool {
    std::string_view name;     // 菜单里显示的名字
    std::string_view summary;  // 菜单里显示的一句话说明
    int (*run)();              // 工具入口，返回 0 表示正常结束
};

const std::vector<Tool>& AllTools();
