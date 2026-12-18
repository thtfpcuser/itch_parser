# itch_parser

C++17 library and CLI for parsing NASDAQ TotalView-ITCH 5.0 daily files and computing a running per-stock VWAP on trades.

This repository is published primarily to demonstrate AI-assisted software development. It is intended for **research, education, and testing**.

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

# Download a public sample day into itch_parser/testdata/ (auto-decompresses)
python itch_parser/scripts/download_itch_data.py --list
python itch_parser/scripts/download_itch_data.py --file S112825-v50.txt.gz
```

## Specs included

- `documents/NQTVITCHspecification.pdf` — TotalView-ITCH 5.0
- `documents/moldudp.pdf` — MoldUDP transport (reference; live feeds often use MoldUDP64)

Protocol documents remain the property of their respective owners (NASDAQ / Nasdaq, Inc.). This project does not claim ownership of those specifications.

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
