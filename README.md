# Market Data Feed Handler

A low-latency C++23 market data feed handler for Binance spot, built around **SBE (Simple Binary Encoding)**, a binary encoding standard from the FIX Trading Community. It decodes Binance's order book snapshots and incremental updates, checks every update's sequence, and maintains an L2 limit order book, either from the live Binance feed or by replaying recorded data.

![make live: the BTCUSDT order book updating from the live Binance feed](docs/demo.gif)

## Results

Measured on an Intel Core i5-1135G7 laptop, replaying **1 hour of real BTCUSDT depth data** (307,151 messages, 3.2 million level updates) on top of a 5,000-level snapshot.

**Latency per message** (about 10 level updates each):

| Path | p50 | p90 | p99 | p99.9 |
|---|---|---|---|---|
| **Raw bytes to book**: decode, sequence check, book update | **85 ns** | **316 ns** | **1.36 µs** | **3.42 µs** |
| Book update only, **price ladder** | **65 ns** | **241 ns** | **1.04 µs** | **2.58 µs** |
| Book update only, `std::map` | 329 ns | 1.62 µs | 7.18 µs | 15.9 µs |
| Book update only, sorted `std::vector` | 343 ns | 1.93 µs | 7.44 µs | 15.6 µs |
| **Ladder vs `std::map`** | **5.1× faster** | **6.7× faster** | **6.9× faster** | **6.2× faster** |
| **Ladder vs sorted `std::vector`** | **5.3× faster** | **8.0× faster** | **7.1× faster** | **6.0× faster** |

The full path from raw bytes is still **3.9× faster at p50** than `std::map` doing only the book update.

**Throughput per level update:**

| Book side | Time per update | Updates per second | Ladder is |
|---|---|---|---|
| **Price ladder** | **9.8 ns** | **103 million** | |
| `std::map` | 71.2 ns | 14.1 million | **7.3× faster** |
| Sorted `std::vector` | 82.8 ns | 12.1 million | **8.5× faster** |

**Correctness:** the ladder and a `std::map` reference book agree on the best bid and ask after every one of the 307,151 messages (0 mismatches). 118 unit tests pass under AddressSanitizer and UndefinedBehaviorSanitizer.

**How it was measured:** benchmark pinned to one core with `taskset`, CPU governor set to `performance`, 5 repetitions (median shown), and a measured clock overhead of about 15 ns per timestamp. The book-only rows decode messages before timing starts; the raw-bytes row times `FeedHandler::onDepthUpdate` on the original message bytes, including the best bid and ask reads.

## Architecture

```
WebSocket (updates) ─┐
                     ├─ raw bytes ─► FeedHandler ─► BookEvent ─► BookSink ─► Orderbook ─► top 10 levels (terminal)
REST (snapshot) ─────┘               │
      ▲                              ├─ SbeDecoder      bytes → views over the buffer, no copies
      │                              └─ SequenceRules   Apply / Drop / Gap
      └──── on Gap: fetch a new snapshot, apply the same update again
```

| Part | Job |
|---|---|
| `binance::SbeDecoder` | Decodes snapshots and updates into zero-copy views. Checks every size before reading. |
| `binance::SequenceRules` | Decides whether each update is next in line (`Apply`), already in the book (`Drop`), or follows missed data (`Gap`). |
| `binance::FeedHandler` | Connects the two, and turns each message into `BookEvent`s: `SetLevel`, `SnapshotEnd` or `Reset`. |
| `orderbook::l2::BookSink` | Applies `BookEvent`s to the `Orderbook`. |
| `orderbook::l2::Orderbook` | Bid and ask sides, each a price ladder. |
| `src/live_book.cpp` | The live program: connects the WebSocket and REST, recovers from gaps, and redraws the top 10 asks and bids. |

The feed handler knows nothing about the order book: it only sends events to a sink. Tests use a sink that records events, the real program uses `BookSink`, and a ring buffer can be added later without changing the handler.

## Design decisions

**Price ladder instead of a tree.** Each side is a flat array with one slot per price tick, so finding a price is one subtraction and one division, with no allocation and no pointer chasing. The cost is memory: covering $0 to about $1.34M in $0.01 ticks takes 2^27 slots, or 1 GB per side.

**Zero-copy decoding.** The decoder returns views that point into the receive buffer. Levels are read with `memcpy`, so nothing depends on alignment. Errors are returned as `std::expected`, never thrown.

