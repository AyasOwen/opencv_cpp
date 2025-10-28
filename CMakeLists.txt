cmake_minimum_required(VERSION 3.5)
project(opencv_cpp)


if(NOT CMAKE_C_STANDARD)
  set(CMAKE_C_STANDARD 99)
endif()

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 14)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(OpenCV REQUIRED)
find_package(cv_bridge REQUIRED)

include_directories(
  include
  ${OpenCV_INCLUDE_DIRS}
  ${cv_bridge_INCLUDE_DIRS}
)

# 节点
add_executable(qr_code_node src/qr_code_node.cpp)
ament_target_dependencies(qr_code_node rclcpp std_msgs geometry_msgs sensor_msgs cv_bridge)
target_link_libraries(qr_code_node ${OpenCV_LIBS})

add_executable(image_publisher_node src/image_publisher_node.cpp)
ament_target_dependencies(image_publisher_node rclcpp sensor_msgs cv_bridge)
target_link_libraries(image_publisher_node ${OpenCV_LIBS})

add_executable(color_tracker_node src/max_color_node.cpp)
ament_target_dependencies(color_tracker_node rclcpp sensor_msgs geometry_msgs cv_bridge)
target_link_libraries(color_tracker_node ${OpenCV_LIBS})

add_executable(video_save_node src/video_save_node.cpp)
ament_target_dependencies(video_save_node rclcpp sensor_msgs cv_bridge)
target_link_libraries(video_save_node ${OpenCV_LIBS})

install(TARGETS 
  qr_code_node 
  image_publisher_node 
  color_tracker_node
  video_save_node
  DESTINATION lib/${PROJECT_NAME}
)


# 安装目标
install(TARGETS 
  qr_code_node 
  image_publisher_node 
  color_tracker_node
  DESTINATION lib/${PROJECT_NAME}
)

# 安装 launch 文件夹
install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}/
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
