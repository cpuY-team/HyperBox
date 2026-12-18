# HyperBox WHPX/NEM & AMD Ryzen (Zen 2–Zen 6) Performance & Stability Fixes

This document details the root causes and fixes implemented in **HyperBox** to resolve:

1. **Slow VM startup on Windows under WHPX / Hyper-V (`NEM`)** (4 GB+ RAM lazy NPT stalls **and** 528 KB EFI NVRAM flash pure-MMIO read storms)
2. **VM freezes / hangs on guest or external reboot under WHPX / Hyper-V (`NEM`)**
3. **AMD Ryzen 5000 / 6000 / 7000 / 8000 / 9000 / Zen 6 (Zen 3 / Zen 4 / Zen 5 / Zen 6) microarchitecture detection, `CPUID 0x80000021` feature loss, broken Zen 4/5/6 virtualized `VMSAVE`/`VMLOAD` (VLS), and SMP spinlock contention**

> **Validation Status**: Built and live-benchmarked on **Windows 11 x64 (AMD Ryzen 9 5950X, WHPX/NEM driverless mode)**. Ring-0 AMD-V/SVM (`HMR3`) Zen 4/5 defaults are compile-verified in `VBoxVMM.dll` and `VMMR0.r0`.

---

## 1. Fix: Slow VM Startup on Windows WHPX / Hyper-V

### Root Cause
In upstream VirtualBox's Windows Hypervisor Platform backend (`src/VBox/VMM/VMMR3/target-x86/NEMR3Native-win-x86.cpp`), `WHvCapabilityCodeGpaRangePopulateFlags` was queried during initialization, but **`WHvAdviseGpaRange` was never imported or called**.

Because `WHvMapGpaRange` only registers the host virtual-address backing without populating Hyper-V's nested page tables (NPT/EPT), guest firmware (SeaBIOS/coreboot, OVMF UEFI) and OS bootloaders triggered hundreds of thousands to millions of lazy 4 KB NPT faults on first touch. On a 4 GB VM, cold boot routinely stalled for ~19–20 seconds before even finishing firmware init.

### Fix
- **`src/VBox/VMM/include/NEMInternal.h`** & **`src/VBox/VMM/VMMR3/target-x86/NEMR3Native-win-x86.cpp`**:
  - Optionally import `WinHvPlatform.dll!WHvAdviseGpaRange` (Windows 10 19H1+).
  - Record host `Prefetch` and `AvoidHardFaults` flags from `WHvCapabilityCodeGpaRangePopulateFlags`.
  - Add `nemR3WinPopulateGpaRange()`, which pre-populates mapped GPA ranges in 64 MiB chunks via `WHvAdviseGpaRange(..., WHvAdviseGpaRangeCodePopulate, ...)` with `AvoidHardFaults = 0` and `Prefetch = <host cap>` immediately after `WHvMapGpaRange` in:
    - `NEMR3NotifyPhysRamRegister` (guest RAM, `WHvMemoryAccessWrite`)
    - `NEMR3NotifyPhysMmioExMapEarly` (VRAM / MMIO2, `WHvMemoryAccessWrite`)
    - `NEMR3NotifyPhysRomRegisterLate` (firmware ROMs, `WHvMemoryAccessRead`)
  - Falls back silently to lazy NPT population if `WHvAdviseGpaRange` is unavailable or fails on an older host.
  - Configurable via CFGM `/NEM/GpaRangePopulate` (default: `true`; disable via `VBoxManage setextradata <vm> "VBoxInternal/NEM/GpaRangePopulate" 0`).

