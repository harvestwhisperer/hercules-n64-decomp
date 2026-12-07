/* SN Systems libsn: development-host I/O (file access through the dev cartridge) and the debug
 * monitor's command loop. */
#include "common.h"
#include "ultra64.h"
#include "types/libsn.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static volatile s32 spin_count;
static s32 D_800BBFC4;
static s32 D_800BBFC8[2];
HostContext host_context;
s32 host_monitor_stack[400];
s32 D_800BC950[5];
FIELD_SYMBOL(host_saved_sr, host_context, 0x178);
FIELD_SYMBOL(host_monitor_running, host_context, 0x320);
FIELD_SYMBOL(host_monitor_armed, host_context, 0x322);
FIELD_SYMBOL(host_exc_mask, host_context, 0x338);

#include "lib/libsn/src/host_io.h"
#include "lib/libsn/src/host_exc.h"

/* Host channel registers in the dev cartridge's address space. */
#define HOST_RESULT     0xB1FFFFDC /* result of the last game -> host command */
#define HOST_CMD        0xB1FFFFE0 /* game -> host command; the host clears it when done */
#define HOST_ARG1       0xB1FFFFE4
#define HOST_ARG2       0xB1FFFFE8
#define HOST_ARG3       0xB1FFFFEC
#define HOST_REQ        0xB1FFFFF0 /* host -> game monitor request */
#define HOST_XFER_ADDR  0xB1FFFFF4 /* peek/poke target address */
#define HOST_XFER_LEN   0xB1FFFFF8 /* peek/poke length */
#define HOST_ACK        0xB1FFFFFC /* game -> host acknowledge */
#define HOST_DATA       0xB1FF0000 /* file I/O buffer */
#define HOST_XFER_BUF   0xB1FE0000 /* peek/poke buffer */

/* Host requests (HOST_REQ). */
#define HOST_REQ_BUSY     1
#define HOST_REQ_RELEASE  2
#define MON_NOP           0x10
#define MON_RESUME        0x11
#define MON_HALT          0x12
#define MON_CLEAR         0x13
#define MON_ARM           0x14
#define MON_DISARM        0x15
#define MON_STATUS        0x16
#define MON_POKE          0x17
#define MON_PEEK          0x18

/* Game -> host commands (HOST_CMD). */
#define HOST_CMD_CONNECT  0x101
#define HOST_CMD_FOPEN    0x202
#define HOST_CMD_FCREATE  0x303
#define HOST_CMD_FCLOSE   0x404
#define HOST_CMD_FREAD    0x505
#define HOST_CMD_FWRITE   0x606
#define HOST_CMD_FSEEK    0x707

#define HOST_ACK_OK       0x101

/* Largest block one host file read or write moves through HOST_DATA. */
#define HOST_CHUNK_MAX    0x8000

/* host_xfer_regions modes. */
#define XFER_PEEK  HOST_MEM_READ
#define XFER_POKE  HOST_MEM_WRITE

/* Host addresses from 0xF0000000 up address the saved CPU context (0xF1000000 = its start). */
#define HOST_CONTEXT_ADDR 0xF1000000

#define SR_IE 1 /* CP0 Status interrupt enable */

/* Fields of host_context the code reaches through their own symbols (as the ROM's code does):
 * the upper half of cop0[C0_SR] (so clearing its IE bit leaves the restored Status unchanged),
 * running and armed. */
extern u32 host_saved_sr;
extern u8 host_monitor_running;
extern u8 host_monitor_armed;

HostMemRegion host_mem_map[9] = {
    { 0x7FFFFFFF, 0 },
    { 0x803FFFFF, HOST_MEM_READ | HOST_MEM_WRITE },                   /* RDRAM, KSEG0 */
    { 0x9FFFFFFF, 0 },
    { 0xA03FFFFF, HOST_MEM_READ | HOST_MEM_WRITE },                   /* RDRAM, KSEG1 */
    { 0xA3FFFFFF, 0 },
    { 0xA4001FFF, HOST_MEM_READ | HOST_MEM_WRITE | HOST_MEM_PACKED }, /* SP DMEM / IMEM */
    { 0xAFFFFFFF, 0 },
    { 0xB1FDFFFF, HOST_MEM_READ | HOST_MEM_WRITE | HOST_MEM_BYTES },  /* cartridge, below the host buffers */
    { 0xFFFFFFFF, 0 },
};

