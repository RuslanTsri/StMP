// Author: Цимбалюк Р. І.
// Interface.h - abstract ICompute interface exported from Interface.dll
#pragma once
#include <vector>

#ifdef INTERFACE_EXPORTS
#define INTERFACE_API __declspec(dllexport)
#else
#define INTERFACE_API __declspec(dllimport)
#endif

#ifdef COMPUTE_EXPORTS
#define COMPUTE_API __declspec(dllexport)
#else
#define COMPUTE_API __declspec(dllimport)
#endif

class ICompute {
public:
    virtual void SetData(const std::vector<int>& data) = 0;
    virtual void Run(int threadsCount) = 0;
    virtual long long GetResult() = 0;
    virtual const char* GetVersion() = 0;
    virtual void Release() = 0;
protected:
    virtual ~ICompute() = default;
};

extern "C" COMPUTE_API ICompute* CreateCompute();
extern "C" INTERFACE_API const char* GetInterfaceVersion();
// END
