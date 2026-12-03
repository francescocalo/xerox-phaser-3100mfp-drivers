/*
 * rastertosag-gdi.c
 *
 * Native macOS (Apple Silicon / Intel) and Linux CUPS raster filter for
 * SAG-GDI printers (Xerox Phaser 3100MFP, Ricoh Aficio SP 1000S / SP 1100S).
 *
 * Derived from the original open-source Python rastertosag-gdi filter
 * Copyright (C) 2011 palz <paalzza@gmail.com> (OpenPrinting / Debian Printing Team)
 * Native C port & macOS 8-bit Floyd-Steinberg dithering (2026).
 *
 * License: GPL-2.0-or-later
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef struct {
    const char *name;
    uint16_t width;
    uint16_t height;
    uint8_t index;
} SagFormat;

static const SagFormat kFormats[] = {
    { "A4",      0x129A, 0x1A7A, 0x00 },
    { "A5",      0x0CE2, 0x1276, 0x04 },
    { "A6",      0x08E9, 0x0CBE, 0x0E },
    { "Letter",  0x1324, 0x18DC, 0x01 },
    { "Legal",   0x1324, 0x1FE4, 0x02 },
    { "B5",      0x1006, 0x16CC, 0x05 },
    { "JIS_B5",  0x1006, 0x16CC, 0x05 },
    { "B5_ISO",  0x1006, 0x16CC, 0x05 },
    { "B6",      0x0B14, 0x0FE2, 0x0D },
    { "JIS_B6",  0x0B14, 0x0FE2, 0x0D },
    { "B6_ISO",  0x0B14, 0x0FE2, 0x0D },
    { "Monarch",    0x0850, 0x10A8, 0x08 },
    { "EnvMonarch", 0x0850, 0x10A8, 0x08 },
    { "Monarch_Envelope", 0x0850, 0x10A8, 0x08 },
};

static const SagFormat *find_format(const char *name, uint32_t pt_w, uint32_t pt_h) {
    if (name && name[0]) {
        for (size_t i = 0; i < sizeof(kFormats) / sizeof(kFormats[0]); i++) {
            if (strcmp(kFormats[i].name, name) == 0) {
                return &kFormats[i];
            }
        }
    }
    /* Fallback: match by PageSize in points if cupsPageSizeName was empty */
    if (pt_w > 0 && pt_h > 0) {
        if (pt_w >= 605 && pt_w <= 620 && pt_h >= 785 && pt_h <= 800) return &kFormats[3]; /* Letter */
        if (pt_w >= 605 && pt_w <= 620 && pt_h >= 1000 && pt_h <= 1015) return &kFormats[4]; /* Legal */
        if (pt_w >= 415 && pt_w <= 425 && pt_h >= 590 && pt_h <= 600) return &kFormats[1]; /* A5 */
        if (pt_w >= 292 && pt_w <= 302 && pt_h >= 415 && pt_h <= 425) return &kFormats[2]; /* A6 */
        if (pt_w >= 510 && pt_w <= 525 && pt_h >= 720 && pt_h <= 735) return &kFormats[5]; /* B5 */
        if (pt_w >= 355 && pt_w <= 370 && pt_h >= 510 && pt_h <= 525) return &kFormats[8]; /* B6 */
        if (pt_w >= 274 && pt_w <= 284 && pt_h >= 535 && pt_h <= 545) return &kFormats[11]; /* Monarch */
    }
    return &kFormats[0]; /* Default: A4 */
}

