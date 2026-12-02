// Author: Цимбалюк Р. І.
// Lab 4: Windows Registry tools (WinAPI) - utils

#include "utils.h"
#include <iostream>

namespace utils {

std::wstring ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}

std::string ToNarrow(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

std::vector<std::string> SplitArgs(int argc, char* argv[]) {
    std::vector<std::string> v;
    for (int i = 0; i < argc; ++i) v.push_back(argv[i]);
    return v;
}

void PrintHeader(const std::string& title) {
    std::cout << "===== " << title << " =====\n";
}

void PrintValue(const std::string& name, const std::string& value) {
    std::cout << name << " = " << value << "\n";
}

} // namespace utils

// END OF FILE
