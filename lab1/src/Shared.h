// File: Shared.h
// Shared names and helpers for the data.dat memory-mapped file.
// Author: Цимбалюк Р. І.
#ifndef SHARED_H
#define SHARED_H

#include <windows.h>

const char* const MMF_NAME = "Local\\MMF_DATA";
const char* const MMF_FILE = "data.dat";
const char* const MMF_MUTEX = "Global\\MMF_MUTEX";
const int ELEMENT_COUNT = 30;
const int MIN_ELEMENT_COUNT = 20;

inline SECURITY_ATTRIBUTES* GetNullSecurityAttributes() {
  static SECURITY_ATTRIBUTES sa = { sizeof(SECURITY_ATTRIBUTES), NULL, FALSE };
  return &sa;
}

inline bool IsMutexAcquired(DWORD result) {
  return result == WAIT_OBJECT_0 || result == WAIT_ABANDONED;
}

#endif
// End of file: Shared.h
