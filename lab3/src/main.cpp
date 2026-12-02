// File: main.cpp
// DiskInfo entry point
// Author: Цимбалюк Р. І.
// End of file: main.cpp

#include <windows.h>
#include <iostream>
#include "DiskInfo.h"
#include "MemoryInfo.h"
#include "UserInfo.h"
#include "Watcher.h"
#include "utils.h"

int main() {
  ShowLogicalDrives();
  ShowAllDrives();
  ShowMemoryInfo();
  ShowUserInfo();
  WatchDirectory("C:\\", 5000);
  return 0;
}