### 1.2 Direct Read-Only MMIO2 Backing for EFI NVRAM Flash (`DevEFI.cpp` / `FlashCore.cpp`)
- **Root Cause**: Upstream `DevEFI.cpp` mapped the 528 KB UEFI NVRAM flash (`0xFFC00000`) as pure trapping MMIO (`PDMDevHlpMmioCreateEx`). EDK2/OVMF firmware drivers (`FaultTolerantWriteDxe.efi`, `FvbServicesRuntimeDxe.efi`, `VariableRuntimeDxe.efi`) scan the entire 528 KB flash byte-by-byte at boot, causing **518,000+ `ExitMemUnmapped` WHPX VM-exits** (~14–15 seconds of boot stall on every boot and reboot!).
- **Fix** (`src/VBox/Devices/EFI/FlashCore.h`, `src/VBox/Devices/EFI/FlashCore.cpp`, `src/VBox/Devices/EFI/DevEFI.cpp`):
  - Backed the page-aligned EFI NVRAM flash with an `MMIO2` region (`PDMDevHlpMmio2Create` + `flashR3InitWithBacking`).
  - In Read-Array mode (`FLASH_CMD_ARRAY_READ` / `0xFF`, `cBusCycle == 0`), attached a `PGMPHYSHANDLERKIND_WRITE` physical handler so guest reads execute directly in hardware at RAM speed (zero VM-exits after first page touch) while any write traps to `efiR3FlashPhysHandler`.
  - When a CFI command switches out of Read-Array mode (e.g., Read ID `0x90`, Read Status `0x70`, Write `0x40`, Erase `0x20`), `efiR3FlashSyncMapping()` transparently swaps to `PGMPHYSHANDLERKIND_ALL`, and uses a 16-read hysteresis counter (`cFlashReadArrayReads`) before restoring `PGMPHYSHANDLERKIND_WRITE` so multi-byte NVRAM writes (such as first-boot `FaultTolerantWriteDxe` initialization) do not thrash WHPX GPA mappings (VM reset and saved-state restore switch immediately).

---

## 2. Fix: VM Freeze on Reboot under WHPX / Hyper-V

### Root Cause
In upstream `src/VBox/VMM/VMMR3/target-x86/NEMR3Native-win-x86.cpp`, both `nemR3NativeReset(PVM)` and `nemR3NativeResetCpu(PVMCPU, bool)` were **empty no-ops**.

Across a guest-initiated reboot (ACPI/CF9/keyboard-controller reset) or `VBoxManage controlvm <vm> reset`:
- Hyper-V retained stale per-vCPU control/event registers (`WHvRegisterPendingInterruption`, `WHvRegisterPendingEvent`, `WHvRegisterInterruptState`, `WHvX64RegisterDeliverabilityNotifications`, and `WHvRegisterInternalActivityState` when Hyper-V Local APIC emulation is active).
- If a vCPU (especially BSP) was halted (`HaltSuspend`) or had a pending interrupt/shadow at the moment of reset, Hyper-V resumed the vCPU at the real-mode reset vector (`0xFFFFFFF0`, `RFLAGS.IF=0`, `IDTR=0`) in a halted or stale-event state, causing an immediate freeze or triple-fault hang.
- Per-vCPU NEM tracking flags (`fCurrentInterruptWindows`, `fDesiredInterruptWindows`, `fIrqWindowRegistered`, `fLastInterruptShadow`, `fClearHaltSuspend`, `fClearTrapFlag`, `enmExitReason`) and `GstCtx.fExtrn` were not reset.

### Fix
- **`src/VBox/VMM/VMMR3/target-x86/NEMR3Native-win-x86.cpp`**:
  - Implemented `nemR3NativeReset(PVM)` to iterate all vCPUs and call `nemR3NativeResetCpu(pVCpu, false)`.
  - Implemented `nemR3NativeResetCpu(PVMCPU, bool)` to:
    1. Reset all per-vCPU NEM software interrupt/debug tracking fields and clear `pVCpu->cpum.GstCtx.fExtrn = 0` so full reset architectural & XSAVE state is pushed to Hyper-V on next entry.
    2. Clear `WHvRegisterPendingInterruption`, `WHvRegisterPendingEvent`, `WHvRegisterInterruptState`, `WHvX64RegisterDeliverabilityNotifications` (and `WHvRegisterInternalActivityState` when `fLocalApicEmulation` is active) via a single batched `WHvSetVirtualProcessorRegisters` call, with a per-register fallback for older Windows 10 builds.
