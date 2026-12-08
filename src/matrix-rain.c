/*
 * matrix-rain - native UTF-8 katakana "digital rain" for the terminal.
 * https://github.com/MEM-Zone/MEM.Zone-MatrixRain
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) Ioan Popovici
 *
 * Independent implementation; the command-line interface (-s, -u, -g and the
 * runtime keys) follows cmatrix by Chris Allegretta and Abishek V Ashok
 * (https://github.com/abishekvashok/cmatrix). No cmatrix code is used.
 */

#include <errno.h>
#include <locale.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define KANA_COUNT 45
#define GLYPH_COUNT 66

static const char *const GLYPHS[GLYPH_COUNT] = {
    /* 45 single-width half-width katakana glyphs (U+FF71..U+FF9D) */
    "ｱ", "ｲ", "ｳ", "ｴ", "ｵ", "ｶ", "ｷ", "ｸ", "ｹ", "ｺ",
    "ｻ", "ｼ", "ｽ", "ｾ", "ｿ", "ﾀ", "ﾁ", "ﾂ", "ﾃ", "ﾄ",
    "ﾅ", "ﾆ", "ﾇ", "ﾈ", "ﾉ", "ﾊ", "ﾋ", "ﾌ", "ﾍ", "ﾎ",
    "ﾏ", "ﾐ", "ﾑ", "ﾒ", "ﾓ", "ﾔ", "ﾕ", "ﾖ", "ﾗ", "ﾘ",
    "ﾙ", "ﾚ", "ﾛ", "ﾜ", "ﾝ",
    /* 21 digits & Matrix symbols */
    "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
    ":", ".", "\"", "=", "*", "+", "-", "<", ">", "¦", "|"
};

typedef struct {
    int head;        /* Current head row (can be < 0 while staggered) */
    int length;      /* Visible trail length */
    int speed;       /* Advance every `speed` base ticks (1..3) */
    int tick;        /* Current tick counter */
    int prev_head;   /* Previous head row */
    int prev_tail;   /* Previous tail row (head - length) */
    uint8_t *cells;  /* Stored glyph index [0..GLYPH_COUNT-1] per row */
} Column;

static volatile sig_atomic_t g_stop = 0;
static volatile sig_atomic_t g_resized = 0;
static struct termios g_orig_termios;
static int g_termios_saved = 0;
static int g_alt_screen_active = 0;

static void on_signal(int sig) {
    (void)sig;
    g_stop = 1;
}

static void on_winch(int sig) {
    (void)sig;
    g_resized = 1;
}

static void restore_terminal(void) {
    if (g_alt_screen_active) {
        const char seq[] = "\x1b[0m\x1b[?25h\x1b[?1049l";
        ssize_t unused = write(STDOUT_FILENO, seq, sizeof(seq) - 1);
        (void)unused;
        g_alt_screen_active = 0;
    }
    if (g_termios_saved) {
        tcsetattr(STDIN_FILENO, TCSANOW, &g_orig_termios);
        g_termios_saved = 0;
    }
}

static uint32_t rng_next(uint32_t *state) {
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static uint8_t pick_glyph(uint32_t *rng) {
    /* Weight katakana ~75% like the movie rain */
    if ((rng_next(rng) & 3u) != 0u) {
        return (uint8_t)(rng_next(rng) % KANA_COUNT);
    }
    return (uint8_t)(KANA_COUNT + (rng_next(rng) % (GLYPH_COUNT - KANA_COUNT)));
}

static void get_term_size(int *rows, int *cols) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_row > 0 && ws.ws_col > 0) {
        *rows = ws.ws_row;
        *cols = ws.ws_col;
    } else {
        *rows = 24;
        *cols = 80;
    }
}

