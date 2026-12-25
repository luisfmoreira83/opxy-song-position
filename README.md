# Song position for the OP-XY

Which scene is this, and how far into the song am I? This shows both in small text, in a corner of
every screen with room for it: the scene's number in a red ring, then the bar playing of the song's.

![Scene 3, bar 23 of 64](images/bar.png)

It is an extension for [Open-XY](https://github.com/etcetc000/open-xy), the community firmware SDK
for the teenage engineering OP-XY (OS 1.2.1).

## On the device

- **The ring** holds the scene's number, centred by its drawn pixels:

  ![Scenes 1, 2, 3, 4, 7, 10, 11, 12, 36 and 99](images/scenes.png)

- **The bar** counts through the song while one is active, else through the scene. Stopped, it stays at
  the bar where playing starts.
- **The place** is the lower left corner, or another the screen leaves empty. On stock's screens it
  covers nothing: where there is no room, it does not show. On an installed machine's own screen it
  always shows, over the drawing if need be, on a small black ground. In the arranger it sits in a
  column, below the patterns; a text too long for the column goes without the ring.
- There is nothing to set. It is on when you tick it in the builder.

## Before you install

Unofficial and experimental: modified firmware can lose data or leave a device unusable. Back up your
projects first. No teenage engineering files are included here; you need your own OS file (`os.ldr`).

**This version has not run on a device yet.** It passes its host tests and compiles for the device. The
same ring and bar have run on one OP-XY, on stock's screens, as part of a larger personal build. Their
place on installed machines' own screens is newer than that.

## Build

Open-XY has no event for drawing over a finished screen, so `patches/` adds one to release `v0.0.8.9`.

```sh
git clone -b v0.0.8.9 https://github.com/etcetc000/open-xy.git
git clone https://github.com/etcetc000/open-xy-core-machines.git
git clone https://github.com/luisfmoreira83/opxy-song-position.git
cd open-xy
git apply ../opxy-song-position/patches/open-xy-0.0.8.9.patch
python sdk.py toolchain fetch
python sdk.py test --extension ../opxy-song-position --firmware
python sdk.py kit --personal --stock-os <your os.ldr> --out ../kit \
    --machine ../open-xy-core-machines/machines/fm2op --extension ../opxy-song-position
```

The builder needs at least one machine; add `--machine <folder>` for each one you want. Then open
`../kit/opxy-builder.html`, tick **Song position** and build. `kit` also needs a Clang++ with wasm32
(`--preview-cxx <clang++>`); see Open-XY's `docs/toolchain.md`. Built on macOS (Apple silicon); not
tried on Linux or Windows.

## With other extensions

- **[opxy-track-icons](https://github.com/luisfmoreira83/opxy-track-icons): one or the other.** It
  already has this same text, as the **bar** choice on its settings page, and both patches change the
  same places in Open-XY. For icons and bar together, use that one.
- It takes no settings page, keys or claims, so it leaves those free for other extensions. Another that
  needs its own patch to Open-XY may still not apply together with this one; none has been tried.

## Files

- `song_text.h`: the ring, the text, and the search for an empty place. Colours, rows and margins are at
  the top of their parts;
- `digits.h`: the characters, one row of pixels to a string, to edit by hand;
- `extension.cpp`: connects them to the `frame` event;
- `patches/open-xy-0.0.8.9.patch`: the SDK's part. `extension_frame.cpp` hands extensions each finished
  screen, with the scene and the bar; `song_position.hpp` counts the bars;
- `tests/placement.cpp`: where the text goes, and that every scene's number is centred;
- `tools/preview.cpp`: draws the images above with the extension's own code.

The `frame` event is not only for this: any extension can use it to draw over a screen.

## Credits

Built on Open-XY by its contributors (MIT). The digits are rasterized from
[Work Sans](https://github.com/weiweihuanghuang/Work-Sans) (SIL Open Font License 1.1, in `licenses/`).

MIT license, as Open-XY. Not affiliated with teenage engineering.