- **`src/VBox/VMM/VMMR3/target-x86/CPUMR3CpuId-x86.cpp` (`IA32_MTRR_CAP` / `RDMSR 0x210` `#GP` fix on WHPX)**:
  - **Root Cause**: Upstream `CPUMR3CpuId-x86.cpp` defaulted `MtrrVarCountIsVirtual = true`, advertising `IA32_MTRR_CAP.VCNT = 16` (`0x510`), whereas Windows Hyper-V WHPX does not allow overriding `WHvX64RegisterMsrMtrrCap` and executes variable MTRR MSRs natively in hardware (8 variable MTRRs `0x200..0x20F` on AMD hosts and WHPX). On UEFI reboots (especially 4+ vCPUs), when `EM` ExitOpt/IEM emulated `RDMSR(0xFE)` and returned `VCNT = 16`, `CpuDxe.efi` looped `0..15` and hit `#GP(0)` on `RDMSR(0x210)` (`IA32_MTRR_PHYSBASE8`) in WHPX, entering `CpuDeadLoop()` permanently right after `PciHostBridgeDxe.efi`.
  - **Fix**: Default `MtrrVarCountIsVirtual = false` under Windows WHPX (`VM_IS_NEM_ENABLED(pVM)`) and clamp non-virtualized `cGuestVarRangeRegs` to `8` on Windows NEM (also protecting Intel guest CPU profiles like `Core i7-6700K` with `VCNT = 10` on AMD hosts). Verified **5/5 consecutive 4-vCPU UEFI resets** passing `PciHostBridgeDxe` (`DXE_AP=9`) to `BdsDxe` with zero `#GP` exceptions.

---

## 3. Fix: AMD Ryzen 5000 / 7000 / 8000 / 9000 / Zen 6 (Zen 3 / Zen 4 / Zen 5 / Zen 6) Performance & Stability

### 3.1 Microarchitecture Detection (Zen 2 / Zen 3 / Zen 4 / Zen 5 / Zen 6)
- **Root Cause**: `CPUMCpuIdDetermineMicroarch()` only mapped AMD Family `0x17` to `kCpumMicroarch_AMD_Zen_Ryzen`. Every AMD Family `0x19` CPU (Ryzen 5000/6000 Zen 3, Ryzen 7000/8000 Zen 4), Family `0x1A` CPU (Ryzen 9000 / Ryzen AI 300 Zen 5), and Family `0x1B` CPU (Zen 6) fell through to `kCpumMicroarch_AMD_Unknown`.
- **Fix** (`include/VBox/vmm/cpum.h`, `src/VBox/VMM/VMMAll/CPUMAllCpuId.cpp`):
  - Added distinct microarchitecture enum values within `[kCpumMicroarch_AMD_Zen_First, kCpumMicroarch_AMD_Zen_End)`:
    - `kCpumMicroarch_AMD_Zen_Ryzen` — Family `17h`, Models `00h–2Fh` (Zen / Zen+; preserves Zen 1 VME erratum scoping)
    - `kCpumMicroarch_AMD_Zen2_Ryzen` — Family `17h`, Models `30h–FFh` (Ryzen 3000/4000, EPYC Rome)
    - `kCpumMicroarch_AMD_Zen3_Ryzen` — Family `19h`, Models `00h–0Fh`, `20h–5Fh` (Ryzen 5000/6000, EPYC Milan)
    - `kCpumMicroarch_AMD_Zen4_Ryzen` — Family `19h`, Models `10h–1Fh`, `60h–FFh` (Ryzen 7000/8000, EPYC Genoa/Bergamo)
    - `kCpumMicroarch_AMD_Zen5_Ryzen` — Family `1Ah`, all models (Ryzen 9000, Ryzen AI 300, EPYC Turin)
    - `kCpumMicroarch_AMD_Zen6_Ryzen` — Family `1Bh`, all models (Zen 6 / Zen 6c)