static void init_column(Column *col, int rows, uint32_t *rng, int initial) {
    int span = (rows * 2) / 3;
    if (span < 6) {
        span = 6;
    }
    col->length = 5 + (int)(rng_next(rng) % (uint32_t)span);
    if (col->length < 4) {
        col->length = 4;
    }
    col->speed = 1 + (int)(rng_next(rng) % 3u);
    col->tick = (int)(rng_next(rng) % (uint32_t)col->speed);
    if (initial) {
        col->head = -1 - (int)(rng_next(rng) % (uint32_t)(rows + 24));
    } else {
        col->head = -3 - (int)(rng_next(rng) % (uint32_t)(rows / 2 + 16));
    }
    col->prev_head = -1;
    col->prev_tail = -1;
    for (int r = 0; r < rows; r++) {
        col->cells[r] = pick_glyph(rng);
    }
}

static void free_columns(Column *cols, int count) {
    if (!cols) {
        return;
    }
    for (int i = 0; i < count; i++) {
        free(cols[i].cells);
    }
    free(cols);
}

static Column *alloc_columns(int rows, int cols_count, uint32_t *rng) {
    Column *cols = calloc((size_t)cols_count, sizeof(Column));
    if (!cols) {
        return NULL;
    }
    for (int c = 0; c < cols_count; c++) {
        cols[c].cells = malloc((size_t)rows * sizeof(uint8_t));
        if (!cols[c].cells) {
            free_columns(cols, cols_count);
            return NULL;
        }
        init_column(&cols[c], rows, rng, 1);
    }
    return cols;
}

static const char *color_for_age(int age, int length) {
    if (age == 0) {
        return "\x1b[1;97m";      /* Crisp white-hot leading glyph */
    }
    if (age == 1) {
        return "\x1b[1;38;5;156m"; /* Pale phosphor halo */
    }
    int third = length / 3;
    int two_thirds = (length * 2) / 3;
    if (age <= 3 || age < third) {
        return "\x1b[1;38;5;46m";  /* Bright neon Matrix green */
    }
    if (age < two_thirds) {
        return "\x1b[38;5;40m";    /* Saturated green */
    }
    if (age < length - 2) {
        return "\x1b[38;5;34m";    /* Deeper green */
    }
    return "\x1b[38;5;22m";        /* Fading dark forest tail */
}

static void drain_pending_input(void) {
    /* Drain multi-byte escape sequences (e.g., arrow keys) before returning to shell */
    for (int pass = 0; pass < 4; pass++) {
        fd_set rfds;
        struct timeval tv = {0, 5000}; /* 5ms */
        FD_ZERO(&rfds);
        FD_SET(STDIN_FILENO, &rfds);
        int rc = select(STDIN_FILENO + 1, &rfds, NULL, NULL, &tv);
        if (rc <= 0) {
            break;
        }
        char dump[64];
        if (read(STDIN_FILENO, dump, sizeof(dump)) <= 0) {
            break;
        }
    }
}

static void print_usage(const char *prog) {
    printf("Usage: %s [-s] [-u 1-9] [-g 0-4] [-h]\n", prog);
    printf("  -s        Screensaver mode (exit on any keypress)\n");
    printf("  -u 1-9    Frame speed delay preset (default 4; lower = faster)\n");
    printf("  -g 0-4    Blank columns between streams (default 1; 0 = packed)\n");
    printf("  -h        Show this help\n");
}

