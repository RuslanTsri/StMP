// Author: Цимбалюк Р. І.
// Lab 4: Windows Registry tools (WinAPI)

#ifndef UTILS_H
#define UTILS_H

#include <windows.h>
#include <string>
#include <vector>

namespace utils {

std::wstring ToWide(const std::string& s);
std::string ToNarrow(const std::wstring& w);
std::vector<std::string> SplitArgs(int argc, char* argv[]);

void PrintHeader(const std::string& title);
void PrintValue(const std::string& name, const std::string& value);

} // namespace utils

#endif // UTILS_H
// END OF FILE
