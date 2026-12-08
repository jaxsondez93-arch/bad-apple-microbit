# Bad Apple!! on micro:bit V2

Firmware for BBC micro:bit V2.21 with the Retro Arcade V1.01 display shield. Download the HEX you want from the [latest release](../../releases/latest), connect the micro:bit by USB, and copy **one** HEX file to the `MICROBIT` drive.

| HEX | Playback |
| --- | --- |
| `bad-apple-video-only.hex` | Silent 128×96 monochrome animation at 8 fps. Button A replays it. |
| `bad-apple-audio-only.hex` | 5,800 Hz mono ADPCM on the micro:bit speaker. Reset to replay. No animation. |
| `bad-apple-with-music.hex` | Preserved combined build: 32×24 monochrome animation at 7 fps with a synthesized melody. |

Import `silent-project.mkcd` into [MakeCode](https://makecode.microbit.org/) to edit or run the silent build in the display-shield simulator. Its source is in `variants/silent-project/`. The [original combined project](https://github.com/jaxsondez93-arch/ba) is separate.

To rebuild the audio-only HEX, put your input video at `build/badapple.mp4`, install FFmpeg, Python 3, and Zig, then run `bash variants/audio-only-src/build.sh` from the repository root. The script checks the flash layout and decodes the full audio stream as a verification step.

Animation and music: *Bad Apple!! feat. nomico*. This is an unofficial fan project and does not claim ownership of the original media.
