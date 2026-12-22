#!/usr/bin/env python3
"""Chunked HTTPS uploader for videos.johanbaskovec.fr.

Reads the bearer token from the VIDEOS_UPLOAD_TOKEN environment variable and
uploads files in chunks (default 20 MiB, safely under Cloudflare's 100 MiB
request limit) with end-to-end SHA-256 verification.

Usage:
    python3 scripts/upload_to_vps.py <local_file> <remote_relpath>
    python3 scripts/upload_to_vps.py --list
    python3 scripts/upload_to_vps.py --delete <remote_relpath>
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import sys
import urllib.error
import urllib.request
from pathlib import Path

DEFAULT_BASE_URL = "https://videos.johanbaskovec.fr"
DEFAULT_CHUNK_SIZE = 20 * 1024 * 1024  # 20 MiB (< Cloudflare 100 MiB cap)


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        while True:
            buf = f.read(1024 * 1024)
            if not buf:
                break
            h.update(buf)
    return h.hexdigest()


def api_request(
    base_url: str,
    token: str,
    method: str,
    endpoint: str,
    data: bytes | None = None,
    headers: dict[str, str] | None = None,
    timeout: int = 300,
) -> dict[str, object]:
    url = f"{base_url.rstrip('/')}{endpoint}"
    req_headers = {
        "Authorization": f"Bearer {token}",
        "User-Agent": "videos-upload-client/1.0",
    }
    if headers:
        req_headers.update(headers)
    if data is not None:
        req_headers["Content-Length"] = str(len(data))
    elif method in ("POST", "PUT", "PATCH"):
        req_headers["Content-Length"] = "0"

    req = urllib.request.Request(url, data=data, headers=req_headers, method=method)
    try:
        with urllib.request.urlopen(req, timeout=timeout) as resp:
            return json.loads(resp.read().decode("utf-8"))
    except urllib.error.HTTPError as exc:
        body = exc.read().decode("utf-8", errors="replace").strip()
        raise SystemExit(f"HTTP {exc.code} on {method} {endpoint}: {body}") from exc


def upload_file(base_url: str, token: str, local_path: Path, remote_path: str, chunk_size: int) -> dict[str, object]:
    if not local_path.is_file():
        raise SystemExit(f"Local file not found: {local_path}")
    size = local_path.stat().st_size
    if size <= 0:
        raise SystemExit(f"File is empty: {local_path}")

    print(f"Hashing {local_path.name} ({size / (1024 * 1024):.2f} MiB)...", flush=True)
    digest = sha256_file(local_path)

    sess = api_request(
        base_url,
        token,
        "POST",
        "/upload/sessions",
        data=json.dumps({"path": remote_path, "size": size, "sha256": digest}).encode("utf-8"),
        headers={"Content-Type": "application/json"},
    )
    sid = str(sess["id"])
    server_chunk_max = int(sess.get("chunk_max", chunk_size))
    step = min(chunk_size, server_chunk_max)

    offset = 0
    with local_path.open("rb") as f:
        while offset < size:
            chunk = f.read(step)
            if not chunk:
                break
            res = api_request(
                base_url,
                token,
                "PATCH",
                f"/upload/sessions/{sid}",
                data=chunk,
                headers={
                    "Content-Type": "application/octet-stream",
                    "X-Upload-Offset": str(offset),
                },
            )
            offset = int(res["offset"])
            pct = 100.0 * offset / size
            print(
                f"  uploaded {offset / (1024 * 1024):.1f} / {size / (1024 * 1024):.1f} MiB ({pct:.1f}%)",
                flush=True,
            )

    done = api_request(base_url, token, "POST", f"/upload/sessions/{sid}/complete")
    print(f"Published: {done['url']} (sha256: {done['sha256']})", flush=True)
    return done


def main() -> int:
    parser = argparse.ArgumentParser(description="Upload videos to videos.johanbaskovec.fr")
    parser.add_argument("local_file", nargs="?", help="Local file to upload")
    parser.add_argument("remote_path", nargs="?", help="Destination path on server (e.g. how-electricity-works/video.mp4)")
    parser.add_argument("--base-url", default=os.environ.get("VIDEOS_BASE_URL", DEFAULT_BASE_URL))
    parser.add_argument("--chunk-mb", type=int, default=20, help="Chunk size in MiB (default: 20)")
    parser.add_argument("--list", action="store_true", help="List published files on the server")
    parser.add_argument("--delete", metavar="REMOTE_PATH", help="Delete a published file from the server")
    args = parser.parse_args()

    token = os.environ.get("VIDEOS_UPLOAD_TOKEN", "").strip()
    if not token:
        raise SystemExit("VIDEOS_UPLOAD_TOKEN environment variable is not set")

    if args.list:
        res = api_request(args.base_url, token, "GET", "/upload/files")
        for item in res.get("files", []):
            mb = int(item["size"]) / (1024 * 1024)
            print(f"{mb:8.2f} MiB  {item['path']}  ->  {item['url']}")
        return 0

    if args.delete:
        res = api_request(args.base_url, token, "DELETE", f"/upload/{args.delete.lstrip('/')}")
        print(f"Deleted: {res['deleted']}")
        return 0

    if not args.local_file or not args.remote_path:
        parser.error("Provide <local_file> <remote_path>, or use --list / --delete")

    upload_file(args.base_url, token, Path(args.local_file), args.remote_path.lstrip("/"), args.chunk_mb * 1024 * 1024)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
