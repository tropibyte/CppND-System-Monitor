#ifndef _WIN32
#include <unistd.h>
#endif
#include <cstddef>
#include <set>
#include <string>
#include <vector>
#include <algorithm>

#include "process.h"
#include "processor.h"
#include "system.h"
#include "system_parser.h"

using std::set;
using std::size_t;
using std::string;
using std::vector;

// Return the system's CPU
Processor& System::Cpu() { return cpu_; }

// Return a container composed of the system's processes
vector<Process>& System::Processes() {
  vector<int> pids = SystemParser::Pids();
  processes_.clear();
  for (int pid : pids) {
    Process proc(pid);
    proc.CpuUtilization();  // compute and cache
    processes_.push_back(proc);
  }
  std::sort(processes_.begin(), processes_.end());
  return processes_;
}

// Return the system's kernel identifier (string)
std::string System::Kernel() { return SystemParser::Kernel(); }

// Return the system's memory utilization
float System::MemoryUtilization() { return SystemParser::MemoryUtilization(); }

// Return the operating system name
std::string System::OperatingSystem() { return SystemParser::OperatingSystem(); }

// Return the number of processes actively running on the system
int System::RunningProcesses() { return SystemParser::RunningProcesses(); }

// Return the total number of processes on the system
int System::TotalProcesses() { return SystemParser::TotalProcesses(); }

// Return the number of seconds since the system started running
long int System::UpTime() { return SystemParser::UpTime(); }
