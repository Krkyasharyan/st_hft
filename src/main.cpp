#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <fstream>
#include <set>
#include "smf_parser.h"
#include "pcap_parser.h"
#include "orderbook.h"
#include "meta_parser.h"

int main(int argc, char** argv)
{
    // Parse the arguments (shared memory paths, etc.)
    if (argc < 7) {
        std::cerr << "Usage: " << argv[0] << " <input_header> <input_buffer> <output_header> <output_buffer> <meta_file>\n";
        return 1;
    }

    std::string input_header = argv[1];
    std::string input_buffer = argv[2];
    std::string output_header = argv[3];
    std::string output_buffer = argv[4];
    uint32_t N = strtoull(argv[5], NULL, 0);
    std::string metaFile = argv[6];

    // print the names for debug
    // std::cerr << "Input header: " << input_header << "\n";
    // std::cerr << "Input buffer: " << input_buffer << "\n";
    // std::cerr << "Output header: " << output_header << "\n";
    // std::cerr << "Output buffer: " << output_buffer << "\n";
    // std::cerr << "Buffer size: " << N << "\n";
    // std::cerr << "Meta file: " << metaFile << "\n";

    // sleep(5);


    // Set up shared memory and the OrderBookManager
    SharedMemoryQueue input_queue(input_header, input_buffer, N, true);
    SharedMemoryQueue output_queue(output_header, output_buffer, N, false); 

    // Instantiate the frame parser and start processing frames
    SharedMemoryFrameParser frameParser(input_queue, output_queue, metaFile);
    frameParser.processFrames();

    return 0;
} 

// int main(int argc, char** argv)
// {
//     if (argc < 3) {
//         std::cerr << "Usage: " << argv[0] << " <pcap_file> <meta_file>\n";
//         return 1;
//     }

//     std::string pcapFile = argv[1];
//     std::string metaFile = argv[2];

//     // Parse meta file to get our two source IPs and the list of instruments to track.
//     MetaData meta;
//     if (!parseMetaFile(metaFile, meta)) {
//         std::cerr << "Failed to parse meta file.\n";
//         return 1;
//     }

//     std::cout << "Meta file info:\n  Source IPs: " << meta.ip1 << " and " << meta.ip2 << "\n";
//     std::cout << "  Tracking instruments:\n";
//     for (const auto &inst : meta.instruments) {
//         std::cout << "    " << inst << "\n";
//     }

//     // Parse the PCAP file using the two IP addresses from the meta file.
//     std::vector<ParsedMessage> messages = PcapParser::parsePcapFile(pcapFile, meta.ip1, meta.ip2);
//     std::cout << "Parsed " << messages.size() << " relevant messages.\n";

//     // Create an OrderBookManager.
//     OrderBookManager obManager;

//     // Map to hold last output VWAP for each instrument (keyed by instrument id).
//     std::unordered_map<int32_t, std::pair<uint32_t, uint32_t>> lastVWAP;

//     std::string filename = "vwaps.txt";
//     std::ofstream outfile(filename);

//     std::set<int32_t> instrument_ids;

//     // Process messages in chronological order.
//     for (auto &msg : messages) {
//         if (msg.isSnapshot) {
//             // Each snapshot can contain multiple instrument groups.
//             for (auto &instr : msg.snapshot.instruments) {
//                 // Only process instruments that are in our meta file.
//                 if (meta.instruments.find(instr.instrument_name) == meta.instruments.end())
//                     continue;
//                 // store the instrument id for later use
//                 instrument_ids.insert(instr.instrument_id);
//                 obManager.setCurrentFrameNo(msg.frameNo);
//                 obManager.applySnapshot(instr);
//             }
//         } else {
//             // Each incremental update message may have multiple instrument updates.
//             if(msg.update.instrument_updates.empty())
//                 continue;
            
//             std::string opening = "frameNo: " + std::to_string(msg.frameNo) + "; ";
//             std::string content = "";
//             bool changed = false;
//             for (auto &upd : msg.update.instrument_updates) {
//                 // Only process instruments that are in our meta file.
//                 if (instrument_ids.find(upd.instrument_id) == instrument_ids.end())
//                     continue;
                
//                 obManager.setCurrentFrameNo(msg.frameNo);
//                 obManager.applyIncrementalUpdate(upd);

//                 // Compute VWAP for the instrument after update.
//                 uint32_t num, den;
//                 if (obManager.computeVWAP(static_cast<int32_t>(upd.instrument_id), num, den)) {
//                     // Check if VWAP has changed compared to last output.
//                     changed = true;
//                     auto it = lastVWAP.find(upd.instrument_id);
//                     if (it != lastVWAP.end() &&
//                         it->second.first == num &&
//                         it->second.second == den) {
//                         changed = false;
//                     }
//                     if (changed) {
//                         lastVWAP[upd.instrument_id] = {num, den};
                        
//                         // std::cout << "Instrument " << upd.instrument_id
//                         //           << " updated. VWAP numerator=" << num
//                         //           << ", denominator=" << den << "\n";
//                         // write to an output file
                         
//                         // outfile << upd.instrument_id
//                         //         << ":"<< num << "/"
//                         //         << den;
//                         content += std::to_string(upd.instrument_id) + ":" + std::to_string(num) + "/" + std::to_string(den) + " ";
//                     }
//                 }
//             }
//             if(content != "") {
//                 // Write the content to the file
//                 outfile << opening << content << "\n";
//             }
//         }
//     }

//     std::cout << "Done processing PCAP data.\n";
//     return 0;
// }


