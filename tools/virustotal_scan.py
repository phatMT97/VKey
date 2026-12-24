#!/usr/bin/env python3
"""
VirusTotal Asset Scanner & GitHub Release Updater for VKey.

Scans release assets (archives, executables, dynamic libraries) with VirusTotal API v3,
formats a clean Markdown report table, and updates the GitHub Release description directly.

No external Python dependencies (pure standard library).
"""

from __future__ import annotations

import argparse
import datetime
import hashlib
import http.client
import json
import os
import re
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.request
import uuid
import zipfile
from typing import Any, Dict, List, Optional, Tuple

VT_API_BASE = "https://www.virustotal.com/api/v3"


def compute_sha256(filepath: str) -> str:
    """Compute lowercase SHA-256 hex digest of a file in chunks."""
    h = hashlib.sha256()
    with open(filepath, "rb") as f:
        while chunk := f.read(65536):
            h.update(chunk)
    return h.hexdigest().lower()


def create_multipart_body(filepath: str, field_name: str = "file") -> Tuple[bytes, str]:
    """Build multipart/form-data payload without external libraries."""
    boundary = f"----WebKitFormBoundary{uuid.uuid4().hex}"
    filename = os.path.basename(filepath)
    with open(filepath, "rb") as f:
        file_bytes = f.read()

    body = (
        f"--{boundary}\r\n"
        f'Content-Disposition: form-data; name="{field_name}"; filename="{filename}"\r\n'
        f"Content-Type: application/octet-stream\r\n\r\n"
    ).encode("utf-8") + file_bytes + f"\r\n--{boundary}--\r\n".encode("utf-8")

    content_type = f"multipart/form-data; boundary={boundary}"
    return body, content_type


class VirusTotalClient:
    def __init__(self, api_key: str, delay_between_calls: float = 15.5):
        self.api_key = api_key
        self.delay = delay_between_calls
        self.last_call_timestamp: float = 0.0

    def _wait_rate_limit(self) -> None:
        """Enforce spacing between API calls to stay within free-tier rate limits (4 req/min)."""
        now = time.time()
        elapsed = now - self.last_call_timestamp
        if elapsed < self.delay:
            wait_time = self.delay - elapsed
            print(f"  [RateLimit] Waiting {wait_time:.1f}s before next VirusTotal API request...")
            time.sleep(wait_time)
        self.last_call_timestamp = time.time()

    def request(
        self,
        endpoint: str,
        method: str = "GET",
        data: Optional[bytes] = None,
        content_type: str = "application/json",
        max_retries: int = 5,
    ) -> Optional[Dict[str, Any]]:
        """Make an authenticated API call with retries on rate limits (429) or transient server errors."""
        url = endpoint if endpoint.startswith("http") else f"{VT_API_BASE}/{endpoint.lstrip('/')}"
        headers = {
            "x-apikey": self.api_key,
            "Accept": "application/json",
            "User-Agent": "VKey-VirusTotal-CI/1.0",
        }
        if data is not None:
            headers["Content-Type"] = content_type

        for attempt in range(1, max_retries + 1):
            self._wait_rate_limit()
            req = urllib.request.Request(url, data=data, headers=headers, method=method)
            try:
                with urllib.request.urlopen(req, timeout=120) as resp:
                    resp_data = resp.read()
                    if not resp_data:
                        return None
                    return json.loads(resp_data.decode("utf-8"))
            except urllib.error.HTTPError as e:
                if e.code == 404:
                    # Item does not exist
                    return None
                if e.code == 429:
                    retry_wait = 30.0 * attempt
                    print(f"  [HTTP 429] Rate limit hit. Backing off for {retry_wait:.0f}s (attempt {attempt}/{max_retries})...")
                    time.sleep(retry_wait)
                    continue
                if e.code in (500, 502, 503, 504):
                    retry_wait = 15.0 * attempt
                    print(f"  [HTTP {e.code}] Server error. Retrying in {retry_wait:.0f}s (attempt {attempt}/{max_retries})...")
                    time.sleep(retry_wait)
                    continue
                # Other HTTP errors
                error_msg = e.read().decode("utf-8", errors="replace")
                print(f"  [HTTP Error {e.code}] {error_msg}", file=sys.stderr)
                raise
            except (OSError, http.client.HTTPException) as e:
                retry_wait = 15.0 * attempt
                print(f"  [Network Error] {e}. Retrying in {retry_wait:.0f}s (attempt {attempt}/{max_retries})...")
                time.sleep(retry_wait)
                continue

        raise RuntimeError(f"VirusTotal API request failed after {max_retries} retries: {url}")

    def get_file_report(self, sha256: str) -> Optional[Dict[str, Any]]:
        """Fetch report if file hash is already known to VirusTotal."""
        return self.request(f"files/{sha256}")

    def upload_file(self, filepath: str) -> str:
        """Upload file to VirusTotal and return analysis ID."""
        size = os.path.getsize(filepath)
        upload_url = "files"
        if size > 32 * 1024 * 1024:
            # Files larger than 32MB must request a special upload URL first
            meta = self.request("files/upload_url")
            if not meta or "data" not in meta:
                raise RuntimeError("Failed to obtain large-file upload URL from VirusTotal")
            upload_url = meta["data"]

        body, content_type = create_multipart_body(filepath)
        resp = self.request(upload_url, method="POST", data=body, content_type=content_type)
        if not resp or "data" not in resp or "id" not in resp["data"]:
            raise RuntimeError(f"Unexpected response when uploading {filepath}: {resp}")
        return resp["data"]["id"]

    def get_finished_analysis(self, analysis_id: str) -> Optional[Dict[str, Any]]:
        """Return the attributes of a finished analysis, or None while it is still queued."""
        res = self.request(f"analyses/{analysis_id}")
        attr = (res or {}).get("data", {}).get("attributes", {})
        return attr if attr.get("status") == "completed" else None


