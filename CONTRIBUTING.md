# Contributing

Issues and pull requests are welcome. For anything larger than a small fix, open an issue first so we can agree on the approach.

## Ground rules

- Keep it a single C file with no runtime dependencies beyond libc and POSIX.
- It must build cleanly with `make CFLAGS="-O2 -Werror"` on macOS and Linux. CI checks Linux; check macOS locally.
- If you change a flag, key or default, update `print_usage()`, the README and the changelog.
- If you change how the rain looks, regenerate the GIFs as described in [docs/README.md](docs/README.md).

## Development

```sh
make && ./matrix-rain
zsh -n shell/matrix-rain.zsh   # syntax-check the idle hook
```
