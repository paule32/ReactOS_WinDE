#ifndef REDE_WINMM189_H
#define REDE_WINMM189_H
#include <stdint.h>
#if defined(_WIN32)
#define MM_CALL __stdcall
#if defined(REDE_WINMM_BUILD)
#define MM_API __declspec(dllexport)
#else
#define MM_API __declspec(dllimport)
#endif
#else
#define MM_CALL
#define MM_API
#endif
#define MMSYSERR_NOERROR 0u
#define MMSYSERR_ERROR 1u
#define MMSYSERR_BADDEVICEID 2u
#define MMSYSERR_ALLOCATED 4u
#define MMSYSERR_INVALHANDLE 5u
#define MMSYSERR_NOTSUPPORTED 8u
#define MMSYSERR_INVALPARAM 11u
#define WAVERR_BADFORMAT 32u
#define WAVERR_STILLPLAYING 33u
#define WAVERR_UNPREPARED 34u
#define WHDR_DONE 1u
#define WHDR_PREPARED 2u
#define WHDR_INQUEUE 16u
#define WAVE_FORMAT_QUERY 1u
#define CALLBACK_NULL 0u
#define CALLBACK_FUNCTION 0x00030000u
#define WOM_OPEN 0x3bbu
#define WOM_CLOSE 0x3bcu
#define WOM_DONE 0x3bdu
#define WAVE_MAPPER 0xffffffffu
#pragma pack(push,1)
typedef struct { uint16_t wFormatTag,nChannels; uint32_t nSamplesPerSec,nAvgBytesPerSec; uint16_t nBlockAlign,wBitsPerSample,cbSize; } WAVEFORMATEX;
#pragma pack(pop)
typedef struct wavehdr { char *lpData; uint32_t dwBufferLength,dwBytesRecorded; uintptr_t dwUser; uint32_t dwFlags,dwLoops; struct wavehdr *lpNext; uintptr_t reserved; } WAVEHDR;
typedef void *HWAVEOUT;
MM_API uint32_t MM_CALL waveOutOpen(HWAVEOUT *,uint32_t,const WAVEFORMATEX *,uintptr_t,uintptr_t,uint32_t);
MM_API uint32_t MM_CALL waveOutPrepareHeader(HWAVEOUT,WAVEHDR *,uint32_t);
MM_API uint32_t MM_CALL waveOutWrite(HWAVEOUT,WAVEHDR *,uint32_t);
MM_API uint32_t MM_CALL waveOutUnprepareHeader(HWAVEOUT,WAVEHDR *,uint32_t);
MM_API uint32_t MM_CALL waveOutReset(HWAVEOUT);
MM_API uint32_t MM_CALL waveOutClose(HWAVEOUT);
MM_API uint32_t MM_CALL waveOutGetNumDevs(void);
MM_API uint32_t MM_CALL waveOutPoll(HWAVEOUT);
MM_API uint32_t MM_CALL waveOutSetVolume(HWAVEOUT,uint32_t);
MM_API uint32_t MM_CALL waveOutGetVolume(HWAVEOUT,uint32_t *);
#endif
