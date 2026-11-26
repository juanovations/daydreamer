#!/usr/bin/env python3
"""Ask an ACE-Step 1.5 API server for a loop at a fixed tempo and save it as a WAV file.

Example:
    python3 tools/fetch_loop.py --prompt "warm lo-fi keys, soft drums" --bpm 90 --bars 8 \
        --out loops/keys.wav
    ./build/daydreamer --loop loops/keys.wav --loop-bpm 90

Set ACESTEP_API_KEY if the server was started with an API key.
Python 3.8+, standard library only.
"""

import argparse
import json
import os
import sys
import time
import urllib.parse
import urllib.request

MIN_SECONDS = 10.0  # shortest audio ACE-Step will generate
MAX_SECONDS = 600.0
POLL_SECONDS = 2.0
STATUS_RUNNING, STATUS_DONE, STATUS_FAILED = 0, 1, 2


class FetchError(Exception):
    pass


def loop_seconds(bpm, bars, beats_per_bar):
    """Length of the requested bars, raised to the server minimum by adding whole bars."""
    bar_seconds = beats_per_bar * 60.0 / bpm
    while bars * bar_seconds < MIN_SECONDS:
        bars += 1
    seconds = bars * bar_seconds
    if seconds > MAX_SECONDS:
        raise FetchError("loop is longer than %d seconds" % MAX_SECONDS)
    return bars, seconds


def call(server, path, body=None, api_key=None, timeout=60):
    """POSTs JSON (or GETs when body is None) and returns the response bytes."""
    data = None if body is None else json.dumps(body).encode()
    request = urllib.request.Request(server.rstrip("/") + path, data=data)
    if data is not None:
        request.add_header("Content-Type", "application/json")
    if api_key:
        request.add_header("Authorization", "Bearer " + api_key)
    try:
        with urllib.request.urlopen(request, timeout=timeout) as response:
            return response.read()
    except OSError as error:
        raise FetchError("request to %s failed: %s" % (path, error)) from error


def call_json(server, path, body, api_key):
    envelope = json.loads(call(server, path, body, api_key))
    if envelope.get("code") != 200 or envelope.get("error"):
        raise FetchError("%s returned an error: %s" % (path, envelope.get("error")))
    return envelope["data"]


def wait_for_result(server, task_id, api_key, timeout_seconds):
    deadline = time.monotonic() + timeout_seconds
    while time.monotonic() < deadline:
        tasks = call_json(server, "/query_result", {"task_id_list": [task_id]}, api_key)
        task = tasks[0]
        if task["status"] == STATUS_FAILED:
            raise FetchError("generation failed")
        if task["status"] == STATUS_DONE:
            results = json.loads(task["result"])
            if not results or "file" not in results[0]:
                raise FetchError("generation finished without an audio file")
            return results[0]
        time.sleep(POLL_SECONDS)
    raise FetchError("gave up after %d seconds" % timeout_seconds)


def fetch_loop(server, prompt, bpm, bars, beats_per_bar, out, api_key=None, timeout_seconds=600):
    bars, seconds = loop_seconds(bpm, bars, beats_per_bar)
    task = call_json(server, "/release_task", {
        "prompt": prompt,
        "bpm": bpm,
        "audio_duration": seconds,
        "time_signature": str(beats_per_bar),
        "audio_format": "wav",
    }, api_key)
    result = wait_for_result(server, task["task_id"], api_key, timeout_seconds)
    audio_path = urllib.parse.urlsplit(result["file"])
    path = audio_path.path + ("?" + audio_path.query if audio_path.query else "")
    audio = call(server, path, api_key=api_key, timeout=120)
    directory = os.path.dirname(out)
    if directory:
        os.makedirs(directory, exist_ok=True)
    with open(out, "wb") as handle:
        handle.write(audio)
    return bars, result.get("metas", {}).get("bpm", bpm)


def parse_args(argv):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--server", default="http://localhost:8001")
    parser.add_argument("--prompt", required=True)
    parser.add_argument("--bpm", type=int, required=True, help="30-300")
    parser.add_argument("--bars", type=int, default=8)
    parser.add_argument("--beats-per-bar", type=int, default=4, choices=[2, 3, 4, 6])
    parser.add_argument("--out", required=True, help="where to save the WAV file")
    parser.add_argument("--timeout", type=int, default=600, help="seconds to wait")
    args = parser.parse_args(argv)
    if not 30 <= args.bpm <= 300:
        parser.error("--bpm must be 30-300")
    if args.bars < 1:
        parser.error("--bars must be at least 1")
    return args


def main(argv=None):
    args = parse_args(argv)
    try:
        bars, bpm = fetch_loop(args.server, args.prompt, args.bpm, args.bars,
                               args.beats_per_bar, args.out,
                               os.environ.get("ACESTEP_API_KEY"), args.timeout)
    except FetchError as error:
        print("fetch_loop: %s" % error, file=sys.stderr)
        return 1
    print("saved %d bars to %s" % (bars, args.out))
    if bpm != args.bpm:
        print("warning: server reports %s BPM, not %d" % (bpm, args.bpm), file=sys.stderr)
    print("play it with: ./build/daydreamer --loop %s --loop-bpm %d" % (args.out, args.bpm))
    return 0


if __name__ == "__main__":
    sys.exit(main())
