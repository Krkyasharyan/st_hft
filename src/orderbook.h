#ifndef ORDERBOOK_H
#define ORDERBOOK_H

#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>
#include <map>
#include "types.h"

struct Level {
    int64_t price_in_ticks; 
    int64_t volume;
};

/**
 * Holds the state of one instrument’s order book, plus a cache (pendingUpdates)
 * for out-of-order or early-arriving updates.
 */
struct InstrumentOrderBook {
    bool valid = false;                 // Do we have a valid snapshot baseline?
    int32_t current_change_no = -1;     // Last applied change_no
    double reference_price = 0.0;
    double tick_size = 1.0;
    // int32_t instrument_id = 0;
    std::pair<uint32_t, uint32_t> last_vwap = {0, 0};

    // Up to 5 levels for both bids & asks, after truncation
    std::vector<Level> bids; // descending
    std::vector<Level> asks; // ascending

    /**
     * We cache updates by their change_no. Once we have a valid snapshot
     * and the next consecutive change_no, we apply them in ascending order.
     */
    std::map<int32_t, std::vector<UpdateEvent>> pendingUpdates;

    void clear() {
        bids.clear();
        asks.clear();
        bids.reserve(5);
        asks.reserve(5);
        // clearOldPendingUpdates();
    }

    void clearOldPendingUpdates() {
        if(pendingUpdates.empty())
            return;
        if(pendingUpdates.rbegin()->first <= current_change_no) {
            pendingUpdates.clear();
            return;
        }
        // Clear old pending updates that are below the current change_no
        for (auto it = pendingUpdates.begin(); it != pendingUpdates.end();) {
            if (it->first <= current_change_no) {
                it = pendingUpdates.erase(it);
            } else {
                ++it;
            }
        }
    }
};

/**
 * Manages multiple instruments’ order books.
 */
class OrderBookManager {
public:
    /**
     * Called when a new snapshot arrives for a given instrument.
     * Rebuild the order book from the snapshot, set valid = true,
     * and apply any cached updates that fit consecutively.
     */
    void applySnapshot(const SnapshotInstrument& snap);

    /**
     * Called when an incremental update arrives for a single instrument.
     * If we have a valid snapshot, and this update is consecutive, apply it.
     * Otherwise, cache it for later until we can apply it in proper order.
     */
    bool applyIncrementalUpdate(const InstrumentUpdate& upd, uint32_t &vwapNumerator, uint32_t &vwapDenominator);

    /**
     * Compute the top-5-level VWAP for an instrument, returning numerator
     * and denominator. Only returns true if book is valid and levels exist.
     */
    bool computeVWAP(InstrumentOrderBook& book, uint32_t &vwapNumerator, uint32_t &vwapDenominator);

    void setCurrentFrameNo(int no) { frameNo = no; }

private:
    // instrument_id -> InstrumentOrderBook
    std::unordered_map<int32_t, InstrumentOrderBook> books_;
    int frameNo = 0;

    /**
     * Actually apply a list of UpdateEvent objects to a single instrument's order book.
     * Sort & truncate to top 5 levels after each update.
     */
    void applyEvents(InstrumentOrderBook& book, const std::vector<UpdateEvent>& events);

    /**
     * Attempt to apply any pending updates for the instrument if they follow consecutively.
     * e.g. if current_change_no=10, and we have pending updates at 11, 12, 13, we apply them
     * in ascending order until a gap is found.
     */
    void applyPendingUpdates(InstrumentOrderBook &book);

    /**
     * Sort and remove zero-volume levels and keep only top 5.
     */
    void sortAndTruncate(std::vector<Level>& levels, bool isBid);

    int counter = 0;
    
};

#endif // ORDERBOOK_H
