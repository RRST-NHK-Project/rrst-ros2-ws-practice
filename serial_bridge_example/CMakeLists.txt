cmake_minimum_required(VERSION 3.8)
project(serial_bridge_example)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(common REQUIRED)

add_executable(servo_example src/servo_example.cpp)
ament_target_dependencies(servo_example rclcpp std_msgs sensor_msgs common)

add_executable(md_example src/md_example.cpp)
ament_target_dependencies(md_example rclcpp std_msgs sensor_msgs common)

add_executable(solenoid_example src/solenoid_example.cpp)
ament_target_dependencies(solenoid_example rclcpp std_msgs sensor_msgs common)

add_executable(encoder_example src/encoder_example.cpp)
ament_target_dependencies(encoder_example rclcpp std_msgs sensor_msgs common)

install(TARGETS
  servo_example
  md_example
  solenoid_example
  encoder_example
  DESTINATION lib/${PROJECT_NAME})

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
