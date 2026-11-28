#ifndef LIB_LIBSN_SRC_HOST_IO_H
#define LIB_LIBSN_SRC_HOST_IO_H

#include "ultra64.h"
#include "types/libsn.h"

/* Address map the host may peek and poke, ascending by lastAddr, ending at 0xFFFFFFFF. */
extern HostMemRegion host_mem_map[9];

/* CPU context saved by the monitor's exception handler (lib/libsn/src/host_exc.s). */
extern HostContext host_context;

s32 host_lock(void);
void host_unlock(s32 wasEnabled);
void pi_write32(u32 addr, u32 value);
u32 pi_read32(u32 addr);
void spin_delay(s32 count);
u8 cart_read_u8(u32 addr);
void cart_read(u32 src, u8 *dst, u32 len);
void ram_poke_u8(u32 addr, u32 value);
void cart_read_packed(u32 src, u32 dst, u32 len);
void cart_poke_u8(u32 addr, u8 value);
void cart_write(u32 dst, const u8 *src, u32 len);
void cart_fill(u32 dst, s32 value, u32 len);
void cart_copy_bytes(u32 dst, u32 src, u32 len);
void host_xfer_regions(s32 mode);
void host_iface_init(void);
void host_monitor_service(void);
s32 host_command(u32 cmd, u32 arg1, u32 arg2, u32 arg3);
u32 host_strlen(const char *s);
s32 host_connect(void);
s32 host_fopen(const char *name, u32 mode);
s32 host_fcreate(const char *name, u32 mode);
s32 host_fclose(u32 handle);
s32 host_fread(u32 handle, u8 *buf, u32 size);
s32 host_fwrite(u32 handle, const u8 *buf, u32 size);
s32 host_fseek(u32 handle, u32 offset, u32 whence);

#endif
