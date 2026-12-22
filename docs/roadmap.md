# Roadmap

## Next milestone: Raspberry Pi Pico and Pico 2

Make libsolace build and pass its unit tests on bare-metal microcontrollers, starting with the Raspberry Pi Pico
boards. The library already avoids implicit allocation and uses fixed-capacity containers, so most of it is
portable. The work is in the few places that assume a hosted OS, and in the build and test tooling.

### Targets

| Board  | Chip   | Core                            | SRAM   | Toolchain                      |
|--------|--------|---------------------------------|--------|--------------------------------|
| Pico   | RP2040 | 2× Arm Cortex-M0+ (Armv6-M)     | 264 KB | `arm-none-eabi-gcc` + Pico SDK |
| Pico 2 | RP2350 | 2× Arm Cortex-M33 (Armv8-M)     | 520 KB | `arm-none-eabi-gcc` + Pico SDK |

The RP2350 can also run its Hazard3 RISC-V cores. That variant is out of scope for this milestone.

### Done when

- The library cross-compiles for both boards from a Conan profile and from the Pico SDK's CMake.
- The unit tests run on both boards, on hardware or under an emulator, and pass.
- CI cross-compiles both targets on every push.
- The README documents how to use libsolace in a Pico SDK project.

### Work items

#### 1. Platform detection

- Add a `SOLACE_PLATFORM_BAREMETAL` (or `SOLACE_PLATFORM_PICO`) branch to `include/solace/libsolace_config.hpp`,
  next to the existing `SOLACE_PLATFORM_*` macros.
- Follow the pattern the Windows port set up: one `#if` branch per platform inside each OS-dependent source.

#### 2. OS-dependent code

| File                    | Hosted dependency                         | Bare-metal replacement                                   |
|-------------------------|-------------------------------------------|----------------------------------------------------------|
| `src/memoryManager.cpp` | `sysconf` / `GlobalMemoryStatusEx` for RAM size | Heap bounds from linker symbols, or a configured size |
| `src/memoryManager.cpp` | `getSystemHeapMemoryManager()` is fixed at 16 MiB | Configurable capacity (see below)                |
| `src/memoryView.cpp`    | `mlock` / `VirtualLock`                   | No-op: there is no virtual memory to page out            |
| `src/env.cpp`           | `environ`, `getenv`, `setenv`             | Leave out of the build, or an empty environment          |
| `src/uuid.cpp`          | `std::random_device`                      | Pico SDK `pico_rand` (hardware entropy on both chips)    |
| `src/systemErrorDomain.cpp` | `std::strerror`                       | Keep (newlib provides it), or a short built-in table     |

**The global allocator is the main blocker.** `getSystemHeapMemoryManager()` asks for 16 MiB, and the
`MemoryManager` constructor asserts that this is less than physical RAM. On a Pico the assert fires during static
initialisation, because `Path::Root` allocates through that manager. Fixing it needs:

- A configurable capacity for the global manager, for example a CMake cache variable compiled in as a definition.
- A way to read total RAM on bare metal, or skip the check there.
- Ideally, `Path::Root` stops allocating at static-init time.

#### 3. Build options

- Add CMake options to leave out the hosted-only parts, such as `SOLACE_WITH_ENV` and `SOLACE_WITH_MLOCK`. Defaults
  stay as they are today; a bare-metal toolchain turns them off.
- `cmake/compile_flags.cmake` adds hosted hardening flags (`-fstack-protector-strong`, `-D_FORTIFY_SOURCE=2`).
  Skip them for bare metal, or swap in equivalents the Pico SDK supports.
- Keep `include/solace/output_utils.hpp` (iostream operators) opt-in, as it is today: no other header includes it.
  Pulling in `<iostream>` costs a lot of flash on a microcontroller.

#### 4. Exceptions

The `assert*` helpers throw on contract violations (14 `throw` sites in `src/` and `include/`). Choose one:

- Build with exceptions on (`PICO_CXX_ENABLE_EXCEPTIONS=1` in the Pico SDK). This is the simplest, but costs flash.
- Add a configurable failure handler that the `assert*` helpers call instead of throwing (for example, it logs and
  calls `panic()`). Builds with `-fno-exceptions` then work.

The library uses no RTTI (`dynamic_cast` or `typeid`), so `-fno-rtti` needs no changes.

#### 5. Packaging and toolchain

- Conan profiles for both boards: `os=baremetal`, the right `arch`, and the `arm-none-eabi` toolchain. Check which
  `arch` values Conan's `settings.yml` offers for Armv6-M and Armv8-M; a custom setting may be needed.
- A Pico SDK integration example: an `INTERFACE` library or `add_subdirectory` that links `pico_stdlib`.
- A small example firmware under `examples/` that hashes a buffer and parses a `Path`, as a smoke test.

#### 6. Testing and CI

- A CI job that cross-compiles the library and the example for both boards.
- Unit tests on target. GoogleTest is heavy for 264 KB of SRAM, so this needs one of:
  - running a subset of the suite on hardware, reporting over USB serial;
  - an emulator, if one supports the RP2040/RP2350 well enough (to be investigated);
  - a lighter test runner for on-target runs only.
- Measure code size per module (`arm-none-eabi-size`) to track flash cost over time.

### Open questions

- Should the bare-metal build drop `Env` entirely, or keep it with an empty environment?
- Exceptions on, or a failure handler? This affects every user of the library, not just the Pico build.
- How should the global `MemoryManager` get its capacity: a compile-time constant, linker symbols, or set by the
  application at startup?
