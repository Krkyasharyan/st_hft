# Use the official Ubuntu 24.04 image as the base
FROM ubuntu:24.04

# Set environment variables for non-interactive installation
ENV DEBIAN_FRONTEND=noninteractive

# Install the required packages
RUN apt-get update && apt-get install -y \
    clang-18 \
    gcc-13 \
    cmake \
    make \
    g++ \
    libpcap-dev \
    libboost-all-dev \
    xxd 

# Set working directory
WORKDIR /spectral

# Set the default command to run the build script
# CMD ["./build.sh"]