/* Disables interrupts; returns whether they were enabled. */
s32 host_lock(void) {
    u32 sr = host_get_sr();

    host_set_sr(sr & ~SR_IE);
    return sr & SR_IE;
}

/* Re-enables interrupts if host_lock found them enabled. */
void host_unlock(s32 wasEnabled) {
    host_set_sr(host_get_sr() | wasEnabled);
}

/* Writes a word to a PI-bus address once the PI is idle. */
void pi_write32(u32 addr, u32 value) {
    while (IO_READ(PI_STATUS_REG) & (PI_STATUS_DMA_BUSY | PI_STATUS_IO_BUSY)) {
    }
    *(u32 *)addr = value;
}

/* Reads a word from a PI-bus address once the PI is idle. */
u32 pi_read32(u32 addr) {
    while (IO_READ(PI_STATUS_REG) & (PI_STATUS_DMA_BUSY | PI_STATUS_IO_BUSY)) {
    }
    return *(vu32 *)addr;
}

/* Busy-waits `count` iterations. */
void spin_delay(s32 count) {
    for (spin_count = 0; spin_count < count; spin_count++) {
    }
}

/* Reads the byte at any PI-bus address. */
u8 cart_read_u8(u32 addr) {
    s32 shift = (~addr & 3) * 8;

    return pi_read32(addr & ~3) >> shift;
}

/* Copies `len` bytes from PI-bus address `src` to RAM. */
void cart_read(u32 src, u8 *dst, u32 len) {
    u32 word;

    while (len != 0 && (src & 3)) {
        *dst++ = cart_read_u8(src++);
        len--;
    }
    while (len >= 4) {
        word = pi_read32(src);
        *dst++ = word >> 24;
        *dst++ = word >> 16;
        *dst++ = word >> 8;
        *dst++ = word;
        src += 4;
        len -= 4;
    }
    while (len != 0) {
        *dst++ = cart_read_u8(src++);
        len--;
    }
}

/* Writes the byte at `addr` with a word read-modify-write. */
void ram_poke_u8(u32 addr, u32 value) {
    s32 shift = (~addr & 3) * 8;
    u32 *word = (u32 *)(addr & ~3);

    *word = (*word & ~(0xFF << shift)) | ((value & 0xFF) << shift);
}

/* cart_read for destinations that take only word stores. */
void cart_read_packed(u32 src, u32 dst, u32 len) {
    u32 word;

    while (len != 0 && (src & 3)) {
        ram_poke_u8(dst++, cart_read_u8(src++) & 0xFF);
        len--;
    }
    while (len >= 4) {
        word = pi_read32(src);
        ram_poke_u8(dst++, word >> 24);
        ram_poke_u8(dst++, (word >> 16) & 0xFF);
        ram_poke_u8(dst++, (word >> 8) & 0xFF);
        ram_poke_u8(dst++, word & 0xFF);
        src += 4;
        len -= 4;
    }
    while (len != 0) {
        ram_poke_u8(dst++, cart_read_u8(src++) & 0xFF);
        len--;
    }
}

/* Writes the byte at a PI-bus address with a word read-modify-write. */
void cart_poke_u8(u32 addr, u8 value) {
    s32 shift = (~addr & 3) * 8;

    addr &= ~3;
    pi_write32(addr, (pi_read32(addr) & ~(0xFF << shift)) | ((value & 0xFF) << shift));
}

/* Copies `len` bytes from RAM to PI-bus address `dst`. */
void cart_write(u32 dst, const u8 *src, u32 len) {
    while (len != 0 && (dst & 3)) {
        cart_poke_u8(dst++, *src++);
        len--;
    }
    while (len >= 4) {
        pi_write32(dst, (src[0] << 24) | (src[1] << 16) | (src[2] << 8) | src[3]);
        dst += 4;
        src += 4;
        len -= 4;
    }
    while (len != 0) {
        cart_poke_u8(dst++, *src++);
        len--;
    }
}

/* Fills `len` bytes at PI-bus address `dst` with `value`. */
void cart_fill(u32 dst, s32 value, u32 len) {
    s32 fill = value;
    u32 word;

    while (len != 0 && (dst & 3)) {
        cart_poke_u8(dst++, fill);
        len--;
    }
    if (len >= 4) {
        word = ((fill & 0xFF) << 24) | ((fill & 0xFF) << 16) | ((fill & 0xFF) << 8) | (fill & 0xFF);
        do {
            pi_write32(dst, word);
            len -= 4;
            dst += 4;
        } while (len >= 4);
    }
    while (len != 0) {
        cart_poke_u8(dst++, fill);
        len--;
    }
}

