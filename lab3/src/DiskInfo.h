// File: DiskInfo.h
// Disk information module
// Author: Цимбалюк Р. І.
// End of file: DiskInfo.h

#pragma once
#include <windows.h>
#include <string>

void ShowLogicalDrives();
void ShowDriveInfo(const std::string& root);
void ShowAllDrives();