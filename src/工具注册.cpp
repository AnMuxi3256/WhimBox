// 工具注册表：主菜单照着这张表生成。
// 加新工具时，只需要在 tools/ 里写好实现，然后在这里加一行。
#include "工具.h"

#include "tools/图种合成.h"
#include "tools/身份证信息工具.h"

const std::vector<Tool>& AllTools() {
    static const std::vector<Tool> tools = {
        {"身份证信息工具",
         "解读地址码、出生日期、性别，算校验码或检查校验码对不对",
         idcard::Run},
        {"图种合成",
         "把 zip 压缩包藏进 .jpg / .jpeg / .png 图片里",
         imagezip::Run},
    };
    return tools;
}
