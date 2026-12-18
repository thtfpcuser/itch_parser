# itch_parser

C++17 library and CLI for NASDAQ TotalView-ITCH 5.0 tick files.

This repository is published primarily to demonstrate AI-assisted software development. It is intended for **research, education, and testing**.

## Problem Description

Write an efficient program that parses trades from a NASDAQ ITCH 5.0 tick data file and, on each trade, displays a running volume-weighted average price (VWAP) for each stock.

## Data

Raw TotalView-ITCH 5.0 sample / historical day files are published by Nasdaq on the public EMI HTTP directory (the older anonymous FTP URL is obsolete):

- Browse / download: [https://emi.nasdaq.com/ITCH/Nasdaq%20ITCH/](https://emi.nasdaq.com/ITCH/Nasdaq%20ITCH/)

Files are typically multi-gigabyte `.gz` archives (for example `SMMDDYY-v50.txt.gz` or `MMDDYYYY.NASDAQ_ITCH50.gz`).

**How to obtain data for this project**

1. List available remote files:
   ```bash
   python itch_parser/scripts/download_itch_data.py --list
   ```
2. Download a chosen day into `itch_parser/testdata/` (auto-decompresses for the parser):
   ```bash
   python itch_parser/scripts/download_itch_data.py --file S112825-v50.txt.gz
   # or the smallest available sample:
   python itch_parser/scripts/download_itch_data.py --smallest
   ```
3. Run the CLI on the decompressed file under `itch_parser/testdata/`.

A tiny synthetic fixture is also included at `itch_parser/testdata/sample_trades.bin` for smoke tests without a full day download.

## Specification

ITCH 5.0 message layouts and MoldUDP framing are defined by Nasdaq protocol documents.

**How to obtain the specifications**

1. **Bundled copies** (for offline reference in this repository):
   - [`documents/NQTVITCHspecification.pdf`](documents/NQTVITCHspecification.pdf) — NASDAQ TotalView-ITCH 5.0
   - [`documents/moldudp.pdf`](documents/moldudp.pdf) — MoldUDP (lower-level transport that can carry ITCH messages; live feeds often use MoldUDP64)

2. **Official / canonical sources** (check Nasdaq Trader for the latest revisions):
   - ITCH 5.0: [https://www.nasdaqtrader.com/content/technicalsupport/specifications/dataproducts/NQTVITCHspecification.pdf](https://www.nasdaqtrader.com/content/technicalsupport/specifications/dataproducts/NQTVITCHspecification.pdf)
   - MoldUDP: [https://www.nasdaqtrader.com/content/technicalsupport/specifications/dataproducts/moldudp.pdf](https://www.nasdaqtrader.com/content/technicalsupport/specifications/dataproducts/moldudp.pdf)

Protocol documents remain the property of their respective owners (NASDAQ / Nasdaq, Inc.). This project does not claim ownership of those specifications.

## Intended use

You may use this software to:

- study ITCH 5.0 message layouts
- run local experiments and tests
- evaluate parsing / VWAP logic on sample or historical feeds

## Not for production trading

This software is **not** designed, tested, or warranted for production trading systems, market-making, risk management, regulatory reporting, or any other commercial deployment where incorrect results could cause financial loss.

## Disclaimer of warranty and limitation of liability

THE SOFTWARE IS PROVIDED **AS IS**, WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, AND NON-INFRINGEMENT.

IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES, OR OTHER LIABILITY, WHETHER IN CONTRACT, TORT, OR OTHERWISE, ARISING FROM, OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

Without limiting the foregoing, the authors and copyright holders are **not responsible for any economic loss, trading loss, lost profits, business interruption, or other commercial damages or losses** resulting from faults, bugs, incorrect VWAP or parse results, incomplete data handling, misuse, or any commercial use of this software.

You are solely responsible for validating outputs before relying on them.

## License

Licensed under the [Apache License, Version 2.0](LICENSE). See `LICENSE` for the full terms. Apache 2.0 Section 7 (Disclaimer of Warranty) and Section 8 (Limitation of Liability) apply.

Copyright 2026 thtfpcuser

## Build

```bash
cmake -S itch_parser -B itch_parser/build -G "Visual Studio 17 2022" -A x64
cmake --build itch_parser/build --config Release
```

## Usage

```bash
# Running VWAP on each trade
itch_parser/build/Release/itch_parser.exe path/to/itch_file

# Message dump
itch_parser/build/Release/itch_parser.exe --dump path/to/itch_file
```

## Layout

```
documents/             Protocol specification PDFs
itch_parser/           CMake project (static library + CLI)
  include/             Public headers
  src/                 Library sources
  apps/                CLI entry point
  scripts/             Sample data download helper
  testdata/            Local fixtures / downloaded samples (large files gitignored)
```
