add_library(Blowfish STATIC blowfish.cpp)

target_include_directories(Blowfish PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../include)

# Windows-specific: export symbols if building as DLL
if(WIN32)
    target_compile_definitions(Blowfish PRIVATE BLOWFISH_EXPORTS)
endif()
