cmake_minimum_required(VERSION 3.15)
project(Calculator VERSION 1.0.0 LANGUAGES CXX)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 编译选项
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
    # 性能优化
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O3)
    endif()
endif()

# 源文件
set(SOURCES
    src/main.cpp
    src/calculator.cpp
)

# 头文件
set(HEADERS
    src/calculator.h
)

# 可执行文件
add_executable(calculator ${SOURCES} ${HEADERS})

# 包含目录
target_include_directories(calculator PRIVATE src)

# 链接数学库（Linux 需要）
if(UNIX AND NOT APPLE)
    target_link_libraries(calculator m stdc++fs)
endif()

# 安装规则
install(TARGETS calculator DESTINATION bin)

# 打印构建信息
message(STATUS "===========================================")
message(STATUS "  Calculator Project Configuration")
message(STATUS "===========================================")
message(STATUS "  CMake Version:    ${CMAKE_VERSION}")
message(STATUS "  C++ Standard:     C++${CMAKE_CXX_STANDARD}")
message(STATUS "  Build Type:       ${CMAKE_BUILD_TYPE}")
message(STATUS "  Compiler:         ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "  System:           ${CMAKE_SYSTEM_NAME}")
message(STATUS "  Architecture:     ${CMAKE_SYSTEM_PROCESSOR}")
message(STATUS "===========================================")
