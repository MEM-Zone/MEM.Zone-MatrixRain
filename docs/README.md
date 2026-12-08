# Demo recordings

The GIFs in [`assets/`](assets) are recorded with [VHS](https://github.com/charmbracelet/vhs) from the scripts in [`tapes/`](tapes).

| GIF                                      | Tape                                      | Shows                                  |
| ---------------------------------------- | ----------------------------------------- | -------------------------------------- |
| [`demo.gif`](assets/demo.gif)            | [`demo.tape`](tapes/demo.tape)            | Default settings                       |
| [`dense.gif`](assets/dense.gif)          | [`dense.tape`](tapes/dense.tape)          | `-g 0 -u 2`                            |
| [`screensaver.gif`](assets/screensaver.gif) | [`screensaver.tape`](tapes/screensaver.tape) | zsh idle hook and `matrix-saver`   |

## Regenerating

Run these from the repository root, because the tapes use paths relative to it:

```sh
brew install vhs        # or see the VHS README for other platforms
make
vhs docs/tapes/demo.tape
vhs docs/tapes/dense.tape
vhs docs/tapes/screensaver.tape
```

Each tape hides its setup step: it puts the freshly built binary on `PATH` and sets a neutral prompt.
This keeps local paths, user names and host names out of the recordings.

## Guidelines

- Keep the size at 960×540 and the frame rate at 24 fps. Rain is noisy, so GIF size grows quickly with resolution, frame rate and length.
- Keep each clip under about 15 seconds, and check file sizes before committing.
- Open a frame and check that the katakana render as glyphs, not as empty boxes.
