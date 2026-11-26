# Daydreamer

A music project built on [Ableton Link](https://github.com/Ableton/link). Daydreamer joins the
Link session on your local network and plays audio loops locked to its shared tempo and bar
line. Loops can be generated with [ACE-Step 1.5](https://github.com/ace-step/ACE-Step-1.5), an
open-source music model.

## Build

Needs CMake 3.16+ and a C++17 compiler. Audio goes through
[miniaudio](https://github.com/mackron/miniaudio), so there is nothing else to install.

```
git clone --recurse-submodules https://github.com/juanovations/daydreamer
cd daydreamer
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

If you cloned without `--recurse-submodules`, run `git submodule update --init --recursive`.

## Play a loop

```
./build/daydreamer --loop loops/keys.wav --loop-bpm 90 --quantum 4
```

- `--loop-bpm` is the tempo the loop was recorded at.
- `--quantum` is beats per bar (default 4). Daydreamer plays only whole bars from the file, so
  the loop always restarts on a bar line of the Link session.
- When any Link app changes the tempo, the loop speeds up or slows down to follow it. Pitch
  changes with speed, like a record.

Without `--loop`, Daydreamer only shows the session: peers, tempo, beat and bar position.
Open any other Link app on the same network (Ableton Live, a DJ app, or Link's `LinkHut`
example) to see them sync. Press Ctrl+C to quit.

## Generate loops with ACE-Step

ACE-Step runs separately, on a machine with a GPU (4 GB of VRAM is enough for the small model).
Follow its [install guide](https://github.com/ace-step/ACE-Step-1.5) and start its API server,
which listens on port 8001. Then:

```
python3 tools/fetch_loop.py --prompt "warm lo-fi keys, soft drums" --bpm 90 --bars 8 \
    --out loops/keys.wav
```

- Use `--server http://HOST:8001` when ACE-Step runs on another machine.
- If the server was started with an API key, set `ACESTEP_API_KEY` first.
- ACE-Step generates at least 10 seconds, so short requests are rounded up to whole bars.
- Keep `--beats-per-bar` here the same as `--quantum` in Daydreamer.

The script needs Python 3.8+ and only the standard library.

## Tests

```
ctest --test-dir build
python3 -m unittest discover -s tools
```

## License

Ableton Link is GPLv2+ (or a proprietary license from Ableton). Daydreamer links it, so
Daydreamer is distributed under GPLv2+ as well unless you get that proprietary license.
miniaudio is public domain or MIT-0. Both are pinned as git submodules in `third_party/`.
ACE-Step is MIT and is used over its HTTP API, not bundled.
