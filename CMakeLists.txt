cmake_minimum_required(VERSION 3.10)

project(myChat VERSION 1.0 LANGUAGES CXX)

#配置编译选项
set(CMAKE_CXX_FLAGS ${CMAKE_CXX_FLAGS} -g)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#配置头文件搜索路径
include_directories(${PROJECT_SOURCE_DIR}/include/server)
include_directories(${PROJECT_SOURCE_DIR}/include/server/db)
include_directories(${PROJECT_SOURCE_DIR}/include/server/model)
include_directories(${PROJECT_SOURCE_DIR}/include/server/redis)
include_directories(${PROJECT_SOURCE_DIR}/include)
include_directories(${PROJECT_SOURCE_DIR}/thirdparty)
#配置库文件搜索路径
# link_directories()

#设置可执行文件生成路径
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

#加载子目录
add_subdirectory(src)

#设置需要编译的源文件列表
# set(SRC_LIST ./main.cpp)
#把指定路径下的所有源文件名字放入变量名SRC_LIST里
# aux_source_directory(. SRC_LIST)



#生成可执行文件server，由SRC_LIST变量所定义的源文件编译而来
# add_executable(server ${SRC_LIST})
#生成库文件
# add_library()

#需要链接的库
#表示server这个源文件需要链接 mymuduo pthread 两个库
# target_link_libraries(server mymuduo pthread)