static uint32_t read_u32(const uint8_t *p, int big_endian) {
    if (big_endian) {
        return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
               ((uint32_t)p[2] << 8)  | (uint32_t)p[3];
    }
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void write_u16_le(FILE *out, uint16_t v) {
    uint8_t b[2] = { (uint8_t)(v & 0xFF), (uint8_t)((v >> 8) & 0xFF) };
    fwrite(b, 1, 2, out);
}

static void write_u16_be(FILE *out, uint16_t v) {
    uint8_t b[2] = { (uint8_t)((v >> 8) & 0xFF), (uint8_t)(v & 0xFF) };
    fwrite(b, 1, 2, out);
}

static void write_u32_le(FILE *out, uint32_t v) {
    uint8_t b[4] = {
        (uint8_t)(v & 0xFF),
        (uint8_t)((v >> 8) & 0xFF),
        (uint8_t)((v >> 16) & 0xFF),
        (uint8_t)((v >> 24) & 0xFF)
    };
    fwrite(b, 1, 4, out);
}

static void write_u32_be(FILE *out, uint32_t v) {
    uint8_t b[4] = {
        (uint8_t)((v >> 24) & 0xFF),
        (uint8_t)((v >> 16) & 0xFF),
        (uint8_t)((v >> 8) & 0xFF),
        (uint8_t)(v & 0xFF)
    };
    fwrite(b, 1, 4, out);
}

/* SAG-GDI block buffer (max payload 255 bytes per 0x0012 block) */
typedef struct {
    FILE *out;
    uint8_t buf[256];
    size_t len;
    int current_line_len;
} SagWriter;

static void sag_begin_document(SagWriter *w) {
    static const char header[] =
        ") SAG-GDI RL;0;0;Comment Copyright Sagem Communication 2005. Version 1.0.0.0";
    fwrite(header, 1, 76, w->out);
    uint8_t crlf[2] = { 0x0D, 0x0A };
    fwrite(crlf, 1, 2, w->out);
    write_u16_be(w->out, 0x1000);
    write_u16_be(w->out, 0x0200);
    write_u32_be(w->out, 0);
}

static void sag_end_document(SagWriter *w) {
    write_u16_be(w->out, 0x1400);
    write_u16_be(w->out, 0);
    write_u16_be(w->out, 0);
}

static void sag_begin_page(SagWriter *w, const SagFormat *fmt,
                           uint32_t media_position, uint8_t media_type,
                           uint8_t numcopies, uint8_t toner_economy) {
    write_u32_le(w->out, 0x000F0011);
    write_u32_le(w->out, media_position);
    write_u16_le(w->out, 0x0404);
    write_u16_le(w->out, 0x0000);
    write_u16_le(w->out, fmt->width);
    write_u16_le(w->out, fmt->height);
    uint8_t tail[5] = {
        fmt->index,
        media_type,
        numcopies,
        0x00,
        toner_economy ? 1 : 0
    };
    fwrite(tail, 1, 5, w->out);
    w->len = 0;
    w->current_line_len = 0;
}

static void sag_flush_block(SagWriter *w) {
    write_u16_le(w->out, 0x0012);
    write_u16_le(w->out, (uint16_t)w->len);
    write_u16_le(w->out, 0x0000);
    if (w->len > 0) {
        fwrite(w->buf, 1, w->len, w->out);
    }
    w->len = 0;
}

static void sag_end_page(SagWriter *w) {
    sag_flush_block(w);
    write_u16_be(w->out, 0x1300);
    write_u16_be(w->out, 0);
    write_u16_be(w->out, 0);
}

static void sag_write_run(SagWriter *w, int col, int length) {
    while (length > 0) {
        /* Max representable run in 2 bytes: 63 + 255*64 = 16383 */
        int chunk = length > 16383 ? 16383 : length;
        uint8_t color_bit = col ? 0x40 : 0x00;
        uint8_t first_byte = (uint8_t)(chunk % 64);
        uint8_t second_byte = (uint8_t)(chunk / 64);
        uint8_t two_bytes_bit = second_byte ? 0x80 : 0x00;
        size_t need = second_byte ? 2 : 1;

        if (w->len + need > 0xFF) {
            sag_flush_block(w);
        }
        w->buf[w->len++] = (uint8_t)(two_bytes_bit | color_bit | first_byte);
        if (second_byte) {
            w->buf[w->len++] = second_byte;
        }
        w->current_line_len += chunk;
        length -= chunk;
    }
}

static void sag_fill_line(SagWriter *w, int target_width) {
    int rem = target_width - w->current_line_len;
    if (rem > 0) {
        sag_write_run(w, 0, rem);
    }
    w->current_line_len = 0;
}

static int read_exact(FILE *in, uint8_t *buf, size_t n) {
    size_t got = 0;
    while (got < n) {
        size_t r = fread(buf + got, 1, n - got, in);
        if (r == 0) {
            return got == 0 ? 0 : -1;
        }
        got += r;
    }
    return 1;
}

static int option_is_on(const char *options, const char *key) {
    if (!options || !key) return 0;
    size_t klen = strlen(key);
    const char *p = options;
    while ((p = strstr(p, key)) != NULL) {
        if ((p == options || isspace((unsigned char)p[-1])) && p[klen] == '=') {
            const char *v = p + klen + 1;
            if (strncmp(v, "On", 2) == 0 || strncmp(v, "True", 4) == 0 ||
                strncmp(v, "true", 4) == 0 || v[0] == '1') {
                return 1;
            }
        }
        p += klen;
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 6) {
        fprintf(stderr, "ERROR: Usage: %s job-id user title copies options [file]\n", argv[0]);
        return 1;
    }

    int numcopies = atoi(argv[4]);
    if (numcopies < 1) numcopies = 1;
    if (numcopies > 255) numcopies = 255;

    const char *options = argv[5];
    uint8_t toner_economy = (uint8_t)(option_is_on(options, "EcoTonerMode") ? 1 : 0);

    FILE *in = stdin;
    if (argc > 6 && strcmp(argv[6], "-") != 0 && strcmp(argv[6], ".") != 0) {
        in = fopen(argv[6], "rb");
        if (!in) {
            fprintf(stderr, "ERROR: Unable to open input file %s\n", argv[6]);
            return 1;
        }
    }

    uint8_t sync[4];
    if (read_exact(in, sync, 4) != 1) {
        fprintf(stderr, "ERROR: Empty CUPS raster stream\n");
        if (in != stdin) fclose(in);
        return 1;
    }

    int big_endian = 0;
    int version = 0;
    if (memcmp(sync, "RaS", 3) == 0) {
        big_endian = 1;
        version = sync[3] - '0';
        if (sync[3] == 't') version = 1; /* "RaSt" = v1 BE */
    } else if (memcmp(sync + 1, "SaR", 3) == 0) {
        big_endian = 0;
        version = sync[0] - '0';
    } else if (memcmp(sync, "tSaR", 4) == 0) {
        big_endian = 0;
        version = 1;
    } else {
        fprintf(stderr, "ERROR: Invalid CUPS raster sync word: %02x %02x %02x %02x\n",
                sync[0], sync[1], sync[2], sync[3]);
        if (in != stdin) fclose(in);
        return 1;
    }

    size_t hdr_len = (version == 1) ? 420 : 1796;
    uint8_t hdr_buf[1796];

    SagWriter writer;
    memset(&writer, 0, sizeof(writer));
    writer.out = stdout;

    sag_begin_document(&writer);

    int page_num = 0;
    while (1) {
        int r = read_exact(in, hdr_buf, hdr_len);
        if (r == 0) break; /* EOF */
        if (r < 0) {
            fprintf(stderr, "ERROR: Truncated CUPS raster page header\n");
            break;
        }

        uint32_t media_pos      = read_u32(hdr_buf + 324, big_endian);
        uint32_t page_pt_w      = read_u32(hdr_buf + 352, big_endian);
        uint32_t page_pt_h      = read_u32(hdr_buf + 356, big_endian);
        uint32_t cups_width     = read_u32(hdr_buf + 372, big_endian);
        uint32_t cups_height    = read_u32(hdr_buf + 376, big_endian);
        uint32_t cups_media_typ = read_u32(hdr_buf + 380, big_endian);
        uint32_t bpp            = read_u32(hdr_buf + 388, big_endian);
        uint32_t bytes_per_line = read_u32(hdr_buf + 392, big_endian);
        uint32_t color_space    = read_u32(hdr_buf + 400, big_endian);

        char page_size_name[65];
        memset(page_size_name, 0, sizeof(page_size_name));
        if (version > 1) {
            memcpy(page_size_name, hdr_buf + 1732, 64);
            page_size_name[64] = '\0';
        }

        const SagFormat *fmt = find_format(page_size_name, page_pt_w, page_pt_h);
        page_num++;

        fprintf(stderr, "PAGE: %d %d\n", page_num, numcopies);
        fprintf(stderr, "DEBUG: Page %d: size=%s (%ux%u), raster=%ux%u, bpp=%u, bpl=%u, cs=%u\n",
                page_num, fmt->name, fmt->width, fmt->height,
                cups_width, cups_height, bpp, bytes_per_line, color_space);

        sag_begin_page(&writer, fmt, media_pos, (uint8_t)(cups_media_typ & 0xFF),
                       (uint8_t)numcopies, toner_economy);

        uint8_t *line_buf = (uint8_t *)malloc(bytes_per_line);
        uint8_t *mono_line = (uint8_t *)malloc(fmt->width);
        int *err_curr = NULL;
        int *err_next = NULL;

        if (!line_buf || !mono_line) {
            fprintf(stderr, "ERROR: Out of memory\n");
            free(line_buf);
            free(mono_line);
            if (in != stdin) fclose(in);
            return 1;
        }

        if (bpp == 8) {
            err_curr = (int *)calloc(fmt->width + 2, sizeof(int));
            err_next = (int *)calloc(fmt->width + 2, sizeof(int));
        }

        uint32_t draw_w = cups_width < fmt->width ? cups_width : fmt->width;
        uint32_t draw_h = cups_height < fmt->height ? cups_height : fmt->height;

        /* ColorSpace 3 = Black (1=black, 0=white for 1bpp; 255=black, 0=white for 8bpp)
         * ColorSpace 0/18 = Gray/sGray (0=black, 1=white for 1bpp; 0=black, 255=white for 8bpp) */
        int invert_gray = (color_space == 0 || color_space == 18);

        for (uint32_t y = 0; y < cups_height; y++) {
            if (read_exact(in, line_buf, bytes_per_line) != 1) {
                fprintf(stderr, "ERROR: Truncated raster line %u\n", y);
                break;
            }
            if (y >= draw_h) {
                continue; /* Drain remaining lines of page */
            }

            if (bpp == 1) {
                for (uint32_t x = 0; x < draw_w; x++) {
                    int bit = (line_buf[x >> 3] >> (7 - (x & 7))) & 1;
                    mono_line[x] = (uint8_t)(invert_gray ? (bit ^ 1) : bit);
                }
            } else if (bpp == 8 && err_curr && err_next) {
                memset(err_next, 0, (fmt->width + 2) * sizeof(int));
                for (uint32_t x = 0; x < draw_w; x++) {
                    int blackness = invert_gray ? (255 - line_buf[x]) : line_buf[x];
                    int val = blackness + err_curr[x + 1];
                    int out_px = (val >= 128) ? 1 : 0;
                    int err = val - (out_px ? 255 : 0);
                    mono_line[x] = (uint8_t)out_px;
                    err_curr[x + 2] += (err * 7) / 16;
                    err_next[x]     += (err * 3) / 16;
                    err_next[x + 1] += (err * 5) / 16;
                    err_next[x + 2] += (err * 1) / 16;
                }
                int *tmp = err_curr;
                err_curr = err_next;
                err_next = tmp;
            } else {
                /* Fallback for unexpected bpp: threshold first byte per pixel */
                uint32_t stride = bpp >= 8 ? (bpp / 8) : 1;
                for (uint32_t x = 0; x < draw_w; x++) {
                    uint8_t v = (x * stride < bytes_per_line) ? line_buf[x * stride] : 0;
                    mono_line[x] = (uint8_t)(invert_gray ? (v < 128) : (v >= 128));
                }
            }

            if (draw_w > 0) {
                int last_col = mono_line[0];
                uint32_t run_start = 0;
                for (uint32_t x = 1; x < draw_w; x++) {
                    if (mono_line[x] != last_col) {
                        sag_write_run(&writer, last_col, (int)(x - run_start));
                        last_col = mono_line[x];
                        run_start = x;
                    }
                }
                sag_write_run(&writer, last_col, (int)(draw_w - run_start));
            }
            sag_fill_line(&writer, fmt->width);
        }

        for (uint32_t y = draw_h; y < fmt->height; y++) {
            sag_fill_line(&writer, fmt->width);
        }

        sag_end_page(&writer);

        free(err_curr);
        free(err_next);
        free(mono_line);
        free(line_buf);
    }

    sag_end_document(&writer);
    fflush(stdout);

    if (in != stdin) fclose(in);
    return 0;
}
