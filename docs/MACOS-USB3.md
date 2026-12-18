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
   - When launching a macOS guest on an AMD CPU (e.g. Ryzen 5000–9000) without an explicit `--cpu-profile`, HyperBox automatically selects **`Intel Core i7-6700K`** (Skylake — AVX2/FMA/BMI1/BMI2/MOVBE/SMEP, supported through macOS 15 Sequoia) for macOS 10.11–15, or `Intel Xeon X5482 3.20GHz` for legacy 10.6–10.9.
   - Opt-out anytime via `VBoxManage setextradata "<VM>" "VBoxInternal2/MacOSAutoCpuProfile" "0"` or `--cpu-profile`.
2. **Synthesized Intel `CPUID 0x15` & `CPUID 0x16` Frequency Leaves**:
   - Stock VirtualBox zeroed `CPUID 0x15` (TSC / Core Crystal Clock) and `CPUID 0x16` (Processor Base/Max/Bus Frequency), causing XNU `tsc_init` / `lapic_init` panics or clock drift on Skylake+ profiles and AMD hosts.
   - HyperBox enables `/CPUM/SynthesizeTscFreqLeaves` for macOS guests and synthesizes exact values from `TMCpuTicksPerSecond(pVM)` using Intel's standard 24 MHz core crystal clock and 100 MHz bus reference in `cpumR3CpuIdRing3InitDone()`.
3. **Clean Apple SMBIOS / DMI & 1080p EFI GOP Defaults**:
   - Passes host DMI (`DmiUseHostInfo=1`) only on real Apple hardware; on non-Apple Windows/Linux PCs, applies clean Apple SMBIOS defaults (`iMacPro1,1` / `Mac-7BA5B2D9E42DDD94` for macOS 10.14–15, `MacBookPro11,3` for 10.6–10.13) and defaults EFI GOP resolution to **`1920x1080`**.
   - Every SMBIOS field remains 100% overridable via standard `VBoxInternal/Devices/efi/0/Config/Dmi*` extradata.
4. **SMC Key Configuration**:
   - Supports per-VM or global `VBoxInternal2/SmcDeviceKey` extradata as well as the `HYPERBOX_MACOS_OSK` environment variable fallback on non-Apple hosts.