**Fixed-point prices.** Prices and quantities stay as `int64` mantissas with Binance's exponent (-8), so there's no floating-point rounding. An update whose exponent differs from the snapshot's is rejected.

**Gap recovery.** On a gap, the handler sends `Reset` and returns `Gap`; the live program fetches a new snapshot and passes the same update in again. If that update still gaps, it stops instead of fetching snapshots in a loop. The stream stays connected while the snapshot is fetched, so new updates wait in the kernel's receive buffer, sized to 4 MB (minutes of updates at Binance's rate). A broken update also sends `Reset`, so the book is never left looking valid while it's missing data.

**Templates instead of virtual calls.** The sink type is known at compile time, so `FeedHandler<Sink>` lets the compiler inline every `push`. A C++20 concept, `BookEventSink`, states what a sink must provide.

## Build and test

Requires GCC 14, CMake 3.28+, Ninja, Boost 1.83+ and OpenSSL (`sudo apt install libboost-dev libssl-dev`). GoogleTest and Google Benchmark are downloaded by CMake.

```bash
export CC=gcc-14 CXX=g++-14
make test                      # debug build, all unit tests
make test FILTER=FeedHandler   # only tests matching a regex
make asan                      # tests under AddressSanitizer and UBSan
```

## Live order book

Needs a Binance Ed25519 API key in `.env` as `BINANCE_API_KEY` (Binance's SBE stream requires one).

```bash
make live
```

It connects to the SBE depth stream over a TLS WebSocket, loads a 5,000-level REST snapshot, and redraws the top 10 asks and bids (price, quantity) in place after every applied update:

```
    PRICE    QTY
ASK 45384.45 3.20960
ASK 45384.44 1.45240
ASK 45384.43 0.00012
ASK 45384.01 0.00012
ASK 45384.00 0.00014
ASK 45383.96 0.01468
ASK 45383.95 0.00012
ASK 45383.17 0.00023
ASK 45382.88 0.00262
ASK 45382.87 0.23511
  ---spread 0.01---
BID 45382.86 1.34790
BID 45382.85 0.00072
BID 45382.75 0.00013
BID 45382.74 0.00019
BID 45382.61 0.00030
BID 45382.50 0.04170
BID 45382.48 0.00013
BID 45382.32 0.00023
BID 45382.10 0.00012
BID 45382.02 0.00013
```

## Benchmarks

The benchmarks replay a capture file, which isn't included in the repo.

**1. Record a capture** (needs Node 22 and a Binance Ed25519 API key in `.env` as `BINANCE_API_KEY`). It saves the stream and a depth snapshot taken right after it starts:

```bash
node scripts/capture_sbe.mjs --symbol btcusdt --duration 3600
# captures/btcusdt-depth-<time>.txt and captures/btcusdt-depth-<time>.snapshot.bin
```

**2. Run the benchmarks** on an otherwise idle machine:

```bash
echo performance | sudo tee /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor
CAPTURE_BENCH_PATH=captures/<file>.txt \
CAPTURE_BENCH_SNAPSHOT_PATH=captures/<file>.snapshot.bin \
taskset -c 2 make bench
CAPTURE_BENCH_PATH=captures/<file>.txt make diff   # ladder vs std::map, best bid and ask after every message
make clock                                          # cost of reading the clock
```

## Project layout

```
include/binance/            SBE decoder, sequencing, feed handler
include/orderbook/          shared types and BookEvent
include/orderbook/l2/       order book, book sides, BookSink
tests/                      unit tests (GoogleTest)
bench/                      benchmarks, differential test, clock probe
src/                        live order book program
scripts/                    capture script
```

## Roadmap

- [x] SBE decoder for depth updates and snapshots
- [x] Sequencing and gap detection
- [x] L2 order book with a price ladder
- [x] Feed handler and `BookSink`
- [x] Bytes-to-book latency benchmark
- [x] Live WebSocket and REST connection, with gap recovery
- [ ] Automatic reconnect when the connection drops
- [ ] Asynchronous logger on a lock-free SPSC ring buffer

## Limitations

- One symbol per process.
- The live program stops if the connection drops; reconnecting is on the roadmap.
- The ladder needs 2 GB per book and a fixed price range; prices outside it are ignored.
- Linux only, tested with GCC 14.
