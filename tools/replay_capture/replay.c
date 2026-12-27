/*
 * Linux replay tool for the Pico Constellation FSK receiver.
 *
 * Feeds a recorded ADC capture directly into the real Peregrine decoder
 * chain (FSK -> bit stuffer unwise -> byte assembler -> packet decoder)
 * and prints the CRC-valid packets it finds.
 *
 * This does not run the Pico ADC/USB/network/orchestrator. It replaces only
 * the sample source with a file and keeps the actual decoding code.
 *
 * Build:
 *   make
 * Run:
 *   ./replay_capture capture.dat              # 500 baud, 48000 Hz, threshold 0.10
 *   ./replay_capture capture.dat 500 48000 0 0.10
 *   ./replay_capture capture.raw 500 48000 1 0.10   # uint16 .raw
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>

#include "decoding/decoder.h"
#include "decoding/fsk_decoder.h"
#include "decoding/byte_assembler.h"
#include "interface/pconfig.h"
#include "c-logger.h"

static void print_packet_detailed(const packet_t *p, int index, size_t near_sample, int fs)
{
    printf("PACKET %d at ~sample %zu (%.3f s): src=0x%02X dst=0x%02X id=%u ttl=%u type=%u len=%u crc=0x%04X\n",
           index, near_sample, (double)near_sample / (double)fs,
           p->content.src_addr, p->content.dest_addr, p->content.id,
           p->content.ttl, p->content.type, p->content.payload_length, p->content.crc);
    printf("  hex:");
    for (int i = 0; i < p->content.payload_length; i++) printf(" %02X", p->content.payload[i]);
    printf("\n  asc:");
    for (int i = 0; i < p->content.payload_length; i++) {
        unsigned char c = p->content.payload[i];
        putchar(isprint(c) ? c : '.');
    }
    printf("\n");
}

static uint16_t clamp_code(float v)
{
    if (v <= 0.0f) return 0;
    if (v >= 4095.0f) return 4095;
    return (uint16_t)(v + 0.5f);
}

static int drain_and_print(decoder_handle_t *dec, int *packets, size_t near_sample, int fs)
{
    int guard = 0;
    while ((circular_buffer_count(&dec->input_buffer) > 0 || dec->state != DECODER_STATE_IDLE) && guard++ < 100000) {
        if (decoder_task(dec) != 0) return -1;
    }
    while (decoder_has_packet(dec)) {
        packet_t p;
        if (decoder_get_packet(dec, &p) != 0) break;
        print_packet_detailed(&p, *packets, near_sample, fs);
        (*packets)++;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr,
                "usage: %s capture.dat [baud=500] [sample_rate=48000] [uint16=0] [threshold=0.10]\n"
                "  .dat is headerless little-endian float32 ADC codes (recorder format)\n"
                "  .raw is little-endian uint16; pass 1 as the 4th argument\n",
                argv[0]);
        return 2;
    }

    const char *path = argv[1];
    int baud = argc > 2 ? atoi(argv[2]) : 500;
    int fs = argc > 3 ? atoi(argv[3]) : 48000;
    int as_uint16 = argc > 4 ? atoi(argv[4]) : 0;
    float threshold = argc > 5 ? atof(argv[5]) : pconfigFSK_POWER_THRESHOLD;

    if (baud <= 0 || fs <= 0) {
        fprintf(stderr, "invalid baud/sample rate\n");
        return 2;
    }
    int sps = fs / baud;
    if (sps <= 0) {
        fprintf(stderr, "baud/sample rate produces zero samples per symbol\n");
        return 2;
    }

    /* The recorder .dat is float32; .raw is uint16. Detect .raw by extension
       unless the user explicitly passed 0/1. */
    const char *ext = strrchr(path, '.');
    if (argc < 5 && ext && strcmp(ext, ".raw") == 0) as_uint16 = 1;

    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); return 1; }
    if (fseek(f, 0, SEEK_END) != 0) { perror("fseek"); return 1; }
    long sz = ftell(f);
    rewind(f);
    if (sz <= 0) { fprintf(stderr, "empty file\n"); return 1; }

    size_t n = (size_t)sz / (as_uint16 ? sizeof(uint16_t) : sizeof(float));
    uint16_t *samples = malloc(n * sizeof(*samples));
    float *tmp = NULL;
    if (!samples) { perror("malloc"); return 1; }
    if (as_uint16) {
        if (fread(samples, sizeof(uint16_t), n, f) != n) { fprintf(stderr, "short read\n"); return 1; }
    } else {
        tmp = malloc(n * sizeof(*tmp));
        if (!tmp) { perror("malloc"); return 1; }
        if (fread(tmp, sizeof(float), n, f) != n) { fprintf(stderr, "short read\n"); return 1; }
        for (size_t i = 0; i < n; i++) samples[i] = clamp_code(tmp[i]);
    }
    fclose(f);
    free(tmp);

    fprintf(stderr,
            "Replay: %s samples=%zu fs=%d baud=%d sps=%d threshold=%.3f\n"
            "pconfig: baud=%d fs=%d (decoder is explicitly configured with the CLI values)\n",
            path, n, fs, baud, sps, threshold,
            pconfigBAUD_RATE, pconfigSAMPLE_RATE_HZ);
    if (baud != pconfigBAUD_RATE || fs != pconfigSAMPLE_RATE_HZ) {
        fprintf(stderr,
                "NOTE: pconfig does not match the CLI. Make sure the firmware build that "
                "produced this capture used the same baud/sample rate.\n");
    }
    log_init(LOG_LEVEL_WARN);

    fsk_decoder_handle_t fsk;
    byte_assembler_handle_t ba;
    decoder_handle_t dec;

    fsk_decoder_init(&fsk);
    fsk_decoder_set_symbol_sample_size(&fsk, (size_t)sps, 32);
    fsk_decoder_set_sample_rate(&fsk, fs);
    fsk_decoder_set_frequencies(&fsk, 1200.0f, 2200.0f);
    fsk_decoder_set_power_threshold(&fsk, threshold);

    byte_assembler_init(&ba);
    byte_assembler_set_preamble(&ba, 0xABBA);

    decoder_init(&dec);
    decoder_set_bit_decoder(&dec, BIT_DECODER_FSK, &fsk);
    decoder_set_byte_decoder(&dec, BYTE_DECODER_BIT_STUFFING, &ba);

    /* decoder_init() leaves the decoder in INITIALIZING; run it once to
       allocate buffers and let the FSK decoder build its filters. */
    int init_guard = 0;
    while (decoder_busy(&dec) && init_guard++ < 1000) {
        if (decoder_task(&dec) != 0) {
            fprintf(stderr, "decoder init task failed\n");
            return 1;
        }
    }

    const size_t chunk = 512;
    size_t off = 0;
    int packets = 0;

    while (off < n) {
        size_t m = n - off;
        if (m > chunk) m = chunk;
        if (decoder_process_samples(&dec, samples + off, m) != 0) {
            fprintf(stderr, "decoder_process_samples failed\n");
            return 1;
        }
        off += m;

        if (drain_and_print(&dec, &packets, off, fs) != 0) {
            fprintf(stderr, "decoder task failed\n");
            return 1;
        }
    }

    if (drain_and_print(&dec, &packets, n, fs) != 0) {
        fprintf(stderr, "final drain failed\n");
        return 1;
    }

    printf("RESULT: %d packet(s) decoded from %zu samples (%s, %d baud, %d Hz, threshold %.3f)\n",
           packets, n, path, baud, fs, threshold);
    free(samples);
    return packets ? 0 : 3;
}