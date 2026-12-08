# matrix-rain

[![CI](https://github.com/MEM-Zone/MEM.Zone-MatrixRain/actions/workflows/ci.yml/badge.svg)](https://github.com/MEM-Zone/MEM.Zone-MatrixRain/actions/workflows/ci.yml)
[![License](https://img.shields.io/github/license/MEM-Zone/MEM.Zone-MatrixRain.svg)](LICENSE)

Native UTF-8 katakana "digital rain" for the terminal, with an idle screensaver hook for zsh.
One C file, no dependencies, no ncurses.

![matrix-rain running in a terminal](docs/assets/demo.gif)

## Features

- **Movie-style glyphs**: half-width katakana (U+FF71–U+FF9D) mixed with digits and symbols, about 75% katakana.
- **Phosphor gradient**: a white-hot leading glyph that fades through five shades of green on the xterm 256-color palette.
- **Organic motion**: each column has its own speed and trail length, and trail glyphs flicker as they fall.
- **Lightweight**: writes ANSI escape sequences directly and redraws only the cells that change.
- **Well-behaved**: uses the alternate screen, follows terminal resizes, and restores the screen, cursor and tty mode on exit.
- **Screensaver mode**: any key exits, and the key is discarded so it never reaches your shell.
- **zsh idle hook**: starts the rain after the prompt has been idle for a set time.

## Requirements

- macOS or Linux, with a C compiler (`cc`, `clang` or `gcc`) and `make`
- A terminal with 256-color support and a UTF-8 locale
- A font that has half-width katakana. Most macOS and Linux setups fall back to one automatically.
- zsh, for the idle screensaver hook only

## Installation

```sh
git clone https://github.com/MEM-Zone/MEM.Zone-MatrixRain.git
cd MEM.Zone-MatrixRain
make install
```

By default this installs to `~/.local`, so make sure `~/.local/bin` is on your `PATH`.
For a system-wide install use `sudo make install PREFIX=/usr/local`.

| Installed file                                | Purpose            |
| --------------------------------------------- | ------------------ |
| `$PREFIX/bin/matrix-rain`                     | The program        |
| `$PREFIX/share/matrix-rain/matrix-rain.zsh`   | zsh idle hook      |

To remove it, run `make uninstall` with the same `PREFIX`.

## Usage

```text
matrix-rain [-s] [-u 1-9] [-g 0-4] [-h]
```

| Option   | Description                                                             | Default |
| -------- | ----------------------------------------------------------------------- | ------- |
| `-s`     | Screensaver mode: exit on any keypress                                  | off     |
| `-u 1-9` | Frame delay preset, about 25 ms (1) to 81 ms (9). Lower is faster.      | `4`     |
| `-g 0-4` | Blank columns between streams. `0` packs every column.                  | `1`     |
| `-h`     | Show help                                                               |         |

Values outside a range are clamped to the nearest limit.

### Keys

| Key                  | Action                  |
| -------------------- | ----------------------- |
| `q`, `Esc`, `Ctrl-C` | Quit                    |
| `Space`              | Pause or resume         |
| `1`–`9`              | Set the speed preset    |
| `+` / `=`            | Faster                  |
| `-` / `_`            | Slower                  |

In screensaver mode (`-s`), any key quits.

### Dense rain

`matrix-rain -g 0 -u 2` fills every column at a faster preset:

![Packed columns at a faster preset](docs/assets/dense.gif)

## Idle screensaver (zsh)

![The rain starting after the prompt sits idle, then a keypress returning to the shell](docs/assets/screensaver.gif)

Add this to `~/.zshrc`:

```zsh
MATRIX_IDLE_TIMEOUT=300   # optional, in seconds; the default is 180
source ~/.local/share/matrix-rain/matrix-rain.zsh
```

Change it in the current shell with `matrix-saver`:

| Command                      | Effect                                    |
| ---------------------------- | ----------------------------------------- |
| `matrix-saver`               | Show the current state                    |
| `matrix-saver on [seconds]`  | Enable it, optionally with a new timeout  |
| `matrix-saver off`           | Disable it                                |

The hook also defines `matrix` as an alias for `matrix-rain`.

**How it works**: the hook sets zsh's `TMOUT`. When the prompt has been idle that long, zsh raises `SIGALRM`.
The hook's `TRAPALRM` then runs `matrix-rain -s` on the terminal and redraws the prompt when you press a key.
It only activates in interactive shells attached to a terminal.

> [!NOTE]
> The hook takes over `TMOUT` and `TRAPALRM`. If your configuration already uses them, for example for a prompt clock, the two will conflict.

## Building from source

```sh
make          # builds ./matrix-rain with -std=gnu11 -Wall -Wextra -Wpedantic
make clean
```

CI builds and smoke-tests on Ubuntu with `-Werror`; macOS builds are checked locally.
To regenerate the demo GIFs, see [docs/README.md](docs/README.md).

## Acknowledgements

- [cmatrix](https://github.com/abishekvashok/cmatrix) by Chris Allegretta and Abishek V Ashok. matrix-rain follows its interface: `-s` screensaver mode, the `-u` delay preset with a default of 4, and the digit and `q` keys. matrix-rain is an independent implementation and contains no cmatrix code. cmatrix is licensed under GPL-3.0.
- [VHS](https://github.com/charmbracelet/vhs) by Charm, which records the demo GIFs.

## License

[MIT](LICENSE) © Ioan Popovici
