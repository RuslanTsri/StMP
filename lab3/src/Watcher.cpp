// File: Watcher.cpp
// Watches a directory and records create, delete, and modify events.
// Author: Цимбалюк Р. І.
#include "Watcher.h"
#include "utils.h"
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>

namespace {
struct FileStamp {
  std::uintmax_t size;
  std::filesystem::file_time_type modified;
};

std::map<std::string, FileStamp> SnapshotDirectory(const std::filesystem::path& root) {
  std::map<std::string, FileStamp> state;
  std::error_code ec;
  for (std::filesystem::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
    const auto status = it->status(ec);
    if (ec) { ec.clear(); continue; }
    FileStamp stamp{};
    if (std::filesystem::is_regular_file(status)) stamp.size = it->file_size(ec);
    if (ec) { ec.clear(); stamp.size = 0; }
    stamp.modified = it->last_write_time(ec);
    if (ec) { ec.clear(); stamp.modified = {} ; }
    state[it->path().filename().string()] = stamp;
  }
  return state;
}

void LogEvent(std::ofstream& log, const SYSTEMTIME& time, const char* type, const std::string& name) {
  log << FormatTime(time) << " " << type << " " << name << std::endl;
  std::cout << type << ": " << name << std::endl;
}
}

void WatchDirectory(const std::string& path, DWORD timeoutMs) {
  const std::filesystem::path root(path);
  if (!std::filesystem::is_directory(root)) {
    std::cout << "Directory does not exist: " << path << std::endl;
    return;
  }
  HANDLE h = FindFirstChangeNotificationA(path.c_str(), FALSE,
    FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME |
    FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_ATTRIBUTES | FILE_NOTIFY_CHANGE_SIZE);
  if (h == INVALID_HANDLE_VALUE) { std::cout << "Watch failed: " << GetLastError() << std::endl; return; }
  std::ofstream log("changes.log", std::ios::app);
  if (!log) { std::cout << "Could not open changes.log" << std::endl; FindCloseChangeNotification(h); return; }

  auto previous = SnapshotDirectory(root);
  const DWORD start = GetTickCount();
  while (GetTickCount() - start < timeoutMs) {
    const DWORD wait = WaitForSingleObject(h, 500);
    if (wait == WAIT_TIMEOUT) continue;
    if (wait != WAIT_OBJECT_0) { std::cout << "Directory wait failed: " << GetLastError() << std::endl; break; }

    const auto current = SnapshotDirectory(root);
    SYSTEMTIME time; GetLocalTime(&time);
    for (const auto& entry : current) {
      const auto old = previous.find(entry.first);
      if (old == previous.end()) LogEvent(log, time, "CREATED", entry.first);
      else if (old->second.size != entry.second.size || old->second.modified != entry.second.modified)
        LogEvent(log, time, "MODIFIED", entry.first);
    }
    for (const auto& entry : previous) {
      if (current.find(entry.first) == current.end()) LogEvent(log, time, "DELETED", entry.first);
    }
    previous = current;
    if (!FindNextChangeNotification(h)) { std::cout << "FindNextChangeNotification failed: " << GetLastError() << std::endl; break; }
  }
  FindCloseChangeNotification(h);
  log.close();
}
// End of file: Watcher.cpp
