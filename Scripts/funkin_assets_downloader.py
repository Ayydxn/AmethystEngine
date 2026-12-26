"""Downloads the original Friday Night Funkin' assets from the funkin.assets and funkin.art into a gitignored folder in Assets.

Run once when setting up the project, and again after the pinned commits below change.

Please NEVER, and I mean NEVER, commit ANYTHING that this downloads to the repository.
"""
import argparse
import fnmatch
import gzip
import http.client
import os
import shutil
import sys
import tarfile
import threading
import time
import urllib.request
import zlib
from concurrent.futures import FIRST_EXCEPTION, ThreadPoolExecutor, wait
from pathlib import Path, PurePosixPath

# Commit hashes are pinned so that everyone builds against the same files and they should ONLY match what the latest release on the main Funkin repository (https://github.com/FunkinCrew/Funkin) uses.
# Do NOT change them otherwise for any reason unless necessary.
REPOSITORIES = {
    "assets": ("FunkinCrew/funkin.assets", "724eba9de9e76761d9cefd52169926bc51c760a5", 1_260_000_000),
    "art": ("FunkinCrew/funkin.art", "429ab728b19272dca834c83d97b1646455b22579", 23_200_000),
}

# Files and folders to leave out from the download. Plain names matches at any depth, and wildcards ("*.mp4") work.
# Pattern with slashes (e.g. "videos/*") is matched against the path inside the repository.
# You can assume most things in here are either GitHub repo boilerplate, or to scripts/tooling which are useful for the original version of the game, but useless to us.
# That holds true especially for the funkin.art repository.
EXCLUDE = [
    # GitHub repo metadata
    ".github",
    ".gitattributes",
    ".gitignore",
    "README.md",
    "readme.txt",
    "ChartFormat-README.txt",

    # Raw art sources & unused files (funkin.art)
    "flashFiles",
    "weekend1Seperated.psd",
    "c_z.mp3",

    # Build, packaging, & asset-conversion scripts
    "funScripts",
    "newgrounds",
    "Postbuild.hx",
    "SongConverter.hx",
    "convertOGGToMP3.sh",
    "genNGEvents.py",
    "macos-codesign.sh",
    "macos-universal.sh",
    "optimizePNG.sh",
    "resizeHealthIcons.sh",
]

DESTINATION = Path(__file__).resolve().parents[1] / "Assets" / "Funkin"
MARKER_NAME = ".commit"  # Written last, so an interrupted run is never mistaken for a finished one.
CHUNK_SIZE = 1024 * 1024

cancelled = threading.Event()

class Cancelled(Exception):
    pass

def enable_color():
    if not sys.stdout.isatty() or "NO_COLOR" in os.environ:
        return False

    if os.name == "nt":  # Windows consoles understand ANSI codes, but only once asked to.
        import ctypes

        kernel32 = ctypes.windll.kernel32
        kernel32.GetStdHandle.restype = ctypes.c_void_p
        handle = ctypes.c_void_p(kernel32.GetStdHandle(-11))
        mode = ctypes.c_uint32()

        return bool(kernel32.GetConsoleMode(handle, ctypes.byref(mode)) and kernel32.SetConsoleMode(handle, mode.value | 0x0004))

    return True

USE_COLOR = enable_color()

def supports(text):
    try:
        text.encode(sys.stdout.encoding or "ascii")
        return True
    except UnicodeEncodeError:
        return False


BAR_FULL, BAR_EMPTY = ("█", "░") if supports("█░") else ("#", "-")

def color(text, code):
    return f"\033[{code}m{text}\033[0m" if USE_COLOR else text

class Progress:
    """What one fetch is up to. Written by its thread, drawn by the main thread."""

    def __init__(self, name):
        self.name = name
        self.status = "waiting"
        self.received = 0
        self.files = 0
        self.expected = REPOSITORIES[name][2]
        self.start = time.monotonic()
        self.elapsed = None

    def finish(self, status):
        self.status = status
        self.elapsed = time.monotonic() - self.start

    def line(self):
        label = color(f"{self.name:<7}", "1;36")
        megabytes = self.received / (1024 * 1024)
        seconds = self.elapsed if self.elapsed is not None else time.monotonic() - self.start

        if self.status == "up to date":
            return f"{label} {color('already up to date', '2')}"
        if self.status == "done":
            return f"{label} {color('done', '1;32')}  {self.files} files, {megabytes:.0f} MiB in {seconds:.0f}s"
        if self.status == "failed":
            return f"{label} {color('failed', '1;31')}"
        if self.status == "replacing":
            return f"{label} {color('replacing the old copy...', '33')}"

        # Capped, because the expected size is only an estimate.
        fraction = min(self.received / self.expected, 0.99)
        filled = int(fraction * 24)
        bar = color(BAR_FULL * filled, "35") + color(BAR_EMPTY * (24 - filled), "2")
        speed = megabytes / max(seconds, 0.001)

        return f"{label} {bar} {fraction:4.0%}  {megabytes:6.0f} MiB  {speed:5.1f} MiB/s  {self.files} files"


