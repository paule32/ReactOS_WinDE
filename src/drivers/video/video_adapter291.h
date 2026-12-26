#ifndef VIDEO_ADAPTER291_H
#define VIDEO_ADAPTER291_H
/* Kernel-local catalog ABI, not a user-mode pointer or driver activation ABI. */
typedef struct {
 unsigned size,bdf,ids,class_revision,candidate,service,priority,verified_caps;
} video291_record;
#define VIDEO291_NONE 0u
#define VIDEO291_BIOS_LFB 1u
#define VIDEO291_NO_PREFERENCE 0xffffffffu
#endif
