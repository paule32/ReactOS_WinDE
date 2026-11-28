; Trusted test module, position dependent operands need HIGHLOW fixups.
bits 32
org 0x401000
 mov eax,[0x402000]
 push eax
 call [0x402050]
 ret
