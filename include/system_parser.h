#ifndef SYSTEM_PARSER_PLATFORM_H
#define SYSTEM_PARSER_PLATFORM_H

// Platform abstraction: include the correct parser based on OS
#ifdef _WIN32
#include "win_parser.h"
namespace SystemParser = WinParser;
#else
#include "linux_parser.h"
namespace SystemParser = LinuxParser;
#endif

#endif
