#pragma once
#include <vector>
#include <string>
#include "types.h"
#include "orderbook.h"

class Logger {
public:
    static void logFrame(int frameNo, const std::string& ip, size_t payload_len);
    static void logSnapshot(int frameNo, const SnapshotInstrument& instr);
    static void logIncrementalHeader(int frameNo, const InstrumentUpdate& upd, const int& currentChangeNo);
    static void logIncrementalEvents(int instrument_id, const std::vector<UpdateEvent>& events);
    static void logVWAPStat(int frameNo, int32_t instrument_id, uint32_t num, uint32_t den);
    static void logCachedUpdate(int frameNo, const InstrumentUpdate& upd);
    static void logInvalidUpdate(int frameNo, const InstrumentUpdate& upd);
    static void logPendingApplication(int frameNo, int32_t instrument_id, int64_t change_no);
};