class ScanResult:
    def __init__(self, display_name: str, sha256: str):
        self.display_name = display_name
        self.sha256 = sha256
        self.malicious = 0
        self.suspicious = 0
        self.scan_time_utc: Optional[str] = None  # None: VirusTotal has not answered yet

    def set_stats(self, stats: Dict[str, int], engines: Dict[str, Dict[str, Any]], timestamp: int) -> None:
        self.malicious = stats.get("malicious", 0)
        self.suspicious = stats.get("suspicious", 0)
        self.scan_time_utc = datetime.datetime.fromtimestamp(timestamp, datetime.timezone.utc).strftime("%Y-%m-%d %H:%M:%S")
        print(f"  -> {self.display_name}: {self.malicious} malicious, {self.suspicious} suspicious ({self.scan_time_utc} UTC)")
        flagged = [f"{name} ({r.get('result')})" for name, r in sorted(engines.items())
                   if r.get("category") in ("malicious", "suspicious")]
        if flagged:
            # An annotation, so that whoever approves the release sees who flagged what.
            print(f"::notice title=VirusTotal::{self.display_name}: {', '.join(flagged)}")

    @property
    def vt_url(self) -> str:
        return f"https://www.virustotal.com/gui/file/{self.sha256}/detection"


def scan_files(client: VirusTotalClient, files: List[Tuple[str, str]], wait_minutes: float) -> List[ScanResult]:
    """
    Hand every file to VirusTotal first, then collect the results.

    A file can sit in VirusTotal's queue for many minutes. Waiting for one file
    before sending the next adds those waits up; queued together they overlap.
    """
    results: List[ScanResult] = []
    queued: Dict[str, ScanResult] = {}

    for path, name in files:
        result = ScanResult(name, compute_sha256(path))
        results.append(result)
        print(f"\n[*] {name} (SHA-256: {result.sha256})")
        try:
            report = client.get_file_report(result.sha256)
            attr = (report or {}).get("data", {}).get("attributes", {})
            # Files unpacked from an archive are known before they are scanned:
            # without a date the zeros in the stats mean "not scanned yet".
            if attr.get("last_analysis_date"):
                result.set_stats(attr.get("last_analysis_stats", {}), attr.get("last_analysis_results", {}),
                                 attr["last_analysis_date"])
                continue
            queued[client.upload_file(path)] = result
            print("  -> Sent, waiting in VirusTotal's queue.")
        except (RuntimeError, urllib.error.HTTPError) as e:
            print(f"  -> Not sent: {e}", file=sys.stderr)

    deadline = time.monotonic() + wait_minutes * 60
    while queued and time.monotonic() < deadline:
        print(f"\n[*] {len(queued)} of {len(files)} files still in the queue")
        for analysis_id, result in list(queued.items()):
            try:
                attr = client.get_finished_analysis(analysis_id)
            except (RuntimeError, urllib.error.HTTPError) as e:
                print(f"  -> {result.display_name}: {e}", file=sys.stderr)
                continue
            if attr:
                result.set_stats(attr.get("stats", {}), attr.get("results", {}), attr.get("date") or int(time.time()))
                del queued[analysis_id]

    return results


