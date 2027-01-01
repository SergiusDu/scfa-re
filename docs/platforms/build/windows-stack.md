# Windows stack differences

| Owner | Microsoft SDK and ABI | MinGW-w64 SDK and ABI | Proof |
|---|---|---|---|
| [Shader reflection](../../../src/platform/windows/directx-sdk/D3d11Shader.h) and [DXC](../../../src/platform/windows/directx-sdk/DxcApi.h) | Native `__uuidof` | Explicit interface UUID specializations | Compile both Windows client targets against their SDKs. |
| [XACT](../../../src/platform/windows/directx-sdk/Xact3.h) | COM declarations come from the Windows SDK. | Include MinGW's split COM declaration header before XACT. | Compile the audio headers on both Windows stacks. |
| [Floating-point control](../../../src/platform/FpControl.h) | The SDK declares the x64 UCRT FMA control functions. | The owner declares the same two UCRT functions because MinGW headers omit them. | Compile both x64 targets and run the startup floating-point checks. |
| [Windows fault boundary](../../../src/platform/windows/CallThatMayFault.cpp) | Clang emits native structured exception handling on x64 and x86. | Clang emits native structured exception handling on x64. The i686 implementation registers a Windows exception handler explicitly. | [CallThatMayFaultTests](../../../tests/platform/CallThatMayFaultTests.cpp) checks filtering, return codes and a second fault after unwinding. |
| [Initializer order](../../../src/platform/windows/start/InitializersInLinkOrder.c) | The CRT walks the initializer table in link order. | The startup archive makes the same order explicit. | [InitializersInLinkOrderTests](../../../tests/startup/initializers-in-link-order/InitializersInLinkOrderTests.cpp), then the normal start-order check and replays. |
| [Call argument evaluation](../../../tools/difffuzz/README.md) | The pinned compiler evaluates the second call first in a two-call argument list on x64 and x86. | The same compiler evaluates the first call first on both targets. Store simulation draws and other state changes before passing their results as arguments. | An unoptimized LLVM IR probe shows the order for both ABIs. Simulation-wide enforcement and Windows replay evidence are open. |
| [Windows square root](../../../src/platform/windows/SquareRoot.cpp) | The shared engine implementation was linked into the MSVC-ABI build. | The GNU Windows build links the same implementation. | The stored math cases cover rounding, NaN signs and precision. Replay evidence for the GNU Windows builds is pending. |
| [x86-64 x87 routines](../../../src/legacy/math/X87Math64.S) | Windows x64 calling convention and the caller's shadow space. | The same Windows x64 calling convention and source. | Compare disassembled instruction bodies and verify against the stored math cases. |
| Editor linker options | The COFF driver takes `/ENTRY`, `/MANIFEST:NO` and `/DELAYLOAD`. | The GNU driver supplies startup and takes `--delayload`. | Compare generated link commands and PE delay imports. |
| WebRTC exception flags | The WebRTC translation unit retains `/EHsc`. | The GNU driver enables C++ exceptions by default. | Compare the compilation databases and exercise the WebRTC exception path. |
| [Linked program properties](../../development/build/README.md#finished-program-properties) | The linker supplies the default process manifest, the PE security cookie and x86 SafeSEH metadata. | The shared executable declaration embeds the process manifest. The compiled stack checks use MinGW runtime symbols. | Inspect the finished PE image at link and plant missing properties in both architectures. |

## Lua number text

| Caller | Original result | Owner |
|---|---|---|
| Lua VM numeric literals and conversions, dotted-path numeric keys | C-locale `strtod` syntax, consumed bytes and Windows NaN encodings | [Lua number reader](../../../src/platform/NumberText.h) uses libc++ `from_chars` for finite values and infinities on Windows and Linux. macOS exports `from_chars` for a floating number only from a newer release than the oldest that the game runs on, and the one in Android's libc++ holds an `fnmul`, which [no ARM64 program with the simulation may hold](../../../cmake/engine/gates/check-nan-sign.cmake). These two read the magnitude with the C library of the system, in the C locale, to the same rounded value, consumed length and `errno`. |
| Lua VM `tostring`, `string.format`, and `io.write` numeric values | Decimal conversion with the requested precision, width, flags, case, and Windows NaN spelling | [Lua number writer](../../../src/platform/NumberText.h) uses pinned libc++ `to_chars` for decimal digits and applies the Lua format flags. |
| Lua `math.asin` and `math.pow` | x87 arithmetic and the special-value results defined by IEC 60559 | [Engine math](../../../src/legacy/math/X87Math.cpp) handles the special values before entering the original finite x87 calculation. |

The [number text check](../../../tests/platform/LuaNumberTextTests.cpp) compares stored bytes and end positions for rounding, incomplete input, hexadecimal numbers, signed zero, infinities, and NaNs, on Windows, Linux, macOS and Android. Native Windows and Linux tests and the [Windows release replay and save checks](../../development/PR_REPLAY_CHECK.md#windows-llvm-release-evidence) are required for parity.

## Lua random and string order

Lua's `math.randomseed` takes the low 32 bits of the truncated seed. Each thread starts at one and each draw updates that 32-bit state with multiplier 214013 and addend 2531011. The draw takes bits 16 through 30. The binding retains the retail reduction modulo 32767 and its single-precision scale. [Lua math bindings](../../../src/lua/LuaObjectTableMathLib.inl), [stored float results](../../../tests/lua/LuaMathLibTests.cpp).

Lua compares string bytes as unsigned values in C-locale order. A shorter prefix sorts before a longer string, and embedded NULs participate in the comparison. [Lua VM](../../../src/lua/LuaObjectVm.inl), [comparison cases](../../../tests/lua/LuaLanguageTests.cpp).
