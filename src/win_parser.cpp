#ifdef _WIN32

#include <windows.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <sddl.h>
#include <lm.h>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>

#include "win_parser.h"

#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "netapi32.lib")

using std::string;
using std::to_string;
using std::vector;

// Helper: Convert wide string to narrow string (UTF-8)
static string WideToNarrow(const std::wstring& wide) {
  if (wide.empty()) return string();
  int size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, nullptr, 0,
                                  nullptr, nullptr);
  string result(size - 1, 0);
  WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, &result[0], size,
                      nullptr, nullptr);
  return result;
}

// Helper: FILETIME to 100-nanosecond intervals (as long long)
static long long FileTimeToLL(const FILETIME& ft) {
  ULARGE_INTEGER li;
  li.LowPart = ft.dwLowDateTime;
  li.HighPart = ft.dwHighDateTime;
  return static_cast<long long>(li.QuadPart);
}

// Read and return the system memory utilization
float WinParser::MemoryUtilization() {
  MEMORYSTATUSEX memInfo;
  memInfo.dwLength = sizeof(MEMORYSTATUSEX);
  if (GlobalMemoryStatusEx(&memInfo)) {
    DWORDLONG totalPhys = memInfo.ullTotalPhys;
    DWORDLONG availPhys = memInfo.ullAvailPhys;
    if (totalPhys > 0) {
      return static_cast<float>(totalPhys - availPhys) /
             static_cast<float>(totalPhys);
    }
  }
  return 0.0f;
}

// Read and return the system uptime in seconds
long WinParser::UpTime() {
  ULONGLONG tickMs = GetTickCount64();
  return static_cast<long>(tickMs / 1000);
}

// Read and return all process IDs
vector<int> WinParser::Pids() {
  vector<int> pids;
  HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (hSnapshot == INVALID_HANDLE_VALUE) return pids;

  PROCESSENTRY32W pe;
  pe.dwSize = sizeof(PROCESSENTRY32W);
  if (Process32FirstW(hSnapshot, &pe)) {
    do {
      pids.push_back(static_cast<int>(pe.th32ProcessID));
    } while (Process32NextW(hSnapshot, &pe));
  }
  CloseHandle(hSnapshot);
  return pids;
}

// Read and return the total number of processes
int WinParser::TotalProcesses() {
  return static_cast<int>(Pids().size());
}

// Read and return the number of running processes
// On Windows, all processes in the snapshot are running (or suspended).
// We count threads in a running state as a proxy.
int WinParser::RunningProcesses() {
  int count = 0;
  HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (hSnapshot == INVALID_HANDLE_VALUE) return 0;

  PROCESSENTRY32W pe;
  pe.dwSize = sizeof(PROCESSENTRY32W);
  if (Process32FirstW(hSnapshot, &pe)) {
    do {
      if (pe.cntThreads > 0) count++;
    } while (Process32NextW(hSnapshot, &pe));
  }
  CloseHandle(hSnapshot);
  return count;
}

// Read and return the operating system name
string WinParser::OperatingSystem() {
  HKEY hKey;
  if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                    L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", 0,
                    KEY_READ, &hKey) == ERROR_SUCCESS) {
    wchar_t productName[256] = {0};
    DWORD size = sizeof(productName);
    if (RegQueryValueExW(hKey, L"ProductName", nullptr, nullptr,
                         reinterpret_cast<LPBYTE>(productName),
                         &size) == ERROR_SUCCESS) {
      RegCloseKey(hKey);
      return WideToNarrow(productName);
    }
    RegCloseKey(hKey);
  }
  return "Windows";
}

// Read and return the kernel version
string WinParser::Kernel() {
  HKEY hKey;
  if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                    L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", 0,
                    KEY_READ, &hKey) == ERROR_SUCCESS) {
    wchar_t buildNumber[64] = {0};
    DWORD size = sizeof(buildNumber);
    RegQueryValueExW(hKey, L"CurrentBuildNumber", nullptr, nullptr,
                     reinterpret_cast<LPBYTE>(buildNumber), &size);

    wchar_t majorStr[16] = {0};
    size = sizeof(majorStr);
    DWORD major = 0;
    if (RegQueryValueExW(hKey, L"CurrentMajorVersionNumber", nullptr, nullptr,
                         reinterpret_cast<LPBYTE>(&major),
                         &size) != ERROR_SUCCESS) {
      // Fallback for older Windows
      size = sizeof(majorStr);
      RegQueryValueExW(hKey, L"CurrentVersion", nullptr, nullptr,
                       reinterpret_cast<LPBYTE>(majorStr), &size);
      RegCloseKey(hKey);
      return WideToNarrow(majorStr) + "." + WideToNarrow(buildNumber);
    }

    DWORD minor = 0;
    size = sizeof(minor);
    RegQueryValueExW(hKey, L"CurrentMinorVersionNumber", nullptr, nullptr,
                     reinterpret_cast<LPBYTE>(&minor), &size);
    RegCloseKey(hKey);

    return to_string(major) + "." + to_string(minor) + "." +
           WideToNarrow(buildNumber);
  }
  return "Unknown";
}

