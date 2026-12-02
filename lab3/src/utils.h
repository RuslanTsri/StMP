// File: utils.h
// Utility helpers for DiskInfo
// Author: Цимбалюк Р. І.
// End of file: utils.h

#pragma once
#include <windows.h>
#include <string>

void PrintLine(const std::string& s);
std::string ToGB(ULONGLONG bytes);
std::string DriveTypeStr(UINT t);
std::string FsFlagsStr(DWORD f);
std::string FormatTime(SYSTEMTIME st);