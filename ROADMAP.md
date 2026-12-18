# HyperBox — Fork Objectives & Technical Roadmap

> **HyperBox** (`cpuY-team/HyperBox`) is an enhanced fork of **Oracle VirtualBox** (`VirtualBox/virtualbox`, currently based on VirtualBox 7.2 trunk) focused on modern hardware support, broader architecture & VirtIO coverage, better graphics & macOS support, host CPU/hypervisor optimizations, and low-end PC efficiency.

---

## Quick Objectives Checklist

| # | Objective | Scope / Platform | Priority Track | Status |
|---|-----------|------------------|----------------|--------|
| 1 | [Custom BIOS / EFI](#1-custom-bios--efi) | All Hosts | Phase 1 — Core Foundation | `[~]` In Progress |
| 2 | [Serial Console](#2-serial-console) | All Hosts | Phase 1 — Core Foundation | `[ ]` Planned |
| 3 | [Custom GPU / CPU (Spoofing)](#3-custom-gpu--cpu-spoofing) | All Hosts | Phase 1 — Core Foundation | `[ ]` Planned |
| 4 | [Expanded Media Format Support](#4-expanded-media-format-support-ajout-de-plus-de-support-de-média) | All Hosts | Phase 1 — Core Foundation | `[ ]` Planned |
| 5 | [WHPX / Hyper-V Optimization](#5-whpx--hyper-v-optimization-opti-whcihyper-v) | Windows Host | Phase 1 — Host Perf | `[~]` In Progress |
| 6 | [AMD Ryzen Host Optimization](#6-amd-ryzen-host-optimization-opti-ryzen-host) | All Hosts (AMD) | Phase 1 — Host Perf | `[~]` In Progress |
| 7 | [Intel P-core / E-core Management](#7-intel-p-core--e-core-management-gestion-pcore-ecore-intel) | All Hosts (Intel Hybrid) | Phase 1 — Host Perf | `[ ]` Planned |
| 8 | [Low-End PC Performance Optimization](#8-low-end-pc-performance-optimization-opti-perf-pour-pc-pas-puissant) | All Hosts | Phase 2 — Performance & UX | `[ ]` Planned |
| 9 | [Expanded VirtIO Support](#9-expanded-virtio-support-ajout-support-virtio) | All Hosts / Guests | Phase 2 — Virtual Devices | `[ ]` Planned |
| 10 | [Better Guest-Side GPU Support](#10-better-guest-side-gpu-support-meilleur-support-gpu-guest-side) | All Hosts / Guests | Phase 2 — Graphics | `[ ]` Planned |
| 11 | [Better macOS Guest & Host Support](#11-better-macos-guest--host-support-meilleur-support-macos-guesthost) | macOS Host & Guest | Phase 2 — Platform | `[~]` In Progress |
| 12 | [Hardware Passthrough (**Linux Host Only**)](#12-hardware-passthrough-linux-host-only--pour-linux-seulement) | **Linux Host Only** | Phase 2 — Platform | `[ ]` Planned |
| 13 | [ARM Support (Windows, Linux, macOS)](#13-arm-support-windows-linux-macos) | Win / Linux / macOS | Phase 3 — Architectures | `[ ]` Planned |
| 14 | [TCG Software Virtualization (`virt TCG`)](#14-tcg-software-virtualization-virt-tcg) | All Hosts | Phase 3 — Architectures | `[ ]` Planned |
| 15 | [Multi-Architecture Support like QEMU](#15-multi-architecture-support-like-qemu-support-de-toutes-les-archs-comme-qemu) | All Hosts | Phase 3 — Architectures | `[ ]` Planned |

---

## Detailed Objectives & VirtualBox Subsystem Mapping

### 1. Custom BIOS / EFI
- **Goal**: Allow users to load custom legacy BIOS ROMs and custom UEFI/OVMF firmware images (including custom NVRAM/variable templates, SMBIOS/ACPI table overrides, and Secure Boot key management) directly via UI and `VBoxManage`.
- **Current Baseline**: VirtualBox bundles prebuilt BIOS and EDK2-based EFI blobs with limited custom-firmware exposure via extradata.
- **Target Subsystems**:
  - `src/VBox/Devices/EFI/` (`DevEFI.cpp`, `DevEFI-armv8.cpp`, `DevFlash.cpp`, `Firmware/`, `FirmwareBin/`)
  - `src/VBox/Devices/PC/` (`DevPcBios.cpp`, `DevACPI.cpp`, `DevFwCommon.cpp`, `DevQemuFwCfg.cpp`)
  - `src/VBox/Main/` (machine XML schema / API properties)
  - `src/VBox/Frontends/VBoxManage/` & `src/VBox/Frontends/VirtualBox/`
- **Milestones**:
  - [x] Built-in Custom RGB UEFI (`VBoxEFI-amd64-CUSTOM-RGB.fd`) alongside Stock UEFI (`VBoxEFI-amd64.fd`), embedded in `VBoxDD2` and selectable via VM Settings → System → Motherboard (`Firmware Image`) or `VBoxInternal2/EfiRom` extradata.
  - [x] Built-in full **Libreboot** port (`HyperBox-Libreboot-amd64.rom`: coreboot + SeaBIOS + GRUB2 + U-Boot + Memtest86+ + SeaVGABIOS) as a 3rd prebuilt firmware option, with Coreboot ROM loader (`DevPcBios.cpp`) and extended QEMU `fw_cfg` support (`DevQemuFwCfg.cpp`).
  - [x] GUI option to browse and load any external custom UEFI/Coreboot firmware image (`.fd`, `.rom`, `.bin`) with validation.
  - [ ] First-class `VBoxManage` flags for custom BIOS ROM / UEFI code + NVRAM files.
  - [ ] Support custom legacy BIOS ROM selection in GUI/CLI, custom ACPI SSDT/DSDT table injection, and `fw_cfg` entries.
  - [ ] Clean runtime fallback if a custom firmware image fails to load.

---

### 2. Serial Console
- **Goal**: Provide a built-in, interactive serial console experience directly inside HyperBox (GUI terminal tab/window + direct CLI attach in `VBoxManage`/`VBoxHeadless`) with full ANSI/VT100/xterm support, scrollback, copy/paste, and logging—no external named-pipe/socat/PuTTY setup required.
- **Current Baseline**: VirtualBox emulates 16550A (`DevSerial.cpp`) and PL011 (`DevPL011.cpp`) UARTs backed by named pipes, TCP sockets, raw files, or host serial devices, but has no integrated interactive console frontend.
- **Target Subsystems**:
  - `src/VBox/Devices/Serial/` (`DevSerial.cpp`, `DevPL011.cpp`, `DrvChar.cpp`, `UartCore.cpp`)
  - `src/VBox/Frontends/VirtualBox/` (integrated Qt terminal widget / console view)
  - `src/VBox/Frontends/VBoxManage/` & `src/VBox/Frontends/VBoxHeadless/` (`attach-serial` / PTY mode)
- **Milestones**:
  - [ ] Add direct interactive PTY/console attach via `VBoxManage`.
  - [ ] Add an embedded serial console tab/window in the HyperBox Qt GUI.
  - [ ] Support baud/flow-control presets, session logging, and ARM PL011 console out of the box.

---

### 3. Custom GPU / CPU (Spoofing)
- **Goal**: Expose clean, centralized profiles and overrides for guest-visible hardware identity: CPUID vendor/brand/leaves/hypervisor bit, PCI vendor/device/subsystem IDs, GPU model/VRAM/EDID reporting, and SMBIOS/DMI/ACPI strings.
- **Current Baseline**: Some fields can be tweaked manually via scattered `VBoxManage setextradata` keys and `CPUMR3Db` CPU profiles, but GPU/PCI/ACPI spoofing is incomplete and fragmented.
- **Target Subsystems**:
  - `src/VBox/VMM/VMMR3/` (`CPUMR3CpuIdInfo.cpp`, `CPUMR3CpuIdInfo-x86.cpp`, `CPUMR3Db.cpp`, `cpus/`)
  - `src/VBox/Devices/Graphics/` (`DevVGA.cpp`, `DevVGA-SVGA.cpp`)
  - `src/VBox/Devices/Bus/` (`DevPCI.cpp`, `DevPciIch9.cpp`)
  - `src/VBox/Devices/PC/` (`DevFwCommon.cpp`, `DevACPI.cpp`)
- **Milestones**:
  - [ ] Unified hardware-profile configuration (CPU brand/vendor/flags + hypervisor presence toggle).
  - [ ] Configurable PCI/GPU vendor, device, subsystem IDs, and custom EDID/monitor descriptors.
  - [ ] Consistent SMBIOS/DMI/ACPI OEM table customization without hardcoding VirtualBox strings.

---

### 4. Expanded Media Format Support (Ajout de plus de support de média)
- **Goal**: Broaden disk, optical, and removable media format support with reliable read/write, snapshot, and conversion capabilities.
- **Current Baseline**: VirtualBox supports `VDI`, `VMDK`, `VHD`, `VHDX`, `QCOW` (limited), `QED`, `Parallels`, `RAW`, `DMG`, `CUE`, `VISO`, and `ISCSI`.
- **Target Subsystems**:
  - `src/VBox/Storage/` (`VD.cpp`, `QCOW.cpp`, `VHDX.cpp`, `DMG.cpp`, `CUE.cpp`, `RAW.cpp`, `VISO.cpp`)
  - `src/VBox/Devices/Storage/` (NVMe, AHCI, VirtIO, SD/eMMC/flash media controllers)
- **Milestones**:
  - [ ] Full QCOW2 v3 support (read/write, backing files, compression/zstd, snapshots).
  - [ ] Improved VHDX (dynamic/differencing/resize) and macOS DMG/APFS image handling.
  - [ ] Additional image/optical/network formats (NBD, compressed/sparse raw, extended optical image formats, virtual SD/eMMC/NVMe).

---

### 5. WHPX / Hyper-V Optimization (Opti WHCI/Hyper-V)
- **Goal**: Significantly reduce the "turtle mode" performance penalty when running on Windows hosts with Hyper-V / VBS / Core Isolation enabled via the Windows Hypervisor Platform (WHPX / NEM).
- **Current Baseline**: VirtualBox falls back to `NEMR3Native-win-x86.cpp` (WHPX) when Hyper-V is active, which incurs higher VM-exit, MMIO/PIO, and interrupt-delivery overhead compared to native Ring-0 HM.
- **Target Subsystems**:
  - `src/VBox/VMM/VMMR3/target-x86/NEMR3Native-win-x86.cpp`
  - `src/VBox/VMM/VMMR3/target-x86/APICR3Nem-win-x86.cpp`
  - `src/VBox/VMM/VMMR3/target-armv8/NEMR3Native-win-armv8.cpp`
  - `src/VBox/VMM/VMMR3/EMR3Nem.cpp`
- **Milestones**:
  - [x] Pre-populate WHPX guest RAM / VRAM / ROM GPA ranges via `WHvAdviseGpaRange(WHvAdviseGpaRangeCodePopulate)` to eliminate lazy NPT cold-boot stalls (~7.5× faster 4 GB cold start).
  - [x] Direct read-only MMIO2 backing (QEMU `pflash`-style) for EFI NVRAM flash (`DevEFI.cpp` / `FlashCore.cpp`), eliminating 518,000+ `ExitMemUnmapped` WHPX exits during `FaultTolerantWriteDxe` (>60× faster UEFI NVRAM scan).
  - [x] Implement full `nemR3NativeReset` / `nemR3NativeResetCpu` vCPU state & pending-event/activity clearing to fix WHPX reboot freezes.
  - [ ] Benchmark & profile VM-exit hot paths under WHPX (I/O, MMIO, APIC, CR/MSR exits).
  - [ ] Optimize WHPX register batching, APIC virtualization, and dirty-page / memory mapping operations.
  - [ ] Improve Hyper-V enlightenments and nested virtualization stability on Windows 11+.

---

### 6. AMD Ryzen Host Optimization (Opti Ryzen Host)
- **Goal**: Maximize guest throughput and minimize latency on AMD Ryzen / Threadripper / EPYC (Zen 2/3/4/5 & X3D) hosts.
- **Current Baseline**: VirtualBox supports AMD-V/SVM in `HMR0SVM-x86.cpp` and generic CPU topology detection, without CCX/CCD-aware scheduling or X3D V-Cache affinity policies.
- **Target Subsystems**:
  - `src/VBox/VMM/VMMR0/target-x86/HMR0SVM-x86.cpp`
  - `src/VBox/VMM/VMMR3/CPUMR3Host-x86.cpp`
  - `src/VBox/Runtime/` (host topology & thread affinity APIs)
- **Milestones**:
  - [x] Add AMD Zen 2 / Zen 3 / Zen 4 / Zen 5 / Zen 6 (Family `17h`/`19h`/`1Ah`/`1Bh`) microarchitecture detection, sanitize `CPUID 0x80000021` (`LFENCE_ALWAYS_SERIALIZING`, `FSRS`/`FSRC`, `SRSO_NO`), expose `FP256` / `CLZERO` / `XSaveErPtr`, and auto-guard Zen 5 `RDSEED` erratum (`AMD-SB-7055`).
  - [x] Fix broken virtualized `VMSAVE`/`VMLOAD` (VLS) on Zen 4/5/6: wire up per-VM `--virt-vmsave-vmload` in `ConsoleImplConfigX86.cpp`, disable `SvmVirtVmsaveVmload` by default on Zen 4/5/6 hosts, and enable SVM pause filtering by default on multi-vCPU Zen 2–6 hosts.
  - [x] Detect AMD CCD/CCX & L3 cache domains (including asymmetric 3D V-Cache CCDs) on Windows and Linux (`VMR3.cpp`).
  - [x] Keep a VM's vCPUs pinned within a single CCD (preferring the largest L3 / 3D V-Cache CCD) while offloading PDM device/I/O/VMSVGA worker threads to the secondary CCD when `cCpus` fits in one CCD's physical cores.
  - [x] Partition larger VMs (`cCpus > physical cores/CCD`) across both/all CCDs in contiguous vCPU blocks with matching guest `CPUID 0x8000001D` L3 cache domain topology.
  - [ ] Optimize SVM AVIC / x2AVIC paths where supported by host firmware.

---

### 7. Intel P-core / E-core Management (Gestion Pcore Ecore Intel)
- **Goal**: Add full hybrid CPU scheduling and topology management for Intel 12th-gen+ (Alder Lake, Raptor Lake, Meteor Lake, Arrow Lake, etc.) P-cores and E-cores.
- **Current Baseline**: vCPU threads can be migrated freely by the host OS between P-cores and E-cores, causing inconsistent performance, asymmetric feature/frequency behavior, and jitter.
- **Target Subsystems**:
  - `src/VBox/VMM/VMMR0/target-x86/HMR0VMX-x86.cpp`
  - `src/VBox/VMM/VMMR3/CPUMR3Host-x86.cpp`
  - `src/VBox/VMM/VMMR3/EM*.cpp`
  - `src/VBox/Runtime/` (`RTThreadSetAffinity` / host CPU core-type detection)
  - `src/VBox/Frontends/VirtualBox/` & `src/VBox/Frontends/VBoxManage/`
- **Milestones**:
  - [ ] Detect Intel hybrid core types (`CPUID.1Ah` + OS hybrid scheduling APIs on Windows/Linux).
  - [ ] Add VM scheduling policies: `p-cores-only`, `e-cores-only`, `hybrid-aware` (pinning vCPUs to matching core classes), or `auto`.
  - [ ] Ensure consistent CPUID/TSC/feature advertisement across hybrid cores.

---

### 8. Low-End PC Performance Optimization (Opti perf pour PC pas puissant)
- **Goal**: Make HyperBox fast, responsive, and lightweight on low-spec / older PCs (limited RAM, 2–4 CPU cores, integrated GPUs, HDDs/slow SSDs).
- **Current Baseline**: Default VM settings and Qt GUI / timer / graphics overhead can be heavy on resource-constrained hosts.
- **Target Subsystems**:
  - `src/VBox/VMM/VMMR3/` (`PGM*.cpp`, `TM*.cpp`, `EM*.cpp`)
  - `src/VBox/Frontends/VirtualBox/`, `src/VBox/Frontends/VBoxSDL/`, `src/VBox/Frontends/VBoxHeadless/`
  - `src/VBox/Devices/Graphics/` (frame pacing / idle display throttling)
- **Milestones**:
  - [ ] Introduce a "Low-Resource / Eco" VM profile (lazy RAM allocation, smarter ballooning, tuned timer coalescing).
  - [ ] Reduce host idle CPU usage when a guest is idle or minimized (adaptive display refresh & I/O polling backoff).
  - [ ] Streamline lightweight frontend options (`VBoxSDL` / minimal GUI mode) with lower memory footprint.

---

### 9. Expanded VirtIO Support (Ajout support VirtIO)
- **Goal**: Bring modern VirtIO 1.x paravirtualized devices to HyperBox for lower overhead, better Linux/Windows/BSD guest compatibility, and higher I/O throughput.
- **Current Baseline**: VirtualBox already has `VirtioCore.cpp`, `DevVirtioNet.cpp`, and `DevVirtioSCSI.cpp`, but lacks key modern VirtIO devices.
- **Target Subsystems**:
  - `src/VBox/Devices/VirtIO/` (`VirtioCore.cpp`, `VirtioCore.h`)
  - `src/VBox/Devices/Storage/` (`DevVirtioSCSI.cpp`, new `DevVirtioBlk.cpp`)
  - `src/VBox/Devices/Graphics/` (new `DevVirtioGpu.cpp`)
  - `src/VBox/Devices/Input/`, `src/VBox/Devices/Audio/`, `src/VBox/Devices/Serial/`, `src/VBox/HostServices/SharedFolders/`
- **Milestones**:
  - [ ] Audit & harden `VirtioCore` for full VirtIO 1.1/1.2 packed-ring & MSI-X support.
  - [ ] Add `virtio-blk` and `virtio-input` (tablet/keyboard/mouse).
  - [ ] Add `virtio-gpu` (2D first, then 3D / VirGL / Venus), `virtio-snd`, `virtio-fs`, `virtio-serial`, and `virtio-balloon`.

---

### 10. Better Guest-Side GPU Support (Meilleur support GPU guest-side)
- **Goal**: Deliver smooth, modern 2D/3D graphics inside guests (Windows, Linux, macOS) with better Direct3D/OpenGL/Vulkan support, higher VRAM limits, and reliable multi-monitor/HiDPI/high-refresh displays.
- **Current Baseline**: VMSVGA (`DevVGA-SVGA3d*`) is limited primarily to D3D9/OpenGL-era paths and lower VRAM ceilings; Vulkan/DX11+/Wayland guest performance lags behind modern expectations.
- **Target Subsystems**:
  - `src/VBox/Devices/Graphics/` (`DevVGA-SVGA*.cpp`, `DevVGA-SVGA3d-dx*.cpp`, `DevVGA-SVGA3d-ogl.cpp`, `DevVGA-SVGA3d-cocoa.m`)
  - `src/VBox/Additions/3D/`, `src/VBox/Additions/win/Graphics/`, `src/VBox/Additions/linux/drm/`
- **Milestones**:
  - [ ] Expand configurable VRAM limits and improve VMSVGA DX11/DXVK/Metal backend stability.
  - [ ] Pair with `virtio-gpu` (VirGL / Vulkan Venus) for modern Linux and Windows guest 3D acceleration.
  - [ ] Improve guest display responsiveness (Wayland/KMS, Windows WDDM, HiDPI scaling, 120Hz+ refresh rates).

---

### 11. Better macOS Guest & Host Support (Meilleur support macOS guest/host)
- **Goal**: Make running macOS as a guest and running HyperBox on macOS hosts (Intel & Apple Silicon) smooth, stable, and well-supported.
- **Current Baseline**: VirtualBox includes `DevSmc.cpp`, macOS EFI support, `NEMR3Native-darwin-*.cpp`, and basic Darwin Guest Additions, but newer macOS guests require manual workarounds and lack polished Guest Additions.
- **Target Subsystems**:
  - `src/VBox/Devices/EFI/` (`DevSmc.cpp`, `DevEFI.cpp`, `DevEFI-armv8.cpp`)
  - `src/VBox/Additions/darwin/`
  - `src/VBox/VMM/VMMR3/target-x86/NEMR3Native-darwin-x86.cpp`
  - `src/VBox/VMM/VMMR3/target-armv8/NEMR3Native-darwin-armv8.cpp`
  - `src/VBox/Devices/Graphics/DevVGA-SVGA3d-cocoa.m`
- **Milestones**:
  - [x] Add native modern macOS guest templates (**macOS 10.14 Mojave through macOS 15 Sequoia**) with USB 3.0 (xHCI), EFI, ICH9, VMSVGA, 1920x1080 default EFI GOP, and modern RAM/vCPU/VRAM/disk defaults.
  - [x] Auto-select macOS-compatible Intel Skylake CPU profile (`Intel Core i7-6700K`) on AMD Ryzen hosts, synthesize Intel `CPUID 0x15` (24 MHz core crystal clock) and `CPUID 0x16` (processor/bus frequency) for XNU `tsc_init`/`lapic_init`, and apply clean Apple SMBIOS defaults (`iMacPro1,1` / `Mac-7BA5B2D9E42DDD94`) on non-Apple hosts.
  - [x] Upgrade native GPLv3 USB 3.0 (xHCI): fix `getUSBStandard()` (`0x0300`), add Intel `SunrisePoint` (`8086:A12F`) & `CannonPoint` (`8086:A36D`) chip models (`VBoxInternal2/XhciChipType`), and enable USB 3.0 by default on modern 64-bit Linux & macOS 10.11–15 guests.
  - [ ] Improve macOS Guest Additions (dynamic resolution, clipboard, shared folders, audio, graphics).
  - [ ] Strengthen macOS host support via Hypervisor.framework (x86_64 & Apple Silicon) and Metal-backed 3D rendering.

---

### 12. Hardware Passthrough (**Linux Host Only** — POUR LINUX SEULEMENT)
- **Goal**: Provide full, production-ready PCIe / GPU / NVMe / USB-controller hardware passthrough **strictly on Linux hosts** using VFIO and IOMMU.
- **Platform Constraint**: **Linux host only** (do not add Windows/macOS host PCIe passthrough hacks).
- **Current Baseline**: VirtualBox 7.2 contains VFIO device scaffolding (`src/VBox/Devices/Bus/DevPciVfio.cpp`) and virtual IOMMU code (`DevIommuAmd.cpp`, `DevIommuIntel.cpp`), which need completion, hardening, and user-facing integration.
- **Target Subsystems**:
  - `src/VBox/Devices/Bus/` (`DevPciVfio.cpp`, `DevPciVfio.h`, `DevIommuAmd.cpp`, `DevIommuIntel.cpp`, `DevPciIch9.cpp`)
  - `src/VBox/HostDrivers/Support/linux/`
  - `src/VBox/Frontends/VBoxManage/` & `src/VBox/Frontends/VirtualBox/` (Linux-only UI/CLI guards)
- **Milestones**:
  - [ ] Complete VFIO PCIe BAR, MSI/MSI-X, DMA mapping, and GPU ROM/reset support on Linux.
  - [ ] Add IOMMU group inspection & preflight checks in `VBoxManage` and GUI (Linux-gated).
  - [ ] Support GPU passthrough workflows (including Looking Glass / IVSHMEM shared-memory framebuffer option).

---

### 13. ARM Support (Windows, Linux, macOS)
- **Goal**: Achieve full first-class ARM64 (AArch64) host and guest support across **Windows**, **Linux**, and **macOS**.
- **Current Baseline**: VirtualBox 7.1/7.2 added `target-armv8` NEM backends (`NEMR3Native-win-armv8.cpp`, `NEMR3Native-linux-armv8.cpp`, `NEMR3Native-darwin-armv8.cpp`), GICv3, PL011, and ARMv8 EFI, but parity with x86_64 features and Guest Additions is still incomplete.
- **Target Subsystems**:
  - `src/VBox/VMM/VMMR3/target-armv8/`
  - `src/VBox/Devices/EFI/DevEFI-armv8.cpp`
  - `src/VBox/Devices/Serial/DevPL011.cpp`
  - `src/VBox/Additions/` (Windows ARM64, Linux aarch64, macOS arm64 Guest Additions)
- **Milestones**:
  - [ ] Reach host parity across Windows on ARM (WHPX), Linux ARM64 (KVM), and macOS Apple Silicon (HVF).
  - [ ] Ensure seamless VirtIO networking/storage/GPU/input for ARM64 guests.
  - [ ] Build & package Guest Additions for Windows ARM64, Linux ARM64, and macOS ARM64.

---

### 14. TCG Software Virtualization (`virt TCG`)
- **Goal**: Provide fast dynamic binary translation (JIT / TCG-style software virtualization) so guests can run without hardware virtualization (VT-x / AMD-V / KVM / HVF) and enable cross-architecture guest execution.
- **Current Baseline**: VirtualBox includes IEM (`IEMAllN8veRecompiler.cpp`, `IEMAllThrdRecompiler.cpp`), a native/threaded recompiler primarily targeting x86 guests.
- **Target Subsystems**:
  - `src/VBox/VMM/VMMR3/IEMR3.cpp`, `src/VBox/VMM/VMMR3/EMR3*.cpp`
  - `src/VBox/VMM/VMMAll/IEM*.cpp`
  - Optional modular JIT/TCG backend abstraction under `src/VBox/VMM/`
- **Milestones**:
  - [ ] Design a clean software-execution backend interface (extending IEM native recompiler and/or integrating a TCG-like IR/JIT layer).
  - [ ] Enable selectable "Software / TCG" execution mode per VM via CLI and GUI.
  - [ ] Support full-system boot of Linux/Windows guests in software-emulated mode with acceptable interactive speed.

---

### 15. Multi-Architecture Support like QEMU (Support de toutes les archs comme QEMU)
- **Goal**: Evolve HyperBox from an x86 + ARMv8 hypervisor into a modular multi-architecture virtualization/emulation platform inspired by QEMU (e.g., RISC-V, PowerPC, MIPS, ARM32, SPARC, etc.).
- **Current Baseline**: VirtualBox has begun separating `target-x86` and `target-armv8` inside `src/VBox/VMM/VMMR3/`, plus generic PCI ECAM (`DevPciGenericEcam.cpp`).
- **Target Subsystems**:
  - `src/VBox/VMM/VMMR3/target-*` (target CPU/MMU/IRQ abstraction)
  - `src/VBox/Devices/Bus/DevPciGenericEcam.cpp`, `src/VBox/Devices/PC/DevPcArch.cpp`
  - `src/VBox/Main/` (machine architecture registry & board presets)
  - `src/VBox/Frontends/` (architecture/machine picker in GUI & `VBoxManage`)
- **Milestones**:
  - [ ] Decouple machine/board definitions from x86 PC assumptions (memory maps, IRQ chips, firmware, device tree / ACPI).
  - [ ] Build on the `virt TCG` / IEM execution layer to add the first non-x86/ARM64 architecture (e.g., **RISC-V 64** `virt` board) as a reference template.
  - [ ] Establish a pluggable target-architecture framework for adding PowerPC, ARM32, MIPS, and other architectures cleanly.

---

## Upstream Sync & Development Rules

- **Upstream Remote**: `upstream` tracks `https://github.com/VirtualBox/virtualbox.git`; `origin` tracks `https://github.com/cpuY-team/HyperBox.git`.
- Keep fork-specific changes modular and well-isolated so rebasing/merging from `upstream/main` remains manageable.
- Follow `doc/VBox-CodingGuidelines.cpp`, `doc/VBox-MakefileGuidelines.cpp`, and security rules in `AGENTS.md`.
- Maintain GPLv3 license headers and Oracle copyright notices on modified upstream files.
