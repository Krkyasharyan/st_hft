#ifndef TYPES_H
#define TYPES_H

#include <cstdint>
#include <string>
#include <vector>

/**
 * Book entry inside a snapshot field (field_id=0x0103).
 */
struct SnapshotBookEntry {
    int32_t instrument_id;
    int32_t volume;
    double price;
    char direction;       // '0' for bid, '1' for ask
};

/**
 * Data about a single instrument pulled from a snapshot.
 */
struct SnapshotInstrument {
    double tick_size;
    double reference_price;
    int32_t instrument_id = -1;
    int32_t change_no = -1;  // from field_id=0x0102, last 4 bytes
    // std::string instrument_name; 

    std::vector<SnapshotBookEntry> book_entries; 

    void clear() {
        book_entries.clear();
    }
};

/**
 * A complete snapshot message can contain multiple instruments
 * (as the protocol can embed multiple 0x0101/0x0102/0x0103 groups in one packet).
 */
struct SnapshotMessage {
    std::vector<SnapshotInstrument> instruments;
};

/**
 * Single update event in an incremental update (field_id=0x1001).
 */
struct UpdateEvent {
    int64_t price_level;
    int64_t price_offset;
    int64_t volume;

    char event_type;    // '1' = insert, '2' = update, '3' = delete
    char md_entry_type; // '0' = bid, '1' = ask
};

/**
 * Incremental updates come in groups for each instrument.
 */
struct InstrumentUpdate {
    uint32_t instrument_id;
    int32_t change_no;
    std::vector<UpdateEvent> events; 

    void clear() {
        events.clear();
    }
};

/**
 * An incremental update message can contain multiple instruments.
 */
struct IncrementalMessage {
    std::vector<InstrumentUpdate> instrument_updates;
};

/**
 * Packet header
 */
#pragma pack(push, 1)
struct PacketHeader {
    uint8_t  dummy;
    uint8_t  type_id;
    uint16_t msg_len;
};
#pragma pack(pop)


#endif // TYPES_H
