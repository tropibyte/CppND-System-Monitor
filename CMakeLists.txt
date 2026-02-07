cmake_minimum_required(VERSION 3.10)
project(monitor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

if(WIN32)
    # Windows build: use win_parser, no ncurses dependency
    set(SOURCES
        src/format.cpp
        src/main.cpp
        src/process.cpp
        src/processor.cpp
        src/system.cpp
        src/win_parser.cpp
    )

    add_executable(monitor ${SOURCES})

    # Link Windows system libraries
    target_link_libraries(monitor psapi advapi32 netapi32)
    target_compile_definitions(monitor PRIVATE _WIN32_WINNT=0x0601)

    if(MSVC)
        target_compile_options(monitor PRIVATE /W4)
    else()
        target_compile_options(monitor PRIVATE -Wall -Wextra)
    endif()
else()
    # Linux build: use linux_parser with ncurses
    find_package(Curses REQUIRED)
    include_directories(${CURSES_INCLUDE_DIRS})

    set(SOURCES
        src/format.cpp
        src/linux_parser.cpp
        src/main.cpp
        src/ncurses_display.cpp
        src/process.cpp
        src/processor.cpp
        src/system.cpp
    )

    add_executable(monitor ${SOURCES})

    target_link_libraries(monitor ${CURSES_LIBRARIES})
    target_compile_options(monitor PRIVATE -Wall -Wextra)
endif()
