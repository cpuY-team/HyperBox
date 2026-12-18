# HyperBox Native USB 3.0 (xHCI) & Modern macOS Guest Support

> **Runtime testing note:** Live VM boot and hardware verification have been performed on **Windows 11 x64 (`win.amd64`, driverless WHPX/NEM, AMD Ryzen 9 5950X)** only. Linux and macOS host builds are compiled in CI and remain experimental.

---

## 1. Native GPLv3 USB 3.0 (xHCI) Enhancements

VirtualBox 7.2 / HyperBox includes full open-source GPLv3 implementations of **USB 2.0 (EHCI)**, **USB 3.0 (xHCI)**, **NVMe**, and **Host Webcam Passthrough** directly in `VBoxDD` — no proprietary Oracle PUEL Extension Pack is required.

HyperBox adds the following native USB 3.0 improvements:

1. **USB 3.0 Standard Reporting Fix** (`src/VBox/Main/src-server/USBControllerImpl.cpp`):
   - `IUSBController::USBStandard` now reports `0x0300` (USB 3.0) for `USBControllerType_XHCI` instead of `0x0200`.
2. **USB 3.0 (xHCI) Enabled by Default on Modern Guests** (`src/VBox/Main/src-all/Global.cpp`):
   - Enabled `VBOXOSHINT_USB3` by default on modern 64-bit Linux distributions (`VBOX_LINUX_OSHINTS_A_X64`) and **macOS 10.11 El Capitan through macOS 15 Sequoia** (required by macOS 11+ where Apple dropped legacy USB 1.1/2.0 HID support).
3. **Modern Intel xHCI Controller Models** (`src/VBox/Devices/USB/DevXHCI.cpp`, `ConsoleImplConfigCommon.cpp`):
   - Added Intel **`SunrisePoint`** (`8086:A12F`, 100/200-Series PCH) and **`CannonPoint`** (`8086:A36D`, 300-Series PCH) chip profiles alongside `PantherPoint` (`8086:1E31`, default), `LynxPoint` (`8086:8C31`), and Renesas `uPD720201` (`1912:0014`).
   - Configurable per-VM or globally via extradata:
     ```bash
     VBoxManage setextradata "<VM>" "VBoxInternal2/XhciChipType" "CannonPoint"
     ```

---

## 2. Modern macOS Guest Support (10.14 Mojave – 15 Sequoia)

Stock VirtualBox templates stopped at **macOS 10.13 High Sierra** (2017) with 1 vCPU, 2 GB RAM, 16 MB VRAM, USB 1.1 OHCI, and host non-Apple DMI passthrough — causing modern macOS installers/kernels to panic or lose input, especially on **AMD Ryzen** hosts.

### New Built-in macOS Guest Templates
Added to `include/VBox/ostypes.h`, `src/VBox/Main/src-all/Global.cpp`, and `UIIconPool.cpp`:

| Guest OS ID | Display Name | Default vCPU / RAM / VRAM / Disk | Defaults |
|---|---|---|---|
| `MacOS1014_64` | macOS 10.14 Mojave (64-bit) | 4 vCPU / 4 GB / 128 MB / 64 GB | EFI, ICH9, USB 3.0 xHCI, VMSVGA, AHCI, HDA, X2APIC |
| `MacOS1015_64` | macOS 10.15 Catalina (64-bit) | 4 vCPU / 4 GB / 128 MB / 64 GB | EFI, ICH9, USB 3.0 xHCI, VMSVGA, AHCI, HDA, X2APIC |
| `MacOS11_64` | macOS 11 Big Sur (64-bit) | 4 vCPU / 6 GB / 128 MB / 80 GB | EFI, ICH9, USB 3.0 xHCI, VMSVGA, AHCI, HDA, X2APIC |
| `MacOS12_64` | macOS 12 Monterey (64-bit) | 4 vCPU / 6 GB / 128 MB / 80 GB | EFI, ICH9, USB 3.0 xHCI, VMSVGA, AHCI, HDA, X2APIC |
| `MacOS13_64` | macOS 13 Ventura (64-bit) | 4 vCPU / 8 GB / 128 MB / 80 GB | EFI, ICH9, USB 3.0 xHCI, VMSVGA, AHCI, HDA, X2APIC |
| `MacOS14_64` | macOS 14 Sonoma (64-bit) | 4 vCPU / 8 GB / 128 MB / 80 GB | EFI, ICH9, USB 3.0 xHCI, VMSVGA, AHCI, HDA, X2APIC |
| `MacOS15_64` | macOS 15 Sequoia (64-bit) | 4 vCPU / 8 GB / 128 MB / 80 GB | EFI, ICH9, USB 3.0 xHCI, VMSVGA, AHCI, HDA, X2APIC |

