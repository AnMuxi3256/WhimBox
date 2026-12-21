#pragma once

#include <string_view>

namespace idcard {

// 17 位本体 → 第 18 位校验码（'0'~'9' 或 'X'）。
// 调用前保证 id17 长度为 17 且全是数字。
char ComputeCheckDigit(std::string_view id17);

// 身份证信息工具的入口。
int Run();

}  // namespace idcard
