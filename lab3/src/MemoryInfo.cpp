// File: MemoryInfo.cpp
// Memory information implementation
// Author: Цимбалюк Р. І.
// End of file: MemoryInfo.cpp

#include "MemoryInfo.h"
#include <iostream>

void ShowMemoryInfo() {
  MEMORYSTATUS ms;
  ms.dwLength = sizeof(ms);
  GlobalMemoryStatus(&ms);
  std::cout << "Memory load: " << ms.dwMemoryLoad << "%" << std::endl;
  std::cout << "Total phys: " << ms.dwTotalPhys << std::endl;
  std::cout << "Avail phys: " << ms.dwAvailPhys << std::endl;
  std::cout << "Total pagefile: " << ms.dwTotalPageFile << std::endl;
  std::cout << "Avail pagefile: " << ms.dwAvailPageFile << std::endl;
  std::cout << "Total virtual: " << ms.dwTotalVirtual << std::endl;
  std::cout << "Avail virtual: " << ms.dwAvailVirtual << std::endl;
}