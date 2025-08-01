#include "smq.h"
#include <arpa/inet.h>
// Constructor for initializing shared memory and buffer
SharedMemoryQueue::SharedMemoryQueue(const std::string& header_name, const std::string& buffer_name, uint32_t N, const bool& isInput) : buffer_size(N) {
    mapSharedMemory(buffer_name, N);
    mapHeaderFile(header_name);
    if(isInput)
        _consumer_offset = header->consumer_offset.load();
    else 
        _producer_offset = header->producer_offset.load();
}

// Destructor to clean up resources
SharedMemoryQueue::~SharedMemoryQueue() {
    if (header != nullptr) {
        munmap(header, sizeof(spsc_header_t)); 
    }
    if (buffer != nullptr) {
        munmap(buffer, 2 * buffer_size);
    }
    close(shm_fd);

    close(header_fd);
}

// Map shared memory using mmap, handling circular buffer
void SharedMemoryQueue::mapSharedMemory(const std::string& buffer_name, uint32_t N) {
    // Step 1: create an anonymous mmap region (2*N bytes)
    void* addr = mmap(nullptr, 2*N, PROT_NONE, MAP_ANONYMOUS | MAP_PRIVATE | MAP_HUGETLB, -1, 0);
    if (addr == MAP_FAILED) {
        std::cerr << "Anonymous mmap failed: " << strerror(errno) << "\n";
        return;
    }

    // Step 2: open your shm buffer file
    int fd = open(buffer_name.c_str(), O_RDWR);
    if (fd == -1) {
        std::cerr << "Open shm file failed: " << strerror(errno) << "\n";
        munmap(addr, 2*N);
        return;
    }

    // Step 3: mmap buffer file onto the first half
    void* first_half = mmap(addr, N, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED | MAP_HUGETLB, fd, 0);
    // void* first_half = mmap(addr, N, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0);
    if (first_half == MAP_FAILED) {
        std::cerr << "First half mmap failed: " << strerror(errno) << "\n";
        close(fd);
        munmap(addr, 2*N);
        return;
    }

    // Step 4: mmap buffer file onto the second half
    void* second_half = mmap((char*)addr + N, N, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED | MAP_HUGETLB, fd, 0);
    // void* second_half = mmap((char*)addr + N, N, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0);
    if (second_half == MAP_FAILED) {
        std::cerr << "Second half mmap failed: " << strerror(errno) << "\n";
        close(fd);
        munmap(addr, 2*N);
        return;
    }

    close(fd);

    // Map the buffer
    buffer = reinterpret_cast<uint8_t*>(addr); 
}

void SharedMemoryQueue::mapHeaderFile(const std::string& header_name) {

    // Open the header file for reading/writing offsets
    header_fd = open(header_name.c_str(), O_RDWR);
    if (header_fd == -1) {
        std::cerr << "Error opening shared memory file for header: " << strerror(errno) << std::endl;
        exit(1);
    }

    // Map the header to read offsets
    header = reinterpret_cast<spsc_header_t*>(mmap(NULL, 128, PROT_READ | PROT_WRITE, MAP_SHARED, header_fd, 0));
    if (header == MAP_FAILED) {
        std::cerr << "Error mapping shared memory for header: " << strerror(errno) << std::endl;
        exit(1);
    }

}

void SharedMemoryQueue::write0() {
    // write a single 4-byte 0 to the output
    // uint32_t producer_offset = header->producer_offset.load();

    // Write the frame data to the buffer
    std::memcpy(&buffer[_producer_offset % buffer_size], &zero, sizeof(uint32_t));

    // Update the producer offset (atomic operation)
    _producer_offset += 4;
    header->producer_offset = _producer_offset;
} 

// Write the UDP frame to shared memory
void SharedMemoryQueue::write(const std::vector<VWAPStat>& vwapStats) 
{
    // uint32_t producer_offset = header->producer_offset.load();
    uint32_t k = static_cast<uint32_t>(vwapStats.size());

    // First write the size of the vector
    std::memcpy(&buffer[_producer_offset % buffer_size], &k, sizeof(uint32_t));
    _producer_offset += sizeof(uint32_t); // Move the producer offset to after the uint32_t k

    // Calculate the total amount of data to be written
    size_t data_size = sizeof(VWAPStat) * k;
    
    std::memcpy(&buffer[_producer_offset % buffer_size], vwapStats.data(), data_size);

    // Update the producer offset (atomic operation)
    _producer_offset += data_size;
    header->producer_offset = _producer_offset;
}

// Read the UDP frame from shared memory
void SharedMemoryQueue::read(UDPFrame& frame) {
    uint32_t producer_offset = header->producer_offset;

    //Check if there is data to read
    if (_consumer_offset >= producer_offset) {
        frame.valid = false;
        return;
    }

    _consumer_offset = (_consumer_offset + 7) & ~7; // align

    // Read the frame data (atomic operation)
    frame.data_length = producer_offset - _consumer_offset; // length of the data in the buffer

    // if (frame.data_length > buffer_size) {
    //     return {};  // Invalid frame length
    // }

    // if(frame.data_length > 2048) {
    //     frame.valid = false;
    //     return;
    // }

    // Read the data from the buffer
    // std::memcpy(frame.data, &buffer[_consumer_offset % buffer_size], frame.data_length);
    frame.data = &buffer[_consumer_offset % buffer_size]; // point to the data in the buffer

    // consumer_offset += frame.data_length;

    _consumer_offset = producer_offset;
    header->consumer_offset = producer_offset;

    frame.valid = true;
}

// void updateOffset(const int& plusOffset, const bool& isConsumer) 
// {

// }
