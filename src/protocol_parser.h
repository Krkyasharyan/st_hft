// protocol_parser.h
#ifndef PROTOCOL_PARSER_H
#define PROTOCOL_PARSER_H

#include <cstdint>
#include <cstddef>
#include <vector>
#include <unordered_set>
#include <set>
#include "types.h"
#include "meta_parser.h"
#include "smq.h"
#include "orderbook.h"


class ProtocolParser
{
    public:
    ProtocolParser() {}
    ProtocolParser(std::string& metaFile) {
        // Read the meta file to get the list of instrument ids we are tracking
        if (!parseMetaFile(metaFile, meta)) {
            // std::cerr << "Failed to parse meta file: " << metaFile << "\n";
            exit(1);
        }
    }

    /**
     * @brief Parse *all* application-layer sub-packets from a single UDP payload.
     * Each sub-packet starts with:
     *    uint8 dummy,
     *    uint8 typeId,
     *    uint16 length,
     *    [ type-specific extra header... ],
     *    [ fields... ]
     *
     * Results are appended into snapshots or updates, depending on typeId.
     */
    void parseApplicationMessages(
        const uint8_t* buf, const size_t& len,
        std::vector<VWAPStat>& stats,
        bool& isSnap
    );

    private:
    void parseSnapshotMessage(const uint8_t* msgData, const size_t& msgLen);
    void parseIncrementalMessage(const uint8_t* msgData, const size_t& msgLen, std::vector<VWAPStat>& stats);

    OrderBookManager obManager;


    //std::unordered_set<std::string> instruments;
    std::set<int32_t> instrument_ids;  // Set of instrument ids we are tracking

    public:
    MetaData meta;

};

#endif // PROTOCOL_PARSER_H
