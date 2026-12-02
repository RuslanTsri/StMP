// File: RegExport.cpp
// Recursively exports registry keys and values to valid .reg syntax.
// Author: Цимбалюк Р. І.
#include "RegExport.h"
#include <windows.h>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <cstring>

namespace {
std::string RootName(HKEY root) {
  if (root == HKEY_LOCAL_MACHINE) return "HKEY_LOCAL_MACHINE";
  if (root == HKEY_CURRENT_USER) return "HKEY_CURRENT_USER";
  if (root == HKEY_CLASSES_ROOT) return "HKEY_CLASSES_ROOT";
  if (root == HKEY_USERS) return "HKEY_USERS";
  if (root == HKEY_CURRENT_CONFIG) return "HKEY_CURRENT_CONFIG";
  return {};
}

std::string QuoteRegString(const BYTE* bytes, DWORD size) {
  std::ostringstream out;
  out << '"';
  for (DWORD i = 0; i < size && bytes[i] != 0; ++i) {
    const char c = static_cast<char>(bytes[i]);
    if (c == '\\' || c == '"') out << '\\';
    if (c == '\n') out << "\\n";
    else if (c == '\r') out << "\\r";
    else if (c == '\t') out << "\\t";
    else out << c;
  }
  out << '"';
  return out.str();
}

void WriteHexValue(std::ofstream& out, const char* name, DWORD type, const BYTE* data, DWORD size) {
  out << '"' << name << "\"=hex";
  if (type == REG_EXPAND_SZ) out << "(2)";
  else if (type == REG_MULTI_SZ) out << "(7)";
  else if (type == REG_QWORD) out << "(b)";
  out << ':';
  for (DWORD i = 0; i < size; ++i) {
    if (i == 0) out << std::hex << std::setfill('0') << std::setw(2) << static_cast<unsigned int>(data[i]);
    else if ((i % 16) == 0) out << ",\\\n  " << std::hex << std::setfill('0') << std::setw(2) << static_cast<unsigned int>(data[i]);
    else out << ',' << std::hex << std::setfill('0') << std::setw(2) << static_cast<unsigned int>(data[i]);
  }
  out << std::dec << "\n";
}

bool WriteKey(HKEY root, const std::string& subkey, const std::string& fullPath, std::ofstream& out) {
  HKEY key = nullptr;
  if (RegOpenKeyExA(root, subkey.c_str(), 0, KEY_READ, &key) != ERROR_SUCCESS) return false;
  out << "\n[" << fullPath << "]\n";

  DWORD valueCount = 0, maxValueName = 0, maxValueData = 0, subkeyCount = 0, maxSubkeyName = 0;
  const LONG infoStatus = RegQueryInfoKeyA(key, nullptr, nullptr, nullptr, &subkeyCount, &maxSubkeyName,
    nullptr, &valueCount, &maxValueName, &maxValueData, nullptr, nullptr);
  if (infoStatus != ERROR_SUCCESS) { RegCloseKey(key); return false; }
  std::vector<char> valueName(static_cast<size_t>(maxValueName) + 2, '\0');
  std::vector<BYTE> data(static_cast<size_t>(maxValueData) + 2, 0);
  for (DWORD index = 0; index < valueCount; ++index) {
    DWORD nameLength = maxValueName + 1, dataLength = maxValueData, type = 0;
    const LONG status = RegEnumValueA(key, index, valueName.data(), &nameLength, nullptr, &type, data.data(), &dataLength);
    if (status != ERROR_SUCCESS) { RegCloseKey(key); return false; }
    const char* name = valueName.data();
    if (type == REG_SZ && dataLength > 0) out << '"' << name << "\"=" << QuoteRegString(data.data(), dataLength) << "\n";
    else if (type == REG_DWORD && dataLength == sizeof(DWORD)) {
      DWORD value = 0; memcpy(&value, data.data(), sizeof(value));
      out << '"' << name << "\"=dword:" << std::hex << std::setw(8) << std::setfill('0') << value << std::dec << "\n";
    } else WriteHexValue(out, name, type, data.data(), dataLength);
  }

  std::vector<char> childName(static_cast<size_t>(maxSubkeyName) + 2, '\0');
  for (DWORD index = 0; index < subkeyCount; ++index) {
    DWORD nameLength = maxSubkeyName + 1;
    const LONG status = RegEnumKeyExA(key, index, childName.data(), &nameLength, nullptr, nullptr, nullptr, nullptr);
    if (status != ERROR_SUCCESS) { RegCloseKey(key); return false; }
    const std::string child(childName.data(), nameLength);
    if (!WriteKey(root, subkey + "\\" + child, fullPath + "\\" + child, out)) { RegCloseKey(key); return false; }
  }
  RegCloseKey(key);
  return true;
}
}

bool RegExport::ExportKey(HKEY root, const std::string& subkey, const std::string& outFile) {
  const std::string rootName = RootName(root);
  if (rootName.empty()) return false;
  std::ofstream output(outFile, std::ios::binary | std::ios::trunc);
  if (!output) return false;
  output << "Windows Registry Editor Version 5.00\n";
  const bool success = WriteKey(root, subkey, rootName + "\\" + subkey, output);
  output.close();
  return success && !output.fail();
}
// End of file: RegExport.cpp
