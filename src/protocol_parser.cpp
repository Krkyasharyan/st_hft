#include "protocol_parser.h"
#include "utils.h"
#include <cstring>   // for memcpy
#include <iostream> 

// The summary fields (0x1002, 0x1011..0x1016) are not needed, we skip them.
// Field identifiers we care about.
constexpr uint16_t FIELD_INSTRUMENT_INFO   = 0x0101;
constexpr uint16_t FIELD_TRADE_INFO        = 0x0102;
constexpr uint16_t FIELD_ORDERBOOK         = 0x0103;

constexpr uint16_t FIELD_INSTRUMENT_HEADER = 0x0003;
constexpr uint16_t FIELD_BOOK_UPDATE       = 0x1001;
/**
 * @brief Parse the body of a snapshot message (typeid=0x32).
 * 
 * The first 4 bytes of that message body are part of a "message-specific header,"
 * which we skip (problem statement mentions snapshot has 4 extra header bytes).
 *
 * After skipping, we parse a sequence of fields, each with:
 *  - uint16 field_id
 *  - uint16 field_len
 *  - field_data[field_len bytes]
 */


void ProtocolParser::parseSnapshotMessage(const uint8_t* msgData, const size_t& msgLen)
{
    const uint8_t* ptr = msgData;
    size_t remain = msgLen;
    bool relevant = false;

    SnapshotInstrument instr;
    instr.book_entries.reserve(10);  // Reserve space for book entries

    // Use direct pointer manipulation for better performance
    while (remain >= 4) {
        const uint16_t field_id = *reinterpret_cast<const uint16_t*>(ptr);
        const uint16_t field_len = *reinterpret_cast<const uint16_t*>(ptr + 2);
        ptr += 4;
        remain -= 4;

        if (field_len > remain) {
            break;  // Handle error or truncation
        }

        const uint8_t* field_data = ptr;


        switch (field_id) {
            case FIELD_INSTRUMENT_INFO:
            {
                if(relevant)
                    obManager.applySnapshot(instr);


                relevant = false;
                instr.clear();

                if (field_len < (31 + 61 + 8 + 8 + 4)) {
                    ptr += field_len;
                    remain -= field_len;
                    continue;
                }

                // char nameBuf[32];
                char nameBuf[32];
                // std::memset(nameBuf, 0, sizeof(nameBuf));
                std::memcpy(nameBuf, field_data, 31);


                // if (meta.instruments.find(std::string(nameBuf)) == meta.instruments.end()) {
                //     ptr += field_len;
                //     remain -= field_len;
                //     continue;
                // }

                // instruments.insert(nameBuf);
                // relevant = true;

                // instr.instrument_name = nameBuf;
                const uint8_t* p = field_data + 31 + 61;
                instr.tick_size = *reinterpret_cast<const double*>(p);
                instr.reference_price = *reinterpret_cast<const double*>(p + sizeof(double));
                instr.instrument_id = *reinterpret_cast<const int32_t*>(p + 2 * sizeof(double));

                // if (relevant) {
                //     instrument_ids.insert(instr.instrument_id);
                // } else if (instrument_ids.find(instr.instrument_id) == instrument_ids.end()) {
                //     ptr += field_len;
                //     remain -= field_len;
                //     continue;
                // }

                /// aa:1 bb:2 cc:3 

                if(instrument_ids.find(instr.instrument_id) == instrument_ids.end()) {
                    if(instrument_ids.size() == meta.instruments.size()) {
                        ptr += field_len;
                        remain -= field_len;
                        continue;
                    }
                    if (meta.instruments.find(std::string(nameBuf)) == meta.instruments.end()) {
                        ptr += field_len;
                        remain -= field_len;
                        continue;
                    }
    
                    // instruments.insert(nameBuf);
                    instrument_ids.insert(instr.instrument_id);
                }

                // instr.change_no = 0;
                relevant = true;
                break;
            }
            case FIELD_TRADE_INFO:
            {
                if (relevant) {
                    // std::memcpy(&instr.change_no, field_data + field_len - 4, 4);
                    instr.change_no = *reinterpret_cast<const int32_t*>(field_data + field_len - 4);
                }
                break;
            }
            case FIELD_ORDERBOOK:
            {
                if (relevant) {
                    const uint8_t* p = field_data;
                    size_t fRemain = field_len;
                    while (fRemain >= 17) {
                        SnapshotBookEntry be;
                        be.instrument_id = *reinterpret_cast<const int32_t*>(p);
                        p += 4;
                        be.direction = static_cast<char>(*p);
                        p += 1;
                        be.price = *reinterpret_cast<const double*>(p);
                        p += sizeof(double);
                        be.volume = *reinterpret_cast<const int32_t*>(p);
                        p += sizeof(int32_t);
                        // p += 17;
                        fRemain -= 17;
                        instr.book_entries.push_back(be);
                    }
                }
                break;
            }
            default:
                break;
        }

        ptr += field_len;
        remain -= field_len;
    }

    if (relevant) {
        obManager.applySnapshot(instr); // Apply only after full instrument info
    }
}

