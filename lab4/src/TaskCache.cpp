// File: TaskCache.cpp
// Enumerates Task Scheduler metadata from registry TaskCache keys, not COM.
// Author: Цимбалюк Р. І.
#include "TaskCache.h"
#include <windows.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {
bool ReadStringValue(HKEY key, const char* valueName, std::string& value) {
  DWORD type = 0, bytes = 0;
  LONG status = RegQueryValueExA(key, valueName, NULL, &type, NULL, &bytes);
  if (status != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) || bytes == 0) return false;
  std::vector<char> buffer(bytes + 1, '\0');
  status = RegQueryValueExA(key, valueName, NULL, &type, reinterpret_cast<BYTE*>(buffer.data()), &bytes);
  if (status != ERROR_SUCCESS) return false;
  value.assign(buffer.data());
  return true;
}

std::string ExtractTag(const std::string& xml, const std::string& tag) {
  const std::string open = "<" + tag + ">";
  const std::string close = "</" + tag + ">";
  const size_t start = xml.find(open);
  if (start == std::string::npos) return {};
  const size_t valueStart = start + open.size();
  const size_t end = xml.find(close, valueStart);
  return end == std::string::npos ? std::string() : xml.substr(valueStart, end - valueStart);
}

std::string ReadTaskXml(const std::string& taskPath) {
  char windowsDir[MAX_PATH] = {};
  if (!GetEnvironmentVariableA("SystemRoot", windowsDir, MAX_PATH)) return {};
  std::string relative = taskPath;
  while (!relative.empty() && (relative[0] == '\\' || relative[0] == '/')) relative.erase(relative.begin());
  for (char& c : relative) if (c == '/') c = '\\';
  const std::string filePath = std::string(windowsDir) + "\\System32\\Tasks\\" + relative;
  std::ifstream file(filePath, std::ios::binary);
  if (!file) return {};
  std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  std::string xml;
  if (bytes.size() >= 2 && bytes[0] == 0xFF && bytes[1] == 0xFE) {
    for (size_t i = 2; i + 1 < bytes.size(); i += 2) {
      const unsigned int codepoint = bytes[i] | (static_cast<unsigned int>(bytes[i + 1]) << 8);
      xml.push_back(codepoint < 0x80 ? static_cast<char>(codepoint) : ' ');
    }
  } else {
    xml.assign(bytes.begin(), bytes.end());
  }
  return xml;
}

std::string GetTriggers(const std::string& xml) {
  const char* names[] = { "BootTrigger", "LogonTrigger", "SessionStateChangeTrigger", "CalendarTrigger",
    "TimeTrigger", "EventTrigger", "IdleTrigger", "RegistrationTrigger" };
  std::string result;
  for (const char* name : names) {
    if (xml.find(std::string("<") + name) != std::string::npos) {
      if (!result.empty()) result += ", ";
      result += name;
    }
  }
  return result.empty() ? "unavailable" : result;
}

void EnumerateTaskRoot(HKEY root, const char* rootName, const char* subkey) {
  HKEY tasks = nullptr;
  const LONG openStatus = RegOpenKeyExA(root, subkey, 0, KEY_READ, &tasks);
  std::cout << "\n" << rootName << "\\" << subkey << ":\n";
  if (openStatus != ERROR_SUCCESS) {
    std::cout << "  Cannot open registry key (error " << openStatus << ").\n";
    return;
  }
  for (DWORD index = 0; ; ++index) {
    char id[256] = {};
    DWORD idLength = sizeof(id);
    const LONG enumStatus = RegEnumKeyExA(tasks, index, id, &idLength, nullptr, nullptr, nullptr, nullptr);
    if (enumStatus == ERROR_NO_MORE_ITEMS) break;
    if (enumStatus != ERROR_SUCCESS) { std::cout << "  Enumeration error " << enumStatus << ".\n"; break; }

    HKEY task = nullptr;
    if (RegOpenKeyExA(tasks, id, 0, KEY_READ, &task) != ERROR_SUCCESS) continue;
    std::string path, registryDescription;
    ReadStringValue(task, "Path", path);
    ReadStringValue(task, "Description", registryDescription);
    RegCloseKey(task);

    const std::string xml = path.empty() ? std::string() : ReadTaskXml(path);
    std::string description = ExtractTag(xml, "Description");
    if (description.empty()) description = registryDescription.empty() ? "unavailable" : registryDescription;
    std::string command = ExtractTag(xml, "Command");
    if (command.empty()) command = "unavailable";
    std::cout << "  ID: " << id << "\n"
              << "  Task path: " << (path.empty() ? "unavailable" : path) << "\n"
              << "  Description: " << description << "\n"
              << "  Executable: " << command << "\n"
              << "  Trigger: " << GetTriggers(xml) << "\n\n";
  }
  RegCloseKey(tasks);
}
}

void TaskCache::Enumerate() {
  static const char* machineKey = "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Schedule\\TaskCache\\Tasks";
  static const char* userKey = "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Schedule\\TaskCache\\Tasks";
  EnumerateTaskRoot(HKEY_LOCAL_MACHINE, "HKEY_LOCAL_MACHINE", machineKey);
  EnumerateTaskRoot(HKEY_CURRENT_USER, "HKEY_CURRENT_USER (current user's SID)", userKey);
}
// End of file: TaskCache.cpp
