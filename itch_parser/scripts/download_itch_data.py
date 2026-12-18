#!/usr/bin/env python3
"""Download NASDAQ TotalView-ITCH sample data into itch_parser/testdata/.

Official public source (HTTPS; the old FTP URL is obsolete):
  https://emi.nasdaq.com/ITCH/Nasdaq%20ITCH/

Downloads are decompressed automatically into itch_parser/testdata/ so the
parser can read them directly (it does not understand .gz / .zip).

Examples:
  python download_itch_data.py --list
  python download_itch_data.py --smallest
  python download_itch_data.py --file S112825-v50.txt.gz
"""

from __future__ import annotations

import argparse
import gzip
import re
import shutil
import sys
import urllib.error
import urllib.parse
import urllib.request
import zipfile
from pathlib import Path

BASE_URL = "https://emi.nasdaq.com/ITCH/Nasdaq%20ITCH/"
USER_AGENT = "itch_parser-download/1.0 (+https://github.com/thtfpcuser/itch_parser)"
CHUNK = 1024 * 1024  # 1 MiB


def testdata_dir() -> Path:
    # scripts/ -> itch_parser/testdata/
    return Path(__file__).resolve().parent.parent / "testdata"


def remote_url(filename: str) -> str:
    return urllib.parse.urljoin(BASE_URL, urllib.parse.quote(filename))


def http_request(url: str, method: str = "GET", headers: dict | None = None):
    req = urllib.request.Request(url, method=method, headers={"User-Agent": USER_AGENT})
    if headers:
        for k, v in headers.items():
            req.add_header(k, v)
    return urllib.request.urlopen(req, timeout=120)


def list_remote_files() -> list[str]:
    with http_request(BASE_URL) as resp:
        html = resp.read().decode("utf-8", "replace")
    names = []
    for href in re.findall(r'href="([^"]+)"', html, flags=re.I):
        name = urllib.parse.unquote(href.rstrip("/").split("/")[-1])
        if name.lower().endswith((".gz", ".zip")) and not name.lower().endswith(".md5sum"):
            names.append(name)
    return sorted(set(names))


def content_length(filename: str) -> int | None:
    try:
        with http_request(remote_url(filename), method="HEAD") as resp:
            value = resp.headers.get("Content-Length")
            return int(value) if value is not None else None
    except Exception:
        return None


def format_bytes(n: int | None) -> str:
    if n is None:
        return "?"
    units = ["B", "KiB", "MiB", "GiB", "TiB"]
    x = float(n)
    for u in units:
        if x < 1024.0 or u == units[-1]:
            return f"{x:.1f} {u}" if u != "B" else f"{int(x)} {u}"
        x /= 1024.0
    return str(n)


def download_file(filename: str, dest: Path, force: bool = False) -> Path:
    dest.parent.mkdir(parents=True, exist_ok=True)
    out = dest / filename
    url = remote_url(filename)

    existing = out.stat().st_size if out.exists() else 0
    headers = {}
    if existing > 0 and not force:
        headers["Range"] = f"bytes={existing}-"
        print(f"Resuming {filename} from byte {existing} ...")
    elif out.exists() and force:
        out.unlink()
        existing = 0

    try:
        resp = http_request(url, headers=headers)
    except urllib.error.HTTPError as e:
        if e.code == 416 and existing > 0:
            print(f"Already complete: {out}")
            return out
        raise

    with resp:
        # 200 = full body (server ignored Range or fresh download)
        # 206 = partial content
        mode = "ab" if resp.status == 206 else "wb"
        if resp.status == 200 and existing > 0 and not force:
            print("Server returned full file; restarting download.")
            mode = "wb"
            existing = 0

        total_header = resp.headers.get("Content-Length")
        total = int(total_header) if total_header else None
        if resp.status == 206 and total is not None:
            total = existing + total

        print(f"Downloading {filename}")
        print(f"  URL : {url}")
        print(f"  To  : {out}")
        if total is not None:
            print(f"  Size: {format_bytes(total)}")

        written = existing if mode == "ab" else 0
        with open(out, mode) as f:
            while True:
                chunk = resp.read(CHUNK)
                if not chunk:
                    break
                f.write(chunk)
                written += len(chunk)
                if total:
                    pct = 100.0 * written / total
                    sys.stdout.write(f"\r  Progress: {format_bytes(written)} / {format_bytes(total)} ({pct:5.1f}%)")
                else:
                    sys.stdout.write(f"\r  Progress: {format_bytes(written)}")
                sys.stdout.flush()
        print()

    print(f"Saved {out} ({format_bytes(out.stat().st_size)})")
    return out


