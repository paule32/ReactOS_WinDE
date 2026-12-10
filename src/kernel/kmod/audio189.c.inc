#include "../../drivers/audio/pcm187.h"
#include "loader_api.h"
static const audio189_service service={sizeof(service),AUDIO189_ABI,pcm189_configure,pcm189_stop,
    pcm187_available,pcm187_poll,pcm187_call,pcm187_sid,pcm188_snapshot,pcm188_test_start,pcm188_tick};
static const kmod_kernel_api91 *kernel;
static unsigned self;
int KmodInitialize(const kmod_kernel_api91 *api,unsigned handle)
{
    if(!api||api->size<sizeof(*api)||api->abi!=KMOD_KERNEL_ABI91||!api->publish||!api->withdraw||kernel) return -1;
    if(api->publish(api->ctx,handle,AUDIO189_SERVICE,&service)) return -1;
    kernel=api; self=handle; return 0;
}
int KmodShutdown(void)
{
    if(!kernel||kernel->withdraw(kernel->ctx,self,AUDIO189_SERVICE)) return -1;
    kernel=0; return 0;
}
