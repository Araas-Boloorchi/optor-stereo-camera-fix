cmake_minimum_required(VERSION 3.5...3.27)

project(camtest)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")

find_package(OpenCV REQUIRED)

include_directories("${PROJECT_SOURCE_DIR}/include")

add_library(optorusbcam src/optorusb.cpp src/optorcam.cpp)
target_link_libraries(optorusbcam optorimu)

add_library(optorimu src/optorimu.cpp)

add_executable(optor_test src/optor_test.cpp)
target_link_libraries(optor_test optorusbcam optorimu usb-1.0 ${OpenCV_LIBS})
