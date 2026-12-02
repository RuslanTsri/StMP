// Author: Цимбалюк Р. І.
// Compute.h
#pragma once
#include "../Interface/Interface.h"
#include <vector>
#include <thread>

class Compute : public ICompute {
private:
    std::vector<int> data;
    long long result = 0;
    int threads = 1;
public:
    void SetData(const std::vector<int>& d) override;
    void Run(int threadsCount) override;
    long long GetResult() override;
    const char* GetVersion() override;
    void Release() override { delete this; }
};

extern "C" __declspec(dllexport) ICompute* CreateCompute();
// END
