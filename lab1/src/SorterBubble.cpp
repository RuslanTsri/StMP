// File: SorterBubble.cpp
// Sorts the binary data.dat array in ascending order, one visible pass at a time.
// Author: Цимбалюк Р. І.
#include <windows.h>
#include <conio.h>
#include <iostream>
#include "Shared.h"

int main() {
  std::cout << "Generate data.dat and start Visualizer.exe first. Press SPACE to sort.\n";
  int key = 0;
  do { key = _getch(); } while (key != ' ');

  HANDLE hMutex = OpenMutexA(MUTEX_MODIFY_STATE | SYNCHRONIZE, FALSE, MMF_MUTEX);
  if (!hMutex) hMutex = CreateMutexA(GetNullSecurityAttributes(), FALSE, MMF_MUTEX);
  if (!hMutex) { std::cerr << "Mutex error: " << GetLastError() << "\n"; return 1; }
  HANDLE hFile = CreateFileA(MMF_FILE, GENERIC_READ | GENERIC_WRITE,
    FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
  if (hFile == INVALID_HANDLE_VALUE) { std::cerr << "File missing: " << GetLastError() << "\n"; CloseHandle(hMutex); return 1; }
  LARGE_INTEGER liSize;
  if (!GetFileSizeEx(hFile, &liSize) || liSize.QuadPart < MIN_ELEMENT_COUNT * sizeof(int) ||
      liSize.QuadPart > ELEMENT_COUNT * sizeof(int) || liSize.QuadPart % sizeof(int) != 0) {
    std::cerr << "data.dat must contain 20-30 binary integers.\n";
    CloseHandle(hFile); CloseHandle(hMutex); return 1;
  }
  const DWORD dwSize = static_cast<DWORD>(liSize.QuadPart);
  const int nCount = static_cast<int>(liSize.QuadPart / sizeof(int));
  HANDLE hMap = CreateFileMappingA(hFile, GetNullSecurityAttributes(), PAGE_READWRITE, 0, dwSize, MMF_NAME);
  if (!hMap) { std::cerr << "Mapping error: " << GetLastError() << "\n"; CloseHandle(hFile); CloseHandle(hMutex); return 1; }
  int* pValues = static_cast<int*>(MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, dwSize));
  if (!pValues) { std::cerr << "View error: " << GetLastError() << "\n"; CloseHandle(hMap); CloseHandle(hFile); CloseHandle(hMutex); return 1; }

  for (int i = 0; i < nCount - 1; ++i) {
    const DWORD wait = WaitForSingleObject(hMutex, INFINITE);
    if (!IsMutexAcquired(wait)) { std::cerr << "Mutex wait failed: " << GetLastError() << "\n"; break; }
    for (int j = 0; j < nCount - i - 1; ++j) {
      if (pValues[j] > pValues[j + 1]) {
        const int temp = pValues[j]; pValues[j] = pValues[j + 1]; pValues[j + 1] = temp;
      }
    }
    FlushViewOfFile(pValues, dwSize);
    ReleaseMutex(hMutex);
    Sleep(1000);
  }

  std::cout << "Робота завершена\n";
  UnmapViewOfFile(pValues); CloseHandle(hMap); CloseHandle(hFile); CloseHandle(hMutex);
  return 0;
}
// End of file: SorterBubble.cpp
