// Author: Цимбалюк Р. І.
// Lab 4: Windows Registry tools (WinAPI) - RegExport

#ifndef REG_EXPORT_H
#define REG_EXPORT_H

#include <windows.h>
#include <string>

class RegExport {
public:
    static bool ExportKey(HKEY root, const std::string& subkey, const std::string& outFile);
};

#endif // REG_EXPORT_H
// END OF FILE
