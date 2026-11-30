#ifndef _SBE_APP_STREAM_EVENTS_H_
#define _SBE_APP_STREAM_EVENTS_H_

// Decoded representations of the market data stream events defined in `stream_1_0.xml`
// (SBE schema ID 1), together with their JSON serialization.
//
// This header intentionally does not depend on the `spot_sbe` (REST/WebSocket API) decoders,
// so that it can be used alongside the `spot_stream` decoders without any name clashes.

#include <inttypes.h>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "decimal.h"

namespace market_stream {

struct PriceLevel {
    Decimal price;
    Decimal qty;
};

struct Trade {
    int64_t id;
    Decimal price;
    Decimal qty;
    bool is_buyer_maker;
    bool is_best_match;
};

struct TradesEvent {
    int64_t event_time;
    int64_t transact_time;
    std::vector<Trade> trades;
    std::string symbol;
};

struct BestBidAskEvent {
    int64_t event_time;
    int64_t book_update_id;
    Decimal bid_price;
    Decimal bid_qty;
    Decimal ask_price;
    Decimal ask_qty;
    std::string symbol;
};

struct DepthSnapshotEvent {
    int64_t event_time;
    int64_t book_update_id;
    std::vector<PriceLevel> bids;
    std::vector<PriceLevel> asks;
    std::string symbol;
};

struct DepthDiffEvent {
    int64_t event_time;
    int64_t first_book_update_id;
    int64_t last_book_update_id;
    std::vector<PriceLevel> bids;
    std::vector<PriceLevel> asks;
    std::string symbol;
};

inline void print_json_string(const std::string& value) {
    putchar('"');
    for (const unsigned char c : value) {
        switch (c) {
            case '"':
                fputs("\\\"", stdout);
                break;
            case '\\':
                fputs("\\\\", stdout);
                break;
            default:
                if (c < 0x20) {
                    printf("\\u%04x", c);
                } else {
                    putchar(c);
                }
        }
    }
    putchar('"');
}

inline void print_json_decimal(const Decimal& value) {
    printf("\"%s\"", to_string(value).c_str());
}

inline void print_json_levels(const char* const key, const std::vector<PriceLevel>& levels) {
    printf("\"%s\":[", key);
    for (size_t i = 0; i < levels.size(); ++i) {
        printf("%s[", i == 0 ? "" : ",");
        print_json_decimal(levels[i].price);
        putchar(',');
        print_json_decimal(levels[i].qty);
        putchar(']');
    }
    putchar(']');
}

inline void print_json_header(const char* const event, const int64_t event_time) {
    printf("{\"event\":\"%s\",\"eventTime\":%" PRIi64, event, event_time);
}

inline void print_json_symbol(const std::string& symbol) {
    fputs(",\"symbol\":", stdout);
    print_json_string(symbol);
}

inline void print_json(const TradesEvent& event) {
    print_json_header("TradesStreamEvent", event.event_time);
    printf(",\"transactTime\":%" PRIi64, event.transact_time);
    print_json_symbol(event.symbol);
    fputs(",\"trades\":[", stdout);
    for (size_t i = 0; i < event.trades.size(); ++i) {
        const auto& trade = event.trades[i];
        printf("%s{\"id\":%" PRIi64 ",\"price\":", i == 0 ? "" : ",", trade.id);
        print_json_decimal(trade.price);
        fputs(",\"qty\":", stdout);
        print_json_decimal(trade.qty);
        printf(",\"isBuyerMaker\":%s,\"isBestMatch\":%s}", trade.is_buyer_maker ? "true" : "false",
               trade.is_best_match ? "true" : "false");
    }
    puts("]}");
}

inline void print_json(const BestBidAskEvent& event) {
    print_json_header("BestBidAskStreamEvent", event.event_time);
    printf(",\"bookUpdateId\":%" PRIi64, event.book_update_id);
    print_json_symbol(event.symbol);
    fputs(",\"bidPrice\":", stdout);
    print_json_decimal(event.bid_price);
    fputs(",\"bidQty\":", stdout);
    print_json_decimal(event.bid_qty);
    fputs(",\"askPrice\":", stdout);
    print_json_decimal(event.ask_price);
    fputs(",\"askQty\":", stdout);
    print_json_decimal(event.ask_qty);
    puts("}");
}

inline void print_json(const DepthSnapshotEvent& event) {
    print_json_header("DepthSnapshotStreamEvent", event.event_time);
    printf(",\"bookUpdateId\":%" PRIi64, event.book_update_id);
    print_json_symbol(event.symbol);
    putchar(',');
    print_json_levels("bids", event.bids);
    putchar(',');
    print_json_levels("asks", event.asks);
    puts("}");
}

inline void print_json(const DepthDiffEvent& event) {
    print_json_header("DepthDiffStreamEvent", event.event_time);
    printf(",\"firstBookUpdateId\":%" PRIi64 ",\"lastBookUpdateId\":%" PRIi64,
           event.first_book_update_id, event.last_book_update_id);
    print_json_symbol(event.symbol);
    putchar(',');
    print_json_levels("bids", event.bids);
    putchar(',');
    print_json_levels("asks", event.asks);
    puts("}");
}

}

#endif
