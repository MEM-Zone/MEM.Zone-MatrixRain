# matrix-rain idle screensaver for zsh.
# https://github.com/MEM-Zone/MEM.Zone-MatrixRain
#
# Source this file from ~/.zshrc after matrix-rain is on your PATH:
#   source ~/.local/share/matrix-rain/matrix-rain.zsh
#
# Set MATRIX_IDLE_TIMEOUT (seconds, default 180) before sourcing to change the delay.
# Runtime control: matrix-saver [on [seconds] | off]

alias matrix='matrix-rain'

if [[ -o interactive && -t 0 && -t 1 ]] && command -v matrix-rain >/dev/null 2>&1; then
  MATRIX_IDLE_TIMEOUT=${MATRIX_IDLE_TIMEOUT:-180}
  TMOUT=$MATRIX_IDLE_TIMEOUT

  TRAPALRM() {
    if (( TMOUT > 0 )) && [[ -o interactive && -t 0 && -t 1 ]]; then
      matrix-rain -s </dev/tty >/dev/tty 2>/dev/null
      zle reset-prompt 2>/dev/null || true
    fi
  }

  matrix-saver() {
    case "$1" in
      off)
        TMOUT=0
        echo "Matrix idle screensaver: OFF"
        ;;
      on)
        [[ -n "$2" && "$2" == <-> ]] && MATRIX_IDLE_TIMEOUT="$2"
        TMOUT=$MATRIX_IDLE_TIMEOUT
        echo "Matrix idle screensaver: ON (${TMOUT}s)"
        ;;
      *)
        if (( TMOUT > 0 )); then
          echo "Matrix idle screensaver: ON (${TMOUT}s) — usage: matrix-saver [on [seconds]|off]"
        else
          echo "Matrix idle screensaver: OFF — usage: matrix-saver [on [seconds]|off]"
        fi
        ;;
    esac
  }
fi
