// Author: Цимбалюк Р. І.
// Lab 4: Windows Registry tools (WinAPI) - main

#include <windows.h>
#include <iostream>
#include <string>
#include "RegistryTool.h"
#include "RegExport.h"
#include "TaskCache.h"
#include "utils.h"

int main(int argc, char* argv[]) {
    std::vector<std::string> args = utils::SplitArgs(argc, argv);
    bool readOnly = true;
    for (auto& a : args) {
        if (a == "--set-autostart") { readOnly = false; }
    }
    if (args.size() < 2) {
        std::cout << "Usage: RegistryTool [--enumerate] [--taskcache] [--export ROOT\\SubKey file.reg] [--set-autostart path]\n";
        return 0;
    }
    for (size_t i = 1; i < args.size(); ++i) {
        if (args[i] == "--enumerate") {
            utils::PrintHeader("Run/RunOnce keys");
            RegistryTool::EnumerateRunKeys();
        } else if (args[i] == "--taskcache") {
            utils::PrintHeader("TaskCache");
            TaskCache::Enumerate();
        } else if (args[i] == "--export" && i + 2 < args.size()) {
            std::string key = args[++i];
            std::string file = args[++i];
            HKEY root = HKEY_CURRENT_USER;
            std::string sub = key;
            if (key.rfind("HKLM\\", 0) == 0) { root = HKEY_LOCAL_MACHINE; sub = key.substr(5); }
            else if (key.rfind("HKCU\\", 0) == 0) { root = HKEY_CURRENT_USER; sub = key.substr(5); }
            else if (key.rfind("HKCR\\", 0) == 0) { root = HKEY_CLASSES_ROOT; sub = key.substr(5); }
            if (RegExport::ExportKey(root, sub, file)) std::cout << "Exported to " << file << "\n";
            else std::cout << "Export failed\n";
        } else if (args[i] == "--set-autostart" && i + 1 < args.size()) {
            if (RegistryTool::SetAutoStart(args[++i])) std::cout << "AutoStart set\n";
            else std::cout << "Failed\n";
        }
    }
    if (readOnly) {
        // read-only default: nothing destructive done
    }
    return 0;
}

// END OF FILE
