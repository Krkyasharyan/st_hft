cmake_minimum_required(VERSION 3.10)
project(myhft)

# Set the build type to Release for optimizations
set(CMAKE_BUILD_TYPE Release)

# Set the C++ standard to C++17
set(CMAKE_CXX_STANDARD 17)

# Add compiler optimization flags for the Release build
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -flto -funroll-loops -ftree-vectorize -g")
    set(CMAKE_C_FLAGS_RELEASE "-O3 -march=native -flto -funroll-loops -ftree-vectorize -g")
    # set(CMAKE_CXX_FLAGS_RELEASE "-Ofast -flto -ftree-vectorize")
    # set(CMAKE_C_FLAGS_RELEASE "-Ofast -flto -ftree-vectorize")
endif()

# Find required packages
# find_package(PkgConfig REQUIRED)
# pkg_check_modules(PCAP REQUIRED libpcap)

# Include directories for PCAP
# include_directories(${PCAP_INCLUDE_DIRS})
# link_directories(${PCAP_LIBRARY_DIRS})

# Create the executable
add_executable(solution
    main.cpp
    protocol_parser.cpp
    meta_parser.cpp
    orderbook.cpp
    utils.cpp
    smf_parser.cpp
    smq.cpp
)

# Link the libraries
# target_link_libraries(solution ${PCAP_LIBRARIES})

# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fprofile-generate")
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fprofile-use")
