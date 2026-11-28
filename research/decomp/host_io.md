# lib/libsn/src/host_io — SN libsn host I/O and debug monitor

25 functions, all in C, all matching in the four versions (no `NON_MATCHING`). `host_mem_map`
(`.data`) and the `host_monitor_service` jump table (`.rodata`) are compiler output; `.bss` stays a
generated piece (`spin_count`, `host_saved_sr`, `host_monitor_running`, `host_monitor_armed` are externs). The code is
identical in us, pal, p1999 and p2000 (only addresses differ).

## What it is

SN Systems' development library, linked into the retail game and never called by game code: the
only callers are the hand-written monitor in `lib/libsn/src/host_exc.s` (its exception handler
calls `host_monitor_service`, and its `break 1, 8` service call returns the address of
`host_iface_init`). It talks
to the development host through registers at the top of the dev cartridge's address space:

| address | use |
|---|---|
| `B1FFFFDC` | result of a game -> host command |
| `B1FFFFE0` | game -> host command (the host zeroes it when done) |
| `B1FFFFE4..EC` | three command arguments |
| `B1FFFFF0` | host -> game monitor request (0 idle, 1 busy, 2 release, 0x10..0x18 commands) |
| `B1FFFFF4` / `F8` | peek/poke address and length |
| `B1FFFFFC` | game -> host acknowledge (0x101) |
| `B1FF0000` | file I/O buffer (32 KB chunks) |
| `B1FE0000` | peek/poke buffer, also the status word of command 0x16 |

Layers: interrupt lock (`host_lock`/`host_unlock`, CP0 Status IE through `host_get_sr`/`host_set_sr`);
PI-gated word access (`pi_read32`/`pi_write32` wait for `PI_STATUS_REG` DMA/IO busy to clear);
byte/block copies between RAM and the PI bus (`cart_*`, `ram_poke_u8`); the monitor's memory
peek/poke through the region table `host_mem_map` (`host_xfer_regions`; host addresses from
0xF0000000 are rebased onto `host_context`, so 0xF1000000 is the saved CPU context); the monitor
loop `host_monitor_service`; and a file API (`host_connect`, `host_fopen`, `host_fcreate`,
`host_fclose`, `host_fread`, `host_fwrite`, `host_fseek`) built on `host_command`.

Behaviour worth knowing: `host_fread`/`host_fwrite` return on the first zero-byte transfer
without calling `host_unlock`, so interrupts stay disabled; `host_command` withdraws its command,
executes `break 1` (trapping into the monitor) and resends it whenever the host raises a monitor
request while it waits.

The jump table of `host_monitor_service` covers commands 0x10..0x18 only. The rebase base (splat's
`D_8F0BBFD0`) is `host_context + 0x0F000000`, written in C as `(u32)&host_context - 0xF1000000`.

## Match notes

All functions match; the forms that were needed:

- `pi_write32`, `ram_poke_u8`: plain (not volatile) store, so it fills the return delay slot.
- `spin_delay`: `spin_count` volatile.
- `cart_read_u8`, `cart_poke_u8`: shift computed first; `cart_poke_u8` reassigns `addr &= ~3`.
- `cart_copy_bytes`: `for (i = len - 1; i != -1; i--)` (the ROM's -1 sentinel and 0x30 frame).
- `cart_fill`: the word built once under `if (len >= 4)` before a `do`/`while`, and the
  fill value copied to a local (otherwise the prologue copies `value` before `len`).
- `host_xfer_regions`: `addr - 1` in its own variable; the inaccessible-region branch first.
- `host_strlen`: `while (*p++ != '\0')` from `p = s`.
- `host_fread`/`host_fwrite`: `size < 0x8000 ? size : 0x8000`, `u8 *` buffer parameter advanced
  in place, `total = 0` after `host_lock`.

## host_context

`host_context` is a `HostContext` (`include/types/libsn.h`, 0x340 bytes; layout from
`host_save_context` / `host_exc_handler` in `host_exc.s`). The C reaches three of its fields
through their own symbols: `host_saved_sr` (+0x178), `host_monitor_running` (+0x320) and
`host_monitor_armed` (+0x322). Written as `host_context.<field>`, gcc keeps the field addresses
(symbol + offset) in saved registers across `host_monitor_service`'s loop, and the ROM doesn't.
`host_saved_sr` is the upper half of the saved 64-bit Status, so `MON_HALT` clearing its bit 0
doesn't change the Status the handler restores (`ld`/`mtc0` take the low half).
