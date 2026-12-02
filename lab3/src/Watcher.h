// File: Watcher.h
// Directory change watcher module
// Author: Цимбалюк Р. І.
// End of file: Watcher.h

#pragma once
#include <windows.h>
#include <string>

void WatchDirectory(const std::string& path, DWORD timeoutMs);