def build_markdown_table(results: List[ScanResult], tag: str) -> str:
    """Format scan results into markdown table matching VKey's RELEASE_NOTES format."""
    lines = [
        f"### Kết quả VirusTotal ({tag})",
        "",
        "| Tệp / báo cáo VirusTotal | Engine báo độc hại | Đáng ngờ | Quét lúc (UTC) |",
        "|---|---|---|---|",
    ]
    for r in results:
        cells = f"{r.malicious} | {r.suspicious} | {r.scan_time_utc}" if r.scan_time_utc else "chưa có kết quả | – | –"
        lines.append(f"| [{r.display_name}]({r.vt_url}) | {cells} |")

    lines.extend([
        "",
        "VKey sử dụng hook bàn phím và gửi phím tổng hợp để xử lý tiếng Việt; các hành vi này có thể bị bộ quét nhận nhầm. "
        "Đây là khả năng giải thích cảnh báo, chưa phải kết luận từ các hãng antivirus. "
        "Xem [hướng dẫn kiểm tra bản tải](https://github.com/phatMT97/VKey/blob/Main/docs/ANTIVIRUS.md).",
    ])
    return "\n".join(lines)


# Matches the placeholder in RELEASE_NOTES.md ("## 🛡️ VirusTotal") and the
# heading this script writes ("### Kết quả VirusTotal (tag)"), at either level.
# A heading that merely mentions VirusTotal is someone's own section and must
# not match. The section runs to the next heading, a "---" rule, or the end.
VT_SECTION_PATTERN = re.compile(
    r"^(#{2,3}) (?:[^\w\n]+ )?(?:Kết quả )?VirusTotal(?: \([^\n]*\))?[ \t]*\n"
    r"[\s\S]*?(?=\n#{1,6} |\n---|\Z)",
    re.MULTILINE,
)


def replace_vt_section(body: str, vt_markdown_block: str) -> str:
    """Swap the notes' VirusTotal section for the scan table, keeping its heading level."""
    def swap(match: "re.Match[str]") -> str:
        return re.sub(r"\A#+", match.group(1), vt_markdown_block, count=1) + "\n"

    return VT_SECTION_PATTERN.sub(swap, body)


