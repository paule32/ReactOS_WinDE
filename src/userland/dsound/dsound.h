#ifndef REDE_DSOUND190_H
#define REDE_DSOUND190_H
#include "../winmm/winmm.h"
#if defined(_WIN32)
#define DS_CALL __stdcall
#if defined(REDE_DSOUND_BUILD)
#define DS_API __declspec(dllexport)
#else
#define DS_API __declspec(dllimport)
#endif
#else
#define DS_CALL
#define DS_API
#endif
typedef int32_t DSRESULT;
#define DS_OK 0
#define DSERR_INVALIDPARAM ((DSRESULT)0x80070057u)
#define DSERR_UNSUPPORTED ((DSRESULT)0x80004001u)
#define DSERR_ALLOCATED ((DSRESULT)0x8878000au)
#define DSERR_OUTOFMEMORY ((DSRESULT)0x8007000eu)
#define DSERR_INVALIDCALL ((DSRESULT)0x88780032u)
#define DSERR_GENERIC ((DSRESULT)0x80004005u)
#define DSBPLAY_LOOPING 1u
#define DSBSTATUS_PLAYING 1u
#define DSBSTATUS_LOOPING 4u
#define DSBLOCK_ENTIREBUFFER 2u
#define DSBCAPS_CTRLVOLUME 0x80u
#define DSBCAPS_CTRLPAN 0x40u
typedef struct { uint32_t a;uint16_t b,c;uint8_t d[8]; } DSGUID;
typedef struct dsound190 IDirectSound;
typedef struct dsbuffer190 IDirectSoundBuffer;
typedef struct { uint32_t dwSize,dwFlags,dwBufferBytes,dwReserved; WAVEFORMATEX *lpwfxFormat; DSGUID guid3DAlgorithm; } DSBUFFERDESC;
typedef struct { uint32_t dwSize,dwFlags,dwBufferBytes,dwUnlockTransferRate,dwPlayCpuOverhead; } DSBCAPS;
typedef struct ds190_vtbl {
 DSRESULT (DS_CALL *QueryInterface)(IDirectSound *,const DSGUID *,void **);
 uint32_t (DS_CALL *AddRef)(IDirectSound *); uint32_t (DS_CALL *Release)(IDirectSound *);
 DSRESULT (DS_CALL *CreateSoundBuffer)(IDirectSound *,const DSBUFFERDESC *,IDirectSoundBuffer **,void *);
 DSRESULT (DS_CALL *GetCaps)(IDirectSound *,void *);
 DSRESULT (DS_CALL *DuplicateSoundBuffer)(IDirectSound *,IDirectSoundBuffer *,IDirectSoundBuffer **);
 DSRESULT (DS_CALL *SetCooperativeLevel)(IDirectSound *,void *,uint32_t);
 DSRESULT (DS_CALL *Compact)(IDirectSound *);
 DSRESULT (DS_CALL *GetSpeakerConfig)(IDirectSound *,uint32_t *);
 DSRESULT (DS_CALL *SetSpeakerConfig)(IDirectSound *,uint32_t);
 DSRESULT (DS_CALL *Initialize)(IDirectSound *,const DSGUID *);
} ds190_vtbl;
typedef struct dsb190_vtbl {
 DSRESULT (DS_CALL *QueryInterface)(IDirectSoundBuffer *,const DSGUID *,void **);
 uint32_t (DS_CALL *AddRef)(IDirectSoundBuffer *); uint32_t (DS_CALL *Release)(IDirectSoundBuffer *);
 DSRESULT (DS_CALL *GetCaps)(IDirectSoundBuffer *,DSBCAPS *);
 DSRESULT (DS_CALL *GetCurrentPosition)(IDirectSoundBuffer *,uint32_t *,uint32_t *);
 DSRESULT (DS_CALL *GetFormat)(IDirectSoundBuffer *,WAVEFORMATEX *,uint32_t,uint32_t *);
 DSRESULT (DS_CALL *GetVolume)(IDirectSoundBuffer *,int32_t *);
 DSRESULT (DS_CALL *GetPan)(IDirectSoundBuffer *,int32_t *);
 DSRESULT (DS_CALL *GetFrequency)(IDirectSoundBuffer *,uint32_t *);
 DSRESULT (DS_CALL *GetStatus)(IDirectSoundBuffer *,uint32_t *);
 DSRESULT (DS_CALL *Initialize)(IDirectSoundBuffer *,IDirectSound *,const DSBUFFERDESC *);
 DSRESULT (DS_CALL *Lock)(IDirectSoundBuffer *,uint32_t,uint32_t,void **,uint32_t *,void **,uint32_t *,uint32_t);
 DSRESULT (DS_CALL *Play)(IDirectSoundBuffer *,uint32_t,uint32_t,uint32_t);
 DSRESULT (DS_CALL *SetCurrentPosition)(IDirectSoundBuffer *,uint32_t);
 DSRESULT (DS_CALL *SetFormat)(IDirectSoundBuffer *,const WAVEFORMATEX *);
 DSRESULT (DS_CALL *SetVolume)(IDirectSoundBuffer *,int32_t);
 DSRESULT (DS_CALL *SetPan)(IDirectSoundBuffer *,int32_t);
 DSRESULT (DS_CALL *SetFrequency)(IDirectSoundBuffer *,uint32_t);
 DSRESULT (DS_CALL *Stop)(IDirectSoundBuffer *);
 DSRESULT (DS_CALL *Unlock)(IDirectSoundBuffer *,void *,uint32_t,void *,uint32_t);
 DSRESULT (DS_CALL *Restore)(IDirectSoundBuffer *);
} dsb190_vtbl;
struct dsound190 { const ds190_vtbl *lpVtbl; };
struct dsbuffer190 { const dsb190_vtbl *lpVtbl; };
DS_API DSRESULT DS_CALL DirectSoundCreate(const DSGUID *,IDirectSound **,void *);
/* ReactOS DE cooperative extension; call periodically from app event loop. */
DS_API DSRESULT DS_CALL DirectSoundPump(IDirectSoundBuffer *);
#endif
