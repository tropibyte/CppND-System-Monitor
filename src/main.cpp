#include "system.h"

#ifdef _WIN32
#include <windows.h>
#include <iostream>
#include <iomanip>
#include <thread>
#include <chrono>
#include <string>
#include <vector>
#include "format.h"

// Windows console display (no ncurses)
void DisplaySystem(System& system) {
  std::cout << "OS: " << system.OperatingSystem() << "\n";
  std::cout << "Kernel: " << system.Kernel() << "\n";
  std::cout << "CPU: " << std::fixed << std::setprecision(1)
            << (system.Cpu().Utilization() * 100.0f) << "%\n";
  std::cout << "Memory: " << std::fixed << std::setprecision(1)
            << (system.MemoryUtilization() * 100.0f) << "%\n";
  std::cout << "Total Processes: " << system.TotalProcesses() << "\n";
  std::cout << "Running Processes: " << system.RunningProcesses() << "\n";
  std::cout << "Up Time: " << Format::ElapsedTime(system.UpTime()) << "\n";
}

void DisplayProcesses(std::vector<Process>& processes, int n) {
  std::cout << std::left << std::setw(7) << "PID"
            << std::setw(10) << "USER"
            << std::setw(8) << "CPU[%]"
            << std::setw(10) << "RAM[MB]"
            << std::setw(12) << "TIME+"
            << "COMMAND" << "\n";
  int count = 0;
  for (auto& p : processes) {
    if (count >= n) break;
    std::cout << std::left << std::setw(7) << p.Pid()
              << std::setw(10) << p.User().substr(0, 9)
              << std::setw(8) << std::fixed << std::setprecision(1)
              << (p.CpuUtilization() * 100.0f)
              << std::setw(10) << p.Ram()
              << std::setw(12) << Format::ElapsedTime(p.UpTime())
              << p.Command().substr(0, 40) << "\n";
    count++;
  }
}

int main() {
  System system;
  int n = 10;
  HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

  while (true) {
    // Clear screen
    COORD topLeft = {0, 0};
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    DWORD written;
    GetConsoleScreenBufferInfo(hConsole, &csbi);
    DWORD size = csbi.dwSize.X * csbi.dwSize.Y;
    FillConsoleOutputCharacterW(hConsole, L' ', size, topLeft, &written);
    FillConsoleOutputAttribute(hConsole, csbi.wAttributes, size, topLeft,
                               &written);
    SetConsoleCursorPosition(hConsole, topLeft);

    std::cout << "=== System Monitor ===\n\n";
    DisplaySystem(system);
    std::cout << "\n=== Processes ===\n\n";
    DisplayProcesses(system.Processes(), n);
    std::cout << std::flush;

    std::this_thread::sleep_for(std::chrono::seconds(1));
  }
  return 0;
}

#else
// Linux build uses ncurses
#include "ncurses_display.h"

int main() {
  System system;
  NCursesDisplay::Display(system);
}
#endif
