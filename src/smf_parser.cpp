#include "smf_parser.h"
#include <iostream>
#include <fstream>
#include <algorithm>
#include "utils.h"
#include "logger.h"


SharedMemoryFrameParser::SharedMemoryFrameParser(SharedMemoryQueue& input, SharedMemoryQueue& output, std::string metaFile)
    : input_queue(input), output_queue(output)  {

    protocolParser = std::make_unique<ProtocolParser>(metaFile);
    // if(protocolParser->meta.instruments.begin() == )
    src_ip1 = protocolParser->meta.ip1;
    src_ip2 = protocolParser->meta.ip2;
}

void SharedMemoryFrameParser::processFrames() {
    // Create stats container to hold results
    std::vector<VWAPStat> stats;
    UDPFrame frame;

    

    stats.reserve(protocolParser->meta.instruments.size());

    while (true) {
        isUpd = false; 
        isSnap = false;
        
        input_queue.read(frame);

        // Check if there is no valid frame to process
        if (!frame.valid) continue;

        // ++__frameNo;

        // Reset stats for this frame
        if(!stats.empty())
            stats.resize(0);

        // Extract UDP payload and parse the frame into snapshots and incremental updates
        // extractUdpPayload(frame.data, frame.data_length, stats);

        // Extract source IP to check if it is the right one
        uint32_t src_ip = breadU32(frame.data + 26);

        if (src_ip == src_ip1) {
            isUpd = true;
        } else if (src_ip == src_ip2) {
            isSnap = true;
        } else {
            output_queue.write0();
            continue;  // Not the right source IP
        }

        // Extract the payload length at 38-39 bytes
        uint16_t payload_len = breadU16(frame.data + 38);
        payload_len -= 8;  // Subtract 8 bytes (header length)

        const uint8_t* payload = &frame.data[42];

        // Parse the application messages
        protocolParser->parseApplicationMessages(payload, payload_len, stats, isSnap);

        if (stats.empty()) {
            output_queue.write0();
            continue;  // No valid data to process
        }

        output_queue.write(stats);
        
    }
}

// void SharedMemoryFrameParser::extractUdpPayload(const uint8_t* udpPayload, size_t udpLen,
//                                                std::vector<VWAPStat>& stats)
// {
//     // Extract source IP to check if it is the right one
//     uint32_t src_ip = breadU32(udpPayload + 26);

//     if (src_ip == src_ip1) {
//         isUpd = true;
//     } else if (src_ip == src_ip2) {
//         isSnap = true;
//     } else {
//         output_queue.write0();
//         return;  // Not the right source IP
//     }

//     // Extract the payload length at 38-39 bytes
//     uint16_t payload_len = breadU16(udpPayload + 38);
//     payload_len -= 8;  // Subtract 8 bytes (header length)

//     const uint8_t* payload = &udpPayload[42];

//     // Parse the application messages
//     protocolParser->parseApplicationMessages(payload, payload_len, stats, isSnap);

//     if (stats.empty()) {
//         output_queue.write0();
//         return;  // No valid data to process
//     }

//     output_queue.write(stats);
// }


// void SharedMemoryFrameParser::applyUpdatesToOrderBook(const std::vector<SnapshotMessage>& snapshots,
//                                                       const std::vector<IncrementalMessage>& updates,
//                                                       int64_t frameNo)
// {
//     // Apply each parsed snapshot to the order book
//     for(const auto& snapshot : snapshots)
//     {
//         for (const auto& instr_snap : snapshot.instruments) {    
//             // obManager.setCurrentFrameNo(frameNo);
//             obManager.applySnapshot(instr_snap);
//         }
//     }

//     if(isSnap) {
//         output_queue.write0();
//         return;
//     }

//     std::vector<VWAPStat> stats;

//     for(const auto& update : updates)
//     {
//         for (const auto& instr : update.instrument_updates) {
//             // obManager.setCurrentFrameNo(frameNo);
//             obManager.applyIncrementalUpdate(instr);
            

//             uint32_t num, den;
//             if (obManager.computeVWAP(instr.instrument_id, num, den)) { // Skip if both sides are not populated or volume is 0 (invalid book)

//                 // auto it = lastVWAP.find(instr.instrument_id);
//                 // if (it != lastVWAP.end() &&
//                 //     it->second.first == num &&
//                 //     it->second.second == den) {

//                 //     continue; // VWAP hasn't changed
//                 // }

//                 // lastVWAP[instr.instrument_id] = {num, den};

//                 stats.push_back({instr.instrument_id, num, den});
//             }
//         }
//     }

//     if (stats.empty()) {
//         output_queue.write0(); // corrupt/irelevant frame
//         return;
//     }

//     output_queue.write(stats);
    
// }