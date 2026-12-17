cmake_minimum_required(VERSION 3.8)
project(socketcan_interface)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(socketcan_interface_msgs REQUIRED)
find_package(std_msgs REQUIRED)


add_library(socketcan_interface_lib
  src/socketcan_interface_node.cpp
)

target_compile_definitions(socketcan_interface_lib
  PRIVATE "SOCKETCAN_INTERFACE_LIBRARY"
)

ament_target_dependencies(socketcan_interface_lib
  rclcpp
  std_msgs
  socketcan_interface_msgs
)

target_include_directories(socketcan_interface_lib
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

ament_export_dependencies(socketcan_interface_msgs)

ament_export_targets(export_${PROJECT_NAME} HAS_LIBRARY_TARGET)

install(
        DIRECTORY include/
        DESTINATION include
)

install(
  TARGETS socketcan_interface_lib
  EXPORT export_${PROJECT_NAME}
  DESTINATION lib/${PROJECT_NAME}
)

# custom_executable(socketcan_interface_node)

ament_package()