#ifndef _WIN32
#include <unistd.h>
#endif
#include <cctype>
#include <sstream>
#include <string>
#include <vector>

#include "process.h"
#include "system_parser.h"

using std::string;
using std::to_string;
using std::vector;

// Return this process's ID
int Process::Pid() { return pid_; }

// Return this process's CPU utilization
float Process::CpuUtilization() {
  long activeJiffies = SystemParser::ActiveJiffies(pid_);
  long uptime = SystemParser::UpTime();
#ifdef _WIN32
  // On Windows, activeJiffies is in ms and uptime is in seconds
  if (uptime > 0) {
    cpuUtilization_ = static_cast<float>(activeJiffies) /
                      (static_cast<float>(uptime) * 1000.0f);
  }
#else
  long hertz = sysconf(_SC_CLK_TCK);
  if (uptime > 0 && hertz > 0) {
    cpuUtilization_ = static_cast<float>(activeJiffies) /
                      static_cast<float>(hertz) /
                      static_cast<float>(uptime);
  }
#endif
  return cpuUtilization_;
}

// Return the command that generated this process
string Process::Command() { return SystemParser::Command(pid_); }

// Return this process's memory utilization
string Process::Ram() { return SystemParser::Ram(pid_); }

// Return the user (name) that generated this process
string Process::User() { return SystemParser::User(pid_); }

// Return the age of this process (in seconds)
long int Process::UpTime() { return SystemParser::UpTime(pid_); }

// Overload the "less than" comparison operator for Process objects
bool Process::operator<(Process const& a) const {
  return this->cpuUtilization_ > a.cpuUtilization_;
}
