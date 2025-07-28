cmake_minimum_required(VERSION 3.10.2)
project(filter_chains_erdc)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)

find_package(filters)
find_package(pluginlib)
find_package(filter_msgs_erdc)
find_package(image_transport)
find_package(tf2)
find_package(tf2_ros)
find_package(tf2_sensor_msgs)
find_package(tf2_geometry_msgs)

# build
set(types
  Image
  ImageAndInfo
  CompressedImage
  Imu
  Joy
  LaserScan
  MultiEchoLaserScan
  MagneticField
  NavSatFix
  PointCloud
  PointCloud2
  Range
  RelativeHumidity
  Temperature
)

# Build Chain Nodes
foreach(type IN LISTS types)
  string(TOLOWER "${type}" type_lower)

  set(node_name "${project_name}_${type_lower}")
  add_executable(${node_name} src/chains/${type}FilterChainNode.cpp)
  target_include_directories(${node_name} PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
  ament_target_dependencies(${node_name} rclcpp pluginlib filters filter_msgs_erdc image_transport tf2 tf2_ros tf2_sensor_msgs tf2_geometry_msgs)
  set_target_properties(${node_name}  PROPERTIES OUTPUT_NAME ${type_lower} PREFIX "")

  install(TARGETS ${node_name} RUNTIME DESTINATION lib/${PROJECT_NAME})
endforeach()

install(DIRECTORY include/${PROJECT_NAME} DESTINATION include/${PROJECT_NAME} )
ament_export_include_directories(include/${PROJECT_NAME})

# IBuild example filter plugins
add_library(${PROJECT_NAME}
  src/filters/ChangeHeaderFilter.cpp
)
# target_include_directories(${PROJECT_NAME} PUBLIC
#   $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
#   $<INSTALL_INTERFACE:include>)
ament_target_dependencies(${PROJECT_NAME} 
  rclcpp 
  pluginlib 
  filters 
  sensor_msgs 
  geometry_msgs 
  filter_msgs_erdc)

##############################################################################
# Install
##############################################################################

install(TARGETS ${PROJECT_NAME}
  EXPORT export_${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

pluginlib_export_plugin_description_file(${PROJECT_NAME} plugins.xml)

ament_package()