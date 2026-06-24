cmake_minimum_required(VERSION 3.8)
project(edg_netft_ros2)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(Boost REQUIRED COMPONENTS system thread program_options)
find_package(diagnostic_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(std_msgs REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/Cancel.msg"
  "srv/GetDouble.srv"
  "srv/SetBias.srv"
  "srv/SetFilter.srv"
  "srv/SetMax.srv"
  "srv/SetThreshold.srv"
  "srv/SetToolData.srv"
  "srv/StartSim.srv"
  "srv/StopSim.srv"
  DEPENDENCIES geometry_msgs std_msgs
)

add_library(netft_rdt_driver src/netft_rdt_driver.cpp)
target_include_directories(netft_rdt_driver PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<INSTALL_INTERFACE:include>"
)
ament_target_dependencies(netft_rdt_driver
  diagnostic_msgs
  geometry_msgs
  rclcpp
)
target_link_libraries(netft_rdt_driver ${Boost_LIBRARIES})

add_executable(netft_node src/netft_node.cpp)
target_include_directories(netft_node PRIVATE include)
ament_target_dependencies(netft_node
  diagnostic_msgs
  geometry_msgs
  rclcpp
  std_msgs
)
target_link_libraries(netft_node netft_rdt_driver ${Boost_LIBRARIES})

install(TARGETS
  netft_rdt_driver
  netft_node
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

ament_export_include_directories(include)
ament_export_libraries(netft_rdt_driver)
ament_export_dependencies(diagnostic_msgs geometry_msgs rclcpp rosidl_default_runtime std_msgs)

ament_package()
