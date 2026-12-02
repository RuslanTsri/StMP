// File: Generator.cpp
// Creates data.dat as a binary array of 20-30 random 32-bit integers.
// Author: Цимбалюк Р. І.
#include <windows.h>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include "Shared.h"

int main() {
  srand(static_cast<unsigned int>(time(NULL)));
  const int nCount = MIN_ELEMENT_COUNT + rand() % (ELEMENT_COUNT - MIN_ELEMENT_COUNT + 1);
  const DWORD dwSize = static_cast<DWORD>(nCount * sizeof(int));
  HANDLE hMutex = CreateMutexA(GetNullSecurityAttributes(), FALSE, MMF_MUTEX);
  if (!hMutex) { std::cerr << "CreateMutex failed: " << GetLastError() << "\n"; return 1; }
  if (!IsMutexAcquired(WaitForSingleObject(hMutex, INFINITE))) {
    std::cerr << "WaitForSingleObject failed: " << GetLastError() << "\n";
    CloseHandle(hMutex);
    return 1;
  }

  HANDLE hFile = CreateFileA(MMF_FILE, GENERIC_READ | GENERIC_WRITE,
    FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
  if (hFile == INVALID_HANDLE_VALUE) {
    std::cerr << "CreateFile failed: " << GetLastError() << "\n";
    ReleaseMutex(hMutex); CloseHandle(hMutex); return 1;
  }
  LARGE_INTEGER liSize; liSize.QuadPart = dwSize;
  if (!SetFilePointerEx(hFile, liSize, NULL, FILE_BEGIN) || !SetEndOfFile(hFile)) {
    std::cerr << "Could not size data.dat: " << GetLastError() << "\n";
    CloseHandle(hFile); ReleaseMutex(hMutex); CloseHandle(hMutex); return 1;
  }

  HANDLE hMap = CreateFileMappingA(hFile, GetNullSecurityAttributes(), PAGE_READWRITE, 0, dwSize, MMF_NAME);
  if (!hMap) {
    std::cerr << "CreateFileMapping failed: " << GetLastError() << "\n";
    CloseHandle(hFile); ReleaseMutex(hMutex); CloseHandle(hMutex); return 1;
  }
  int* pValues = static_cast<int*>(MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, dwSize));
  if (!pValues) {
    std::cerr << "MapViewOfFile failed: " << GetLastError() << "\n";
    CloseHandle(hMap); CloseHandle(hFile); ReleaseMutex(hMutex); CloseHandle(hMutex); return 1;
  }

  for (int i = 0; i < nCount; ++i) pValues[i] = 10 + rand() % 91;
  const bool flushed = FlushViewOfFile(pValues, dwSize) != 0;
  UnmapViewOfFile(pValues); CloseHandle(hMap); CloseHandle(hFile);
  ReleaseMutex(hMutex); CloseHandle(hMutex);
  if (!flushed) { std::cerr << "FlushViewOfFile failed: " << GetLastError() << "\n"; return 1; }
  std::cout << "Generated " << nCount << " binary integers in data.dat\n";
  return 0;
}
// End of file: Generator.cpp
