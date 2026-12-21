// 奇想箱 · WhimBox —— 主程序：只负责菜单、读入和分发。
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <iostream>
#include <string>

#include "工具.h"
#include "控制台.h"

namespace {

void PrintMenu() {
    const auto& tools = AllTools();
    std::cout << "==================================================\n"
              << "                 奇想箱 · WhimBox\n"
              << "           一箱子的突发奇想，又装回来了\n"
              << "==================================================\n";
    for (std::size_t i = 0; i < tools.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << tools[i].name << '\n'
                  << "       " << tools[i].summary << '\n';
    }
    std::cout << "  0. 退出\n"
              << "--------------------------------------------------\n";
}

// 读一个菜单编号；不是干净的数字时返回 -1。
int ParseChoice(const std::string& text) {
    try {
        std::size_t used = 0;
        const int value = std::stoi(text, &used);
        if (used != text.size()) return -1;
        return value;
    } catch (...) {
        return -1;
    }
}

}  // namespace

int main() {
    // 让控制台按 UTF-8 收发，中文才不会乱码。
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    const auto& tools = AllTools();
    for (;;) {
        PrintMenu();
        std::string input;
        if (!ReadLine("请输入编号：", input)) break;
        if (input.empty()) continue;

        if (input == "q" || input == "Q") break;

        const int choice = ParseChoice(input);
        if (choice == 0) break;
        if (choice < 1 || choice > static_cast<int>(tools.size())) {
            std::cout << "\n没有这个编号，请重新输入。\n\n";
            continue;
        }

        const int result = tools[static_cast<std::size_t>(choice - 1)].run();
        std::cout << '\n';
        if (result != 0) {
            std::cout << "这个工具没有正常结束（返回 " << result << "）。\n";
        }
        std::string dummy;
        if (!ReadLine("按回车返回主菜单…", dummy)) break;
        std::cout << '\n';
    }

    std::cout << "箱子合上了，下次再来翻翻。\n";
    return 0;
}