/* Copies `len` bytes between PI-bus addresses one byte at a time. */
void cart_copy_bytes(u32 dst, u32 src, u32 len) {
    s32 i;

    for (i = len - 1; i != -1; i--) {
        cart_poke_u8(dst++, cart_read_u8(src++));
    }
}

/* Serves a host peek (XFER_PEEK: memory -> HOST_XFER_BUF) or poke (XFER_POKE: the reverse) of
 * HOST_XFER_LEN bytes at HOST_XFER_ADDR, region by region through host_mem_map. Regions without
 * the access read as zeros and ignore writes. */
void host_xfer_regions(s32 mode) {
    u32 buf = HOST_XFER_BUF;
    u32 addr = pi_read32(HOST_XFER_ADDR);
    u32 remaining = pi_read32(HOST_XFER_LEN);
    s32 i;
    u32 before;
    u32 len;
    u32 access;

    if (addr > 0xEFFFFFFF) {
        addr += (u32)&host_context - HOST_CONTEXT_ADDR;
    }
    while (remaining != 0) {
        i = 0;
        while (host_mem_map[i].lastAddr < addr) {
            i++;
        }
        before = addr - 1;
        len = host_mem_map[i].lastAddr - before;
        if (len > remaining) {
            len = remaining;
        }
        access = host_mem_map[i].access;
        if (!(access & mode)) {
            if (mode == XFER_PEEK) {
                cart_fill(buf, 0, len);
            }
        } else if (access & HOST_MEM_BYTES) {
            if (mode == XFER_PEEK) {
                cart_copy_bytes(buf, addr, len);
            } else {
                cart_copy_bytes(addr, buf, len);
            }
        } else if (mode == XFER_PEEK) {
            cart_write(buf, (const u8 *)addr, len);
        } else if (access & HOST_MEM_PACKED) {
            cart_read_packed(buf, addr, len);
        } else {
            cart_read(buf, (u8 *)addr, len);
        }
        buf += len;
        remaining -= len;
        addr += len;
    }
}

/* Installs the monitor's exception handler and resets the host channel. */
void host_iface_init(void) {
    s32 wasEnabled = host_lock();

    host_install_vectors();
    pi_write32(HOST_REQ, 0);
    pi_write32(HOST_ACK, 0);
    host_monitor_running = 1;
    host_monitor_armed = 0xFF;
    host_unlock(wasEnabled);
}

/* Debug monitor: serves host requests until the host resumes the game while the monitor is
 * armed. */
void host_monitor_service(void) {
    s32 stay = TRUE;
    s32 req;

    do {
        stay = TRUE;
        while ((req = pi_read32(HOST_REQ)) == 0) {
            spin_delay(1000);
        }
        if (req == HOST_REQ_RELEASE) {
            pi_write32(HOST_ACK, 0);
            spin_delay(1000);
            continue;
        }
        pi_write32(HOST_ACK, HOST_ACK_OK);
        while (pi_read32(HOST_REQ) == req) {
            spin_delay(500);
        }
        if (pi_read32(HOST_REQ) == HOST_REQ_RELEASE) {
            pi_write32(HOST_ACK, 0);
            continue;
        }
        switch (req) {
            case MON_NOP:
                break;
            case MON_RESUME:
                stay = FALSE;
                break;
            case MON_HALT:
                host_monitor_running = 0;
                host_monitor_armed = 0;
                host_saved_sr &= ~SR_IE;
                host_set_sr(host_get_sr() & ~SR_IE);
                break;
            case MON_CLEAR:
                host_monitor_armed = 0;
                host_monitor_running = 0;
                break;
            case MON_ARM:
                host_monitor_armed = 0xFF;
                break;
            case MON_DISARM:
                host_monitor_armed = 0;
                break;
            case MON_STATUS:
                pi_write32(HOST_XFER_BUF, (host_monitor_armed << 24) | (host_monitor_running << 16));
                break;
            case MON_POKE:
                host_xfer_regions(XFER_POKE);
                break;
            case MON_PEEK:
                host_xfer_regions(XFER_PEEK);
                break;
        }
        pi_write32(HOST_ACK, 0);
        while (pi_read32(HOST_REQ) == HOST_REQ_BUSY) {
            spin_delay(500);
        }
    } while (stay || host_monitor_armed == 0);
}

