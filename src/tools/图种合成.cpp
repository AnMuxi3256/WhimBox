#include "tools/图种合成.h"

#include "控制台.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cwctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <system_error>

namespace imagezip {
namespace {

namespace fs = std::filesystem;

std::wstring Widen(std::string_view utf8) {
    if (utf8.empty()) return {};
    const int length = MultiByteToWideChar(CP_UTF8, 0, utf8.data(),
                                           static_cast<int>(utf8.size()), nullptr, 0);
    if (length <= 0) return {};
    std::wstring wide(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()),
                        wide.data(), length);
    return wide;
}

std::string ToUtf8(const std::wstring& wide) {
    if (wide.empty()) return {};
    const int length = WideCharToMultiByte(CP_UTF8, 0, wide.data(),
                                           static_cast<int>(wide.size()),
                                           nullptr, 0, nullptr, nullptr);
    if (length <= 0) return {};
    std::string utf8(static_cast<std::size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()),
                        utf8.data(), length, nullptr, nullptr);
    return utf8;
}

// 控制台里拿到的是 UTF-8 字节，std::filesystem::path 在 Windows 上要宽字符。
fs::path PathFromUtf8(std::string_view utf8) {
    return fs::path(Widen(utf8));
}

std::string Display(const fs::path& path) {
    return ToUtf8(path.wstring());
}

// 拖拽文件进控制台时，路径两边可能带上双引号，这里去掉。
std::string CleanPath(std::string_view text) {
    if (text.size() >= 2 && text.front() == '"' && text.back() == '"') {
        return Trim(text.substr(1, text.size() - 2));
    }
    return std::string(text);
}

std::wstring LowerCase(std::wstring text) {
    for (wchar_t& ch : text) {
        ch = static_cast<wchar_t>(std::towlower(ch));
    }
    return text;
}

std::wstring LowerExtension(const fs::path& path) {
    return LowerCase(path.extension().wstring());
}

bool SamePath(const fs::path& a, const fs::path& b) {
    std::error_code ec;
    if (fs::exists(a, ec) && fs::exists(b, ec) && fs::equivalent(a, b, ec)) {
        return true;
    }
    // 输出文件还没生成时，用规范化后的绝对路径比较（Windows 路径不分大小写）。
    std::error_code aEc;
    std::error_code bEc;
    const fs::path canonA = fs::weakly_canonical(fs::absolute(a, aEc), aEc);
    const fs::path canonB = fs::weakly_canonical(fs::absolute(b, bEc), bEc);
    if (aEc || bEc) return false;
    return LowerCase(canonA.wstring()) == LowerCase(canonB.wstring());
}

bool CopyContents(const fs::path& source, std::ofstream& output) {
    std::ifstream input(source, std::ios::binary);
    if (!input) return false;
    char buffer[64 * 1024];
    while (input) {
        input.read(buffer, sizeof(buffer));
        const std::streamsize bytes = input.gcount();
        if (bytes > 0 && !output.write(buffer, bytes)) return false;
    }
    return input.eof();
}

// 把 image 原样写出，再把 zip 的字节接在后面。全程二进制，不经过 cmd。
bool Merge(const fs::path& image, const fs::path& zip, const fs::path& output) {
    std::ofstream out(output, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    if (!CopyContents(image, out)) return false;
    if (!CopyContents(zip, out)) return false;
    out.close();
    return static_cast<bool>(out);
}

}  // namespace

