cmake_minimum_required(VERSION 3.10)
project(ExtractTags)

if(MSVC)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /arch:AVX2 /std:c++17 /W4 /utf-8")
  set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /O2 /DNDEBUG")
  set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /Od /DEBUG")
else()
  set(CMAKE_CXX_FLAGS "-std=c++17 -msse3 -fopenmp -Wall -Wextra")
  set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
  set(CMAKE_CXX_FLAGS_DEBUG "-g -O0")
endif()

include_directories(${CMAKE_SOURCE_DIR})

find_package(FlexiMath REQUIRED)
list(APPEND REQUIRED_LIBS FlexiMath::FlexiMath)

add_executable(extract_tags
    main.cpp
)

# target_link_libraries(extract_tags PRIVATE ${REQUIRED_LIBS})
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_libraries(extract_tags PRIVATE stdc++fs)
endif()
