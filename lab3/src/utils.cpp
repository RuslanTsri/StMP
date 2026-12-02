// File: utils.cpp
// Utility helpers implementation
// Author: Цимбалюк Р. І.
// End of file: utils.cpp

#include "utils.h"
#include <cstdio>
#include <iostream>

void PrintLine(const std::string& s) { std::cout << s << std::endl; }

std::string ToGB(ULONGLONG bytes) {
  char buf[64];
  sprintf_s(buf, "%.2f GB", bytes / (1024.0 * 1024.0 * 1024.0));
  return buf;
}

std::string DriveTypeStr(UINT t) {
  switch (t) {
    case DRIVE_FIXED: return "DRIVE_FIXED (HDD/SSD)";
    case DRIVE_REMOVABLE: return "DRIVE_REMOVABLE (USB Flash/SD)";
    case DRIVE_CDROM: return "DRIVE_CDROM (CD/DVD)";
    case DRIVE_REMOTE: return "DRIVE_REMOTE (network)";
    case DRIVE_RAMDISK: return "DRIVE_RAMDISK (RAM disk)";
    case DRIVE_UNKNOWN: return "DRIVE_UNKNOWN";
    default: return "DRIVE_NO_ROOT_DIR";
  }
}

std::string FsFlagsStr(DWORD f) {
  std::string r;
  if (f & FILE_CASE_SENSITIVE_SEARCH) r += "case-sensitive; ";
  if (f & FILE_CASE_PRESERVED_NAMES) r += "case-preserved; ";
  if (f & FILE_UNICODE_ON_DISK) r += "Unicode; ";
  if (f & FILE_PERSISTENT_ACLS) r += "ACL; ";
  if (f & FILE_FILE_COMPRESSION) r += "compression; ";
  if (f & FILE_VOLUME_QUOTAS) r += "quotas; ";
  if (f & FILE_SUPPORTS_SPARSE_FILES) r += "sparse; ";
  if (f & FILE_SUPPORTS_REPARSE_POINTS) r += "reparse; ";
  if (f & FILE_SUPPORTS_REMOTE_STORAGE) r += "remote-storage; ";
  if (f & FILE_VOLUME_IS_COMPRESSED) r += "vol-compressed; ";
  if (f & FILE_SUPPORTS_OBJECT_IDS) r += "object-ids; ";
  if (f & FILE_SUPPORTS_ENCRYPTION) r += "EFS; ";
  if (f & FILE_NAMED_STREAMS) r += "named-streams; ";
  if (f & FILE_READ_ONLY_VOLUME) r += "read-only; ";
  if (f & FILE_SEQUENTIAL_WRITE_ONCE) r += "WORM; ";
  if (f & FILE_SUPPORTS_TRANSACTIONS) r += "transactions; ";
  if (f & FILE_SUPPORTS_HARD_LINKS) r += "hard-links; ";
  if (f & FILE_SUPPORTS_EXTENDED_ATTRIBUTES) r += "ext-attrs; ";
  if (f & FILE_SUPPORTS_OPEN_BY_FILE_ID) r += "open-by-id; ";
  if (f & FILE_SUPPORTS_USN_JOURNAL) r += "USN-journal; ";
  return r.empty() ? "(none)" : r;
}

std::string FormatTime(SYSTEMTIME st) {
  char buf[64];
  sprintf_s(buf, "%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
  return buf;
}