cmake_minimum_required (VERSION 2.8) 
project (raspicam_test)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11 ")
##set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11 -lboost_system -lboost_thread")
find_package( OpenCV 3 REQUIRED PATHS "/usr/local/opencv3/" )
include_directories(${OpenCV_INCLUDE_DIRS})
##find_package(Boost REQUIRED)
find_package (Threads)
##include_directories(${Boost_INCLUDE_DIR})
include_directories(/home/pi/Code/socketstreamer)
add_executable (compPiece receiverInterface.cpp)  

target_link_libraries(compPiece ${OpenCV_LIBS} )

if(THREADS_HAVE_PTHREAD_ARG)
  target_compile_options(compPiece PUBLIC "-pthread")
endif()
if(CMAKE_THREAD_LIBS_INIT)
  target_link_libraries(compPiece "${CMAKE_THREAD_LIBS_INIT}")
endif()


##target_link_libraries (piPiece ${Boost_LIBRARIES})
##target_link_libraries(compPiece "${CMAKE_THREAD_LIBS_INIT}")
