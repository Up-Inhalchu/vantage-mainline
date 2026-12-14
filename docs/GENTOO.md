# Gentoo: Portage manages the host, not the phone

Portage on this machine (Gentoo amd64v3) only handles **host software and
build dependencies**. The arm64 kernel for the phone is cross-built by the
scripts and its images are not installed by Portage.

## Package: `app-misc/vantage-mainline-tools`

Live ebuild (git-r3) in the local overlay:

```
/var/db/repos/local/app-misc/vantage-mainline-tools/
├── vantage-mainline-tools-9999.ebuild
├── metadata.xml
└── Manifest
```

Copy kept in `packaging/gentoo/`.

What it does:

- pulls `https://github.com/Up-Inhalchu/vantage-mainline` (`main`)
- installs the tooling into `/usr/share/vantage-mainline/`
  (`scripts/`, `configs/`, `dts/`, `patches/`, `overlay/`, `docs/`)
- pulls the build dependencies as `RDEPEND`: `llvm-core/clang`,
  `llvm-core/lld`, `llvm-core/llvm`, `dev-lang/zig`, `sys-devel/bc`,
  `sys-devel/bison`, `sys-devel/flex`, `app-arch/cpio`, `dev-build/make`,
  `sys-libs/ncurses`, `sys-libs/zlib`, `dev-libs/openssl`
- adds `/usr/bin/vantage-build -> .../scripts/build.sh`

It never compiles a kernel and never installs anything for the phone.

## Building the phone kernel (outside Portage)

```sh
cp /home/halcyon_rain/cachyos-7.4-rc6-2.tar.gz /home/halcyon_rain/rc6-to-rc7.diff ~/src/   # or any location
tar xzf cachyos-7.4-rc6-2.tar.gz && cd cachyos-7.4-rc6-2
patch -p1 -R < ../rc6-to-rc7.diff                # 850 KB delta -> 7.4-rc7
PRJC_RC7=1 SKIP_SCHED_OVERLAY=1 \
  /usr/share/vantage-mainline/scripts/build.sh "$PWD" r0
/usr/share/vantage-mainline/scripts/mkinitramfs.sh
/usr/share/vantage-mainline/scripts/mkimage.sh \
  "$PWD/arch/arm64/boot/Image" \
  "$PWD/arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb"
```

Result: `7.4.0-rc7-halcyon_rain-aarch64-r0` and
`out/boot*.img` / `out/vendor_boot.img` for `fastboot boot`.

## Commands

```sh
emerge -1 app-misc/vantage-mainline-tools
/usr/bin/vantage-build /path/to/linux-7.4-rc7 r0
```