int main(int argc, char **argv) {
    int screensaver = 0;
    int speed_preset = 4;
    int col_gap = 1;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-s") == 0) {
            screensaver = 1;
        } else if (strcmp(argv[i], "-u") == 0 && i + 1 < argc) {
            int val = atoi(argv[++i]);
            if (val < 1) val = 1;
            if (val > 9) val = 9;
            speed_preset = val;
        } else if (strcmp(argv[i], "-g") == 0 && i + 1 < argc) {
            int val = atoi(argv[++i]);
            if (val < 0) val = 0;
            if (val > 4) val = 4;
            col_gap = val;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    setlocale(LC_ALL, "");

    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        fprintf(stderr, "matrix-rain requires an interactive terminal.\n");
        return 1;
    }

    if (tcgetattr(STDIN_FILENO, &g_orig_termios) == 0) {
        g_termios_saved = 1;
        struct termios raw = g_orig_termios;
        raw.c_lflag &= (tcflag_t)~(ICANON | ECHO);
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    }

    atexit(restore_terminal);

    struct sigaction sa_stop;
    memset(&sa_stop, 0, sizeof(sa_stop));
    sa_stop.sa_handler = on_signal;
    sigaction(SIGINT, &sa_stop, NULL);
    sigaction(SIGTERM, &sa_stop, NULL);
    sigaction(SIGHUP, &sa_stop, NULL);

    struct sigaction sa_winch;
    memset(&sa_winch, 0, sizeof(sa_winch));
    sa_winch.sa_handler = on_winch;
    sigaction(SIGWINCH, &sa_winch, NULL);

    uint32_t rng = (uint32_t)(time(NULL) ^ (getpid() << 16) ^ 0x9e3779b9u);
    if (rng == 0) rng = 1;

    int rows = 24;
    int cols_count = 80;
    get_term_size(&rows, &cols_count);

    Column *columns = alloc_columns(rows, cols_count, &rng);
    if (!columns) {
        return 1;
    }

    /* Enter alternate screen, hide cursor, clear screen on default terminal background */
    {
        const char init_seq[] = "\x1b[?1049h\x1b[?25l\x1b[0m\x1b[2J\x1b[H";
        if (write(STDOUT_FILENO, init_seq, sizeof(init_seq) - 1) < 0) {
            free_columns(columns, cols_count);
            return 1;
        }
        g_alt_screen_active = 1;
    }

    size_t frame_cap = 65536;
    char *frame_buf = malloc(frame_cap);
    if (!frame_buf) {
        free_columns(columns, cols_count);
        return 1;
    }

    int paused = 0;
    int stride = col_gap + 1;

    while (!g_stop) {
        if (g_resized) {
            g_resized = 0;
            int new_rows = 24, new_cols = 80;
            get_term_size(&new_rows, &new_cols);
            if (new_rows != rows || new_cols != cols_count) {
                Column *next = alloc_columns(new_rows, new_cols, &rng);
                if (next) {
                    free_columns(columns, cols_count);
                    columns = next;
                    rows = new_rows;
                    cols_count = new_cols;
                    const char clr[] = "\x1b[0m\x1b[2J";
                    ssize_t unused = write(STDOUT_FILENO, clr, sizeof(clr) - 1);
                    (void)unused;
                }
            }
        }

        if (!paused) {
            size_t len = 0;

            for (int c = 0; c < cols_count; c += stride) {
                Column *col = &columns[c];
                col->tick++;
                if (col->tick >= col->speed) {
                    col->tick = 0;
                    col->head++;

                    int tail = col->head - col->length;
                    if (tail >= rows) {
                        /* Erase any remaining bottom-edge trail cells before resetting */
                        for (int r = col->prev_tail; r < rows; r++) {
                            if (r >= 0 && len + 32u < frame_cap) {
                                int n = snprintf(frame_buf + len, frame_cap - len,
                                                 "\x1b[%d;%dH\x1b[0m ", r + 1, c + 1);
                                if (n > 0) len += (size_t)n;
                            }
                        }
                        init_column(col, rows, &rng, 0);
                        continue;
                    }

                    /* Ensure frame buffer stays well ahead of worst-case column output */
                    size_t needed = (size_t)rows * 32u + 256u;
                    if (len + needed > frame_cap) {
                        size_t new_cap = frame_cap * 2u;
                        if (new_cap < len + needed) {
                            new_cap = len + needed;
                        }
                        char *grown = realloc(frame_buf, new_cap);
                        if (grown) {
                            frame_buf = grown;
                            frame_cap = new_cap;
                        }
                    }

                    /* Erase old tail cells left behind since previous frame */
                    for (int r = col->prev_tail; r <= tail - 1; r++) {
                        if (r >= 0 && r < rows) {
                            int n = snprintf(frame_buf + len, frame_cap - len,
                                             "\x1b[%d;%dH\x1b[0m ", r + 1, c + 1);
                            if (n > 0) len += (size_t)n;
                        }
                    }

                    /* Render active trail from head upward */
                    int top = tail > 0 ? tail : 0;
                    int bot = col->head < rows - 1 ? col->head : rows - 1;
                    for (int r = top; r <= bot; r++) {
                        int age = col->head - r;
                        /* Leading head updates glyph; ~4% of active trail cells flicker */
                        if (age == 0 || (rng_next(&rng) % 25u) == 0u) {
                            col->cells[r] = pick_glyph(&rng);
                        }
                        const char *color = color_for_age(age, col->length);
                        const char *glyph = GLYPHS[col->cells[r]];
                        int n = snprintf(frame_buf + len, frame_cap - len,
                                         "\x1b[%d;%dH%s%s", r + 1, c + 1, color, glyph);
                        if (n > 0) len += (size_t)n;
                    }

                    col->prev_head = col->head;
                    col->prev_tail = tail;
                } else {
                    /* Even on intermediate ticks, occasionally shimmer visible trail glyphs */
                    int tail = col->head - col->length;
                    int top = tail > 0 ? tail : 0;
                    int bot = col->head < rows - 1 ? col->head : rows - 1;
                    for (int r = top; r < bot; r++) {
                        if ((rng_next(&rng) % 50u) == 0u) {
                            if (len + 64u > frame_cap) {
                                size_t new_cap = frame_cap * 2u;
                                char *grown = realloc(frame_buf, new_cap);
                                if (grown) {
                                    frame_buf = grown;
                                    frame_cap = new_cap;
                                }
                            }
                            col->cells[r] = pick_glyph(&rng);
                            int age = col->head - r;
                            const char *color = color_for_age(age, col->length);
                            const char *glyph = GLYPHS[col->cells[r]];
                            int n = snprintf(frame_buf + len, frame_cap - len,
                                             "\x1b[%d;%dH%s%s", r + 1, c + 1, color, glyph);
                            if (n > 0) len += (size_t)n;
                        }
                    }
                }
            }

            if (len > 0) {
                size_t written = 0;
                while (written < len && !g_stop) {
                    ssize_t w = write(STDOUT_FILENO, frame_buf + written, len - written);
                    if (w < 0) {
                        if (errno == EINTR) continue;
                        g_stop = 1;
                        break;
                    }
                    written += (size_t)w;
                }
            }
        }

        /* Sleep up to frame delay while waking immediately on keyboard input */
        long delay_us = 18000L + (long)speed_preset * 7000L; /* ~25ms..81ms */
        fd_set rfds;
        struct timeval tv;
        tv.tv_sec = delay_us / 1000000L;
        tv.tv_usec = delay_us % 1000000L;
        FD_ZERO(&rfds);
        FD_SET(STDIN_FILENO, &rfds);
        int sel = select(STDIN_FILENO + 1, &rfds, NULL, NULL, &tv);
        if (sel > 0 && FD_ISSET(STDIN_FILENO, &rfds)) {
            char ch = 0;
            ssize_t nr = read(STDIN_FILENO, &ch, 1);
            if (nr > 0) {
                if (screensaver) {
                    drain_pending_input();
                    break;
                }
                if (ch == 'q' || ch == 'Q' || ch == 3 || ch == 27) {
                    drain_pending_input();
                    break;
                } else if (ch == ' ') {
                    paused = !paused;
                } else if (ch >= '1' && ch <= '9') {
                    speed_preset = ch - '0';
                } else if (ch == '+' || ch == '=') {
                    if (speed_preset > 1) speed_preset--;
                } else if (ch == '-' || ch == '_') {
                    if (speed_preset < 9) speed_preset++;
                }
            }
        }
    }

    free(frame_buf);
    free_columns(columns, cols_count);
    restore_terminal();
    return 0;
}
