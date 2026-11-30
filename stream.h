#ifndef _SBE_APP_STREAM_H_
#define _SBE_APP_STREAM_H_

// Decodes Binance Spot SBE market data stream events (schema `stream_1_0.xml`, schema ID 1).
// Used by `sbe-sample-app --stream`.
//
// Input (STDIN): a sequence of frames, each one being a WebSocket binary message prefixed with its
// length as a 4-byte little-endian unsigned integer. This is the format produced by
// `tools/websocket_stream.py`.
//
// Output (STDOUT): one JSON object per decoded event (JSON Lines).

#include <cstdint>
#include <cstdio>
#include <exception>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "spot_stream/BestBidAskStreamEvent.h"
#include "spot_stream/BoolEnum.h"
#include "spot_stream/DepthDiffStreamEvent.h"
#include "spot_stream/DepthSnapshotStreamEvent.h"
#include "spot_stream/MessageHeader.h"
#include "spot_stream/TradesStreamEvent.h"
#include "stream_events.h"

// Everything lives in its own namespace: the `spot_stream` decoders share class names (e.g.
// `MessageHeader`, `BoolEnum`) with the `spot_sbe` decoders used by the rest of the app.
namespace market_stream {

using spot_stream::BestBidAskStreamEvent;
using spot_stream::BoolEnum;
using spot_stream::DepthDiffStreamEvent;
using spot_stream::DepthSnapshotStreamEvent;
using spot_stream::MessageHeader;
using spot_stream::TradesStreamEvent;

template <typename T>
inline T message_from_header(const std::span<char> buffer, const MessageHeader& header) {
    return T{buffer.data(), MessageHeader::encodedLength(), buffer.size(), header.blockLength(),
             header.version()};
}

inline bool as_bool(const BoolEnum::Value bool_enum) {
    switch (bool_enum) {
        case BoolEnum::Value::False:
            return false;
        case BoolEnum::Value::True:
            return true;
        case BoolEnum::Value::NULL_VALUE:
            break;
    }
    throw std::runtime_error("Unexpected NULL_VALUE for boolEnum");
}

template <typename Group>
inline std::vector<PriceLevel> decode_levels(Group& group,
                                             const int8_t price_exponent,
                                             const int8_t qty_exponent) {
    std::vector<PriceLevel> levels;
    levels.reserve(group.count());
    group.forEach([&](auto& level) {
        const auto price = level.price();
        const auto qty = level.qty();
        levels.push_back(PriceLevel{Decimal{price, price_exponent}, Decimal{qty, qty_exponent}});
    });
    return levels;
}

inline TradesEvent decode_trades(const std::span<char> payload,
                                 const MessageHeader& message_header) {
    auto decoder = message_from_header<TradesStreamEvent>(payload, message_header);

    TradesEvent result;
    result.event_time = decoder.eventTime();
    result.transact_time = decoder.transactTime();
    const auto price_exponent = decoder.priceExponent();
    const auto qty_exponent = decoder.qtyExponent();

    auto& trades = decoder.trades();
    result.trades.reserve(trades.count());
    trades.forEach([&](auto& trade) {
        const auto id = trade.id();
        const auto price = trade.price();
        const auto qty = trade.qty();
        const auto is_buyer_maker = as_bool(trade.isBuyerMaker());
        const auto is_best_match = as_bool(trade.isBestMatch());
        result.trades.push_back(Trade{id, Decimal{price, price_exponent},
                                      Decimal{qty, qty_exponent}, is_buyer_maker, is_best_match});
    });

    result.symbol = decoder.getSymbolAsString();
    return result;
}

inline BestBidAskEvent decode_best_bid_ask(const std::span<char> payload,
                                           const MessageHeader& message_header) {
    auto decoder = message_from_header<BestBidAskStreamEvent>(payload, message_header);

    BestBidAskEvent result;
    result.event_time = decoder.eventTime();
    result.book_update_id = decoder.bookUpdateId();
    const auto price_exponent = decoder.priceExponent();
    const auto qty_exponent = decoder.qtyExponent();
    result.bid_price = Decimal{decoder.bidPrice(), price_exponent};
    result.bid_qty = Decimal{decoder.bidQty(), qty_exponent};
    result.ask_price = Decimal{decoder.askPrice(), price_exponent};
    result.ask_qty = Decimal{decoder.askQty(), qty_exponent};
    result.symbol = decoder.getSymbolAsString();
    return result;
}

inline DepthSnapshotEvent decode_depth_snapshot(const std::span<char> payload,
                                                const MessageHeader& message_header) {
    auto decoder = message_from_header<DepthSnapshotStreamEvent>(payload, message_header);

    DepthSnapshotEvent result;
    result.event_time = decoder.eventTime();
    result.book_update_id = decoder.bookUpdateId();
    const auto price_exponent = decoder.priceExponent();
    const auto qty_exponent = decoder.qtyExponent();
    result.bids = decode_levels(decoder.bids(), price_exponent, qty_exponent);
    result.asks = decode_levels(decoder.asks(), price_exponent, qty_exponent);
    result.symbol = decoder.getSymbolAsString();
    return result;
}

inline DepthDiffEvent decode_depth_diff(const std::span<char> payload,
                                        const MessageHeader& message_header) {
    auto decoder = message_from_header<DepthDiffStreamEvent>(payload, message_header);

    DepthDiffEvent result;
    result.event_time = decoder.eventTime();
    result.first_book_update_id = decoder.firstBookUpdateId();
    result.last_book_update_id = decoder.lastBookUpdateId();
    const auto price_exponent = decoder.priceExponent();
    const auto qty_exponent = decoder.qtyExponent();
    result.bids = decode_levels(decoder.bids(), price_exponent, qty_exponent);
    result.asks = decode_levels(decoder.asks(), price_exponent, qty_exponent);
    result.symbol = decoder.getSymbolAsString();
    return result;
}

inline bool decode_event(const std::span<char> payload) {
    if (payload.size() < MessageHeader::encodedLength()) {
        fprintf(stderr, "Frame too short (%zu bytes) for an SBE message header\n", payload.size());
        return false;
    }
    const MessageHeader message_header{payload.data(), payload.size()};

    const auto schema_id = message_header.schemaId();
    if (schema_id != TradesStreamEvent::sbeSchemaId()) {
        fprintf(stderr, "Unexpected schema ID %d\n", schema_id);
        return false;
    }
    const auto version = message_header.version();
    if (version != TradesStreamEvent::sbeSchemaVersion()) {
        fprintf(stderr, "Warning: Unexpected version %d\n", version);
    }

    const auto template_id = message_header.templateId();
    if (template_id == TradesStreamEvent::sbeTemplateId()) {
        print_json(decode_trades(payload, message_header));
    } else if (template_id == BestBidAskStreamEvent::sbeTemplateId()) {
        print_json(decode_best_bid_ask(payload, message_header));
    } else if (template_id == DepthSnapshotStreamEvent::sbeTemplateId()) {
        print_json(decode_depth_snapshot(payload, message_header));
    } else if (template_id == DepthDiffStreamEvent::sbeTemplateId()) {
        print_json(decode_depth_diff(payload, message_header));
    } else {
        fprintf(stderr, "Unexpected template ID %d\n", template_id);
        return false;
    }
    fflush(stdout);
    return true;
}

inline bool read_exact(char* data, const size_t size) {
    const auto bytes = fread(data, 1, size, stdin);
    if (bytes == size) {
        return true;
    }
    if (ferror(stdin)) {
        perror("fread");
        exit(1);
    }
    if (bytes != 0) {
        fprintf(stderr, "Unexpected EOF: truncated frame\n");
        exit(1);
    }
    return false;
}

inline int run() {
    std::vector<char> frame;
    int failures = 0;
    while (true) {
        unsigned char length_prefix[4];
        if (!read_exact(reinterpret_cast<char*>(length_prefix), sizeof(length_prefix))) {
            break;
        }
        const uint32_t length = uint32_t{length_prefix[0]} | (uint32_t{length_prefix[1]} << 8) |
                                (uint32_t{length_prefix[2]} << 16) |
                                (uint32_t{length_prefix[3]} << 24);
        frame.resize(length);
        if (length > 0 && !read_exact(frame.data(), length)) {
            fprintf(stderr, "Unexpected EOF: missing frame payload\n");
            return 1;
        }
        try {
            if (!decode_event(std::span<char>{frame})) {
                ++failures;
            }
        } catch (const std::exception& e) {
            // The generated decoders throw if a message is truncated or malformed.
            fprintf(stderr, "Failed to decode frame: %s\n", e.what());
            ++failures;
        }
    }
    return failures == 0 ? 0 : 1;
}

}

#endif
