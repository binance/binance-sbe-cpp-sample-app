# C++ SBE Sample Application

This sample application is designed to decode responses from multiple endpoints, when using [Binance Spot API Simple Binary Encoding (SBE)](https://github.com/binance/binance-spot-api-docs/blob/master/faqs/sbe_faq.md):

- [`REST GET /api/v3/exchangeInfo`](#pipe-rest-exchangeinfo-sbe-response-into-sbe-sample-app)
- [`REST GET /api/v3/account`](#pipe-rest-account-sbe-response-into-sbe-sample-app)
- [`REST POST /api/v3/order`](#pipe-rest-new-order-sbe-response-into-sbe-sample-app)
- [`REST GET /api/v3/order`](#pipe-rest-query-order-info-sbe-response-into-sbe-sample-app)
- [`WebSocket exchangeInfo method`](#pipe-websocket-exchangeinfo-sbe-response-into-sbe-sample-app)
- [`SBE Market Data Streams`](#pipe-sbe-market-data-streams-into-sbe-sample-app): `<symbol>@trade`, `<symbol>@bestBidAsk`, `<symbol>@depth` and `<symbol>@depth20`

It decodes a payload from STDIN and prints it as JSON to STDOUT. With `--stream`, it decodes a continuous sequence of market data stream events instead, and prints one JSON object per event.
This sample application is currently supported on Linux and macOS.

## Getting Started

1. Clone the source code:

```shell
git clone git@github.com:binance/binance-sbe-cpp-sample-app.git
```

2. Navigate to the directory where the `main.cpp` file is located and use the following command to generate `sbe-sample-app`:

```shell
c++ -std=c++20 -Wextra -Wall -o sbe-sample-app ./main.cpp
```

## Usage

### Pipe REST ExchangeInfo SBE response into sbe-sample-app

The following command fetches the `exchangeInfo` SBE response from the REST API and has `sbe-sample-app` decode it and output it as JSON to STDOUT:

```shell
curl -X GET -H 'Accept: application/sbe' -H 'X-MBX-SBE: 3:5' \
    'https://api.binance.com/api/v3/exchangeInfo' \
    | ./sbe-sample-app
```

### Pipe REST Account SBE response into sbe-sample-app

The following commands fetch the `account` SBE response from the REST API and have `sbe-sample-app` decode it and output it as JSON to STDOUT:

#### HMAC keys

```shell
hmac_api_key="<your_api_key>"; \
    hmac_secret_key="<your_secret_key>"; \
    url_without_query="https://api.binance.com/api/v3/account"; \
    query="timestamp=$(date +%s000)"; \
    signature=$(echo -n "${query}" | openssl dgst -sha256 -hmac "${hmac_secret_key}"); \
    signature=${signature#*= }; \
    curl -X GET -H "X-MBX-APIKEY: ${hmac_api_key}" -H "Accept: application/sbe" -H "X-MBX-SBE: 3:5" \
    "${url_without_query}?${query}&signature=${signature}" \
    | ./sbe-sample-app
```

#### RSA keys

```shell
rsa_api_key="<your_api_key>"; \
    rsa_secret_path="<pem_file_path>"; \
    url_without_query="https://api.binance.com/api/v3/account"; \
    query="timestamp=$(date +%s000)"; \
    signature=$(echo -n "${query}" | openssl dgst -sha256 -sign "${rsa_secret_path}" | openssl enc -base64 -A); \
    signature=${signature#*= }; \
    curl -X GET -H "X-MBX-APIKEY: ${rsa_api_key}" -H "Accept: application/sbe" -H "X-MBX-SBE: 3:5" \
    "${url_without_query}?${query}&signature=${signature}" \
    | ./sbe-sample-app
```

#### ED25519 keys

```shell
ed25519_api_key="<your_api_key>"; \
    ed25519_secret_path="<pem_file_path>"; \
    url_without_query="https://api.binance.com/api/v3/account"; \
    query="timestamp=$(date +%s000)"; \
    echo -n "${query}" > to_be_signed.txt; \
    signature=$(openssl pkeyutl -sign -inkey "${ed25519_secret_path}" -rawin -in to_be_signed.txt | openssl enc -base64 -A); \
    signature=${signature#*= }; \
    curl -X GET -H "X-MBX-APIKEY: ${ed25519_api_key}" -H "Accept: application/sbe" -H "X-MBX-SBE: 3:5" \
    "${url_without_query}?${query}&signature=${signature}" \
    | ./sbe-sample-app
```

### Pipe REST New Order SBE response into sbe-sample-app

The following commands fetch the new `order` SBE response from the REST API when the `newOrderRespType` parameter is set to `RESULT` and have `sbe-sample-app` decode it and output it as JSON to STDOUT:

#### HMAC keys

```shell
hmac_api_key="<your_api_key>"; \
    hmac_secret_key="<your_secret_key>"; \
    url_without_query="https://api.binance.com/api/v3/order"; \
    query="symbol=BNBUSDT&side=BUY&type=LIMIT&timeInForce=GTC&quantity=1&price=250&newOrderRespType=RESULT&timestamp=$(date +%s000)"; \
    signature=$(echo -n "${query}" | openssl dgst -sha256 -hmac "${hmac_secret_key}"); \
    signature=${signature#*= }; \
    curl -X POST -H "X-MBX-APIKEY: ${hmac_api_key}" -H "Accept: application/sbe" -H "X-MBX-SBE: 3:5" \
    "${url_without_query}?${query}&signature=${signature}" \
    | ./sbe-sample-app
```

#### RSA keys

```shell
rsa_api_key="<your_api_key>"; \
    rsa_secret_path="<pem_file_path>"; \
    url_without_query="https://api.binance.com/api/v3/order"; \
    query="symbol=BNBUSDT&side=BUY&type=LIMIT&timeInForce=GTC&quantity=1&price=250&newOrderRespType=RESULT&timestamp=$(date +%s000)"; \
    signature=$(echo -n "${query}" | openssl dgst -sha256 -sign "${rsa_secret_path}" | openssl enc -base64 -A); \
    signature=${signature#*= }; \
    curl -X POST -H "X-MBX-APIKEY: ${rsa_api_key}" -H "Accept: application/sbe" -H "X-MBX-SBE: 3:5" \
    "${url_without_query}?${query}&signature=${signature}" \
    | ./sbe-sample-app
```

#### ED25519 keys

```shell
ed25519_api_key="<your_api_key>"; \
    ed25519_secret_path="<pem_file_path>"; \
    url_without_query="https://api.binance.com/api/v3/order"; \
    query="symbol=BNBUSDT&side=BUY&type=LIMIT&timeInForce=GTC&quantity=1&price=250&newOrderRespType=RESULT&timestamp=$(date +%s000)"; \
    echo -n "${query}" > to_be_signed.txt; \
    signature=$(openssl pkeyutl -sign -inkey "${ed25519_secret_path}" -rawin -in to_be_signed.txt | openssl enc -base64 -A); \
    signature=${signature#*= }; \
    curl -X POST -H "X-MBX-APIKEY: ${ed25519_api_key}" -H "Accept: application/sbe" -H "X-MBX-SBE: 3:5" \
    "${url_without_query}?${query}&signature=${signature}" \
    | ./sbe-sample-app
```

### Pipe REST Query Order info SBE response into sbe-sample-app

The following commands fetch the `order` info SBE response from the REST API and have `sbe-sample-app` decode it and output it as JSON to STDOUT:

#### HMAC keys

```shell
hmac_api_key="<your_api_key>"; \
    hmac_secret_key="<your_secret_key>"; \
    order_id="<your order ID>"; \
    url_without_query="https://api.binance.com/api/v3/order"; \
    query="symbol=BNBUSDT&orderId=${order_id}&timestamp=$(date +%s000)"; \
    signature=$(echo -n "${query}" | openssl dgst -sha256 -hmac "${hmac_secret_key}"); \
    signature=${signature#*= }; \
    curl -X GET -H "X-MBX-APIKEY: ${hmac_api_key}" -H "Accept: application/sbe" -H "X-MBX-SBE: 3:5" \
    "${url_without_query}?${query}&signature=${signature}" \
    | ./sbe-sample-app
```

#### RSA keys

```shell
rsa_api_key="<your_api_key>"; \
    rsa_secret_path="<pem_file_path>"; \
    order_id="<your order ID>"; \
    url_without_query="https://api.binance.com/api/v3/order"; \
    query="symbol=BNBUSDT&orderId=${order_id}&timestamp=$(date +%s000)"; \
    signature=$(echo -n "${query}" | openssl dgst -sha256 -sign "${rsa_secret_path}" | openssl enc -base64 -A); \
    signature=${signature#*= }; \
    curl -X GET -H "X-MBX-APIKEY: ${rsa_api_key}" -H "Accept: application/sbe" -H "X-MBX-SBE: 3:5" \
    "${url_without_query}?${query}&signature=${signature}" \
    | ./sbe-sample-app
```

#### ED25519 keys

```shell
ed25519_api_key="<your_api_key>"; \
    ed25519_secret_path="<pem_file_path>"; \
    order_id="<your order ID>"; \
    url_without_query="https://api.binance.com/api/v3/order"; \
    query="symbol=BNBUSDT&orderId=${order_id}&timestamp=$(date +%s000)"; \
    echo -n "${query}" > to_be_signed.txt; \
    signature=$(openssl pkeyutl -sign -inkey "${ed25519_secret_path}" -rawin -in to_be_signed.txt | openssl enc -base64 -A); \
    signature=${signature#*= }; \
    curl -X GET -H "X-MBX-APIKEY: ${ed25519_api_key}" -H "Accept: application/sbe" -H "X-MBX-SBE: 3:5" \
    "${url_without_query}?${query}&signature=${signature}" \
    | ./sbe-sample-app
```

### Pipe WebSocket ExchangeInfo SBE response into sbe-sample-app

The following command fetches the `exchangeInfo` SBE response from the WebSocket API and has `sbe-sample-app` decode it and output it as JSON to STDOUT:

```shell
echo '{"id":"93fb61ef-89f8-4d6e-b022-4f035a3fadad","method":"exchangeInfo","params":{"symbol":"BTCUSDT"}}' \
    | ./tools/websocket_send.py  'wss://ws-api.binance.com:443/ws-api/v3?responseFormat=sbe&sbeSchemaId=3&sbeSchemaVersion=5' \
    | ./sbe-sample-app
```

Note: To run `websocket_send.py`, your Python 3 environment should include the `websocket-client` package with the integrated `create_connection` function.

### Pipe SBE Market Data Streams into sbe-sample-app

The following command subscribes to the `btcusdt@trade` [SBE Market Data Stream](https://github.com/binance/binance-spot-api-docs/blob/master/sbe-market-data-streams.md) and has `sbe-sample-app --stream` decode each event and output it as JSON to STDOUT (one line per event):

```shell
export BINANCE_API_KEY="<your_ed25519_api_key>"
./tools/websocket_stream.py 'wss://stream-sbe.binance.com:9443/ws/btcusdt@trade' \
    | ./sbe-sample-app --stream
```

- An API key is required to connect. Only **Ed25519** keys are accepted, and no API key permissions are needed. Connecting without an API key fails during the WebSocket handshake.
- Replace `btcusdt@trade` with `<symbol>@bestBidAsk`, `<symbol>@depth` or `<symbol>@depth20` to receive `BestBidAskStreamEvent`, `DepthDiffStreamEvent` or `DepthSnapshotStreamEvent` events.
- To listen to several streams on one connection, use `/stream?streams=<streamName1>/<streamName2>`, e.g. `'wss://stream-sbe.binance.com:9443/stream?streams=btcusdt@trade/btcusdt@bestBidAsk'`.
- `websocket_stream.py` runs until interrupted (Ctrl+C) or until the server closes the connection. Use `--count <N>` to exit after `N` events.
- `websocket_stream.py` writes every binary WebSocket message to STDOUT prefixed with its length (4-byte little-endian unsigned integer), which is the format `sbe-sample-app --stream` expects. Text messages, e.g. [`serverShutdown`](https://github.com/binance/binance-spot-api-docs/blob/master/sbe-market-data-streams.md#server-shutdown) events, are printed to STDERR.
- All timestamps are in microseconds. Prices and quantities are printed as decimal strings, and order book levels as `[price, qty]` pairs.

Note: To run `websocket_stream.py`, your Python 3 environment should include the `websocket-client` package.

### Notes

- The code in the `main.cpp` file, along with the accompanying header files, is designed specifically for decoding the responses from the `exchangeInfo`, `account`, and `order` endpoints.
- The code in the `stream.h` and `stream_events.h` files decodes the SBE Market Data Streams events (`--stream`).
- There are additional decoder classes in the `spot_sbe` folder that can be useful for decoding SBE responses from other endpoints in the Binance Spot API.

### Testnet

To use the Spot Testnet API, you only need to replace:
- `api.binance.com` with `testnet.binance.vision` for the REST API
- `ws-api.binance.com` with `testnet.binance.vision` for the WebSocket API

### Code formatting

The C++ code in this repository was formatted by running:

```shell
clang-format-15 -i --style '{BasedOnStyle: chromium, IndentWidth: 4, ColumnLimit: 100}' *.h *.cpp
```

## Updates

### C++ decoders

The `spot_sbe` and `spot_stream` directories contain code generated by [simple-binary-encoding](https://github.com/real-logic/simple-binary-encoding), which you will likely want to reuse verbatim:

- `spot_sbe`: REST and WebSocket API responses, generated from [spot_prod_latest.xml](https://github.com/binance/binance-spot-api-docs/blob/master/sbe/schemas/spot_prod_latest.xml).
- `spot_stream`: SBE Market Data Streams events, generated from [stream_1_0.xml](https://github.com/binance/binance-spot-api-docs/blob/master/sbe/schemas/stream_1_0.xml).

However, if you would like to update them, please navigate to the root of this project and follow these steps:

1) Download the schema files:

```shell
curl -o spot_latest.xml https://raw.githubusercontent.com/binance/binance-spot-api-docs/master/sbe/schemas/$(curl -s https://raw.githubusercontent.com/binance/binance-spot-api-docs/master/sbe/schemas/spot_prod_latest.xml)
curl -o stream_1_0.xml https://raw.githubusercontent.com/binance/binance-spot-api-docs/master/sbe/schemas/stream_1_0.xml
```

**Note:** If you are using the Spot Testnet API, replace `spot_prod_latest.xml` with `spot_testnet_latest.xml` in the above `curl ` command.

2) Clone & build [simple-binary-encoding](https://github.com/real-logic/simple-binary-encoding):

```shell
git clone https://github.com/real-logic/simple-binary-encoding.git --branch 1.35.6 \
    && cd simple-binary-encoding \
    && ./gradlew \
    && cd ..
```

3) Run the SBE tool code generator built in the previous step:

```shell
java \
    -Dsbe.output.dir=. \
    -Dsbe.target.language=Cpp \
    -jar simple-binary-encoding/sbe-all/build/libs/sbe-all-1.35.6.jar \
    spot_latest.xml stream_1_0.xml
```
