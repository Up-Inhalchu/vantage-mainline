# Gentoo packaging

The deliverable is packaged for Portage in a local overlay:

```
/var/db/repos/local/app-misc/vantage-mainline/
├── vantage-mainline-7.4.0_rc7.ebuild
├── metadata.xml
└── Manifest
```

It is deliberately **not** in `sys-kernel`: the package cross-builds arm64
phone images on an x86_64 host and installs data under
`/usr/share/vantage-mainline`, never a kernel for the build machine.

A copy lives in `packaging/gentoo/` in this repository.

## Package

`app-misc/vantage-mainline-7.4.0_rc7`

- Uses the 7.4-rc6 base tarball plus the 850 KB cgit delta to build a 7.4-rc7
  tree (no second full kernel download).
- Fetches this repository with `git-r3`.
- `src_compile` runs `scripts/build.sh` with `PRJC_RC7=1
  SKIP_SCHED_OVERLAY=1` (PRJC + the rc7-merged scheduler files), builds the
  initramfs and packs `boot.img` / `vendor_boot.img`.
- Installs into `/usr/share/vantage-mainline/`:
  `Image`, `kaanapali-motorola-vantage.dtb`, `boot.img`, `vendor_boot.img`,
  `initramfs.cpio.gz`, plus the main docs.

Release name of the installed kernel: `7.4.0-rc7-halcyon_rain-aarch64-r0`.

## Requirements

- distfiles: `cachyos-7.4-rc6-2.tar.gz` and `rc6-to-rc7.diff`
  (both are already in `/var/cache/distfiles` on this machine).
- `dev-lang/zig` (initramfs), `llvm-core/clang`, `llvm-core/lld`,
  `sys-devel/bc`, `app-arch/cpio`.

## Commands

```sh
emerge -1 app-misc/vantage-mainline
ls /usr/share/vantage-mainline/
```

Validated on 2026-12-14: `emerge` completed and the cross-built `Image`
reports `7.4.0-rc7-halcyon_rain-aarch64-r0` (`portage@localhost`,
clang 23.1.7). This kernel only runs on the phone. Installed files:

```
boot.img                           39 MB   fastboot flashable
Image                              38 MB   arm64 kernel
initramfs.cpio.gz                 406 KB   bring-up initramfs
kaanapali-motorola-vantage.dtb    117 KB   board DTB (fdt-handoff)
vendor_boot.img                   123 KB   DTB-only vendor_boot
```

The kernel is cross-built for arm64; it is not a host kernel and Portage
does not touch `/boot`.
