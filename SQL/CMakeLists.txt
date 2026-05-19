project(ESRO_SQL VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows-specific settings
if(WIN32)
    add_definitions(-D_WIN32_WINNT=0x0A00)
    add_definitions(-DWIN32_LEAN_AND_MEAN)
    add_definitions(-DNOMINMAX)
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
else()
    # Linux-specific settings for legacy MySQL support
    add_definitions(-DLINUX)
endif()

# Find required packages
find_package(Boost REQUIRED COMPONENTS system thread)

# Database support - SQL Server on Windows, MySQL on Linux
if(WIN32)
    # SQL Server ODBC is built into Windows
    # No additional packages needed
    set(DB_LIBRARIES odbc32 odbccp32)
    set(DB_INCLUDE_DIRS "")
else()
    # MySQL for Linux (legacy support)
    find_package(MySQL REQUIRED)
    find_package(mysqlpp REQUIRED)
    set(DB_LIBRARIES ${MYSQL_LIBRARIES} ${MYSQLPP_LIBRARIES})
    set(DB_INCLUDE_DIRS ${MYSQL_INCLUDE_DIR} ${MYSQLPP_INCLUDE_DIR})
endif()

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${Boost_INCLUDE_DIRS})
include_directories(${DB_INCLUDE_DIRS})

add_library(SQL STATIC property_query.cpp)

target_include_directories(SQL PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(SQL PUBLIC ${DB_LIBRARIES} SOL Boost::system Boost::thread)
