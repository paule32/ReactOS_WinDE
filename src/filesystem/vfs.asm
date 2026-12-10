; Initial VFS facade. One mounted volume, one open file, root only.
vfs_mount:
 jmp fat_mount

vfs_open:
 jmp fat_open

vfs_read:
 jmp fat_read

vfs_close:
 mov byte [fat_opened],0
 clc
 ret
