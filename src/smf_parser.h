#ifndef SHAREDMEMORYFRAMEPARSER_H
#define SHAREDMEMORYFRAMEPARSER_H

#include <unordered_map>
#include <memory>
#include <set>
#include "protocol_parser.h"
#include "utils.h"

// Class to parse frames from shared memory and apply updates
class SharedMemoryFrameParser {
private:
    SharedMemoryQueue& input_queue;     // Input queue (read from here)
    SharedMemoryQueue& output_queue;    // Output queue (write to here)
    // std::unordered_set<std::string> instruments;
    // std::set<int32_t> instrument_ids;  // Set of instrument ids we are tracking
    std::unique_ptr<ProtocolParser> protocolParser;
    bool isSnap = false;
    bool isUpd = false;
    uint32_t src_ip1, src_ip2;

    // Map to hold last output VWAP for each instrument
    std::unordered_map<int32_t, std::pair<uint32_t, uint32_t>> lastVWAP;

public:
    SharedMemoryFrameParser(SharedMemoryQueue& input, SharedMemoryQueue& output, std::string metaFile);

    // Parse and apply frames from shared memory
    void processFrames();

    bool printStats = false;

private:
    // void extractUdpPayload(const uint8_t* udpPayload, size_t udpLen, std::vector<VWAPStat>& stats);

    // // Process parsed packets and apply updates to the order book
    // void applyUpdatesToOrderBook(const std::vector<SnapshotMessage>& snapshots,
    //                              const std::vector<IncrementalMessage>& updates,
    //                              int64_t frameNo);
};

#endif // SHAREDMEMORYFRAMEPARSER_H
