#ifndef REDE_NATIVE_PCM187_H
#define REDE_NATIVE_PCM187_H
#include "../../userland/shell32/pcm.h"
/* Kernel-only, all calls serialized by the supervisor/idle path. */
int pcm187_available(void);
void pcm187_poll(void);
int pcm187_call(rede_pcm187 *, const int16_t *);
void pcm187_sid(const int16_t *, unsigned);
/* Internal diagnostic interface; the public Ring-3 ABI is unchanged. */
typedef struct {
    uint32_t backend, submitted, completed, peak, nonzero, errors, stalled;
    uint32_t queued, civ, lvi, picb, sr, master, pcm, test;
} pcm188_info;
void pcm188_snapshot(pcm188_info *info);
int pcm188_test_start(void);
void pcm188_tick(void);
/* Trusted module ABI: native identity-mapped DMA buffers stay resident. */
#define AUDIO189_SERVICE 10u
#define AUDIO189_ABI 2u
typedef struct {
    unsigned size,abi;
    int (*configure)(void *,void *,void *);
    int (*stop)(void);
    int (*available)(void);
    void (*poll)(void);
    int (*call)(rede_pcm187 *,const int16_t *);
    void (*sid)(const int16_t *,unsigned);
    void (*snapshot)(pcm188_info *);
    int (*test)(void);
    void (*tick)(void);
} audio189_service;
#ifdef PCM189_MODULE
int pcm189_configure(void *,void *,void *);
int pcm189_stop(void);
#else
int pcm189_bind(const audio189_service *);
int pcm190_dma(void *);
void pcm190_hda_mmio(void *);
int pcm189_available(void);
void pcm189_poll(void);
int pcm189_call(rede_pcm187 *,const int16_t *);
void pcm189_sid(const int16_t *,unsigned);
void pcm189_snapshot(pcm188_info *);
int pcm189_test(void);
void pcm189_tick(void);
#endif
#ifdef PCM189_CLIENT
#define pcm187_available pcm189_available
#define pcm187_poll pcm189_poll
#define pcm187_call pcm189_call
#define pcm187_sid pcm189_sid
#define pcm188_snapshot pcm189_snapshot
#define pcm188_test_start pcm189_test
#define pcm188_tick pcm189_tick
#endif
#endif