### 3.2 `CPUID 0x80000021`, `0x8000001A` (`FP256`), `0x80000008` (`CLZERO`/`XSaveErPtr`) & Zen 5 `RDSEED` Erratum
- **Root Causes**:
  1. `CPUMR3CpuId-x86.cpp` unconditionally zeroed `0x80000021`, stripping safe Zen 3/4/5/6 architectural, fast string-op, and SRSO immunity flags.
  2. `CPUID 0x8000001A` masked off bit 2 (`FP256`), causing Linux/Windows math/crypto libraries on Zen 2–6 to fall back to Zen 1 double-pumped 128-bit AVX paths.
  3. `CPUID 0x80000008.EBX` masked off `CLZERO` (fast unprivileged 64-byte cache-line zeroing) and `XSAVE_ER_PTR` (`RstrFpErrPtrs`).
  4. Upstream copy-paste bug at `CPUMR3CpuId-x86.cpp:1911` masked `EBX_RDSEED` instead of `EBX_CLFLUSHOPT` for `CLFLUSHOPT`.
  5. Unpatched AMD Zen 5 (Ryzen 9000 / Family `1Ah`) AGESA BIOSes suffer from `AMD-SB-7055` where 32-bit `RDSEED` returns `0` with `CF=1`, hanging/breaking guest kernels and crypto libraries.
- **Fix** (`include/iprt/x86.h`, `src/VBox/VMM/VMMR3/target-x86/CPUMR3CpuId-x86.cpp`):
  - Defined `X86_CPUID_AMD_21_EAX_NO_NESTED_DATA_BP` (bit 0), `X86_CPUID_AMD_21_EAX_LFENCE_ALWAYS_SERIALIZING` (bit 2), `X86_CPUID_AMD_21_EAX_NULL_SEL_CLR_BASE` (bit 6), `X86_CPUID_AMD_21_EAX_FSRS` (bit 10), and `X86_CPUID_AMD_21_EAX_FSRC` (bit 11), and preserved a safe whitelist on `0x80000021.EAX` (keeping host-specific MSR/AutoIBRS/SMM bits masked).
  - Exposed `FP256` (`0x8000001A.EAX[2]`) whenever guest AVX2 is enabled, plus `CLZERO` and `XSAVE_ER_PTR` on `0x80000008.EBX`, and fixed the `CLFLUSHOPT` mask typo.
  - Added `cpumR3IsAmdZen5RdSeedBroken()`: on Zen 5 hosts, runs a fast 64-sample 32-bit `RDSEED` check (exits on first non-zero sample on healthy/patched CPUs). If all 64 successful reads return `0`, automatically masks `RDSEED` from guest CPUID and logs an AGESA BIOS update warning.