class CountingReader:
    """Passes a download through, counting the bytes and stopping if the run is cancelled."""

    def __init__(self, response, progress):
        self.response = response
        self.progress = progress

    def read(self, size=-1):
        if cancelled.is_set():
            raise Cancelled

        data = self.response.read(size)
        self.progress.received += len(data)
        return data

def is_excluded(parts):
    path = "/".join(parts)

    return any(fnmatch.fnmatchcase(path, pattern) if "/" in pattern
               else any(fnmatch.fnmatchcase(part, pattern) for part in parts)
               for pattern in EXCLUDE)

def download_and_extract(url, destination, progress):
    """Extracts straight from the network, so the archive itself is never written to disk."""
    created = set()

    with urllib.request.urlopen(url, timeout=60) as response:
        # GzipFile, unlike tarfile's own "r|gz", raises if the download is cut short or corrupted.
        with gzip.GzipFile(fileobj=CountingReader(response, progress)) as stream:
            with tarfile.open(fileobj=stream, mode="r|") as archive:
                for member in archive:
                    # Drop the "<repository>-<commit>" folder that GitHub wraps everything in.
                    parts = PurePosixPath(member.name).parts[1:]
                    if not parts or not member.isfile() or is_excluded(parts):
                        continue

                    if any(part == ".." or "\\" in part or ":" in part for part in parts):
                        raise RuntimeError(f"Unsafe path in archive: {member.name}")

                    target = destination.joinpath(*parts)
                    if target.parent not in created:
                        target.parent.mkdir(parents=True, exist_ok=True)
                        created.add(target.parent)

                    with archive.extractfile(member) as source, open(target, "wb") as output:
                        shutil.copyfileobj(source, output, CHUNK_SIZE)

                    progress.files += 1

            # Read to the very end, which is where gzip's checksum gets verified.
            while stream.read(CHUNK_SIZE):
                pass

def fetch(progress, force):
    repository, commit, _ = REPOSITORIES[progress.name]
    target = DESTINATION / progress.name
    marker = target / MARKER_NAME
    staging = DESTINATION / f"{progress.name}.staging"

    # EXCLUDE's contents are recorded in the marker, so that editing it fetches all of the assets again just like a new commit does.
    version = "\n".join([commit, *sorted(EXCLUDE)])

    try:
        if not force and marker.is_file() and marker.read_text() == version:
            progress.finish("up to date")
            return

        progress.status = "downloading"
        shutil.rmtree(staging, ignore_errors=True)
        staging.mkdir(parents=True)

        download_and_extract(f"https://codeload.github.com/{repository}/tar.gz/{commit}", staging, progress)
        (staging / MARKER_NAME).write_text(version)

        # The old copy is only removed once the new one is complete.
        progress.status = "replacing"
        if target.exists():
            shutil.rmtree(target)

        staging.rename(target)
        progress.finish("done")
    except BaseException:
        progress.finish("failed")
        raise
    finally:
        shutil.rmtree(staging, ignore_errors=True)


def draw(rows, redraw):
    if redraw:
        print(f"\033[{len(rows)}F", end="")  # Back up to the first progress line.

    for row in rows:
        print(f"\033[2K{row.line()}")

    sys.stdout.flush()


def run(rows, force):
    with ThreadPoolExecutor(max_workers=len(rows)) as executor:
        futures = [executor.submit(fetch, row, force) for row in rows]
        pending = set(futures)
        drawn = False
        last_report = time.monotonic()

        try:
            while pending:
                # The short timeout keeps Ctrl+C responsive, including on Windows.
                finished, pending = wait(pending, timeout=0.2, return_when=FIRST_EXCEPTION)
                for future in finished:
                    future.result()

                if USE_COLOR:
                    draw(rows, drawn)
                    drawn = True
                elif time.monotonic() - last_report >= 10:  # Logs and pipes get an occasional line instead.
                    last_report = time.monotonic()
                    for row in rows:
                        print(row.line(), flush=True)
        except BaseException:
            cancelled.set()  # Otherwise leaving this block would wait for the other download to finish.
            raise

    if USE_COLOR:
        draw(rows, drawn)
    else:
        for row in rows:
            print(row.line())

def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--only", choices=REPOSITORIES, help="Fetches only the specified repository")
    parser.add_argument("--force", action="store_true", help="Redownloads everything again even if it's all up to date")

    arguments = parser.parse_args()

    names = [arguments.only] if arguments.only else list(REPOSITORIES)

    print(color("Downloading Friday Night Funkin' assets...", "1"))

    try:
        run([Progress(name) for name in names], arguments.force)
    except KeyboardInterrupt:
        sys.exit(color("Cancelled.", "33"))
    except (OSError, EOFError, zlib.error, http.client.HTTPException, tarfile.TarError, RuntimeError) as error:
        sys.exit(color(f"Failed: {error}", "1;31"))

    print(f"{color('Done!', '1;32')} Assets have been downloaded to {DESTINATION}")

if __name__ == "__main__":
    main()
