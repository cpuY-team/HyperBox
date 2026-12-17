# HyperBox Firmware Subsystem & Branding Guide

This document describes HyperBox's custom firmware subsystem (**Stock UEFI**, **Custom RGB UEFI**, **Libreboot Full**, and **Custom External Firmware**), the low-level VirtualBox/HyperBox chipset & device changes required to boot **Libreboot / coreboot** natively, and the **HyperBox** application rebrand.

---

## Table of Contents

1. [Available Firmware Options](#1-available-firmware-options)
2. [Using Custom Firmware (GUI & CLI)](#2-using-custom-firmware-gui--cli)
3. [Libreboot Full Port Architecture](#3-libreboot-full-port-architecture)
4. [Booting Operating Systems under Libreboot](#4-booting-operating-systems-under-libreboot)
5. [HyperBox Application Rebrand](#5-hyperbox-application-rebrand)
6. [Verification & Testing](#6-verification--testing)
7. [Known Limitations & Troubleshooting](#7-known-limitations--troubleshooting)

---

## 1. Available Firmware Options

When **EFI** is enabled on an x86/x86_64 VM (`Settings → System → Motherboard`), HyperBox provides **three prebuilt embedded firmware images** (compiled directly into `VBoxDD2`) plus an external file picker:

| Option in GUI | Extradata Value (`VBoxInternal2/EfiRom`) | Binary | Size | Engine / Payloads |
|---|---|---|---|---|
| **Stock UEFI (Default)** | *(empty)* | `VBoxEFI-amd64.fd` / `VBoxEFI-x86.fd` | 4 MiB | Standard VirtualBox EDK2 UEFI |
| **Custom RGB UEFI** | `VBoxEFI-amd64-CUSTOM-RGB.fd` | `src/VBox/Devices/EFI/FirmwareBin/VBoxEFI-amd64-CUSTOM-RGB.fd` | 4 MiB | Custom EDK2 UEFI with `RgbStripDxe.efi` |
| **Libreboot Full** | `HyperBox-Libreboot-amd64.rom` | `src/VBox/Devices/EFI/FirmwareBin/HyperBox-Libreboot-amd64.rom` | 12 MiB | **coreboot 25.06** (`qemu-i440fx`) + **SeaBIOS** + **GRUB2** (LUKS/AHCI/ATA/USB/NVMe scan) + **U-Boot (UEFI)** + **MemTest86+** + **SeaVGABIOS** |
| **Custom File...** | `/path/to/image.{fd,rom,bin}` | External host file | up to 16 MiB | Routed to `efi` (`.fd`/UEFI) or `pcbios` + `CorebootMode` (`.rom` / CBFS `ORBC` detected) |

> **ARM64 VMs**: `Stock UEFI` and `Custom File...` are shown on ARM64 VMs; x86-only prebuilts (`Custom RGB UEFI`, `Libreboot Full`) are automatically hidden on ARM64.

---

## 2. Using Custom Firmware (GUI & CLI)

### Via HyperBox Qt GUI
1. Power off the VM.
2. Open **Settings → System → Motherboard**.
3. Check **Enable EFI**.
4. Under **Firmware Image**, select:
   - `Stock UEFI (Default)`
   - `Custom RGB UEFI (VBoxEFI-amd64-CUSTOM-RGB.fd)`
   - `Libreboot Full (GRUB2 + SeaBIOS + U-Boot + Memtest)`
   - `Custom File...` (reveals an inline file picker with existence validation for `.fd`, `.rom`, and `.bin` images)
5. Click **OK** and start the VM.

*(Note: When **Libreboot Full** is selected, the EDK2 **Secure Boot** checkbox and key reset button are automatically disabled because Libreboot uses coreboot/SeaBIOS/GRUB2/U-Boot rather than VirtualBox's EDK2 Secure Boot NVRAM.)*

### Via `VBoxManage` CLI

```bash
# Enable EFI mode (required for the Firmware Image extradata routing)
VBoxManage modifyvm "<VM>" --firmware efi --chipset piix3 --ioapic on

# 1) Stock UEFI (default)
VBoxManage setextradata "<VM>" "VBoxInternal2/EfiRom"

# 2) Custom RGB UEFI
VBoxManage setextradata "<VM>" "VBoxInternal2/EfiRom" "VBoxEFI-amd64-CUSTOM-RGB.fd"

# 3) Libreboot Full (GRUB2 + SeaBIOS + U-Boot + MemTest86+)
VBoxManage setextradata "<VM>" "VBoxInternal2/EfiRom" "HyperBox-Libreboot-amd64.rom"

# 4) External custom UEFI (.fd) or coreboot/Libreboot (.rom) image
VBoxManage setextradata "<VM>" "VBoxInternal2/EfiRom" "/path/to/custom-firmware.fd"
```

---

## 3. Libreboot Full Port Architecture

Upstream VirtualBox's PC BIOS device (`DevPcBios`), ACPI device (`DevACPI`), VGA device (`DevVGA`), and QEMU `fw_cfg` device (`DevQemuFwCfg`) make several assumptions specific to VirtualBox's own 64 KiB Bochs BIOS and EDK2 EFI ROMs. Booting a full **12 MiB Libreboot 25.06 SeaGRUB ROM** (`seagrub_qemu_x86_64_12mb_libgfxinit_corebootfb_usqwerty.rom`) required targeted hardware-compatibility improvements across five subsystems:

### 3.1 Firmware Packaging (`VBoxDD2`)
- `Makefile.kmk` & `src/VBox/Devices/Makefile.kmk`: Stage `VBoxEFI-amd64-CUSTOM-RGB.fd` and `HyperBox-Libreboot-amd64.rom` into `$(PATH_STAGE)/$(INST_BIN)`.
- `src/VBox/Devices/EFI/DevEFI-binaries.asm` (x86/amd64) & `DevEFI-binaries.S` (arm64/ELF/PE): Embed and export:
  - `g_abEfiFirmwareAmd64CustomRgb` / `g_cbEfiFirmwareAmd64CustomRgb`
  - `g_abFirmwareAmd64Libreboot` / `g_cbFirmwareAmd64Libreboot`
- `src/VBox/Devices/build/VBoxDD2.h`: Declares both symbol pairs under `VBOX_WITH_EFI_IN_DD2`.

### 3.2 Physical Memory Map & Coreboot Loader (`src/VBox/Devices/PC/DevPcBios.cpp`)
In stock VirtualBox, PGM leaves `0x000C0000..0x000FFFFF` unmapped (filling sub-ranges with read-only VGA BIOS, DMI, ACPI RSDP, LAN PXE, and PC BIOS ROMs) and does not emulate i440FX PAM shadow registers (`0x59..0x5F`). Coreboot's `ramstage` must decompress **SeaBIOS** (`fallback/payload`) into `0x000DE340..0x00100000`, copy PIRQ tables to `0x000F0000`, and allow SeaBIOS to load `SeaVGABIOS` at `0x000C0000`.

When `CorebootMode` is active (explicitly via CFGM, built-in `HyperBox-Libreboot-amd64.rom`, or auto-detected via CBFS master header magic `ORBC` at EOF-4):
- **High ROM mapping**: Maps the full image (up to **16 MiB**, raised from 2 MiB) at `(uint32_t)-(int32_t)cbPcBiosBinary .. 0xFFFFFFFF` (`0xFF400000..0xFFFFFFFF` for the 12 MiB Libreboot ROM), where x86 reset vector `0xFFFFFFF0` begins execution.
- **Writable PAM RAM window (`0x000C0000..0x000FFFFF`)**: Registers a 256 KiB shadowed ROM region at `0x000C0000` and immediately transitions it to `PGMROMPROT_READ_RAM_WRITE_RAM` (and re-applies `READ_RAM_WRITE_RAM` in `pcbiosMemSetup` after every reset), emulating i440FX PAM R/W DRAM.
- **Skips conflicting VirtualBox tables/ROMs**: Skips VirtualBox's `_SM_/_DMI_` anchor assertion, `VBOX_DMI_TABLE_BASE` (`0xE1000`) ROM, low `0xE0000..0xFFFFF` read-only BIOS alias, and LAN PXE boot ROM (`0xE2000`).
- **Above-4GB RAM CMOS**: Writes QEMU/coreboot CMOS registers `0x5b`, `0x5c`, `0x5d` (above-4GB RAM in 64 KiB units) after VirtualBox's SATA CMOS init so SATA LUN #3 (`0x58..0x5f`) cannot clobber them.

```
Physical Address Space in Coreboot/Libreboot Mode
┌────────────────────────────────────────────────────────────────┐
│ 0x00000000 – 0x0009FFFF │ Conventional RAM (640 KiB)           │
│ 0x000A0000 – 0x000BFFFF │ Legacy VGA MMIO Buffer               │
│ 0x000C0000 – 0x000FFFFF │ Writable PAM RAM (256 KiB, R/W)      │
│                         │  • 0xC0000: SeaVGABIOS               │
│                         │  • 0xDE340..0xFFFFF: SeaBIOS + PIRQ  │
│ 0x00100000 – <RAM top>  │ Extended RAM + coreboot CBMEM/ACPI   │
│ 0x40000000 – ...        │ PCI MMIO (VMSVGA BAR 1 framebuffer)  │
│ 0xFEC00000 / 0xFEE00000 │ I/O APIC / Local APIC                │
│ 0xFF400000 – 0xFFFFFFFF │ Libreboot 12 MiB ROM (reset @FFFFFF0)│
└────────────────────────────────────────────────────────────────┘
```

### 3.3 QEMU `fw_cfg` Device (`src/VBox/Devices/PC/DevQemuFwCfg.cpp`)
- **Fixed upstream selector lookup bug**: In `qemuFwCfgItemSelect()`, unknown selectors previously left `pCfgItem` pointing to the last table entry (`QEMU_FW_CFG_ITEM_FILE_DIR`) instead of `NULL`.
- **Added x86 DMA signature I/O port reads**: Handled 32-bit reads on `0x514` (`QEMU_FW_CFG_OFF_DMA_HIGH`) and `0x518` (`QEMU_FW_CFG_OFF_DMA_LOW`) returning big-endian `"QEMU CFG"` when `DmaEnabled=true`.
- **Added standard firmware items**:
  - `QEMU_FW_CFG_ITEM_RAM_SIZE` (`0x0003`)
  - `QEMU_FW_CFG_ITEM_GRAPHICS_ENABLED` (`0x0004`, `NoGraphic = 0`)
  - `QEMU_FW_CFG_ITEM_SMP_CPU_COUNT` (`0x0005`)
  - `QEMU_FW_CFG_ITEM_BOOT_MENU` (`0x000e`)
  - `QEMU_FW_CFG_ITEM_MAX_CPU_COUNT` (`0x000f`)
- Added optional CFGM keys `NumCPUs` and `BootMenu`.

### 3.4 ACPI Spec Compliance & Table Isolation (`src/VBox/Devices/PC/DevACPI.cpp`)
- **Fixed ACPI `SLP_EN` bug in `acpiR3PM1aCtlWrite()`**: Per ACPI Specification §4.8.3.2.1, writing `SLP_TYPx` to `PM1a_CNT` **must not** trigger a sleep/power-off transition unless the write-only `SLP_EN` bit (`BIT(13)`, `0x2000`) is also set. Coreboot writes `0x1401` (`SLP_TYPx=5`, `SCI_EN=1`, `SLP_EN=0`) during PIIX4 ACPI init; previously VirtualBox immediately entered S5 and powered off the VM.
- **Added `NoAcpiTables` CFGM boolean**: When enabled in Coreboot/Libreboot mode, skips VirtualBox's own ACPI table generation and `0x000E0000` read-only RSDP ROM so coreboot builds its own FACS/FACP/SSDT/MCFG/APIC/SPCR/HPET/DSDT tables without blocking `0xE0000`.

### 3.5 Video & Linear Framebuffer (`src/VBox/Devices/Graphics/DevVGA.cpp` & `ConsoleImplConfigCommon.cpp`)
- **Bochs VBE `ID5` & Port `0x01D0` Alias**: Coreboot's `bochs` display driver probes `VBE_DISPI_ID5` (`0xB0C5`) and accesses VBE data via I/O port `0x01D0` (aliased to `0x01CF` in QEMU). `DevVGA.cpp` now accepts `0xB0C5`, reports `vram_size >> 16` on index `0x0a` in ID5 mode, and maps `0x1cf..0x1d0` (`cPorts = 2`).
- **`NoVgaBios` CFGM boolean**: Skips VirtualBox's read-only VGA BIOS ROM at `0xC0000` so SeaBIOS can copy and execute `vgaroms/seavgabios.bin` in writable PAM RAM.
- **Automatic `VMSVGA` PCI ID/BAR exposure in Libreboot mode**: In `ConsoleImplConfigCommon.cpp`, when Libreboot/Coreboot is active, HyperBox automatically exposes `VMSVGAPciId=1` (`0x15AD:0x0405`) and `VMSVGAPciBarLayout=1` (BAR 1 = linear framebuffer) even if the VM was created with `VBoxSVGA` or `VBoxVGA`, guaranteeing working 800×600×32 framebuffer output out of the box.

### 3.6 VM Configuration Routing (`src/VBox/Main/src-client/ConsoleImplConfigX86.cpp` & `ConsoleImplConfigArmV8.cpp`)
- Reads `VBoxInternal2/EfiRom` before firmware device selection:
  - Standard UEFI / `VBoxEFI-amd64-CUSTOM-RGB.fd` / external `.fd` → routed to `efi` device (`DevEFI`).
  - `HyperBox-Libreboot-amd64.rom` / external `.rom` → routed to `pcbios` (`CorebootMode=1`), instantiates `qemu-fw-cfg` (`DmaEnabled=1`, `NumCPUs`, `BootMenu=1`), and sets `NoAcpiTables=1` on `acpi` and `NoVgaBios=1` on `vga`.

---

## 4. Booting Operating Systems under Libreboot

When a VM boots with **Libreboot Full**, the boot flow is:

1. **coreboot 25.06** initializes CPUs, PCI, 800×600×32 linear framebuffer, ACPI, and SMBIOS.
2. **SeaBIOS** initializes storage/USB/PS2 and loads **SeaVGABIOS**, briefly displaying `Press ESC for boot menu.` before launching the default CBFS payload (`img/grub2`).
3. **Libreboot GRUB2 Menu** (`Libreboot 25.06 Luminous Lemon`) offers:
   - **`[o]` Load Operating System** — auto-scans AHCI/ATA/NVMe/USB partitions (including LUKS encrypted disks) for `grub.cfg` / `syslinux.cfg` / `isolinux.cfg`.
   - **`[s]` / `[a]` / `[d]`** — scan USB, AHCI, or ATA/IDE devices directly.
   - **`[b]` Return to SeaBIOS (U-Boot UEFI available in the ESC menu)** — returns to SeaBIOS where pressing **`ESC`** lets you choose:
     - Any legacy BIOS boot disk/ISO, **or**
     - **`img/u-boot`** — launches **U-Boot** with full **UEFI** boot support for GPT/ESP Windows or Linux installations.
   - **`[m]` Load MemTest86+** — runs MemTest86+ directly from ROM.
   - **`[p]` Poweroff** / **`[r]` Reboot**.

---

## 5. HyperBox Application Rebrand

- `Config.kmk`: Sets `VBOX_PRODUCT = HyperBox`, `VBOX_VENDOR_SHORT = HyperBox`, and `VBOX_VENDOR = cpuY-team (HyperBox) / Oracle and/or its affiliates`.
- `VBoxAboutDlg.cpp`, `UIVirtualBoxManager.cpp`, `UIActionPool.cpp`: Updated About dialog, window titles (`HyperBox Manager` / localized equivalent), WM class, and Help menu entry (`&About HyperBox...`).
- **Backwards compatibility preserved**: COM ProgIDs, `.vbox` XML schemas, `VBoxManage` CLI names, and `VirtualBox.exe` / `VirtualBoxVM.exe` internal binary names are kept intact so existing VMs, scripts, and tooling work without breakage.

---

## 6. Verification & Testing

- **Linux (`linux.amd64`, Ubuntu 24.04 / Qt 6.8.3)**:
  - Full release build, `VBoxDD2.so` SHA-256 verification for embedded firmware, `VBoxManage` extradata round-trips, and 8/8 automated Qt widget tests under `xvfb-run`.
- **Windows 11 (`win.amd64`, MSVC 2022 / Qt 6.8.3 / WHPX NEM driverless)**:
  - Full native Windows build (`Config.kmk` `VBOX_SVN_REV` fork-commit fix verified).
  - Verified PE `ProductName = HyperBox` and live window title `HyperBox - Gestionnaire de machines`.
  - Live-booted **Libreboot Full** under WHPX/NEM on both **`VMSVGA`** and **`VBoxSVGA`** VMs:
    - Verified full COM1 coreboot log (`romstage` → `postcar` → `ramstage` → `qemu-fw-cfg` v3 → 2 vCPUs SMP → ACPI/SMBIOS → 800×600×32 framebuffer @ `0x40000000` → `SeaBIOS` → `GRUB2`).
    - Visually verified rendered screenshots of both SeaBIOS (`Libreboot 25.06 Luminous Lemon (SeaBIOS menu)`) and the full graphical GRUB2 menu.
  - Verified **Custom RGB UEFI** (`VBoxEFI-amd64-CUSTOM-RGB.fd`) loads `RgbStripDxe.efi` cleanly.

---

## 7. Known Limitations & Troubleshooting

- **Startup delay on large RAM VMs under Windows WHPX/NEM**: Coreboot's `clear_memory` zeroes guest DRAM in 32-bit protected mode during early boot. Under WHPX lazy page faulting, a 1 GiB VM reaches SeaBIOS in ~3–4 seconds, while a 4 GiB VM takes ~15–18 seconds before video output appears.
- **Chipset**: Libreboot's `emulation/qemu-i440fx` target expects the default **PIIX3** chipset (`8086:1237` / `8086:7000`), not ICH9.
- **Booting UEFI OS images under Libreboot**: The default GRUB2 payload searches for `grub.cfg` / `isolinux.cfg` / `syslinux.cfg`. To boot a pure UEFI disk or ISO (such as Windows), select **`[b]` Return to SeaBIOS** → press **`ESC`** → select **`img/u-boot`**.
- **COM registration when Oracle VirtualBox is also installed on Windows**: Because HyperBox builds VirtualBox 7.2.97 (API `7_3`) while retail Oracle VirtualBox uses API `7_2`, register HyperBox's COM server (`VBoxSVC.exe /RegServer` + `regsvr32 VBoxC.dll`) before launching HyperBox's `VirtualBox.exe`.
