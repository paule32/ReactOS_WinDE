# Stage 274 / Project 321
Adds a host-tested FIFO activation transaction in vmware274_activate.h.
Requires a retained service broker reference, offline validated BAR mask,
exclusive device ownership and kernel mapping callbacks. Pre-write failures
release the mapping; uncertain hardware state quarantines it. No automatic
boot activation: boot shell has no safe mapping callback or offline device
ownership. BIOS display remains unchanged. No hardware reset or detach yet.
The caller must retain the module and mapping in quarantine until safe reset.
