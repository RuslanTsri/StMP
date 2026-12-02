// Author: Цимбалюк Р. І.
// Lab 4: Windows Registry tools (WinAPI) - RegistryTool

#include "RegistryTool.h"
#include "utils.h"
#include <iostream>
#include <cstring>

static const char* roots[] = { "HKLM", "HKCU" };
static HKEY rootHandle(const char* r) {
    return strcmp(r, "HKLM") == 0 ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER;
}

static void enumKey(HKEY root, const char* sub, std::vector<RunEntry>& out) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExA(root, sub, 0, KEY_READ, &hKey) != ERROR_SUCCESS) return;
    char name[256]; BYTE data[1024]; DWORD nameLen, dataLen, type;
    for (DWORD i = 0; ; ++i) {
        nameLen = sizeof(name); dataLen = sizeof(data);
        LONG r = RegEnumValueA(hKey, i, name, &nameLen, nullptr, &type, data, &dataLen);
        if (r == ERROR_NO_MORE_ITEMS) break;
        if (r != ERROR_SUCCESS) break;
        std::string val;
        if (type == REG_SZ || type == REG_EXPAND_SZ) val = (char*)data;
        else val = "<binary/dword>";
        out.push_back({ name, val });
    }
    RegCloseKey(hKey);
}

std::vector<RunEntry> RegistryTool::EnumerateRunKeys() {
    std::vector<RunEntry> out;
    const char* subs[] = {
        "Software\\Microsoft\\Windows\\CurrentVersion\\Run",
        "Software\\Microsoft\\Windows\\CurrentVersion\\RunOnce"
    };
    HKEY rootsH[] = { HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER };
    const char* rootNames[] = { "HKLM", "HKCU" };
    for (int r = 0; r < 2; ++r) {
        for (int s = 0; s < 2; ++s) {
            std::vector<RunEntry> tmp;
            enumKey(rootsH[r], subs[s], tmp);
            for (auto& e : tmp) {
                std::cout << rootNames[r] << "\\" << subs[s] << " :: " << e.name << " = " << e.value << "\n";
            }
        }
    }
    return out;
}

bool RegistryTool::SetAutoStart(const std::string& appPath) {
    HKEY hKey = nullptr;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr) != ERROR_SUCCESS)
        return false;
    std::string v = appPath;
    LONG r = RegSetValueExA(hKey, "MyAutoStartApp", 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)v.size() + 1);
    RegCloseKey(hKey);
    return r == ERROR_SUCCESS;
}

bool RegistryTool::ReadValue(HKEY root, const std::string& subkey, const std::string& name, std::string& out) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExA(root, subkey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS) return false;
    char buf[1024]; DWORD sz = sizeof(buf); DWORD type;
    LONG r = RegQueryValueExA(hKey, name.c_str(), nullptr, &type, (BYTE*)buf, &sz);
    RegCloseKey(hKey);
    if (r != ERROR_SUCCESS) return false;
    if (type == REG_SZ || type == REG_EXPAND_SZ) out = buf;
    else out = "<non-string>";
    return true;
}

// END OF FILE
