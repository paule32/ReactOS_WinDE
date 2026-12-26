#include "loader_api.h"
#include "../../drivers/video/qxl294.h"
static const qxl294_service service={sizeof(service),QXL294_ABI,qxl294_probe,qxl294_range,qxl294_magic,qxl299_push,qxl299_pop,qxl299_address};
static const kmod_kernel_api91 *kernel; static unsigned self;
int KmodInitialize(const kmod_kernel_api91 *api,unsigned handle) {
 if(!api||api->size<sizeof(*api)||api->abi!=KMOD_KERNEL_ABI91||!api->publish||!api->withdraw||kernel) return -1;
 if(api->publish(api->ctx,handle,QXL294_SERVICE,&service)) return -1;
 kernel=api;self=handle;return 0;
}
int KmodShutdown(void) { if(!kernel||kernel->withdraw(kernel->ctx,self,QXL294_SERVICE)) return -1;kernel=0;return 0; }
