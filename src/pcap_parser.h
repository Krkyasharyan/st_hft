#ifndef PCAP_PARSER_H
#define PCAP_PARSER_H

#include <string>
#include <vector>
#include "types.h"

/**
 * A high-level struct to hold either a SnapshotMessage or an IncrementalMessage.
 * We set isSnapshot=true for snapshots, false for incremental updates.
 */
struct ParsedMessage {
    int frameNo;
    bool isSnapshot;
    SnapshotMessage snapshot;
    IncrementalMessage update;
};

/**
 * Namespace for reading pcap files and extracting relevant (snap/update) messages.
 */
namespace PcapParser
{
    /**
     * @brief Parse a pcap file, extracting only UDP packets from the two IP addresses
     * (specified in meta). Then decode application-layer messages. 
     * We rely on typeId=0x32 for snapshots, and typeId=0x01 for incremental updates.
     *
     * @param pcapFilePath   path to the .pcapng file
     * @param ip1            one IPv4 address (e.g. “192.168.2.100”)
     * @param ip2            the other IPv4 address
     * @return A vector of parsed messages (both snapshot & incremental),
     *         in the order they appeared in the pcap file.
     */
    std::vector<ParsedMessage> parsePcapFile(
        const std::string &pcapFilePath,
        const std::string &ip1,
        const std::string &ip2
    );
}

#endif // PCAP_PARSER_H
