// File: DiskInfo.cpp
// Disk information implementation
// Author: Цимбалюк Р. І.
// End of file: DiskInfo.cpp

#include "DiskInfo.h"
#include "utils.h"
#include <iostream>

void ShowLogicalDrives() {
  DWORD mask = GetLogicalDrives();
  std::cout << "Logical drives mask: " << mask << std::endl;
  char buf[256];
  GetLogicalDriveStringsA(256, buf);
  for (char* p = buf; *p; p += strlen(p) + 1) std::cout << "  " << p << std::endl;
}

void ShowDriveInfo(const std::string& root) {
  std::cout << "\n=== " << root << " ===" << std::endl;
  std::cout << "Type: " << DriveTypeStr(GetDriveTypeA(root.c_str())) << std::endl;
  char vol[256] = {0}, fs[32] = {0};
  DWORD serial = 0, maxComp = 0, flags = 0;
  if (GetVolumeInformationA(root.c_str(), vol, 256, &serial, &maxComp, &flags, fs, 32)) {
    std::cout << "Label: " << vol << std::endl;
    std::cout << "Serial: " << serial << std::endl;
    std::cout << "Max filename: " << maxComp << std::endl;
    std::cout << "FS: " << fs << std::endl;
    std::cout << "Flags: " << FsFlagsStr(flags) << std::endl;
  } else std::cout << "Volume info unavailable" << std::endl;
  ULARGE_INTEGER freeB, totalB, availB;
  if (GetDiskFreeSpaceExA(root.c_str(), &availB, &totalB, &freeB)) {
    std::cout << "Total: " << ToGB(totalB.QuadPart) << std::endl;
    std::cout << "Free: " << ToGB(freeB.QuadPart) << std::endl;
    std::cout << "Available: " << ToGB(availB.QuadPart) << std::endl;
    double usedPct = (1.0 - (double)freeB.QuadPart / (double)totalB.QuadPart) * 100.0;
    std::cout << "Used: " << usedPct << "%" << std::endl;
  }
}

void ShowAllDrives() {
  char buf[256];
  GetLogicalDriveStringsA(256, buf);
  for (char* p = buf; *p; p += strlen(p) + 1) ShowDriveInfo(p);
}