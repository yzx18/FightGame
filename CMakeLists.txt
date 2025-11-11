# 设置CMake最低版本要求
cmake_minimum_required(VERSION 3.10)
project(FightGmae)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# 收集源文件
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/src SRC_FILES)

# 添加可执行文件
add_executable(FightGame
    ${SRC_FILES}
)

# 添加头文件搜索路径
target_include_directories(FightGame PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# 添加库文件搜索路径
target_link_directories(FightGame PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/lib64
)

# 链接easyx库
target_link_libraries(FightGame PRIVATE
    easyx
)
