#include "common.h"

INCLUDE_ASM("lib/libsn/src/host_io", host_lock);

INCLUDE_ASM("lib/libsn/src/host_io", host_unlock);

INCLUDE_ASM("lib/libsn/src/host_io", pi_write32);

INCLUDE_ASM("lib/libsn/src/host_io", pi_read32);

INCLUDE_ASM("lib/libsn/src/host_io", spin_delay);

INCLUDE_ASM("lib/libsn/src/host_io", cart_read_u8);

INCLUDE_ASM("lib/libsn/src/host_io", cart_read);

INCLUDE_ASM("lib/libsn/src/host_io", ram_poke_u8);

INCLUDE_ASM("lib/libsn/src/host_io", cart_read_packed);

INCLUDE_ASM("lib/libsn/src/host_io", cart_poke_u8);

INCLUDE_ASM("lib/libsn/src/host_io", cart_write);

INCLUDE_ASM("lib/libsn/src/host_io", cart_fill);

INCLUDE_ASM("lib/libsn/src/host_io", cart_copy_bytes);

INCLUDE_ASM("lib/libsn/src/host_io", host_xfer_regions);

INCLUDE_ASM("lib/libsn/src/host_io", host_iface_init);

INCLUDE_ASM("lib/libsn/src/host_io", host_monitor_service);

INCLUDE_ASM("lib/libsn/src/host_io", host_command);

INCLUDE_ASM("lib/libsn/src/host_io", host_strlen);

INCLUDE_ASM("lib/libsn/src/host_io", host_connect);

INCLUDE_ASM("lib/libsn/src/host_io", host_fopen);

INCLUDE_ASM("lib/libsn/src/host_io", host_fcreate);

INCLUDE_ASM("lib/libsn/src/host_io", host_fclose);

INCLUDE_ASM("lib/libsn/src/host_io", host_fread);

INCLUDE_ASM("lib/libsn/src/host_io", host_fwrite);

INCLUDE_ASM("lib/libsn/src/host_io", host_fseek);