### 3.4 AMD Ryzen Dual-CCD / Multi-CCD & 3D V-Cache (`X3D`) Scheduling, I/O Offload & Guest L3 Topology
- **Root Cause**: On multi-CCD AMD Ryzen / Threadripper / EPYC CPUs (`5900X/5950X`, `7900X/7900X3D/7950X/7950X3D`, `9900X/9900X3D/9950X/9950X3D`), the host scheduler scatters a VM's EMT vCPU threads and host I/O/device worker threads across CCDs, causing ~75–95 ns cross-CCD Infinity Fabric hops, guest L3 cache pollution, and SMT contention while leaving secondary CCDs underutilized.
- **Fix** (`src/VBox/VMM/include/VMInternal.h`, `src/VBox/VMM/include/CPUMInternal.h`, `src/VBox/VMM/VMMR3/VMR3.cpp`, `src/VBox/VMM/VMMR3/VMR3Emt.cpp`, `src/VBox/VMM/VMMR3/PDMR3Thread.cpp`, `src/VBox/VMM/VMMR3/target-x86/CPUMR3CpuId-x86.cpp`):
  - Enumerates host L3 cache domains (CCDs), cache sizes, and actual physical core counts per CCD (Windows `GetLogicalProcessorInformationEx(RelationCache + RelationProcessorCore)` / Linux `/sys/devices/system/cpu/cpu*/cache/index3` + `thread_siblings_list`), sorting largest L3 cache first (automatically placing the **96 MiB 3D V-Cache CCD** first on asymmetric X3D CPUs).
  - **Dual-CCD Dedicated Split (`cCpus <= physical cores in primary CCD`, e.g., 1–8 vCPUs on 5950X/7950X/7950X3D/9950X/9950X3D)**:
    - Pins all guest EMT vCPUs (`0..cCpus-1`) to the **primary CCD** (3D V-Cache CCD on X3D) so every vCPU gets a dedicated physical core with intra-CCD L3 sharing.
    - Offloads all PDM device/I/O/VMSVGA/audio/network worker threads (`PDMR3ThreadIAmRunning` -> `vmR3ApplyIoThreadAffinity`) to the **secondary CCD** (high-clock frequency CCD on X3D) so both CCDs run in parallel with zero guest L3 cache pollution.
  - **Balanced Split-CCD Partitioning + Guest L3 Alignment (`cCpus > physical cores in primary CCD`, e.g., 9–16+ vCPUs on dual-CCD Ryzen)**:
    - Partitions EMT vCPUs in contiguous blocks across all CCDs (e.g., 16 vCPUs -> `vCPU 0..7` on CCD #0, `vCPU 8..15` on CCD #1) so physical cores on **both CCDs** are utilized in parallel without vCPUs bouncing across Infinity Fabric.
    - Updates guest **`CPUID 0x8000001D` (Level 3 cache subleaf)** via `cpumR3SetAmdL3CacheSharing()` when evenly partitioned into power-of-2 blocks so Linux & Windows guest schedulers see the exact multi-CCD L3 cache boundaries.
  - Configurable via CFGM: `/VMM/AmdCcdAffinity` (`true`), `/VMM/AmdCcdMode` (`"auto"` | `"single"` | `"split"` | `"off"`), `/VMM/AmdCcdIndex` (`-1` auto or `0, 1, ...`), and `/VMM/AmdIoCcdOffload` (`true`).

### 3.3 Zen 4 / Zen 5 / Zen 6 Broken Virtualized `VMSAVE`/`VMLOAD` (VLS) & Zen SMP Pause Filtering
- **Root Cause**:
  1. `ConsoleImplConfigX86.cpp` unconditionally inserted `/HM/SvmVirtVmsaveVmload = 1` whenever the host CPU advertised `CPUID 0x8000000A.EDX[15]`, completely ignoring the per-VM `--virt-vmsave-vmload=off` (`HWVirtExPropertyType_VirtVmsaveVmload`) setting!
  2. On AMD **Zen 4** (Ryzen 7000/8000), **Zen 5** (Ryzen 9000 / AI 300), and **Zen 6** (Family `1Bh`) client CPUs, virtualized `VMSAVE`/`VMLOAD` (VLS) can trigger host hangs or instant hard reboots under nested/SVM workloads.
  3. `SvmPauseFilter` and `SvmPauseFilterThreshold` defaulted to `0` (disabled), allowing multi-vCPU guest spinlocks to thrash across Ryzen CCX/CCD domains.
- **Fix** (`src/VBox/Main/src-client/ConsoleImplConfigX86.cpp`, `src/VBox/VMM/VMMR3/target-x86/HMR3-x86.cpp`):
  - Fixed `ConsoleImplConfigX86.cpp` to check both `host->GetProcessorFeature(ProcessorFeature_VirtVmsaveVmload)` and `platformX86->GetHWVirtExProperty(HWVirtExPropertyType_VirtVmsaveVmload)` (making `--virt-vmsave-vmload=off` actually work) and only emit `/HM/SvmVirtVmsaveVmload = 0` when disabled so `HMR3` can apply microarch safeguards cleanly.
  - In `hmR3InitFinalizeR3()`, automatically disable `pVM->hm.s.svm.fVirtVmsaveVmload = false` on AMD **Zen 4 / Zen 5 / Zen 6** (`>= kCpumMicroarch_AMD_Zen4_Ryzen`) hosts unless explicitly forced via `VBoxInternal/HM/SvmVirtVmsaveVmload`. When disabled, `HMR0SVM-x86.cpp` keeps `LbrVirt.u1VirtVmsaveVmload = 0` and safely intercepts/emulates guest `VMSAVE`/`VMLOAD` via IEM.
  - On multi-vCPU VMs (`cCpus > 1`) running on AMD **Zen 2 / Zen 3 / Zen 4 / Zen 5 / Zen 6** hosts, default `SvmPauseFilter = 3000` and `SvmPauseFilterThreshold = 128` unless overridden via `/HM/SvmPauseFilter` / `/HM/SvmPauseFilterThreshold` (ring-0 still gates on hardware CPUID support).

---

## 4. Live Benchmarks (Windows 11 x64, AMD Ryzen 9 5950X, WHPX/NEM Driverless)

Test VM configuration: **4 GB RAM, 4 vCPUs, 32 MB VMSVGA VRAM**.

| Test Case | Before (Upstream VirtualBox) | After (HyperBox) | Delta |
|---|---|---|---|
| **4 GB / 4-vCPU Libreboot Cold Boot** (to SeaBIOS `PIT: mode=2`) | **20.32s** | **2.69s** VM log (**2.78s** wall) | **7.5× faster (-87%)** |
| **4 GB RAM NPT Pre-Population (`WHvAdviseGpaRange`)** | Lazy (~1M 4 KB faults, ~19s) | **514–574 ms** total (`Prefetch=1`) | Eliminated cold-start stall |
| **4 GB / 4-vCPU Libreboot 5× Consecutive Resets** | `nemR3NativeReset` = no-op | **5/5 PASS** (0.92–0.98s VM log, 0 errors) | Zero freezes |
| **4 GB / 4-vCPU Custom RGB UEFI Cold Boot** (`FaultTolerantWriteDxe`) | **>14s stall** (**518,616** `ExitMemUnmapped`) | **3.23s** full boot (**0.23s** in FTW, ~13.5k exits) | **>60× faster NVRAM scan (-97.4% exits)** |
| **4 GB / 4-vCPU Custom RGB UEFI 3× Resets** | >14s stall + no-op reset | **3/3 PASS** (**1.26–1.31s** VM log, ~100 ms FTW) | Instant clean reboots |
| **4 GB / 4-vCPU Stock UEFI Cold Boot** (to `PS2K` init) | Lazy NPT stalls | **2.14s** VM log (**2.23s** wall) | Instant cold boot |
| **4 GB / 4-vCPU Stock UEFI 5× Consecutive Resets** | `nemR3NativeReset` = no-op | **5/5 PASS** (0.95–0.97s VM log, 0 errors) | Zero freezes |
| **Microarch Detection (Ryzen 9 5950X)** | `AMD_Unknown` | `AMD_Zen3_Ryzen` | Recognized |
| **Dual-CCD Scheduling (Ryzen 9 5950X, 8 vCPU)** | Unpinned across both CCDs | EMT `0..7` -> CCD #0 (`0xffff`), PDM I/O/device workers -> CCD #1 (`0xffff0000`) | Verified (2.02s UEFI boot) |
| **Dual-CCD Split + Guest L3 (Ryzen 9 5950X, 16 vCPU)** | Unpinned + single 16T L3 | EMT `0..7` -> CCD #0, `8..15` -> CCD #1, `CPUID 0x8000001D/3` -> 8 vCPU/L3 | Verified (1.91s UEFI boot) |
| **Guest `CPUID 0x80000008 / 0x1A / 0x21`** | `CLZERO=0`, `XSaveErPtr=0`, `FP256=0`, `0x21=0` | `CLZERO=1`, `XSaveErPtr=1`, `FP256=1` (`0x6`), `0x21=0x1` | Preserved |
