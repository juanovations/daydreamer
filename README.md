# Daydreamer

A music project built on [Ableton Link](https://github.com/Ableton/link). Right now it is a
small terminal app: it joins the Link session on your local network and shows the shared
tempo, the current beat, the number of peers, and where you are in the bar.

## Build

Needs CMake 3.16+ and a C++17 compiler.

```
git clone --recurse-submodules <this repo>
cd daydreamer
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

If you cloned without `--recurse-submodules`, run `git submodule update --init --recursive`.

## Run

```
./build/daydreamer --tempo 120 --quantum 4
```

`--quantum` is the number of beats per bar. Open any other Link app on the same network
(Ableton Live, a DJ app, or Link's own `LinkHut` example) and the peer count goes up. A tempo
change in any app is followed by all the others. Press Ctrl+C to quit.

## License

Ableton Link is GPLv2+ (or a proprietary license from Ableton). Daydreamer links it, so
Daydreamer is distributed under GPLv2+ as well unless you get that proprietary license.
Link is pinned as a git submodule in `third_party/link`.
