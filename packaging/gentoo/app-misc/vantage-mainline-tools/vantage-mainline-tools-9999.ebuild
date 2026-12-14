# Copyright 2026 Halcyon Rain
# Distributed under the terms of the GNU General Public License v2

EAPI=8

inherit git-r3

DESCRIPTION="Host tools for building the mainline Linux port of the Motorola Signature (XT2603-1)"
HOMEPAGE="https://github.com/Up-Inhalchu/vantage-mainline"
EGIT_REPO_URI="https://github.com/Up-Inhalchu/vantage-mainline.git"
EGIT_BRANCH="main"
EGIT_CHECKOUT_DIR="${WORKDIR}/vantage-port"

LICENSE="GPL-2.0-only"
SLOT="0"
KEYWORDS=""

# Everything needed on the build host (amd64) to cross-build the arm64
# phone kernel: LLVM toolchain, bc/bison/flex, cpio and zig (initramfs).
RDEPEND="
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

S="${WORKDIR}/vantage-port"

src_install() {
	insinto /usr/share/vantage-mainline
	doins -r scripts configs dts patches overlay docs
	doins README.md LICENSE NOTICE

	fperms 0755 /usr/share/vantage-mainline/scripts/build.sh \
		/usr/share/vantage-mainline/scripts/build-next.sh \
		/usr/share/vantage-mainline/scripts/upgrade-base.sh \
		/usr/share/vantage-mainline/scripts/mkinitramfs.sh \
		/usr/share/vantage-mainline/scripts/mkimage.sh \
		/usr/share/vantage-mainline/scripts/next-test.sh \
		/usr/share/vantage-mainline/scripts/verify.sh \
		/usr/share/vantage-mainline/scripts/selftest.sh

	dosym ../share/vantage-mainline/scripts/build.sh /usr/bin/vantage-build
}
