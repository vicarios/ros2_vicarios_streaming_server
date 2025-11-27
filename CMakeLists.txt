cmake_minimum_required(VERSION 3.20)
project(vicarios_streaming_server)

# ---------- Build type / C++ std ----------
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------- Ament / ROS 2 deps ----------
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(vicarios_messaging REQUIRED)   # your ROS 2 interfaces package
find_package(vicarios_interfaces REQUIRED)   # your ROS 2 interfaces package

# ---------- System / 3rd-party deps ----------
find_package(Boost REQUIRED COMPONENTS system)
find_package(PCL REQUIRED COMPONENTS common io visualization filters kdtree sample_consensus registration)
find_package(OpenCV REQUIRED)
find_package(ZED REQUIRED)              # assumes ZED SDK provides a CMake package
find_package(CUDA REQUIRED)
find_package(realsense2 REQUIRED)
find_package(JPEG REQUIRED)

# If you need Threads (often pulled in transitively)
find_package(Threads REQUIRED)

# ---------- cloud_codec_v2 (prebuilt .a/.so) ----------
# For Jetson or other systems; adjust if needed
find_library(cloud_codec_v2_LIBRARY cloud_codec_v2 PATHS /home/vicarios/Documents/cwi-pcl-codec/install/lib/ REQUIRED)
# Optional: header location for that library
set(cloud_codec_v2_INCLUDE_DIR "/home/vicarios/Documents/cwi-pcl-codec/install/include/pcl/cloud_codec_v2/" CACHE PATH "Where cloud_codec_v2.h lives")

# ---------- pcl_jpeg_io (prebuilt) ----------
find_library(pcl_jpeg_io_LIBRARY pcl_jpeg_io PATHS /usr/lib/x86_64-linux-gnu/libjpeg.so REQUIRED)

# ---------- udev ----------
# Try static first, then shared
find_library(UDEV_LIBRARY NAMES udev libudev.a libudev.so)
if(NOT UDEV_LIBRARY)
  message(FATAL_ERROR "libudev not found. Try: sudo apt-get install libudev-dev")
endif()

# ---------- Sources ----------
set(SRV_SERVER_SOURCES
  src/HotPlug.cpp
  src/VicariosStreamingServer.cpp
  src/VicariosSensors.cpp
  src/Param.cpp
  src/Sensor.cpp
  src/AsyncPCServer.cpp
  src/Streamer.cpp
  src/Buffer.cpp
  src/streaming_node.cpp
)

set(SRV_CLIENT_SOURCES
  src/VicariosSensors.cpp
  src/streaming_node_client.cpp
)

# ---------- Executables ----------
add_executable(vicarios_streaming_server ${SRV_SERVER_SOURCES})
add_executable(vicarios_streaming_client ${SRV_CLIENT_SOURCES})

# ---------- Include dirs (target-scoped) ----------
target_include_directories(vicarios_streaming_server PRIVATE
  ${PCL_INCLUDE_DIRS}
  ${OpenCV_INCLUDE_DIRS}
  ${CUDA_INCLUDE_DIRS}
  ${ZED_INCLUDE_DIRS}
  ${realsense2_INCLUDE_DIRS}
  ${cloud_codec_v2_INCLUDE_DIR}
  ${PROJECT_SOURCE_DIR}/include
  /usr/local/include
)

target_include_directories(vicarios_streaming_client PRIVATE
  ${PCL_INCLUDE_DIRS}
  ${OpenCV_INCLUDE_DIRS}
  ${CUDA_INCLUDE_DIRS}
  ${ZED_INCLUDE_DIRS}
  ${realsense2_INCLUDE_DIRS}
  ${cloud_codec_v2_INCLUDE_DIR}
  ${PROJECT_SOURCE_DIR}/include
  /usr/local/include
)

# ---------- Link libs ----------
# Core ROS 2 deps via ament
ament_target_dependencies(vicarios_streaming_server
  rclcpp std_msgs vicarios_messaging vicarios_interfaces
)
ament_target_dependencies(vicarios_streaming_client
  rclcpp std_msgs vicarios_messaging vicarios_interfaces
)

# Third-party / vendor libs
target_link_libraries(vicarios_streaming_server
  ${OpenCV_LIBS}
  ${ZED_LIBRARIES}
  ${CUDA_CUDA_LIBRARY} ${CUDA_CUDART_LIBRARY} ${CUDA_nppc_LIBRARY} ${CUDA_nppidei_LIBRARY} ${CUDA_nppif_LIBRARY} ${CUDA_nppig_LIBRARY} # adjust CUDA NPP components as your ZED SDK expects
  ${realsense2_LIBRARY}
  ${cloud_codec_v2_LIBRARY}
  ${pcl_jpeg_io_LIBRARY}
  JPEG::JPEG
  ${JPEG_LIBRARIES}
  ${PCL_LIBRARIES}  
  ${UDEV_LIBRARY}
  Threads::Threads
  Boost::system
  rt
)

target_link_libraries(vicarios_streaming_client
  ${OpenCV_LIBS}
  ${ZED_LIBRARIES}
  ${CUDA_CUDA_LIBRARY} ${CUDA_CUDART_LIBRARY} ${CUDA_nppc_LIBRARY} ${CUDA_nppidei_LIBRARY} ${CUDA_nppif_LIBRARY} ${CUDA_nppig_LIBRARY}
  ${realsense2_LIBRARY}
  ${cloud_codec_v2_LIBRARY}
  ${pcl_jpeg_io_LIBRARY}
  JPEG::JPEG
  ${JPEG_LIBRARIES}
  ${PCL_LIBRARIES}  
  Threads::Threads
  Boost::system
)

# If PCL requires definitions
add_definitions(${PCL_DEFINITIONS})

# ---------- Install ----------
install(TARGETS
  vicarios_streaming_server
  vicarios_streaming_client
  DESTINATION lib/${PROJECT_NAME}
)

# If you have headers to export for downstream users:
install(DIRECTORY include/
  DESTINATION include
)

# ---------- Export package ----------
ament_package()
