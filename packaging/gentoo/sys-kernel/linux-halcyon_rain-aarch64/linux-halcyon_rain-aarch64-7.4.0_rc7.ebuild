# Copyright 2026 Halcyon Rain
# Distributed under the terms of the GNU General Public License v2

EAPI=8

inherit git-r3

DESCRIPTION="Mainline Linux 7.4-rc7 with CachyOS PRJC/PDS for the Motorola Signature (vantage, SM8845/Molokai)"
HOMEPAGE="https://github.com/Up-Inhalchu/vantage-mainline"
EGIT_REPO_URI="https://github.com/Up-Inhalchu/vantage-mainline.git"
EGIT_BRANCH="main"
EGIT_CHECKOUT_DIR="${WORKDIR}/vantage-port"

# Base tree plus the tiny tag-to-tag delta that turns 7.4-rc6 into 7.4-rc7
# (avoid downloading a full second kernel tree).
SRC_URI="cachyos-7.4-rc6-2.tar.gz
	rc6-to-rc7.diff"

LICENSE="GPL-2.0-only"
SLOT="0/7.4.0-rc7"
KEYWORDS="~amd64 ~arm64"

IUSE=""

BDEPEND="
	app-arch/cpio
	dev-build/make
	dev-lang/zig
	dev-libs/openssl
	sys-apps/bc
	sys-apps/coreutils
	sys-apps/findutils
	sys-devel/bison
	sys-devel/clang
	sys-devel/flex
	sys-devel/lld
	sys-devel/llvm
	sys-libs/ncurses
	sys-libs/zlib
"

S="${WORKDIR}/linux-7.4-rc7"
RESTRICT="strip"

src_unpack() {
	git-r3_src_unpack
	default
	mv "${WORKDIR}/cachyos-7.4-rc6-2" "${S}" || die
	cd "${S}" || die
	# cgit's rawdiff is generated in the opposite direction: undo it.
	patch -p1 -R --forward < "${DISTDIR}/rc6-to-rc7.diff" || die "rc7 delta failed"
	grep -q '^EXTRAVERSION = -rc7' Makefile || die "tree is not rc7"
}

src_compile() {
	# Applies PRJC (rejects allowed), overlays this repository, installs the
	# rc7-merged scheduler files, the defconfig, and builds Image + dtbs.
	PRJC_RC7=1 SKIP_SCHED_OVERLAY=1 \
		bash "${WORKDIR}/vantage-port/scripts/build.sh" "${S}" r0 || die

	cd "${WORKDIR}/vantage-port" || die
	./scripts/mkinitramfs.sh || die
	./scripts/mkimage.sh \
		"${S}/arch/arm64/boot/Image" \
		"${S}/arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb" || die
}

src_install() {
	local imgdir=/usr/lib/${PN}
	insinto "${imgdir}"
	doins "${S}/arch/arm64/boot/Image"
	doins "${S}/arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb"
	doins "${WORKDIR}/vantage-port/out/boot.img"
	doins "${WORKDIR}/vantage-port/out/vendor_boot.img"
	doins "${WORKDIR}/vantage-port/out/initramfs.cpio.gz"

	dodoc "${WORKDIR}/vantage-port/README.md"
	dodoc "${WORKDIR}/vantage-port/docs/STATUS.md"
	dodoc "${WORKDIR}/vantage-port/docs/BOOT_TEST.md"
	dodoc "${WORKDIR}/vantage-port/docs/UPSTREAM_SERIES.md"
}
