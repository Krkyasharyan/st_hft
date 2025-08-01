#ifndef SHAREDMEMORYQUEUE_H
#define SHAREDMEMORYQUEUE_H

#include <atomic>
#include <cstdint>
#include <iostream>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#include <vector>


// Shared memory header structure for single producer-single consumer queues
struct spsc_header_t {
    alignas(64) std::atomic<uint32_t> producer_offset;
    alignas(64) std::atomic<uint32_t> consumer_offset;
};

#pragma pack(push, 1)
struct VWAPStat {
    uint32_t instrument_id;
    uint32_t numerator;
    uint32_t denominator;
};
#pragma pack(pop)

// Structure for storing the UDP frame data (this is the raw frame from shared memory)
struct UDPFrame {
    uint8_t* data;
    uint32_t data_length;
    bool valid = false;
};

// Class to manage shared memory queue communication
class SharedMemoryQueue {
private:
    spsc_header_t* header;    // Header to track producer and consumer offsets
    uint8_t* buffer;         // Buffer for storing UDP frames (raw data)
    uint32_t buffer_size;     // The buffer size (N)
    int shm_fd;               // Shared memory file descriptor
    int header_fd;            // Shared memory file descriptor for header

public:
    SharedMemoryQueue(const std::string& header_name, const std::string& buffer_name, uint32_t M, const bool& isInput);
    ~SharedMemoryQueue();

    // Write data to shared memory
    void write(const std::vector<VWAPStat>& vwapStats);

    void write0();

    // Read data from shared memory
    void read(UDPFrame& frame);

private:
    // Internal method to map shared memory for circular buffer logic
    void mapHeaderFile(const std::string& shm_name);
    void mapSharedMemory(const std::string& shm_name, uint32_t N);

    alignas(64) uint32_t _consumer_offset;
    alignas(64) uint32_t _producer_offset;
    const uint32_t zero = 0;
};

#endif // SHAREDMEMORYQUEUE_H