### Automatic macOS Platform Fixes (`ConsoleImplConfigX86.cpp` & `CPUMR3CpuId-x86.cpp`)
1. **Automatic Intel CPU Profile on AMD Hosts**:
   - When launching a macOS guest on an AMD CPU (e.g. Ryzen 5000–9000) without an explicit `--cpu-profile`, HyperBox automatically selects **`Intel Core i7-6700K`** (Skylake — AVX2/FMA/BMI1/BMI2/MOVBE/SMEP, supported through macOS 15 Sequoia) for generic 64-bit `MacOS_64` and macOS 10.10–15, or `Intel Xeon X5482 3.20GHz` for legacy 32-bit `MacOS` and 10.6–10.9.
   - Opt-out anytime via `VBoxManage setextradata "<VM>" "VBoxInternal2/MacOSAutoCpuProfile" "0"` or `--cpu-profile`.
2. **AMD WHPX (NEM) Cross-Vendor `#GP`, 64-bit `SYSENTER` MSR & Long-Mode `SYSENTER`/`SYSEXIT` Fix (`NEMR3Native-win-x86.cpp`)**:
   - On AMD/Hygon hosts under Windows Hypervisor Platform (WHPX/SVM), Hyper-V rejects 64-bit `WHvX64RegisterSysenterEip` / `WHvX64RegisterSysenterEsp` values (`> 0xFFFFFFFF`, such as macOS XNU's `hi64_sysenter` = `0xfffffd0000094690`) with `ERROR_HV_INVALID_PARAMETER` (Guru Meditation `-225 / VERR_INTERNAL_ERROR`), raises `#GP(0)` on Intel-only 64-bit `SYSENTER` MSR writes unless `#GP` is intercepted (previously only enabled under `VMSVGA` via `fTrapXcptGpForLovelyMesaDrv`, causing `VBoxVGA` macOS VMs to triple-fault right after `End RandomSeed`), and raises `#UD` on long-mode `SYSENTER`/`SYSEXIT`.
   - HyperBox intercepts `#GP` in WHPX whenever a non-AMD (Intel) CPU profile is spoofed on an AMD/Hygon host so those MSR accesses emulate cleanly via IEM under **any** graphics controller (`VBoxVGA`, `VBoxSVGA`, or `VMSVGA`), masks `SYSENTER_EIP`/`SYSENTER_ESP` to 32-bit when syncing into WHPX while preserving the full 64-bit values in `CPUMCTX`, and emulates long-mode `SYSENTER` (`0f 34`) / `SYSEXIT` (`0f 35`) `#UD` exits via IEM.
   - Upgraded `MacOS_64` and `MacOS1011..1013_64` templates in `Global.cpp` to default to `VMSVGA` (with 2 vCPU / 4 GB RAM / 128 MB VRAM / USB 3.0 xHCI on `MacOS_64`).
   - Live-verified booting **macOS High Sierra 10.13.6** (`Darwin Kernel 17.7.0`, APFS, `BaseSystem.dmg`, `launchd`, `WindowServer`) on Windows 11 x64 + AMD Ryzen 9 5950X (WHPX/NEM) with both `VBoxVGA` and `VMSVGA` and zero Guru Meditations *(only tested on Windows)*.
3. **Synthesized Intel `CPUID 0x15` & `CPUID 0x16` Frequency Leaves**:
   - Stock VirtualBox zeroed `CPUID 0x15` (TSC / Core Crystal Clock) and `CPUID 0x16` (Processor Base/Max/Bus Frequency), causing XNU `tsc_init` / `lapic_init` panics or clock drift on Skylake+ profiles and AMD hosts.
   - HyperBox enables `/CPUM/SynthesizeTscFreqLeaves` for macOS guests and synthesizes exact values from `TMCpuTicksPerSecond(pVM)` using Intel's standard 24 MHz core crystal clock and 100 MHz bus reference in `cpumR3CpuIdRing3InitDone()`.
4. **Clean Apple SMBIOS / DMI & 1080p EFI GOP Defaults**:
   - Passes host DMI (`DmiUseHostInfo=1`) only on real Apple hardware; on non-Apple Windows/Linux PCs, applies clean Apple SMBIOS defaults (`iMacPro1,1` / `Mac-7BA5B2D9E42DDD94` for macOS 10.14–15, `MacBookPro11,3` for 10.6–10.13) and defaults EFI GOP resolution to **`1920x1080`**.
   - Every SMBIOS field remains 100% overridable via standard `VBoxInternal/Devices/efi/0/Config/Dmi*` extradata.
5. **Apple SMC Spoofing (`DevSmc.cpp` & `ConsoleImplConfigX86.cpp`)**:
   - Fixed two upstream `DevSmc` bugs: `smcKeyGetByIndex()` off-by-2 enumeration offset (which leaked non-enum `OSK0`/`OSK1` and dropped the last two keys) and stubbed `smcKeyPutPrepare()` / `smcKeyPutValue()` (`SMC_CMD_PUT_KEY` writes now actually dispatch key putters).
   - Expanded Apple SMC 2.x keyset to **26 sorted enumerated keys** (`#KEY`, `$Adr`, `$Num`, `ACIN`, `BATP`, `BEMB`, `BNum`, `EPCI`, `FNum`, `LKSB`, `MSDW`, `MSFW`, `MSLD`, `MSPS`, `MSSD`, `MSSP`, `MSTf`, `NATJ`, `NATi`, `NTOK`, `RBr `, `REV `, `RPlt`, `RVBF`, `RVUF`, `TC0P`) plus `OSK0`/`OSK1`.
   - Built-in **SMC + SMBIOS synchronized spoofing profiles** via `VBoxInternal2/SmcProfile`:
     | Profile | SMC `REV ` | `RBr ` / `RPlt` | SMBIOS Board-ID | Form Factor (`BNum`) |
     |---|---|---|---|---|
     | `iMacPro1,1` *(default 10.14–15)* | `2.45f0` | `j137` | `Mac-7BA5B2D9E42DDD94` | Desktop (`0`) |
     | `MacPro7,1` | `2.51f3` | `j160` | `Mac-27AD2F918AE68F61` | Desktop (`0`) |
     | `iMac20,1` | `2.55f1` | `j185` | `Mac-CFF7D910A743CAAF` | Desktop (`0`) |
     | `MacBookPro16,1` | `2.58f1` | `j152f` | `Mac-E1008331FDC96864` | Laptop (`1`) |
     | `MacBookPro11,3` *(default 10.6–10.13)* | `2.19f12` | `d8` | `Mac-2BD1B31983FE1663` | Laptop (`1`) |
     | `VirtualBox` | `2.03f53` | `t9` | *(legacy)* | Legacy (`0`) |
   - Per-field overrides:
     ```bash
     VBoxManage setextradata "<VM>" "VBoxInternal2/SmcProfile" "MacPro7,1"
     VBoxManage setextradata "<VM>" "VBoxInternal2/SmcRevision" "2.51f3"
     VBoxManage setextradata "<VM>" "VBoxInternal2/SmcBranch" "j160"
     VBoxManage setextradata "<VM>" "VBoxInternal2/SmcPlatform" "j160"
     VBoxManage setextradata "<VM>" "VBoxInternal2/SmcBatteryCount" "0"
     VBoxManage setextradata "<VM>" "VBoxInternal2/SmcCpuTempC" "42"
     ```
   - Supports per-VM or global `VBoxInternal2/SmcDeviceKey` extradata as well as the `HYPERBOX_MACOS_OSK` environment variable fallback on non-Apple hosts.
   - **GUI Option**: Configurable directly in **Settings → System → Motherboard → Apple SMC Spoofing** (profile selector: `Auto (OS Default)`, `iMacPro1,1`, `MacPro7,1`, `iMac20,1`, `MacBookPro16,1`, `MacBookPro11,3`, `VirtualBox Legacy`, `Disabled`) plus an expandable **Custom SMC Overrides** panel for `SMC Revision`, `Branch / Platform`, `Battery / CPU Temp`, and `OSK Key`.
