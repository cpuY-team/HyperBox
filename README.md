# HyperBox

**HyperBox** (`cpuY-team/HyperBox`) is an enhanced community fork of **Oracle VirtualBox**.

- **Fork Objectives & Technical Roadmap**: See [ROADMAP.md](./ROADMAP.md) for the full feature checklist (Custom BIOS/EFI, TCG virtualization, CPU/GPU spoofing, expanded VirtIO & guest GPU support, macOS & ARM improvements, multi-arch support, expanded media formats, low-end PC optimization, Linux-only hardware passthrough, AMD Ryzen & Intel P-core/E-core host tuning, Serial Console, and WHPX/Hyper-V optimization).
- **Custom Firmware & Libreboot Port Documentation**: See [docs/FIRMWARE.md](./docs/FIRMWARE.md) for architecture, memory maps, GUI/CLI usage, and troubleshooting for Stock UEFI, Custom RGB UEFI, Libreboot Full (GRUB2 + SeaBIOS + U-Boot + MemTest86+), and external firmware images. *(Currently tested on **Windows `win.amd64`** only.)*
- **Pre-Releases**: Automated multi-platform VirtualBox-style pre-releases (Windows x64 `Win_amd64.zip`, Linux amd64/arm64 `.run` + `.tar.xz`, macOS Apple Silicon & Intel `.dmg`, source `.tar.xz`, and `SHA256SUMS.txt`) are built and published via [`.github/workflows/prerelease.yml`](./.github/workflows/prerelease.yml) (triggerable via **Actions → Build & Publish HyperBox Pre-Release (All Platforms)** or by pushing a tag matching `v*-*` / `prerelease-*`).
- **Dev Environment**: Open in **GitHub Codespaces** / VS Code Dev Containers via [`.devcontainer/devcontainer.json`](./.devcontainer/devcontainer.json), or locally with [`HyperBox.code-workspace`](./HyperBox.code-workspace).

---

# Oracle VirtualBox (Upstream Base)

VirtualBox is a general-purpose full virtualization software for x86_64
hardware (with version 7.1 additionally for macOS/Arm), targeted at laptop,
desktop, server and embedded use.

It features a very user friendly graphical user interface and is available for
many popular operating systems (Linux, Windows, macOS and Solaris). Flexible
networking setup and interactive performance are the strong points.

Anyone with the need to run multiple operating systems simultaneously with some
basic knowledge about PCs and operating system installation can use it to
reduce effort with a large number of tasks including software testing.

## Getting started

VirtualBox is a complex product with multiple dependencies, some of them
specific to the operating system on which you want to run it.

The basics for building VirtualBox are described on the [build
instructions](https://www.virtualbox.org/wiki/Build_instructions) page.

## Documentation

The [VirtualBox User
Guide](https://docs.oracle.com/en/virtualization/virtualbox/index.html)
contains all information relevant for users, including the product features and
their configuration.

For developers it is recommended to start with the [technical
documentation](https://www.virtualbox.org/wiki/Technical_documentation) which
contains links to a broad collection of pages related to development, covering
many aspects of the project and its features.

## Examples

Tutorials on how to install and use Oracle VirtualBox are available at
[Learn to Install Oracle VirtualBox and Run Virtual Machines](https://blogs.oracle.com/linux/post/learn-to-install-oracle-virtualbox-and-run-virtual-machines)
and [Use Oracle VirtualBox on Oracle Linux](https://docs.oracle.com/en/learn/ol-vbox/index.html).

## Help

Oracle customers with a support contract covering Oracle VirtualBox should
reach out to [Oracle Support](https://www.oracle.com/support/).

Everyone can use the [VirtualBox Forums](https://forums.virtualbox.org/)
for questions about the product or discussing its functionality. Open an [issue](https://github.com/VirtualBox/virtualbox/issues)
for bug reports or request for enhancements. Report a security vulnerability
according to the [Reporting Vulnerabilities Guide](https://www.oracle.com/corporate/security-practices/assurance/vulnerability/reporting.html).

## Contributing

This project welcomes contributions from the community. Before submitting a
pull request, please [review our contribution guide](./CONTRIBUTING.md)

## Security

Please consult the [security guide](./SECURITY.md) for our responsible security vulnerability disclosure process.

## License

The correct copyright notice format for both documentation and software is

    Copyright (C) [year-]year Oracle and/or its affiliates.

    This file is part of VirtualBox base platform packages, as
    available from https://www.virtualbox.org.

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public License
    as published by the Free Software Foundation, in version 3 of the
    License.

    This program is distributed in the hope that it will be useful, but
    WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program; if not, see <https://www.gnu.org/licenses>.

You must include the year the content was first released (on any platform) and
the most recent year in which it was revised:

    Copyright (C) 2025 Oracle and/or its affiliates.

Released under the GNU General Public License v3.0 as shown at
[COPYING](./COPYING) which contains clarifications regarding allowed licenses
for other code using parts of the project which are covered by multiple
licenses.

