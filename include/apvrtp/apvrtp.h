/* SPDX-License-Identifier: BSD-2-Clause */
/* Copyright (c) 2026, Olaf Razzoli */

/*
 * apvrtp: RTP payload format for APV.
 *
 * Targets draft-ietf-avtcore-rtp-apv-01 (payload format) and RFC 9924
 * (bitstream).
 *
 * API DRAFT FOR REVIEW. Only apvrtp_version() and apvrtp_status_string()
 * are implemented.
 *
 * In scope: payload header, packetizer, depacketizer.
 * Out of scope: RTP header, reordering (jitter buffer), sockets, SDP. The
 * host stack owns these and passes sequence number, timestamp and marker
 * bit explicitly.
 *
 * Rules: no allocation after create(), no global state, no abort or assert
 * on input data. Malformed input yields an error code or a loss event.
 */

#ifndef APVRTP_APVRTP_H
#define APVRTP_APVRTP_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(APVRTP_STATIC)
#define APVRTP_API
#elif defined(_WIN32)
#if defined(APVRTP_BUILDING)
#define APVRTP_API __declspec(dllexport)
#else
#define APVRTP_API __declspec(dllimport)
#endif
#elif defined(__GNUC__)
#define APVRTP_API __attribute__((visibility("default")))
#else
#define APVRTP_API
#endif

#define APVRTP_VERSION_MAJOR 0
#define APVRTP_VERSION_MINOR 1
#define APVRTP_VERSION_PATCH 0

/* Returns "MAJOR.MINOR.PATCH" of the linked library. */
APVRTP_API const char *apvrtp_version(void);

typedef enum apvrtp_status {
    APVRTP_OK = 0,
    APVRTP_DONE = 1,              /* iteration finished, nothing returned */
    APVRTP_ERR_INVALID_ARG = -1,  /* caller error: NULL pointer, bad config */
    APVRTP_ERR_MALFORMED = -2,    /* input violates RFC 9924 or the draft */
    APVRTP_ERR_LIMIT = -3,        /* input exceeds a configured limit */
    APVRTP_ERR_NO_SPACE = -4,     /* output buffer too small */
    APVRTP_ERR_UNSUPPORTED = -5,  /* reserved value or unknown version */
    APVRTP_ERR_NO_MEMORY = -6
} apvrtp_status;

APVRTP_API const char *apvrtp_status_string(apvrtp_status status);

/* ---------------------------------------------------------------------- */
/* Constants                                                              */
/* ---------------------------------------------------------------------- */

#define APVRTP_CLOCK_RATE 90000       /* draft section 5.4 */
#define APVRTP_PAYLOAD_HEADER_SIZE 3  /* draft section 5.5, Figure 7 */
#define APVRTP_AU_SIZE_FIELD_SIZE 4   /* RFC 9924 Appendix A */

typedef enum apvrtp_mode {
    APVRTP_MODE_SIMPLE = 1,    /* OM = 01b, draft section 5.2 */
    APVRTP_MODE_LOW_DELAY = 2  /* OM = 10b, draft section 5.3 */
} apvrtp_mode;

/* PT values in simple mode. */
#define APVRTP_PT_SIMPLE_MIDDLE 0  /* neither first nor last payload of the AU */
#define APVRTP_PT_SIMPLE_LAST 1    /* last payload, or the only one */
#define APVRTP_PT_SIMPLE_FIRST 2   /* first payload of the AU */

/* PT values in low-delay mode. */
#define APVRTP_PT_LD_CONTINUATION 0  /* starts neither a PBU nor a tile_size */
#define APVRTP_PT_LD_PBU 1           /* starts a PBU */
#define APVRTP_PT_LD_TILE_SIZE 2     /* starts a tile_size field */

/* ---------------------------------------------------------------------- */
/* Payload header                                                         */
/* ---------------------------------------------------------------------- */

/*
 *  0                   1                   2
 *  0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 * |V=0|OM |PT |H|S|     FRAGMENT COUNTER (FC)     |
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 */
typedef struct apvrtp_payload_header {
    uint8_t version;              /* V, 0 for this draft */
    uint8_t mode;                 /* OM, apvrtp_mode */
    uint8_t type;                 /* PT, APVRTP_PT_* for the given mode */
    uint8_t header_repeated;      /* H, low-delay mode only */
    uint8_t static_header;        /* S */
    uint16_t fragments_remaining; /* FC, payloads left after this one */
} apvrtp_payload_header;

/*
 * Reads the payload header from the first APVRTP_PAYLOAD_HEADER_SIZE bytes.
 * Reserved V, OM or PT values return APVRTP_ERR_UNSUPPORTED with *out
 * filled in, so callers can log what they received.
 */
APVRTP_API apvrtp_status apvrtp_payload_header_read(
    const uint8_t *data, size_t size, apvrtp_payload_header *out);

APVRTP_API apvrtp_status apvrtp_payload_header_write(
    const apvrtp_payload_header *header, uint8_t *out, size_t size);

/* ---------------------------------------------------------------------- */
/* Packetizer                                                             */
/* ---------------------------------------------------------------------- */

typedef struct apvrtp_packetizer_config {
    apvrtp_mode mode;
    /*
     * Bytes available per RTP payload, payload header included: path MTU
     * minus IP, UDP, RTP (and SRTP) overhead.
     */
    size_t max_payload_size;
    /* Largest AU accepted by apvrtp_packetizer_begin(). */
    size_t max_au_size;
    /*
     * Low-delay mode: append a copy of the frame header to the last
     * payload of each tile and set H. Ignored in simple mode.
     */
    int repeat_frame_header;
} apvrtp_packetizer_config;

