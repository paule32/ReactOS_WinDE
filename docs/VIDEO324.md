# Stage 277 / Project 324
Exclusive PCI BDF registry (64 entries, UP interrupt serialization). EAX is encoded BDF, EBX nonzero owner. pci277_claim checks PCI vendor presence and rejects duplicate claims; pci277_check verifies ownership; pci277_release clears only matching claims. All preserve registers and return CF on failure. BDF zero is valid. Release requires caller to quiesce hardware and release associated MMIO resources first.

pci_size_bar272 now requires EBX owner and checks ownership under the same interrupt-disabled transaction as BAR sizing. No boot caller is added. Ownership is cooperative, not proof of hardware quiescence; existing raw PCI accesses are not globally intercepted. No automatic VMware FIFO activation. NASM/QEMU runtime validation pending.
