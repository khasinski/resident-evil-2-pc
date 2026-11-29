# 64-bit rules for the PC port

The PC port compiles the decompiled game (`Bio2/prog`) natively for a 64-bit host (macOS arm64 first,
then Linux/Windows x86-64) against PsyZ (`third_party/psyz`). Pointers are 64 bits; the game was
written for 32-bit words. macOS cannot map memory below 4 GB, so nothing can rely on addresses that fit
in 32 bits. These are the rules every change to the game code follows. The PS1 build (`Makefile`) must keep
compiling: every PC-only change is either type-neutral on 32-bit targets
(the types below are 32-bit there) or guarded with `#if defined(PLATFORM_PC)`.

## Types (`Bio2/prog/def/TYPES.H`)

| Type | PS1 | PC | Use |
| --- | --- | --- | --- |
| `LONG`, `ULONG` | `long` (32) | `int` (32) | PS1 32-bit words: struct fields, disc data, fixed point |
| `LONGPTR`, `ULONGPTR` | `LONG`, `ULONG` | 64-bit | an integer that holds an address: locals, parameters, return values, pointer arithmetic |
| `ADR32_PTR(w)` | `(VOID*)(w)` | `psx_adr32_ptr(w)` | a 32-bit address word -> pointer |
| `PTR_ADR32(p)` | `(ULONG)(p)` | `psx_ptr_adr32(p)` | pointer -> 32-bit address word |

PsyZ's `u_long` is 64-bit on the PC (`unsigned long long`); `OT_TYPE` and the `O_TAG` primitive tag are
16 bytes (`u_long tag; u_long len;`), so every PsyZ primitive is 12 bytes larger than on the PS1.
`VECTOR`/`MATRIX` keep 32-bit `int` members.

## Which fix where

1. **Locals, parameters, return values** that carry an address in an integer: widen to
   `ULONGPTR`/`LONGPTR` (or, better, a real pointer type when every use is a pointer). Widen the parameter
   in every prototype (headers declare the same function many times, `grep -rn "Name *(" Bio2/prog`),
   and in function-pointer typedefs/tables whose functions share the signature.
2. **Fields of structures and arrays that must keep their 32-bit layout** (disc file data, structures
   overlaid on disc buffers or on `psx_ram`, `Free[]`/scratch arrays, structures whose size or offsets the
   code relies on, save data): keep the field 32-bit and convert at each store (`PTR_ADR32(p)`) and each
   load (`(T*)ADR32_PTR(w)`). Relocation of disc data in place (`*p += (ULONG)base`) becomes
   `*p += PTR_ADR32(base)`; the word is then a game address, read back with `ADR32_PTR`.
   Game addresses keep their offsets: `PTR_ADR32(p) + n == PTR_ADR32((char*)p + n)` inside one object.
3. **Pointer-typed fields inside structures overlaid on disc data** (a `ULONG* pXxx` member in a header
   that a file is read into) have the wrong size on 64-bit. Change the member to `ULONG` on the PC only
   (`#if defined(PLATFORM_PC)` ... `#else` original `#endif`) and convert at the uses, or add an accessor
   macro next to the struct. Work-only structures (never overlaid on disc data, never sized by a constant,
   never saved to the memory card) may simply keep their pointer members.
4. **Fixed sizes and offsets** of primitives (`0x28`, `+= 9` words), of OT entries (`<< 2`), of
   structures with pointer members, written as constants: use `sizeof` on the PC (guarded if the constant
   matters for the PS1 build).
5. **OT and packet buffers** handed to PsyZ (`ClearOTagR`, `DrawOTag`, `addPrim`) must be `OT_TYPE`
   arrays and buffers big enough for PsyZ primitives (PS1 size + 12 bytes per primitive).
6. Fixes to PsyZ (`third_party/psyz`) go to its `resident-evil-2` branch, not into game code.

The address map behind `ADR32_PTR`/`PTR_ADR32` (pc/src/adr32.c): `0x80000000` psx_ram (PS1 RAM stand-in,
the fixed buffers of `def/MEM_MAP.H`), `0x1F800000` scratchpad, `0x40000000` the executable's data/bss
(game globals), `0x60000000` its code (function pointers). Heap or host stack addresses have no 32-bit
form: do not store them in words.

## Checking

The audit build shows the candidates (warnings off by default in the normal build):

```sh
cmake -S . -B build/pc-audit -G Ninja -DBIO2_WARN=ON \
  -DCMAKE_C_FLAGS="-Wno-everything -Wpointer-to-int-cast -Wvoid-pointer-to-int-cast -Wint-to-pointer-cast -Wshorten-64-to-32 -Wint-conversion -Wincompatible-pointer-types"
ninja -C build/pc-audit unit_ROOM          # one unit; units are named after the PS1 objects (CMakeLists.txt)
```

`-Wshorten-64-to-32` from PsyZ functions returning `long` (`SquareRoot0`, `ratan2`, `rcos`...) is
harmless: those are values. Explicit casts such as `(ULONG)(ptr_expr)` do not warn and still truncate:
search for them. `pc/tools/fix_casts.py` and `pc/tools/widen_params.py` did the mechanical first pass.
