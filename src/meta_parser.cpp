#include "meta_parser.h"
#include <fstream>
#include <sstream>
#include <iostream>

uint32_t ipToUint(const std::string& ip) {
    uint32_t result = 0;
    int byte1, byte2, byte3, byte4;
    std::sscanf(ip.c_str(), "%d.%d.%d.%d", &byte1, &byte2, &byte3, &byte4);
    result = (byte1 << 24) | (byte2 << 16) | (byte3 << 8) | byte4;
    return result;
}

bool parseMetaFile(const std::string& metaFilePath, MetaData &meta) {
    std::ifstream infile(metaFilePath);
    if (!infile) {
        std::cerr << "Failed to open meta file: " << metaFilePath << std::endl;
        return false;
    }
    
    std::string line;
    bool firstLine = true;
    while (std::getline(infile, line)) {
        if (line.empty())
            continue;
        
        if (firstLine) {
            std::istringstream iss(line);
            std::string ip1_str, ip2_str;
            if (!(iss >> ip1_str >> ip2_str)) {
                std::cerr << "Error: First line of meta file must contain two IP addresses." << std::endl;
                return false;
            }
            // Convert IPs to uint32_t
            meta.ip1 = ipToUint(ip1_str);
            meta.ip2 = ipToUint(ip2_str);
            firstLine = false;
        } else {
            // Each subsequent non-empty line is an instrument name.
            meta.instruments.insert(line);
            // printf("Instrument: %s\n", line.c_str());
        }
    }
    
    return true;
}