/* Sends a command to the host and waits for its result. A monitor request arriving meanwhile
 * withdraws the command and traps into the monitor, then sends it again. */
s32 host_command(u32 cmd, u32 arg1, u32 arg2, u32 arg3) {
    pi_write32(HOST_ARG1, arg1);
    pi_write32(HOST_ARG2, arg2);
    pi_write32(HOST_ARG3, arg3);
    pi_write32(HOST_CMD, cmd);
    do {
        spin_delay(1000);
        if (pi_read32(HOST_REQ) != 0) {
            pi_write32(HOST_CMD, 0);
            __asm__ __volatile__("break 1");
            pi_write32(HOST_CMD, cmd);
        }
    } while (pi_read32(HOST_CMD) != 0);
    return pi_read32(HOST_RESULT);
}

/* Returns the length of `s` including its terminator. */
u32 host_strlen(const char *s) {
    const char *p = s;

    while (*p++ != '\0') {
    }
    return p - s;
}

/* Opens the connection to the host. */
s32 host_connect(void) {
    s32 wasEnabled = host_lock();
    s32 ret = host_command(HOST_CMD_CONNECT, 0, 0, 0);

    host_unlock(wasEnabled);
    return ret;
}

/* Opens host file `name`; returns a handle, or a negative error. */
s32 host_fopen(const char *name, u32 mode) {
    s32 wasEnabled = host_lock();
    u32 len = host_strlen(name);
    s32 ret;

    cart_write(HOST_DATA, (const u8 *)name, len);
    ret = host_command(HOST_CMD_FOPEN, len, mode, 0);
    if (ret & 0x8000) {
        ret |= 0xFFFF0000;
    }
    host_unlock(wasEnabled);
    return ret;
}

/* Creates host file `name`; returns a handle, or a negative error. */
s32 host_fcreate(const char *name, u32 mode) {
    s32 wasEnabled = host_lock();
    u32 len = host_strlen(name);
    s32 ret;

    cart_write(HOST_DATA, (const u8 *)name, len);
    ret = host_command(HOST_CMD_FCREATE, len, mode, 0);
    if (ret & 0x8000) {
        ret |= 0xFFFF0000;
    }
    host_unlock(wasEnabled);
    return ret;
}

/* Closes a host file; returns 0 or a negative error. */
s32 host_fclose(u32 handle) {
    s32 wasEnabled = host_lock();
    s32 ret = host_command(HOST_CMD_FCLOSE, handle, 0, 0);

    if (ret & 0x8000) {
        ret |= 0xFFFF0000;
    }
    host_unlock(wasEnabled);
    return ret;
}

/* Reads up to `size` bytes of a host file; returns the count read. Stops at the first empty
 * read, returning without host_unlock. */
s32 host_fread(u32 handle, u8 *buf, u32 size) {
    s32 wasEnabled = host_lock();
    s32 total = 0;
    u32 got;

    while (size != 0) {
        got = host_command(HOST_CMD_FREAD, handle, size < HOST_CHUNK_MAX ? size : HOST_CHUNK_MAX, 0);
        if (got == 0) {
            return total;
        }
        cart_read(HOST_DATA, buf, got);
        buf += got;
        size -= got;
        total += got;
    }
    host_unlock(wasEnabled);
    return total;
}

/* Writes up to `size` bytes to a host file; returns the count written. Stops at the first empty
 * write, returning without host_unlock. */
s32 host_fwrite(u32 handle, const u8 *buf, u32 size) {
    s32 wasEnabled = host_lock();
    s32 total = 0;
    u32 want;
    u32 put;

    while (size != 0) {
        want = size < HOST_CHUNK_MAX ? size : HOST_CHUNK_MAX;
        cart_write(HOST_DATA, buf, want);
        put = host_command(HOST_CMD_FWRITE, handle, want, 0);
        if (put == 0) {
            return total;
        }
        buf += put;
        size -= put;
        total += put;
    }
    host_unlock(wasEnabled);
    return total;
}

/* Moves the position in a host file. */
s32 host_fseek(u32 handle, u32 offset, u32 whence) {
    s32 wasEnabled = host_lock();
    s32 ret = host_command(HOST_CMD_FSEEK, handle, offset, whence);

    host_unlock(wasEnabled);
    return ret;
}
