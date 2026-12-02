// File: Visualizer.cpp
// Draws the shared binary array as asterisks and refreshes it every 500 ms.
// Author: Цимбалюк Р. І.
#include <windows.h>
#include <algorithm>
#include <string>
#include <cstring>
#include "Shared.h"

static int* g_pValues = NULL;
static int g_nCount = 0;
static HANDLE g_hMap = NULL;
static HANDLE g_hFile = INVALID_HANDLE_VALUE;
static HANDLE g_hMutex = NULL;

static void Connect() {
  if (g_pValues) return;
  if (!g_hMutex) {
    g_hMutex = OpenMutexA(MUTEX_MODIFY_STATE | SYNCHRONIZE, FALSE, MMF_MUTEX);
    if (!g_hMutex) g_hMutex = CreateMutexA(GetNullSecurityAttributes(), FALSE, MMF_MUTEX);
    if (!g_hMutex) return;
  }
  g_hFile = CreateFileA(MMF_FILE, GENERIC_READ | GENERIC_WRITE,
    FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
  if (g_hFile == INVALID_HANDLE_VALUE) return;
  LARGE_INTEGER liSize;
  if (!GetFileSizeEx(g_hFile, &liSize) || liSize.QuadPart < MIN_ELEMENT_COUNT * sizeof(int) ||
      liSize.QuadPart > ELEMENT_COUNT * sizeof(int) || liSize.QuadPart % sizeof(int) != 0) {
    CloseHandle(g_hFile); g_hFile = INVALID_HANDLE_VALUE; return;
  }
  const DWORD dwSize = static_cast<DWORD>(liSize.QuadPart);
  g_nCount = static_cast<int>(liSize.QuadPart / sizeof(int));
  g_hMap = CreateFileMappingA(g_hFile, GetNullSecurityAttributes(), PAGE_READWRITE, 0, dwSize, MMF_NAME);
  if (!g_hMap) { CloseHandle(g_hFile); g_hFile = INVALID_HANDLE_VALUE; return; }
  g_pValues = static_cast<int*>(MapViewOfFile(g_hMap, FILE_MAP_ALL_ACCESS, 0, 0, dwSize));
  if (!g_pValues) {
    CloseHandle(g_hMap); g_hMap = NULL;
    CloseHandle(g_hFile); g_hFile = INVALID_HANDLE_VALUE;
  }
}

static void Disconnect() {
  if (g_pValues) { UnmapViewOfFile(g_pValues); g_pValues = NULL; }
  if (g_hMap) { CloseHandle(g_hMap); g_hMap = NULL; }
  if (g_hFile != INVALID_HANDLE_VALUE) { CloseHandle(g_hFile); g_hFile = INVALID_HANDLE_VALUE; }
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  switch (msg) {
  case WM_CREATE:
    if (!SetTimer(hWnd, 1, 500, NULL)) return -1;
    Connect();
    return 0;
  case WM_TIMER:
    Connect();
    InvalidateRect(hWnd, NULL, TRUE);
    return 0;
  case WM_PAINT: {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hWnd, &ps);
    if (g_pValues && IsMutexAcquired(WaitForSingleObject(g_hMutex, INFINITE))) {
      int y = 10;
      for (int i = 0; i < g_nCount; ++i) {
        std::string line(static_cast<size_t>(std::max(0, std::min(g_pValues[i], 100))), '*');
        TextOutA(hdc, 10, y, line.c_str(), static_cast<int>(line.size()));
        y += 16;
      }
      ReleaseMutex(g_hMutex);
    } else {
      const char* message = "data.dat not ready or mutex unavailable";
      TextOutA(hdc, 10, 10, message, static_cast<int>(strlen(message)));
    }
    EndPaint(hWnd, &ps);
    return 0;
  }
  case WM_DESTROY:
    KillTimer(hWnd, 1);
    Disconnect();
    if (g_hMutex) CloseHandle(g_hMutex);
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcA(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
  WNDCLASSA wc = {};
  wc.lpfnWndProc = WndProc;
  wc.hInstance = hInst;
  wc.lpszClassName = "VisualizerClass";
  wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
  if (!RegisterClassA(&wc)) return 1;
  HWND hWnd = CreateWindowA("VisualizerClass", "MMF Array Visualizer", WS_OVERLAPPEDWINDOW,
    CW_USEDEFAULT, CW_USEDEFAULT, 800, 600, NULL, NULL, hInst, NULL);
  if (!hWnd) return 1;
  ShowWindow(hWnd, nCmdShow);
  UpdateWindow(hWnd);
  MSG msg;
  while (GetMessageA(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageA(&msg); }
  return static_cast<int>(msg.wParam);
}
// End of file: Visualizer.cpp
