cmake_minimum_required(VERSION 3.16)
project(lab06_opencv_camera LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenCV REQUIRED)

add_executable(camera_app
  src/main.cpp
  src/CameraProvider.cpp
  src/KeyProcessor.cpp
  src/FrameProcessor.cpp
  src/Display.cpp
)
target_include_directories(camera_app PRIVATE include ${OpenCV_INCLUDE_DIRS})
target_link_libraries(camera_app PRIVATE ${OpenCV_LIBS})
target_compile_options(camera_app PRIVATE -Wall -Wextra)
