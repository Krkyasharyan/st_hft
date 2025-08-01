#include "logger.h"
#include <iostream>
#include <iomanip>

bool loggingOn = false;

void Logger::logFrame(int frameNo, const std::string& ip, size_t payload_len) {
    if(!loggingOn)
        return;
    std::cerr << "[Frame] #" << frameNo << " from " << ip
              << " | Payload size: " << payload_len << " bytes\n";
}

void Logger::logSnapshot(int frameNo, const SnapshotInstrument& instr) {
    if(!loggingOn)
        return;
    std::cerr << "[Snapshot] Frame: " << frameNo
              << " | Instr: " << instr.instrument_name
              << " | ID: " << instr.instrument_id
              << " | TickSize: " << instr.tick_size
              << " | RefPrice: " << instr.reference_price
              << " | ChangeNo: " << instr.change_no
              << " | Levels: " << instr.book_entries.size()
              << "\n";
    for (const auto& level : instr.book_entries) {
        std::cerr << "    -> Dir: " << level.direction
                  << " | Price: " << level.price
                  << " | Volume: " << level.volume << "\n";
    }
}

void Logger::logIncrementalHeader(int frameNo, const InstrumentUpdate& upd, const int& currentChangeNo) {
    if(!loggingOn)
        return;
    std::cerr << "[Incremental] Frame: " << frameNo
              << " | ID: " << upd.instrument_id
              << " | ChangeNo: " << upd.change_no
              << " | CurrentChangeNo: " << currentChangeNo
              << " | Events: " << upd.events.size() << "\n";
}

void Logger::logIncrementalEvents(int instrument_id, const std::vector<UpdateEvent>& events) {
    if(!loggingOn)
        return;
    for (const auto& evt : events) {
        std::cerr << "    [Event] Instr: " << instrument_id
                  << " | Type: " << evt.event_type
                  << " | Side: " << evt.md_entry_type
                  << " | PriceLvl: " << evt.price_level
                  << " | Offset: " << evt.price_offset
                  << " | Vol: " << evt.volume << "\n";
    }
}

void Logger::logVWAPStat(int frameNo, int32_t instrument_id, uint32_t num, uint32_t den) {
    if(!loggingOn)
        return;
    std::cerr << "[VWAP] Frame: " << frameNo
              << " | Instr: " << instrument_id
              << " | VWAP = " << num << " / " << den << "\n";
}

void Logger::logCachedUpdate(int frameNo, const InstrumentUpdate& upd) {
    if(!loggingOn)
        return;
    std::cerr << "[Cache] Frame: " << frameNo
              << " | Caching update for ID: " << upd.instrument_id
              << " | ChangeNo: " << upd.change_no << "\n";
}

void Logger::logInvalidUpdate(int frameNo, const InstrumentUpdate& upd) {
    if(!loggingOn)
        return;
    std::cerr << "[Invalid] Frame: " << frameNo
              << " | No snapshot for ID: " << upd.instrument_id
              << " | Stashing ChangeNo: " << upd.change_no << "\n";
}

void Logger::logPendingApplication(int frameNo, int32_t instrument_id, int64_t change_no) {
    if(!loggingOn)
        return;
    std::cerr << "[ApplyCache] Frame: " << frameNo
              << " | Applying cached update for ID: " << instrument_id
              << " | ChangeNo: " << change_no << "\n";
}
