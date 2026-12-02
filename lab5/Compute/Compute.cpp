// File: Compute.cpp
// Implements parallel sorting and the interface factory exported by Compute.dll.
// Author: Цимбалюк Р. І.
#include "Compute.h"
#include <algorithm>
#include <cstdlib>
#include <thread>

void Compute::SetData(const std::vector<int>& input) {
  data = input;
  result = 0;
}

static int CompareInt(const void* left, const void* right) {
  const int a = *static_cast<const int*>(left);
  const int b = *static_cast<const int*>(right);
  return (a > b) - (a < b);
}

void Compute::Run(int threadsCount) {
  if (data.empty()) { result = 0; return; }
  if (threadsCount < 1) threadsCount = 1;
  if (threadsCount > static_cast<int>(data.size())) threadsCount = static_cast<int>(data.size());
  threads = threadsCount;

  // Additional memory workload, sorted with the C runtime qsort implementation.
  std::vector<int> load(data.size() * 4);
  for (size_t i = 0; i < load.size(); ++i) load[i] = static_cast<int>((i * 7919u) % 100003u);
  qsort(load.data(), load.size(), sizeof(int), CompareInt);

  std::vector<size_t> bounds(static_cast<size_t>(threadsCount) + 1);
  for (int i = 0; i <= threadsCount; ++i) bounds[static_cast<size_t>(i)] = data.size() * static_cast<size_t>(i) / static_cast<size_t>(threadsCount);
  std::vector<std::thread> workers;
  workers.reserve(static_cast<size_t>(threadsCount));
  for (int i = 0; i < threadsCount; ++i) {
    const size_t begin = bounds[static_cast<size_t>(i)];
    const size_t end = bounds[static_cast<size_t>(i + 1)];
    workers.emplace_back([this, begin, end]() { std::sort(data.begin() + begin, data.begin() + end); });
  }
  for (auto& worker : workers) worker.join();

  // Merge the sorted segments so GetResult() describes a fully sorted array.
  for (int stride = 1; stride < threadsCount; stride *= 2) {
    for (int first = 0; first < threadsCount; first += stride * 2) {
      const int middleIndex = first + stride;
      if (middleIndex >= threadsCount) continue;
      const int endIndex = std::min(first + stride * 2, threadsCount);
      std::inplace_merge(data.begin() + bounds[static_cast<size_t>(first)],
        data.begin() + bounds[static_cast<size_t>(middleIndex)],
        data.begin() + bounds[static_cast<size_t>(endIndex)]);
    }
  }

  long long sum = 0;
  for (int value : data) sum += value;
  result = sum;
}

long long Compute::GetResult() { return result; }
const char* Compute::GetVersion() { return "Compute 1.1"; }

extern "C" COMPUTE_API ICompute* CreateCompute() {
  return new Compute();
}
// End of file: Compute.cpp