def decompress_gzip(path: Path) -> Path:
    if path.suffix.lower() != ".gz":
        raise SystemExit(f"Not a .gz file: {path}")
    # S112825-v50.txt.gz -> S112825-v50.txt (still binary ITCH payload)
    out = path.with_suffix("")
    print(f"Decompressing {path.name} -> {out.name} ...")
    with gzip.open(path, "rb") as src, open(out, "wb") as dst:
        shutil.copyfileobj(src, dst, length=CHUNK)
    print(f"Saved {out} ({format_bytes(out.stat().st_size)})")
    return out


def decompress_zip(path: Path) -> Path:
    if path.suffix.lower() != ".zip":
        raise SystemExit(f"Not a .zip file: {path}")
    print(f"Extracting {path.name} ...")
    with zipfile.ZipFile(path, "r") as zf:
        members = [m for m in zf.namelist() if not m.endswith("/")]
        if not members:
            raise SystemExit(f"Zip archive is empty: {path}")
        # Prefer a single top-level payload; otherwise extract all into testdata/.
        if len(members) == 1:
            member = members[0]
            out = path.parent / Path(member).name
            with zf.open(member) as src, open(out, "wb") as dst:
                shutil.copyfileobj(src, dst, length=CHUNK)
            print(f"Saved {out} ({format_bytes(out.stat().st_size)})")
            return out
        zf.extractall(path.parent)
        for member in members:
            print(f"  extracted {member}")
        return path.parent / Path(members[0]).name


def decompress_archive(path: Path, keep_archive: bool) -> Path:
    lower = path.name.lower()
    if lower.endswith(".gz"):
        out = decompress_gzip(path)
    elif lower.endswith(".zip"):
        out = decompress_zip(path)
    else:
        return path

    if not keep_archive:
        path.unlink()
        print(f"Removed archive {path.name}")
    return out


def pick_smallest(names: list[str]) -> tuple[str, int | None]:
    best_name = None
    best_size = None
    print("Probing remote sizes (HEAD) ...")
    for name in names:
        size = content_length(name)
        print(f"  {format_bytes(size):>10}  {name}")
        if size is None:
            continue
        if best_size is None or size < best_size:
            best_size = size
            best_name = name
    if best_name is None:
        raise SystemExit("Could not determine a download candidate.")
    return best_name, best_size


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Download NASDAQ ITCH sample data into itch_parser/testdata/"
    )
    parser.add_argument(
        "--list",
        action="store_true",
        help="List files available on emi.nasdaq.com",
    )
    parser.add_argument(
        "--file",
        metavar="NAME",
        help="Remote file name to download",
    )
    parser.add_argument(
        "--smallest",
        action="store_true",
        help="Download the smallest available .gz/.zip sample",
    )
    parser.add_argument(
        "--no-decompress",
        action="store_true",
        help="Keep the downloaded .gz/.zip as-is (default: auto-decompress for the parser)",
    )
    parser.add_argument(
        "--keep-archive",
        action="store_true",
        help="After decompressing, also keep the original .gz/.zip",
    )
    parser.add_argument(
        "--force",
        action="store_true",
        help="Redownload even if the local file already exists",
    )
    parser.add_argument(
        "--outdir",
        type=Path,
        default=None,
        help="Override output directory (default: itch_parser/testdata)",
    )
    args = parser.parse_args()

    outdir = args.outdir if args.outdir is not None else testdata_dir()

    if args.list or (not args.file and not args.smallest):
        names = list_remote_files()
        print(f"Source: {BASE_URL}")
        print(f"Files ({len(names)}):")
        for name in names:
            print(f"  {name}")
        if args.list and not args.file and not args.smallest:
            print("\nDownloads are auto-decompressed into:")
            print(f"  {outdir}")
            print("Use --file NAME or --smallest to download.")
            return 0
        if not args.file and not args.smallest:
            print("\nNo download requested. Pass --file NAME or --smallest.", file=sys.stderr)
            return 2

    names = list_remote_files()
    if args.smallest:
        filename, size = pick_smallest(names)
        print(f"Selected smallest: {filename} ({format_bytes(size)})")
    else:
        filename = args.file
        if filename not in names:
            print(f"File not found on server: {filename}", file=sys.stderr)
            print("Use --list to see available names.", file=sys.stderr)
            return 1

    path = download_file(filename, outdir, force=args.force)
    if not args.no_decompress:
        path = decompress_archive(path, keep_archive=args.keep_archive)

    print(f"\nDone. Data directory: {outdir}")
    print("Example parse:")
    print(f"  itch_parser.exe {path}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except KeyboardInterrupt:
        print("\nInterrupted.", file=sys.stderr)
        raise SystemExit(130)
    except Exception as exc:
        print(f"error: {exc}", file=sys.stderr)
        raise SystemExit(1)
