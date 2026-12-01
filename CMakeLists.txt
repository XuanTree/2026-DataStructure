cmake_minimum_required(VERSION 3.18)
project(app LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_LIST_DIR}/bin)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

include_directories(core/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/third_party/mongoose)
aux_source_directory(core/src SRC)

set(MONGOOSE_SRC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/mongoose/mongoose.c)
set_source_files_properties(${MONGOOSE_SRC} PROPERTIES COMPILE_OPTIONS "-w")

add_executable(app core/main.cpp ${SRC} ${MONGOOSE_SRC})

target_compile_definitions(app PRIVATE
  DS_PROJECT_ROOT="${CMAKE_CURRENT_SOURCE_DIR}"
)

find_package(Threads REQUIRED)
target_link_libraries(app PRIVATE Threads::Threads ${CMAKE_DL_LIBS} m)

# 生成 compile_commands.json 后，IDE 可识别 mongoose 头文件路径
target_compile_options(app PRIVATE -Wall -Wextra -Wno-unused-parameter)