// Read and return CPU utilization values as strings
// Returns: [user, nice, system, idle, iowait, irq, softirq, steal, guest, guestnice]
// On Windows we map: [user, 0, kernel, idle, 0, 0, 0, 0, 0, 0]
vector<string> WinParser::CpuUtilization() {
  FILETIME idleTime, kernelTime, userTime;
  vector<string> values(10, "0");
  if (GetSystemTimes(&idleTime, &kernelTime, &userTime)) {
    long long idle = FileTimeToLL(idleTime);
    long long kernel = FileTimeToLL(kernelTime);
    long long user = FileTimeToLL(userTime);
    // kernel includes idle on Windows
    long long system = kernel - idle;

    values[0] = to_string(user);      // user
    values[1] = "0";                   // nice
    values[2] = to_string(system);     // system
    values[3] = to_string(idle);       // idle
    values[4] = "0";                   // iowait
    values[5] = "0";                   // irq
    values[6] = "0";                   // softirq
    values[7] = "0";                   // steal
    values[8] = "0";                   // guest
    values[9] = "0";                   // guestnice
  }
  return values;
}

// Read and return the number of jiffies for the system
long WinParser::Jiffies() {
  return ActiveJiffies() + IdleJiffies();
}

// Read and return the number of active jiffies for the system
long WinParser::ActiveJiffies() {
  FILETIME idleTime, kernelTime, userTime;
  if (GetSystemTimes(&idleTime, &kernelTime, &userTime)) {
    long long idle = FileTimeToLL(idleTime);
    long long kernel = FileTimeToLL(kernelTime);
    long long user = FileTimeToLL(userTime);
    long long system = kernel - idle;
    return static_cast<long>((user + system) / 10000);  // convert to ms
  }
  return 0;
}

// Read and return the number of active jiffies for a PID
long WinParser::ActiveJiffies(int pid) {
  HANDLE hProcess =
      OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
  if (hProcess == nullptr) return 0;

  FILETIME creation, exit, kernel, user;
  long result = 0;
  if (GetProcessTimes(hProcess, &creation, &exit, &kernel, &user)) {
    long long kernelTime = FileTimeToLL(kernel);
    long long userTime = FileTimeToLL(user);
    result = static_cast<long>((kernelTime + userTime) / 10000);  // ms
  }
  CloseHandle(hProcess);
  return result;
}

// Read and return the number of idle jiffies for the system
long WinParser::IdleJiffies() {
  FILETIME idleTime, kernelTime, userTime;
  if (GetSystemTimes(&idleTime, &kernelTime, &userTime)) {
    return static_cast<long>(FileTimeToLL(idleTime) / 10000);  // ms
  }
  return 0;
}

// Read and return the command associated with a process
string WinParser::Command(int pid) {
  // First try: OpenProcess with QueryFullProcessImageName
  HANDLE hProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE,
                                static_cast<DWORD>(pid));
  if (hProcess != nullptr) {
    wchar_t exePath[MAX_PATH] = {0};
    DWORD size = MAX_PATH;
    if (QueryFullProcessImageNameW(hProcess, 0, exePath, &size)) {
      CloseHandle(hProcess);
      return WideToNarrow(exePath);
    }
    CloseHandle(hProcess);
  }

  // Fallback: use toolhelp snapshot for process name
  HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (hSnapshot != INVALID_HANDLE_VALUE) {
    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(PROCESSENTRY32W);
    if (Process32FirstW(hSnapshot, &pe)) {
      do {
        if (static_cast<int>(pe.th32ProcessID) == pid) {
          CloseHandle(hSnapshot);
          return WideToNarrow(pe.szExeFile);
        }
      } while (Process32NextW(hSnapshot, &pe));
    }
    CloseHandle(hSnapshot);
  }
  return string();
}

