# 定义了一个SRC_LIST变量，包含了当前目录下所有的源文件
aux_source_directory(. SRC_LIST)

# 定义了一个DB_LIST变量，包含了db目录下所有的源文件，并添加到SRC_LIST变量
aux_source_directory(./db DB_LIST)
list(APPEND SRC_LIST ${DB_LIST})

# 定义了一个MODULE_LIST变量，包含了model目录下所有的源文件，并添加到SRC_LIST变量
aux_source_directory(./model MODULE_LIST)
list(APPEND SRC_LIST ${MODULE_LIST})

# 定义了一个REDIS_LIST变量，包含了model目录下所有的源文件，并添加到SRC_LIST变量
aux_source_directory(./redis REDIS_LIST)
list(APPEND SRC_LIST ${REDIS_LIST})

#指定生成可执行文件
add_executable(ChatServer ${SRC_LIST})

# #配置头文件搜索路径
# include_directories(~/code/build/release-cpp11/muduo/net)
# include_directories(~/code/build/release-cpp11/muduo/base)
# #配置库文件搜索路径
# link_directories(~/code/build/release-cpp11/muduo/lib)


#指定可执行文件需要依赖的库文件
target_link_libraries(ChatServer mymuduo mysqlclient hiredis pthread)
# target_link_libraries(ChatServer muduo_net muduo_base mysqlclient pthread)