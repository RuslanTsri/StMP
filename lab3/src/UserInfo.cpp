// File: UserInfo.cpp
// User/computer info implementation
// Author: Цимбалюк Р. І.
// End of file: UserInfo.cpp

#include "UserInfo.h"
#include <iostream>

void ShowUserInfo() {
  char name[256]; DWORD sz = 256;
  GetComputerNameA(name, &sz);
  std::cout << "Computer: " << name << std::endl;
  sz = 256;
  GetUserNameA(name, &sz);
  std::cout << "User: " << name << std::endl;
  char sys[256], win[256], tmp[256], cur[256];
  GetSystemDirectoryA(sys, 256);
  GetWindowsDirectoryA(win, 256);
  GetTempPathA(256, tmp);
  GetCurrentDirectoryA(256, cur);
  std::cout << "System dir: " << sys << std::endl;
  std::cout << "Windows dir: " << win << std::endl;
  std::cout << "Temp dir: " << tmp << std::endl;
  std::cout << "Current dir: " << cur << std::endl;
}