def update_github_release_notes(tag: str, repo: Optional[str], vt_markdown_block: str) -> bool:
    """Fetch release notes via gh CLI, replace/append VirusTotal section, and update release."""
    gh_cmd = ["gh", "release", "view", tag, "--json", "body", "--jq", ".body"]
    if repo:
        gh_cmd.extend(["--repo", repo])

    print(f"\n[*] Fetching release notes for tag '{tag}' via GitHub CLI...")
    try:
        # Release notes are UTF-8 Vietnamese; never decode with the locale
        # code page (cp1252 on Windows runners).
        current_body = subprocess.check_output(
            gh_cmd, text=True, encoding="utf-8", stderr=subprocess.PIPE
        )
    except subprocess.CalledProcessError as e:
        print(f"Error fetching release notes: {e.stderr}", file=sys.stderr)
        return False

    if VT_SECTION_PATTERN.search(current_body):
        print("  -> Existing VirusTotal section found in release notes. Replacing...")
        updated_body = replace_vt_section(current_body, vt_markdown_block)
    else:
        print("  -> VirusTotal section not found in release notes. Appending before trailer...")
        trailer_match = re.search(r"(\n---\s*\n\s*\[Xem các thay đổi)", current_body)
        if trailer_match:
            idx = trailer_match.start()
            updated_body = current_body[:idx] + "\n\n" + vt_markdown_block + "\n" + current_body[idx:]
        else:
            updated_body = current_body.rstrip() + "\n\n" + vt_markdown_block + "\n"

    # Write to a temporary file to avoid command-line quoting issues
    with tempfile.NamedTemporaryFile("w", encoding="utf-8", delete=False, suffix=".md") as tmp:
        tmp.write(updated_body)
        tmp_path = tmp.name

    try:
        edit_cmd = ["gh", "release", "edit", tag, "--notes-file", tmp_path]
        if repo:
            edit_cmd.extend(["--repo", repo])
        print(f"[*] Updating GitHub release '{tag}'...")
        subprocess.check_call(edit_cmd)
        print("[+] GitHub release updated successfully!")
        return True
    except subprocess.CalledProcessError as e:
        print(f"Error editing GitHub release: {e}", file=sys.stderr)
        return False
    finally:
        if os.path.exists(tmp_path):
            os.remove(tmp_path)


def resolve_files_to_scan(
    files: Optional[List[str]],
    dir_path: Optional[str],
    temp_dir: str,
) -> List[Tuple[str, str]]:
    """
    Resolve file paths and display names.
    Automatically extracts VKey.exe / VKeyClassic.exe from the x64 and ARM64 archives.
    Order matches canonical VKey release notes:
      1. VKey-x64.zip
      2. VKey.exe
      3. VKeyClassic-x64.zip
      4. VKeyClassic.exe
      5. vkey_engine.dll
      6. The same five for ARM64
    Legacy un-suffixed VKey.zip / VKeyClassic.zip are still accepted for
    rescanning releases older than v4.3.2.
    """
    candidates: Dict[str, str] = {}

    def add_candidate(path: str) -> None:
        if os.path.isfile(path):
            candidates[os.path.basename(path)] = os.path.abspath(path)

    if files:
        for f in files:
            add_candidate(f)

    if dir_path and os.path.isdir(dir_path):
        for entry in os.listdir(dir_path):
            add_candidate(os.path.join(dir_path, entry))

    # Auto-extract executables from archives if needed. Both architectures use
    # the same file name inside the archive, so each gets its own folder and label.
    executables = [
        ("VKey.exe", "VKey.exe", ("VKey-x64.zip", "VKey.zip")),
        ("VKeyClassic.exe", "VKeyClassic.exe", ("VKeyClassic-x64.zip", "VKeyClassic.zip")),
        ("VKey.exe (ARM64)", "VKey.exe", ("VKey-arm64.zip",)),
        ("VKeyClassic.exe (ARM64)", "VKeyClassic.exe", ("VKeyClassic-arm64.zip",)),
    ]
    for label, member, archives in executables:
        archive = next((candidates[name] for name in archives if name in candidates), None)
        if label in candidates or not archive:
            continue
        try:
            with zipfile.ZipFile(archive, "r") as z:
                if member in z.namelist():
                    folder = os.path.join(temp_dir, os.path.basename(archive))
                    candidates[label] = z.extract(member, folder)
                    print(f"[*] Auto-extracted {label} from {archive}")
        except Exception as e:
            print(f"Warning: Failed to extract {label}: {e}")

    # Canonical order
    canonical_order = [
        "VKey-x64.zip",
        "VKey.zip",
        "VKey.exe",
        "VKeyClassic-x64.zip",
        "VKeyClassic.zip",
        "VKeyClassic.exe",
        "vkey_engine.dll",
        "VKey-arm64.zip",
        "VKey.exe (ARM64)",
        "VKeyClassic-arm64.zip",
        "VKeyClassic.exe (ARM64)",
        "vkey_engine-arm64.dll",
    ]

    result: List[Tuple[str, str]] = []
    for name in canonical_order:
        if name in candidates:
            result.append((candidates[name], name))

    # Any other matching passed files
    for name, path in candidates.items():
        if name not in canonical_order and not name.endswith((".sha256", ".sig", ".txt")):
            result.append((path, name))

    return result


