#ifndef REDE_PCM187_H
#define REDE_PCM187_H
#include "abi.h"
/* Interleaved signed little-endian 16-bit stereo, fixed 48000 Hz.
 * Nonblocking: returns accepted frames, 0 when full, REDE54_ERR if absent.
 * QUERY returns backend id and currently queued DMA buffers. No user pointer
 * or user-supplied physical address reaches the driver. */
#define REDE_PCM187 0x014fu
#define PCM187_ABI 1u
#define PCM187_RATE 48000u
#define PCM187_FRAMES 480u
#define PCM187_QUERY 0u
#define PCM187_WRITE 1u
#define PCM187_AC97 1u
/* Stage 189 extensions. queued is kernel-owned source ID on input to the
 * driver for MIX_WRITE/PENDING/CLOSE; never trust a ring-3 source ID. */
#define PCM189_MIX_WRITE 2u
#define PCM189_PENDING 3u
#define PCM189_CLOSE 4u
#define PCM189_VOLUME 5u /* frames = 0..100, or UINT32_MAX to query */
#define PCM189_TEST 6u
#define PCM189_STATUS 7u /* accepted=completed, queued=submitted, frames=peak */
#define PCM189_PAULA_SET 8u /* accepted=channel, backend=period, errors=volume, queued=loop */
/* Stage 190: volume packed L/R percentages, bit 16 mute. Query UINT32_MAX.
 * STREAM_CTL: current process; SOURCE_CTL/LIST: global mixer panel.
 * READ is nonblocking stereo capture, returned through a checked user buffer. */
#define PCM190_STREAM_CTL 9u
#define PCM190_MASTER_CTL 10u
#define PCM190_SOURCE_LIST 11u
#define PCM190_SOURCE_CTL 12u
#define PCM190_CAPTURE_START 13u
#define PCM190_CAPTURE_READ 14u
#define PCM190_CAPTURE_STOP 15u
#define PCM190_MAX_OP PCM190_CAPTURE_STOP
#define PCM189_MAX_OP PCM190_MAX_OP
#define PCM190_GAIN_DEFAULT 0x6464u
#define PCM190_MUTE 0x10000u
#define PCM190_AC97 1u
#define PCM190_HDA 2u
typedef struct
{
    uint32_t version, op, buffer, frames, accepted, backend, queued, errors;
} rede_pcm187;
K32_API uint32_t RedePcmCall(rede_pcm187 *request);
#endif
