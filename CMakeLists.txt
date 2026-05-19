cmake_minimum_required(VERSION 3.15)
project(ESRO VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Windows-specific settings
if(WIN32)
    add_definitions(-D_WIN32_WINNT=0x0A00)
    add_definitions(-DWIN32_LEAN_AND_MEAN)
    add_definitions(-DNOMINMAX)
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
    add_definitions(-D_SCL_SECURE_NO_WARNINGS)
    
    # Use static runtime library
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    
    # Export symbols for DLLs
    set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
    
    # Windows socket library
    set(WINDOWS_LIBS ws2_32 wsock32 mswsock)
else()
    set(WINDOWS_LIBS "")
endif()

# Find required packages
find_package(Boost REQUIRED COMPONENTS system thread)

# SQL Server Native Client (ODBC)
find_package(ODBC REQUIRED)

# Include directories
include_directories(${Boost_INCLUDE_DIRS})
include_directories(${ODBC_INCLUDE_DIRS})

# Add Windows include path for SQL Server
if(WIN32)
    include_directories("C:/Program Files/Microsoft SQL Server/Client SDK/ODBC/170/SDK/Include")
    link_directories("C:/Program Files/Microsoft SQL Server/Client SDK/ODBC/170/SDK/Lib")
endif()

# Add subdirectories
add_subdirectory(Blowfish)
add_subdirectory(SOL)
add_subdirectory(SQL)
add_subdirectory(khamaileon)
add_subdirectory(EPL)
add_subdirectory(SRNL)
add_subdirectory(MasterServer)
add_subdirectory(GatewayServer)
add_subdirectory(AgentServer)

