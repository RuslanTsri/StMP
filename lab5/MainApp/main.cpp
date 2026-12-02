// File: main.cpp
// Dynamically loads Compute.dll and measures sorting time and working-set size.
// Author: Цимбалюк Р. І.
#include <windows.h>
#include <psapi.h>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "../Interface/Interface.h"
#pragma comment(lib, "psapi.lib")

typedef ICompute* (*CreateCompute_t)();

static std::wstring ExecutableDirectory() {
  wchar_t path[MAX_PATH] = {};
  const DWORD length = GetModuleFileNameW(NULL, path, MAX_PATH);
  if (length == 0 || length >= MAX_PATH) return L".";
  std::wstring result(path, length);
  const size_t slash = result.find_last_of(L"\\/");
  return slash == std::wstring::npos ? L"." : result.substr(0, slash);
}

static bool ReadWorkingSet(SIZE_T& bytes) {
  PROCESS_MEMORY_COUNTERS counters = {};
  counters.cb = sizeof(counters);
  if (!GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters))) return false;
  bytes = counters.WorkingSetSize;
  return true;
}

int main(int argc, char** argv) {
  if (argc < 2 || std::string(argv[1]) != "--run") {
    std::cout << "Usage: MainApp.exe --run [results.csv]\n";
    return 2;
  }
  const std::string csvPath = argc > 2 ? argv[2] : "results.csv";
  const std::wstring dllPath = ExecutableDirectory() + L"\\Compute.dll";

  HMODULE hCompute = GetModuleHandleW(L"Compute.dll");
  const bool alreadyLoaded = hCompute != NULL;
  if (!hCompute) hCompute = LoadLibraryW(dllPath.c_str());
  if (!hCompute) { std::cerr << "LoadLibraryW failed: " << GetLastError() << "\n"; return 1; }

  auto createCompute = reinterpret_cast<CreateCompute_t>(GetProcAddress(hCompute, "CreateCompute"));
  if (!createCompute) {
    std::cerr << "GetProcAddress failed: " << GetLastError() << "\n";
    if (!alreadyLoaded) FreeLibrary(hCompute);
    return 1;
  }
  std::ofstream csv(csvPath, std::ios::trunc);
  if (!csv) {
    std::cerr << "Cannot open output CSV: " << csvPath << "\n";
    if (!alreadyLoaded) FreeLibrary(hCompute);
    return 1;
  }
  csv << "size,threads,repeat,time_ms,working_set_before_bytes,working_set_after_bytes,result\n";

  const std::vector<size_t> sizes = { 100000, 500000, 1000000 };
  const std::vector<int> threadCounts = { 1, 2, 4, 8 };
  constexpr int repetitions = 3;
  std::mt19937 generator(20261201u);
  std::uniform_int_distribution<int> distribution(0, 1000000);

  for (size_t size : sizes) {
    std::vector<int> input(size);
    for (int& value : input) value = distribution(generator);
    for (int threadCount : threadCounts) {
      for (int repeat = 1; repeat <= repetitions; ++repeat) {
        ICompute* compute = createCompute();
        if (!compute) { std::cerr << "CreateCompute returned null\n"; csv.close(); if (!alreadyLoaded) FreeLibrary(hCompute); return 1; }
        compute->SetData(input);
        SIZE_T before = 0, after = 0;
        if (!ReadWorkingSet(before)) {
          std::cerr << "GetProcessMemoryInfo failed before Run: " << GetLastError() << "\n";
          compute->Release(); csv.close(); if (!alreadyLoaded) FreeLibrary(hCompute); return 1;
        }
        const auto start = std::chrono::steady_clock::now();
        compute->Run(threadCount);
        const auto finish = std::chrono::steady_clock::now();
        if (!ReadWorkingSet(after)) {
          std::cerr << "GetProcessMemoryInfo failed after Run: " << GetLastError() << "\n";
          compute->Release(); csv.close(); if (!alreadyLoaded) FreeLibrary(hCompute); return 1;
        }
        const double milliseconds = std::chrono::duration<double, std::milli>(finish - start).count();
        const long long result = compute->GetResult();
        csv << size << ',' << threadCount << ',' << repeat << ',' << milliseconds << ','
            << before << ',' << after << ',' << result << '\n';
        std::cout << "size=" << size << " threads=" << threadCount << " repeat=" << repeat
                  << " time_ms=" << milliseconds << " working_set=" << before << "->" << after
                  << " result=" << result << '\n';
        compute->Release();
      }
    }
  }
  csv.close();
  if (!alreadyLoaded && !FreeLibrary(hCompute)) {
    std::cerr << "FreeLibrary failed: " << GetLastError() << "\n";
    return 1;
  }
  std::cout << "Benchmark data saved to " << csvPath << "\n";
  return 0;
}
// End of file: main.cpp