int Run() {
    std::cout << "\n【图种合成】\n"
              << "把 zip 压缩包追加到图片后面，合成一个「图种」：\n"
              << "图片照常能看；要取压缩包时，把副本后缀改成 .zip 再解压。\n"
              << "支持 .jpg / .jpeg / .png，原图片和压缩包都不会被改动。\n"
              << "输入 0 返回主菜单。\n\n";

    for (;;) {
        std::string input;
        std::error_code ec;

        // ---- 1. 图片 ----
        if (!ReadLine("图片路径：", input)) return 0;
        if (input == "0") return 0;
        const fs::path image = PathFromUtf8(CleanPath(input));
        if (input.empty() || !fs::exists(image, ec) || !fs::is_regular_file(image, ec)) {
            std::cout << "  找不到这个图片文件，请重新输入。\n\n";
            continue;
        }
        const std::wstring extension = LowerExtension(image);
        if (extension != L".jpg" && extension != L".jpeg" && extension != L".png") {
            std::cout << "  图片只支持 .jpg / .jpeg / .png，这个文件的后缀是 “"
                      << ToUtf8(extension) << "”。\n\n";
            continue;
        }

        // ---- 2. zip ----
        if (!ReadLine("zip 压缩包路径：", input)) return 0;
        if (input == "0") return 0;
        const fs::path zip = PathFromUtf8(CleanPath(input));
        if (input.empty() || !fs::exists(zip, ec) || !fs::is_regular_file(zip, ec)) {
            std::cout << "  找不到这个压缩包，请重新输入。\n\n";
            continue;
        }
        if (LowerExtension(zip) != L".zip") {
            std::cout << "  压缩包需要是 .zip 文件，请重新输入。\n\n";
            continue;
        }

        // ---- 3. 输出路径 ----
        const fs::path defaultOutput =
            image.parent_path() / (image.stem().wstring() + L"_图种" + image.extension().wstring());
        if (!ReadLine("输出路径（直接回车 = " + Display(defaultOutput) + "）：", input)) return 0;
        if (input == "0") return 0;
        fs::path output = input.empty() ? defaultOutput : PathFromUtf8(CleanPath(input));
        if (output.extension().empty()) {
            output += image.extension();
        }
        if (LowerExtension(output) != extension) {
            std::cout << "  输出文件的后缀要和原图一致（" << ToUtf8(extension) << "）。\n\n";
            continue;
        }
        if (SamePath(output, image) || SamePath(output, zip)) {
            std::cout << "  输出文件不能覆盖图片或压缩包本身，请换个输出路径。\n\n";
            continue;
        }
        if (fs::exists(output, ec) && fs::is_directory(output, ec)) {
            std::cout << "  这个输出路径是个文件夹，请填一个文件名。\n\n";
            continue;
        }
        if (fs::exists(output, ec)) {
            std::string answer;
            if (!ReadLine("输出文件已存在：" + Display(output) + "\n要覆盖它吗？(y/N)：", answer)) {
                return 0;
            }
            if (answer != "y" && answer != "Y") {
                std::cout << "  好的，不覆盖。回到开头重新填。\n\n";
                continue;
            }
        }
        const fs::path parent = output.parent_path();
        if (!parent.empty() && (!fs::exists(parent, ec) || !fs::is_directory(parent, ec))) {
            std::cout << "  输出目录不存在：" << Display(parent) << "\n请先建好目录，或换一个输出路径。\n\n";
            continue;
        }

        // ---- 4. 合成并核对 ----
        const auto imageSize = fs::file_size(image, ec);
        if (ec) {
            std::cout << "  读不到图片大小，换一张试试。\n\n";
            continue;
        }
        const auto zipSize = fs::file_size(zip, ec);
        if (ec) {
            std::cout << "  读不到压缩包大小，请检查文件是否被占用。\n\n";
            continue;
        }

        if (!Merge(image, zip, output)) {
            std::error_code ignored;
            fs::remove(output, ignored);
            std::cout << "  合成失败：写入时出错，半成品已清理。请检查输出目录是否可写。\n\n";
            continue;
        }
        std::error_code sizeEc;
        const auto outputSize = fs::file_size(output, sizeEc);
        if (sizeEc || outputSize != imageSize + zipSize) {
            std::error_code ignored;
            fs::remove(output, ignored);
            std::cout << "  合成后大小对不上，已删掉输出文件，请重试。\n\n";
            continue;
        }

        std::cout << "  合成成功！\n"
                  << "  输出：" << Display(output) << '\n'
                  << "  大小：" << imageSize << " + " << zipSize << " = " << outputSize
                  << " 字节（已核对）\n"
                  << "  用法：图片照常打开；要取压缩包，就复制一份并把副本后缀改成 .zip 再解压。\n\n";
        return 0;
    }
}

}  // namespace imagezip