/* Fills defaults: simple mode, 1200-byte payloads, 64 MiB AUs. */
APVRTP_API void apvrtp_packetizer_config_init(apvrtp_packetizer_config *config);

typedef struct apvrtp_packetizer apvrtp_packetizer;

APVRTP_API apvrtp_status apvrtp_packetizer_create(
    const apvrtp_packetizer_config *config, apvrtp_packetizer **out);
APVRTP_API void apvrtp_packetizer_destroy(apvrtp_packetizer *packetizer);

/*
 * Starts packetizing one AU in raw bitstream format (RFC 9924 Appendix A):
 * the 32-bit au_size field followed by au_size bytes. Parses the AU, plans
 * the payload boundaries and computes FC for each payload.
 *
 * The buffer is not copied. It must stay valid and unchanged until
 * apvrtp_packetizer_next() returns APVRTP_DONE or begin() is called again.
 */
APVRTP_API apvrtp_status apvrtp_packetizer_begin(
    apvrtp_packetizer *packetizer, const uint8_t *data, size_t size);

typedef struct apvrtp_chunk {
    const uint8_t *data;
    size_t size;
} apvrtp_chunk;

/*
 * One RTP payload as a scatter list. Wire order: header, chunks[0],
 * chunks[1]. Chunks point into the AU buffer given to begin(); chunks[1]
 * is used only for a repeated frame header. Hosts that need a contiguous
 * buffer use apvrtp_payload_copy().
 */
typedef struct apvrtp_payload {
    uint8_t header[APVRTP_PAYLOAD_HEADER_SIZE];
    apvrtp_chunk chunks[2];
    unsigned chunk_count;
    size_t size;  /* header plus all chunks */
    int marker;   /* RTP M bit: set on the first payload of the AU */
} apvrtp_payload;

/*
 * Returns the next payload of the current AU, or APVRTP_DONE when the AU
 * is exhausted. The RTP timestamp is the same for all payloads of an AU
 * and is set by the host.
 */
APVRTP_API apvrtp_status apvrtp_packetizer_next(
    apvrtp_packetizer *packetizer, apvrtp_payload *out);

APVRTP_API apvrtp_status apvrtp_payload_copy(
    const apvrtp_payload *payload, uint8_t *out, size_t size, size_t *written);

/* ---------------------------------------------------------------------- */
/* Depacketizer                                                           */
/* ---------------------------------------------------------------------- */

typedef struct apvrtp_depacketizer_config {
    /* Reassembly buffer size, allocated once by create(). */
    size_t max_au_size;
} apvrtp_depacketizer_config;

/* Fills defaults: 64 MiB AUs. */
APVRTP_API void apvrtp_depacketizer_config_init(
    apvrtp_depacketizer_config *config);

typedef struct apvrtp_depacketizer apvrtp_depacketizer;

APVRTP_API apvrtp_status apvrtp_depacketizer_create(
    const apvrtp_depacketizer_config *config, apvrtp_depacketizer **out);
APVRTP_API void apvrtp_depacketizer_destroy(apvrtp_depacketizer *depacketizer);

/* RTP header fields the depacketizer needs, extracted by the host. */
typedef struct apvrtp_packet_info {
    uint16_t sequence;
    uint32_t timestamp;
    int marker;
} apvrtp_packet_info;

typedef enum apvrtp_event_type {
    APVRTP_EVENT_AU = 1,   /* a complete AU */
    APVRTP_EVENT_LOSS = 2  /* an AU was discarded */
} apvrtp_event_type;

typedef struct apvrtp_event {
    apvrtp_event_type type;
    uint32_t timestamp;
    /*
     * APVRTP_EVENT_AU: raw bitstream AU starting at the au_size field;
     * data + APVRTP_AU_SIZE_FIELD_SIZE is access_unit() starting with
     * 'aPv1'. Valid until the next push(), poll() or reset().
     * APVRTP_EVENT_LOSS: data is NULL, size is 0.
     */
    const uint8_t *data;
    size_t size;
    /* APVRTP_EVENT_LOSS: why the AU was discarded. */
    apvrtp_status reason;
} apvrtp_event;

/*
 * Feeds one RTP payload, payload header included. Payloads must arrive in
 * sequence order; reordering is the job of the jitter buffer upstream.
 * Sequence gaps, FC inconsistencies and malformed payloads do not fail the
 * call: they produce APVRTP_EVENT_LOSS. Errors are returned only for
 * invalid arguments.
 */
APVRTP_API apvrtp_status apvrtp_depacketizer_push(
    apvrtp_depacketizer *depacketizer, const apvrtp_packet_info *info,
    const uint8_t *payload, size_t size);

/* Returns the next pending event, or APVRTP_DONE when none is pending. */
APVRTP_API apvrtp_status apvrtp_depacketizer_poll(
    apvrtp_depacketizer *depacketizer, apvrtp_event *out);

/* Drops any partial AU and pending events, for example after a seek. */
APVRTP_API void apvrtp_depacketizer_reset(apvrtp_depacketizer *depacketizer);

#ifdef __cplusplus
}
#endif

#endif /* APVRTP_APVRTP_H */
