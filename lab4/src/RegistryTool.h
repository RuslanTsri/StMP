// Author: Цимбалюк Р. І.
// Lab 4: Windows Registry tools (WinAPI) - RegistryTool

#ifndef REGISTRY_TOOL_H
#define REGISTRY_TOOL_H

#include <windows.h>
#include <string>
#include <vector>

struct RunEntry {
    std::string name;
    std::string value;
};

class RegistryTool {
public:
    static std::vector<RunEntry> EnumerateRunKeys();
    static bool SetAutoStart(const std::string& appPath);
    static bool ReadValue(HKEY root, const std::string& subkey, const std::string& name, std::string& out);
};

#endif // REGISTRY_TOOL_H
// END OF FILE
