# Copyright 2026 Halcyon Rain
# Distributed under the terms of the GNU General Public License v2

EAPI=8

inherit git-r3

DESCRIPTION="Cross-built arm64 Linux (7.4-rc7 + PRJC/PDS) and fastboot images for the Motorola Signature (XT2603-1) - NOT a host kernel"
HOMEPAGE="https://github.com/Up-Inhalchu/vantage-mainline"
EGIT_REPO_URI="https://github.com/Up-Inhalchu/vantage-mainline.git"
EGIT_BRANCH="main"
EGIT_CHECKOUT_DIR="${WORKDIR}/vantage-port"

SRC_URI="cachyos-7.4-rc6-2.tar.gz
	rc6-to-rc7.diff"

LICENSE="GPL-2.0-only"
SLOT="0/7.4.0-rc7"
# Build host only: this package produces arm64 phone images, it never
# installs a kernel for the build machine.
KEYWORDS="~amd64"

BDEPEND="
	app-arch/cpio
	dev-build/make
	dev-lang/zig
	dev-libs/openssl
	sys-apps/coreutils
	sys-apps/findutils
	sys-devel/bc
	sys-devel/bison
	sys-devel/flex
	sys-libs/ncurses
	sys-libs/zlib
	llvm-core/clang
	llvm-core/lld
	llvm-core/llvm
"

S="${WORKDIR}/linux-7.4-rc7"
RESTRICT="strip"
PROPERTIES=""

src_unpack() {
	git-r3_src_unpack
	default
	mv "${WORKDIR}/cachyos-7.4-rc6-2" "${S}" || die
	cd "${S}" || die
	patch -p1 -R --forward < "${DISTDIR}/rc6-to-rc7.diff" || die "rc7 delta failed"
	grep -q '^EXTRAVERSION = -rc7' Makefile || die "tree is not rc7"
}

src_compile() {
	PRJC_RC7=1 SKIP_SCHED_OVERLAY=1 \
		bash "${WORKDIR}/vantage-port/scripts/build.sh" "${S}" r0 || die

	cd "${WORKDIR}/vantage-port" || die
	./scripts/mkinitramfs.sh || die
	./scripts/mkimage.sh \
		"${S}/arch/arm64/boot/Image" \
		"${S}/arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb" || die
}

src_install() {
	# Data, not a host kernel: keep it out of /boot and /usr/lib.
	insinto /usr/share/vantage-mainline
	doins "${S}/arch/arm64/boot/Image"
	doins "${S}/arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb"
	doins "${WORKDIR}/vantage-port/out/boot.img"
	doins "${WORKDIR}/vantage-port/out/vendor_boot.img"
	doins "${WORKDIR}/vantage-port/out/initramfs.cpio.gz"

	dodoc "${WORKDIR}/vantage-port/README.md"
	dodoc "${WORKDIR}/vantage-port/docs/STATUS.md"
	dodoc "${WORKDIR}/vantage-port/docs/BOOT_TEST.md"
	dodoc "${WORKDIR}/vantage-port/docs/UPSTREAM_SERIES.md"
	dodoc "${WORKDIR}/vantage-port/docs/GENTOO.md"
}