def main() -> int:
    # Vietnamese report text must print on Windows consoles/pipes whose
    # default encoding is cp1252.
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(encoding="utf-8", errors="replace", line_buffering=True)

    parser = argparse.ArgumentParser(description="Scan VKey release assets with VirusTotal & update GitHub Release.")
    parser.add_argument("--api-key", default=os.environ.get("VIRUSTOTAL_API_KEY"), help="VirusTotal API Key")
    parser.add_argument("--tag", default=os.environ.get("GITHUB_REF_NAME"), help="Release tag (e.g. v4.3.2)")
    parser.add_argument("--repo", default=os.environ.get("GITHUB_REPOSITORY"), help="GitHub repo (e.g. phatMT97/VKey)")
    parser.add_argument("--dir", help="Directory containing release assets")
    parser.add_argument("--files", nargs="*", help="Specific files to scan")
    parser.add_argument("--delay", type=float, default=15.5, help="Delay in seconds between API calls (default 15.5s)")
    parser.add_argument("--wait-minutes", type=float, default=30, help="How long to wait for queued files (default 30)")
    parser.add_argument("--no-update-release", action="store_true", help="Do not update GitHub Release body")
    parser.add_argument("--dry-run", action="store_true", help="Perform SHA-256 calculation and preview without calling VT API")
    args = parser.parse_args()

    if not args.tag:
        print("Error: --tag or GITHUB_REF_NAME must be specified", file=sys.stderr)
        return 1

    if not args.dry_run and not args.api_key:
        print("Warning: VIRUSTOTAL_API_KEY is not set. Skipping VirusTotal scan step.")
        return 0

    with tempfile.TemporaryDirectory() as temp_dir:
        files_to_scan = resolve_files_to_scan(args.files, args.dir, temp_dir)
        if not files_to_scan:
            print("Error: No valid release files found to scan.", file=sys.stderr)
            return 1

        print(f"=== VirusTotal Scan for Release {args.tag} ===")
        print("Files queued for scanning:")
        for path, name in files_to_scan:
            print(f"  • {name} ({os.path.getsize(path):,} bytes)")

        scan_results: List[ScanResult] = []

        if args.dry_run:
            print("\n[DRY RUN] Calculating SHA-256 digests:")
            now_str = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d %H:%M:%S")
            for path, name in files_to_scan:
                digest = compute_sha256(path)
                print(f"  {name}: {digest}")
                result = ScanResult(name, digest)
                result.scan_time_utc = now_str
                scan_results.append(result)
        else:
            client = VirusTotalClient(args.api_key, delay_between_calls=args.delay)
            scan_results = scan_files(client, files_to_scan, args.wait_minutes)

        missing = [r.display_name for r in scan_results if not r.scan_time_utc]
        if missing:
            # The step is allowed to fail, so without an annotation the run would look fully scanned.
            print(f"::warning title=VirusTotal::No result for {len(missing)} of {len(scan_results)} files: {', '.join(missing)}")
        if len(missing) == len(scan_results):
            return 1

        table_md = build_markdown_table(scan_results, args.tag)
        print("\n=== Formatted Markdown Table ===")
        print(table_md)

        # Output to GitHub Actions Step Summary if available
        step_summary_path = os.environ.get("GITHUB_STEP_SUMMARY")
        if step_summary_path:
            with open(step_summary_path, "a", encoding="utf-8") as f:
                f.write("\n" + table_md + "\n")
            print(f"[*] Appended table to $GITHUB_STEP_SUMMARY ({step_summary_path})")

        # Update GitHub Release if requested
        if not args.no_update_release and not args.dry_run:
            success = update_github_release_notes(args.tag, args.repo, table_md)
            if not success:
                print("Warning: Failed to update GitHub Release notes, but scan finished.", file=sys.stderr)

    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
