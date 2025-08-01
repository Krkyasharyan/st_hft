#include "orderbook.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <functional>
// #define // LOG(x) std::cerr << "[// LOG] " << x << std::endl;
// #define // LOG(x)

// #include "// LOGger.h"

/**
 * Sort & truncate top 5 for one side (bids or asks).
 */

void OrderBookManager::sortAndTruncate(std::vector<Level>& levels, bool isBid)
{
    if (isBid) {
        // Sort descending by price
        std::sort(levels.begin(), levels.end(), [](const Level &a, const Level &b){
            return a.price_in_ticks > b.price_in_ticks;
        });
    } else {
        // Sort ascending
        std::sort(levels.begin(), levels.end(), [](const Level &a, const Level &b){
            return a.price_in_ticks < b.price_in_ticks;
        });
    }

    // >??? dunno if update can send zero volume
    // // Now remove zero-volume and keep top 5
    // levels.erase(std::remove_if(levels.begin(), levels.end(),
    //                             [](const Level& lvl) { return lvl.volume <= 0; }),
    //              levels.end());

    // Keep only top 5, by removing elements after the first 5
    if (levels.size() > 5) {
        levels.erase(levels.begin() + 5, levels.end());
    }
}


void OrderBookManager::applySnapshot(const SnapshotInstrument& snap)
{
    InstrumentOrderBook &book = books_[snap.instrument_id];

    // LOG("Applying snapshot for id=" << snap.instrument_id << ", change_no=" << snap.change_no);

    // 0) check if snapshot is new
    if (book.valid && snap.change_no <= book.current_change_no) {
        // LOG("Snapshot is outdated. Ignoring.");
        return;
    }

    // 1) Clear and rebuild from snapshot
    book.valid = true;
    // book.instrument_id     = snap.instrument_id;
    book.current_change_no = snap.change_no;
    book.reference_price   = snap.reference_price;
    book.tick_size         = snap.tick_size;
    book.clear();
    book.clearOldPendingUpdates();

    // 2) Populate snapshot levels
    for (auto &entry : snap.book_entries) {
        int64_t ticks = std::llround(entry.price / snap.tick_size);
        Level lvl{ ticks, (int64_t)entry.volume };
        if (entry.direction == '0') {
            book.bids.push_back(lvl);
        } else {
            book.asks.push_back(lvl);
        }
    }

    // 3) Sort & truncate
    sortAndTruncate(book.bids, true);
    sortAndTruncate(book.asks, false);

    // 4) Now apply any pending updates that are consecutive to snapshot.change_no
    if(!book.pendingUpdates.empty() && book.pendingUpdates.begin()->first == book.current_change_no + 1) [[unlikely]] {
        applyPendingUpdates(book);
    }
}

void OrderBookManager::applyPendingUpdates(InstrumentOrderBook &book) {
    int32_t nextChange = book.current_change_no + 1;
    auto it = book.pendingUpdates.find(nextChange);
    
    // // LOG("Applying pending updates starting at change_no=" << book.current_change_no + 1);


    while (it != book.pendingUpdates.end()) {
        
        // LOG("Applying pending update at change_no=" << nextChange << ", instrument_id=" << book.instrument_id);

        applyEvents(book, it->second);  // Apply events for this change
        book.current_change_no = nextChange;
        book.pendingUpdates.erase(it); // Erase applied update
        ++nextChange;
        it = book.pendingUpdates.find(nextChange); // Look for the next consecutive update
    }
}

bool OrderBookManager::applyIncrementalUpdate(const InstrumentUpdate &upd, uint32_t &vwapNumerator, uint32_t &vwapDenominator)
{
    InstrumentOrderBook &book = books_[upd.instrument_id];

    // // LOG("Incremental received: id=" << upd.instrument_id << ", change_no=" << upd.change_no << ", current=" << book.current_change_no << ", valid=" << book.valid);

    if (!book.valid) {
        // // LOG("Book not valid. Caching update at change_no=" << upd.change_no << ", instrument_id=" << upd.instrument_id);
        book.pendingUpdates[upd.change_no] = upd.events;
        return false;
    }

    if (upd.change_no == book.current_change_no + 1) {
        applyEvents(book, upd.events);
        book.current_change_no = upd.change_no;
        
        return computeVWAP(book, vwapNumerator, vwapDenominator);
    }
    else if (upd.change_no > book.current_change_no + 1) {
        // // LOG("Future update detected. Caching update at change_no=" << upd.change_no << ", instrument_id=" << upd.instrument_id << ", marking book invalid.");
        book.pendingUpdates[upd.change_no] = upd.events;
        book.valid = false;
        return false;
    }

    return false;
    
}


bool OrderBookManager::computeVWAP(InstrumentOrderBook& book, // TODO: transfer inside applyIncrementalUpdate
    uint32_t &vwapNumerator,
    uint32_t &vwapDenominator)
{
    //if (!book.valid || book.bids.empty() || book.asks.empty()) return false;

    uint64_t num64 = 0, den64 = 0;
    int blen = book.bids.size(), alen = book.asks.size();
    if(blen == alen) {
        int len = book.bids.size();
        for(int i = 0; i < len; ++i) {
            num64 += book.bids[i].price_in_ticks * book.bids[i].volume;
            den64 += book.bids[i].volume;

            num64 += book.asks[i].price_in_ticks * book.asks[i].volume;
            den64 += book.asks[i].volume;
        }
    } else {
        for (const auto& lvl : book.bids) {
            num64 += lvl.price_in_ticks * lvl.volume;
            den64 += lvl.volume;
        }
    
        for (const auto& lvl : book.asks) {
            num64 += lvl.price_in_ticks * lvl.volume;
            den64 += lvl.volume;
        }
    }

    vwapNumerator   = static_cast<uint32_t>(num64);
    vwapDenominator = static_cast<uint32_t>(den64);


    std::pair newVwap = {vwapNumerator, vwapDenominator};
    if(book.last_vwap == newVwap)
    {
        return false;
    }

    book.last_vwap = newVwap;
    return true;
}


void OrderBookManager::applyEvents(InstrumentOrderBook& book,
                                   const std::vector<UpdateEvent>& events)
{
    // For each event, do the insert/update/delete
    for (auto &evt : events) {
        bool isBid = (evt.md_entry_type == '0');
        auto &levels = isBid ? book.bids : book.asks;

        size_t idx = (size_t)evt.price_level - 1; // 1-based index
        int64_t base_ticks = std::llround(book.reference_price / book.tick_size);
        int64_t tick_price = base_ticks + evt.price_offset;


        if (evt.event_type == '1') {
            // Insert
            Level newLvl{ tick_price, evt.volume };
            if (idx >= levels.size()) {
                levels.push_back(newLvl);
            } else {
                levels.insert(levels.begin() + idx, newLvl);
            }
            
        }
        else if (evt.event_type == '2') {
            // Update existing
            if (idx < levels.size()) {
                levels[idx].price_in_ticks  = tick_price;
                levels[idx].volume = evt.volume;
            }
        }
        else if (evt.event_type == '3') {
            // Delete
            if (idx < levels.size()) {

                levels.erase(levels.begin() + idx);
            }
        }
    }

    // Sort & truncate after each update, if such exist
    if(!events.empty()) {
        sortAndTruncate(book.bids, true);
        sortAndTruncate(book.asks, false);
    }
}

