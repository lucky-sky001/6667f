cmake_minimum_required(VERSION 3.16)
project(doorkey)

set(tool_path /home/luyq/work/rv1109_linux/buildroot/output/rockchip_rv1126_rv1109_facial_gate/host)
 
set(CMAKE_C_COMPILER ${tool_path}/bin/arm-linux-gnueabihf-gcc)
set(CMAKE_CXX_COMPILER ${tool_path}/bin/arm-linux-gnueabihf-g++)

set(CMAKE_CROSSCOMPILING TRUE)
set(CMAKE_SYSTEM_NAME "Linux")
set(CMAKE_SYSTEM_PROCESSOR arm)

# 自动调用moc uic rcc处理qt的扩展部分
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)



#set(CMAKE_PREFIX_PATH "${HOST_DIR}/arm-buildroot-linux-gnueabihf/sysroot/usr")

set(CMAKE_PREFIX_PATH "/home/luyq/work/rv1109_linux/buildroot/output/rockchip_rv1126_rv1109_facial_gate/host/arm-buildroot-linux-gnueabihf/sysroot/usr")
set(Qt5_DIR "${CMAKE_PREFIX_PATH}/lib/cmake/Qt5")
set(Qt5Widgets_DIR "${CMAKE_PREFIX_PATH}/lib/cmake/Qt5Widgets")
set(Qt5Network_DIR "${CMAKE_PREFIX_PATH}/lib/cmake/Qt5Network")
set(Qt5WebSockets_DIR "${CMAKE_PREFIX_PATH}/lib/cmake/Qt5WebSockets")
set(Qt5Svg_DIR "${CMAKE_PREFIX_PATH}/lib/cmake/Qt5Svg")
set(Qt5SerialPort_DIR "${CMAKE_PREFIX_PATH}/lib/cmake/Qt5SerialPort")
# 设置 Qt Sql 库的地址
set(Qt5Sql_DIR "${CMAKE_PREFIX_PATH}/lib/cmake/Qt5Sql")

# 增加查找 Sql 库
find_package(Qt5 COMPONENTS Widgets Network Sql SerialPort Multimedia MultimediaWidgets WebSockets REQUIRED)
add_definitions(-DQT_DEPRECATED_WARNINGS -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_CORE_LIB)
add_definitions(${Qt5SerialPort_DIR})

#set(EXECUTABLE_OUTPUT_PATH ${CMAKE_SOURCE_DIR}/target/userdata/app/com.telpo.face/test)

include_directories(../../include/camera)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
link_directories(${CMAKE_CURRENT_SOURCE_DIR})

aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR} DIR_platforms_SRCS)
LINK_LIBRARIES(-lpthread)
add_library (featuresql SHARED ${DIR_platforms_SRCS})

target_link_libraries(featuresql Qt5::Widgets Qt5::Network Qt5::Sql Qt5::SerialPort Qt5::Multimedia Qt5::MultimediaWidgets Qt5::WebSockets )