/**
 * @brief Parse the body of an incremental update message (typeid=0x01).
 *
 * The first 20 bytes of that message body are an "extra header" (see problem statement).
 * Then we parse multiple fields (field_id=..., field_len=...).
 */
void ProtocolParser::parseIncrementalMessage(const uint8_t* msgData, const size_t& msgLen, std::vector<VWAPStat>& stats)
{
    const uint8_t* ptr = msgData;
    size_t remain = msgLen;
    bool relevant = false;
    InstrumentUpdate instrUpd;
    instrUpd.events.reserve(10);  
    uint32_t num, den;



    // We know that a single update has a header at the beginning, we can process this upfront
    while (remain >= 4) {
        uint16_t field_id  = *reinterpret_cast<const uint16_t*>(ptr);  
        uint16_t field_len = *reinterpret_cast<const uint16_t*>(ptr + 2);  
        ptr    += 4;
        remain -= 4;

        // if (field_len > remain) {
        //     return;  // Malformed or truncated field
        // }

        switch (field_id) {
            case FIELD_INSTRUMENT_HEADER:
                // Read instrument_id and change_no
                {
                    if(relevant)
                    {
                        if(obManager.applyIncrementalUpdate(instrUpd, num, den)) {
                            // Skip if both sides are not populated or volume is 0 (invalid book)
                            stats.push_back({instrUpd.instrument_id, num, den});
                        }
                    }
                    relevant = false;
                    num = den = 0;
                    instrUpd.clear();

                    const uint8_t* p = ptr;
                    size_t fsize = field_len;

                    instrUpd.instrument_id = decodeVint(p, fsize);                    

                    // Early exit if not a relevant instrument
                    if (instrument_ids.find(instrUpd.instrument_id) == instrument_ids.end()) {
                        ptr += field_len;  // Skip to the next field
                        remain -= field_len;
                        continue;
                    }

                    instrUpd.change_no = decodeVint(p, fsize);

                    relevant = true;
                }
                break;

            case FIELD_BOOK_UPDATE:
            {
                if (relevant) {
                    const uint8_t* p = ptr;
                    size_t fsize = field_len;

                    // Loop to process multiple events in a single field
                    while (fsize > 0) {
                        if (fsize < 2) {
                            break;  // Insufficient bytes for event_type + md_entry_type
                        }

                        UpdateEvent evt;
                        evt.event_type    = static_cast<char>(p[0]);
                        evt.md_entry_type = static_cast<char>(p[1]);
                        p     += 2;
                        fsize -= 2;

                        // Decode the 3 varints
                        evt.price_level  = decodeVint(p, fsize);
                        // if (!ok) [[unlikely]] break;
                        evt.price_offset = decodeVint(p, fsize);
                        // if (!ok) [[unlikely]] break;
                        evt.volume       = decodeVint(p, fsize);
                        // if (!ok) [[unlikely]] break;

                        instrUpd.events.push_back(evt);
                    }
                }
                break;
            }
            default:
                break;  // Ignore irrelevant fields
        }

        ptr += field_len;
        remain -= field_len;
    }

    if(relevant)
    {
        if(obManager.applyIncrementalUpdate(instrUpd, num, den)) {
            // Skip if both sides are not populated or volume is 0 (invalid book)
            stats.push_back({instrUpd.instrument_id, num, den});
        }
}
}

void ProtocolParser::parseApplicationMessages(
    const uint8_t* buf, const size_t& len,
    std::vector<VWAPStat>& stats,
    bool& isSnap)
{
    size_t offset = 0;

    PacketHeader header;


    while (offset + 4 <= len) {

        // A single UDP payload contains an "Application Layer packets,"
        // with the 4-byte header: [uint8 dummy][uint8 typeid][uint16 length].
        std::memcpy(&header, buf + offset, sizeof(PacketHeader));
        offset += 4;
        // Check we have enough bytes left for this message
        if (offset + header.msg_len > len) {
            // Not enough data to read this entire message -> stop
            return;
        }

        switch(header.type_id) {
            case 0x32: // Snapshot
                {
                    offset += 4; // rest of the header
                    parseSnapshotMessage(buf + offset, header.msg_len);
                }
                break;
            case 0x01: // Incremental
                {
                    offset += 20; // rest of the header
                    parseIncrementalMessage(buf + offset, header.msg_len, stats);
                    // for (const auto& instr : inc.instrument_updates) {
                    //     // obManager.setCurrentFrameNo(frameNo);
                    //     uint32_t num, den;
                    //     if(obManager.applyIncrementalUpdate(instr, num, den)) {
                    //         // Skip if both sides are not populated or volume is 0 (invalid book)
                    //         stats.push_back({instr.instrument_id, num, den});
                    //     }
                    // }
                }
                break;
            default:
                // Unknown type_id, skip this message
                // offset += header.msg_len;
                // continue;
                return;
        }

        // Move the offset forward by the length of the message we just parsed
        offset += header.msg_len;
    }
}