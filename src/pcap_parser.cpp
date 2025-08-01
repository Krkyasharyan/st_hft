#include "pcap_parser.h"
#include "protocol_parser.h"
#include "utils.h"

#include <pcap.h>      // libpcap
#include <arpa/inet.h> // inet_ntoa, ntohs, etc.
#include <cstring>
#include <iostream>

// Typically 14 for Ethernet, but can vary. We'll keep it simple here:
static constexpr int ETHERNET_HEADER_LEN = 14;

// If we assume IPv4 with no IP options, IP header is 20 bytes; UDP header is 8 bytes.
static constexpr int IPV4_HEADER_MIN_LEN = 20;
static constexpr int UDP_HEADER_LEN      = 8;

namespace {

/**
 * @brief Extract UDP payload from an Ethernet+IP+UDP packet,
 *        returning source IP as a string, source port, and
 *        pointer+length for the payload.
 *
 * @return true if successfully extracted, false otherwise.
 */
bool extractUdpPayload(const u_char* packet, size_t packet_len,
                       std::string& srcIp, uint16_t& srcPort,
                       const uint8_t*& udpPayload, size_t& udpLen)
{
    if (packet_len < (size_t)(ETHERNET_HEADER_LEN + IPV4_HEADER_MIN_LEN + UDP_HEADER_LEN)) {
        return false;
    }

    // 1) Skip Ethernet header
    const u_char* ipHeader = packet + ETHERNET_HEADER_LEN;
    size_t ipTotalLen      = packet_len - ETHERNET_HEADER_LEN;

    // 2) Check IPv4
    uint8_t versionIHL = ipHeader[0];
    uint8_t version    = (versionIHL >> 4) & 0x0F;
    if (version != 4) {
        return false; // not IPv4
    }

    // IP Header length in 32-bit words
    uint8_t ihl       = (versionIHL & 0x0F);
    size_t ipHeaderLen = ihl * 4; // typically 20 bytes if no IP options
    if (ipTotalLen < ipHeaderLen + UDP_HEADER_LEN) {
        return false; // truncated
    }

    // Protocol field offset 9 in IPv4 header
    uint8_t protocol = ipHeader[9];
    if (protocol != 17) {
        return false; // not UDP
    }

    // 3) Source IP (offset 12 in IPv4 header)
    uint32_t src_ip_raw;
    memcpy(&src_ip_raw, ipHeader + 12, 4);
    in_addr src_addr;
    src_addr.s_addr = src_ip_raw;
    srcIp = inet_ntoa(src_addr);

    // 4) Next: UDP header
    const u_char* udpHeader = ipHeader + ipHeaderLen;
    size_t udpTotalLen      = ipTotalLen - ipHeaderLen;
    if (udpTotalLen < UDP_HEADER_LEN) {
        return false; // truncated
    }

    // Parse source port (first 2 bytes)
    uint16_t src_port_net;
    memcpy(&src_port_net, udpHeader, 2);
    srcPort = ntohs(src_port_net);

    // Parse total length from UDP header (bytes 4..6)
    uint16_t udpLenNet;
    memcpy(&udpLenNet, udpHeader + 4, 2);
    uint16_t udp_length = ntohs(udpLenNet);
    if (udp_length < UDP_HEADER_LEN) {
        return false; // malformed
    }

    // The UDP payload is what's after the 8-byte UDP header
    udpPayload = udpHeader + UDP_HEADER_LEN;
    udpLen     = udp_length - UDP_HEADER_LEN;

    // Check we aren't truncated
    if (udpLen > udpTotalLen - UDP_HEADER_LEN) {
        return false; // truncated
    }

    return true;
}

} // end anonymous namespace


namespace PcapParser
{

std::vector<ParsedMessage> parsePcapFile(
    const std::string &pcapFilePath,
    const std::string &ip1,
    const std::string &ip2)
{
    std::vector<ParsedMessage> result;

    char errbuf[PCAP_ERRBUF_SIZE] = {0};
    pcap_t* handle = pcap_open_offline(pcapFilePath.c_str(), errbuf);
    if (!handle) {
        std::cerr << "Failed to open pcap: " << errbuf << std::endl;
        return result;
    }

    pcap_pkthdr* header;
    const u_char* packetData;

    int64_t frameNo = 0;
    // Read packets in the order they appear
    while (true) {
        ++frameNo;
        int ret = pcap_next_ex(handle, &header, &packetData);
        if (ret == 0) {
            // Possibly live capture or timed out. For offline pcap, 0 can mean no more packets yet.
            continue;
        }
        if (ret == -1) {
            std::cerr << "Error reading packet: " << pcap_geterr(handle) << std::endl;
            break;
        }
        if (ret == -2) {
            // End of file
            break;
        }

        if (header->caplen < ETHERNET_HEADER_LEN) {
            continue; // too short
        }

        // Extract UDP payload5
        std::string srcIp;
        uint16_t srcPort;
        const uint8_t* udpPayload = nullptr;
        size_t udpLen = 0;

        if(frameNo == 1152)
            int a = 0;

        if (!extractUdpPayload(packetData, header->caplen,
                               srcIp, srcPort,
                               udpPayload, udpLen))
        {
            continue; // not a valid/truncated UDP packet
        }

        // Filter: skip if srcIp not in {ip1, ip2}
        if (srcIp != ip1 && srcIp != ip2) {
            continue;
        }

        // Now parse all sub-packets within this UDP payload by typeId
        SnapshotMessage snapshot;
        IncrementalMessage update;
        ProtocolParser::parseApplicationMessages(
            udpPayload, udpLen, snapshot, update, frameNo);

        if(!snapshot.instruments.empty())
        {
            ParsedMessage pm;
            pm.frameNo   = frameNo;
            pm.isSnapshot = true;
            pm.snapshot   = std::move(snapshot);
            result.push_back(std::move(pm));
            continue;
        }
        
        if(!update.instrument_updates.empty())
        {
            ParsedMessage pm;
            pm.frameNo   = frameNo;
            pm.isSnapshot = false;
            pm.update     = std::move(update);
            result.push_back(std::move(pm));
            continue;
        }


        ParsedMessage pm;
        pm.frameNo   = frameNo;
        pm.isSnapshot = true;
        pm.snapshot   = std::move(snapshot);
        result.push_back(std::move(pm));

    }

    pcap_close(handle);
    return result;
}

} // namespace PcapParser