// Read and return the memory used by a process (in MB)
string WinParser::Ram(int pid) {
  HANDLE hProcess =
      OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE,
                  static_cast<DWORD>(pid));
  if (hProcess == nullptr) return "0";

  PROCESS_MEMORY_COUNTERS pmc;
  if (GetProcessMemoryInfo(hProcess, &pmc, sizeof(pmc))) {
    CloseHandle(hProcess);
    // WorkingSetSize is in bytes, convert to MB
    return to_string(pmc.WorkingSetSize / (1024 * 1024));
  }
  CloseHandle(hProcess);
  return "0";
}

// Read and return the user ID associated with a process
// On Windows, returns the SID string
string WinParser::Uid(int pid) {
  HANDLE hProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE,
                                static_cast<DWORD>(pid));
  if (hProcess == nullptr) return string();

  HANDLE hToken = nullptr;
  if (!OpenProcessToken(hProcess, TOKEN_QUERY, &hToken)) {
    CloseHandle(hProcess);
    return string();
  }

  DWORD tokenInfoLen = 0;
  GetTokenInformation(hToken, TokenUser, nullptr, 0, &tokenInfoLen);
  if (tokenInfoLen == 0) {
    CloseHandle(hToken);
    CloseHandle(hProcess);
    return string();
  }

  vector<BYTE> buffer(tokenInfoLen);
  TOKEN_USER* tokenUser = reinterpret_cast<TOKEN_USER*>(buffer.data());
  if (GetTokenInformation(hToken, TokenUser, tokenUser, tokenInfoLen,
                          &tokenInfoLen)) {
    LPWSTR sidStr = nullptr;
    if (ConvertSidToStringSidW(tokenUser->User.Sid, &sidStr)) {
      string result = WideToNarrow(sidStr);
      LocalFree(sidStr);
      CloseHandle(hToken);
      CloseHandle(hProcess);
      return result;
    }
  }

  CloseHandle(hToken);
  CloseHandle(hProcess);
  return string();
}

// Read and return the user associated with a process
string WinParser::User(int pid) {
  HANDLE hProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE,
                                static_cast<DWORD>(pid));
  if (hProcess == nullptr) return string();

  HANDLE hToken = nullptr;
  if (!OpenProcessToken(hProcess, TOKEN_QUERY, &hToken)) {
    CloseHandle(hProcess);
    return string();
  }

  DWORD tokenInfoLen = 0;
  GetTokenInformation(hToken, TokenUser, nullptr, 0, &tokenInfoLen);
  if (tokenInfoLen == 0) {
    CloseHandle(hToken);
    CloseHandle(hProcess);
    return string();
  }

  vector<BYTE> buffer(tokenInfoLen);
  TOKEN_USER* tokenUser = reinterpret_cast<TOKEN_USER*>(buffer.data());
  if (GetTokenInformation(hToken, TokenUser, tokenUser, tokenInfoLen,
                          &tokenInfoLen)) {
    wchar_t name[256] = {0};
    wchar_t domain[256] = {0};
    DWORD nameLen = 256, domainLen = 256;
    SID_NAME_USE sidType;
    if (LookupAccountSidW(nullptr, tokenUser->User.Sid, name, &nameLen,
                           domain, &domainLen, &sidType)) {
      CloseHandle(hToken);
      CloseHandle(hProcess);
      return WideToNarrow(name);
    }
  }

  CloseHandle(hToken);
  CloseHandle(hProcess);
  return string();
}

// Read and return the uptime of a process in seconds
long int WinParser::UpTime(int pid) {
  HANDLE hProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE,
                                static_cast<DWORD>(pid));
  if (hProcess == nullptr) return 0;

  FILETIME creation, exit, kernel, user;
  if (GetProcessTimes(hProcess, &creation, &exit, &kernel, &user)) {
    // Get current time as FILETIME
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    long long createTime = FileTimeToLL(creation);
    long long currentTime = FileTimeToLL(now);
    CloseHandle(hProcess);
    // Difference in 100-nanosecond intervals, convert to seconds
    return static_cast<long>((currentTime - createTime) / 10000000LL);
  }
  CloseHandle(hProcess);
  return 0;
}

#endif  // _WIN32
