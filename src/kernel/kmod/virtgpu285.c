#include "loader_api.h"
#include "../../drivers/video/virtgpu285.h"
static const virtgpu285_service service={sizeof(service),VIRTGPU285_ABI,virtgpu285_probe,virtgpu285_features,virtgpu285_queue};
static const kmod_kernel_api91 *kernel; static unsigned self;
int KmodInitialize(const kmod_kernel_api91 *api,unsigned handle) {
 if(!api||api->size<sizeof(*api)||api->abi!=KMOD_KERNEL_ABI91||!api->publish||!api->withdraw||kernel) return -1;
 if(api->publish(api->ctx,handle,VIRTGPU285_SERVICE,&service)) return -1;
 kernel=api;self=handle;return 0;
}
int KmodShutdown(void) { if(!kernel||kernel->withdraw(kernel->ctx,self,VIRTGPU285_SERVICE)) return -1;kernel=0;return 0; }
