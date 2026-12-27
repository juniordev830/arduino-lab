#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../experiments/button-debounce/debounce.h"

/*
 * Replay raw INPUT_PULLUP readings without an Arduino board.
 * Usage: ./debounce_sim [--threshold-ms 35] [--summary]
 * Input: timestamp-ms 0|1 (one sample per line).
 */
static int read_u32(const char *text, uint32_t *value) {
    if (text[0] == '\0') return 0;
    for (const char *p = text; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9') return 0;
    }
    errno = 0;
    char *end = NULL;
    unsigned long long n = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || n > UINT32_MAX) return 0;
    *value = (uint32_t)n;
    return 1;
}

/* Read one bounded text line, rejecting embedded NUL instead of silently
 * treating it as the end of a C string. Keep streaming semantics. */
static int read_line(char *line, size_t capacity) {
    size_t used = 0u;
    int ch;
    while ((ch = fgetc(stdin)) != EOF) {
        if (ch == 0) return -2;
        if (ch == '\n') break;
        if (used >= capacity - 2u) return -1;
        line[used++] = (char)ch;
    }
    if (ch == EOF && ferror(stdin)) return -3;
    if (ch == EOF && used == 0u) return 0;
    line[used] = '\0';
    return 1;
}

int main(int argc, char **argv) {
    uint32_t threshold_ms = 35u;
    int summary = 0, threshold_set = 0;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--summary") == 0 && !summary) {
            summary = 1;
        } else if (strcmp(argv[i], "--threshold-ms") == 0 && !threshold_set &&
                   i + 1 < argc && read_u32(argv[i + 1], &threshold_ms) &&
                   threshold_ms >= 1u && threshold_ms <= 10000u) {
            threshold_set = 1;
            ++i;
        } else {
            fputs("Usage: debounce_sim [--threshold-ms 1..10000] [--summary]\n", stderr);
            return 2;
        }
    }

    DebounceState state;
    debounce_init(&state, 1u, 0u);
    uint8_t previous_level = 1u;
    uint32_t previous_ms = 0u;
    int saw_sample = 0;
    char line[256];
    unsigned line_number = 0u;
    uint64_t samples = 0u, pressed = 0u, released = 0u;

    int line_result;
    while ((line_result = read_line(line, sizeof line)) != 0) {
        uint32_t timestamp_ms, raw_level;
        ++line_number;
        if (line_result == -1) {
            fprintf(stderr, "Line %u is too long\n", line_number);
            return 2;
        }
        if (line_result == -2) {
            fprintf(stderr, "Invalid sample at line %u (use: millis 0|1)\n", line_number);
            return 2;
        }
        if (line_result == -3) {
            fputs("Failed to read samples\n", stderr);
            return 1;
        }
        char *sample = line;
        while (isspace((unsigned char)*sample)) ++sample;
        if (*sample == '\0' || *sample == '#') continue;
        /* Split complete tokens, not width-limited scanf fields: a long
         * timestamp must not be mistaken for two adjacent tokens. */
        char *timestamp_text = strtok(sample, " \t\r\v\f");
        char *level_text = strtok(NULL, " \t\r\v\f");
        if (!timestamp_text || !level_text || strtok(NULL, " \t\r\v\f") ||
            !read_u32(timestamp_text, &timestamp_ms) ||
            !read_u32(level_text, &raw_level) || raw_level > 1u) {
            fprintf(stderr, "Invalid sample at line %u (use: millis 0|1)\n", line_number);
            return 2;
        }

        /* Unsigned delta supports millis() wraparound; reject backward samples. */
        if (saw_sample && (uint32_t)(timestamp_ms - previous_ms) > UINT32_MAX / 2u) {
            fprintf(stderr, "Timestamps out of order at line %u\n", line_number);
            return 2;
        }
        if (summary) {
            if (samples == UINT64_MAX) {
                fputs("Sample count limit reached\n", stderr);
                return 2;
            }
            ++samples;
        }
        saw_sample = 1;
        previous_ms = timestamp_ms;

        uint8_t stable = debounce_update(
            &state, (uint8_t)raw_level, timestamp_ms, threshold_ms
        );
        if (stable != previous_level) {
            if (summary) {
                if (stable == 0u) ++pressed;
                else ++released;
            } else if (printf("%" PRIu32 " %s\n", timestamp_ms,
                       stable == 0u ? "PRESSED" : "RELEASED") < 0 ||
                fflush(stdout) == EOF) {
                fputs("Failed to write events\n", stderr);
                return 1;
            }
            previous_level = stable;
        }
    }

    if (ferror(stdin)) {
        fputs("Failed to read samples\n", stderr);
        return 1;
    }
    if (summary &&
        (printf("samples=%" PRIu64 " pressed=%" PRIu64 " released=%" PRIu64 "\n",
                samples, pressed, released) < 0 || fflush(stdout) == EOF)) {
        fputs("Failed to write summary\n", stderr);
        return 1;
    }
    return 0;
}
