# vantage-mainline

Motorola Signature `XT2603-1` (`vantage`, Qualcomm **SM8845 / ALOR**) 的
mainline Linux 移植工作树。

目标：Linux **7.4-rc6** + CachyOS **PRJC/PDS** 调度器，最终能在这台手机上启动。

> **状态：不可启动，禁止刷入。**
> 当前只完成了“能编译的 arm64 Image + 部分 ALOR 驱动对齐”，
> UFS / USB / PMIC / 显示 / 设备树还没有完成，刷进去只会 bootloop。

## 当前进度

- [x] Linux 7.4-rc6 arm64 交叉编译，生成 `arch/arm64/boot/Image`
- [x] CachyOS PRJC 7.4 补丁移植到 7.4-rc6（手动修复两处 API 差异）
- [x] `CONFIG_SCHED_PDS=y`，`CONFIG_SCHED_ALT=y`
- [x] QCOM-only 裁剪配置 `configs/vantage_defconfig`
- [x] 从官方固件 `vendor_boot.img` / `dtbo.img` 抽出真实 DTB
      （SoC：`qcom,alor`，板级：`vantage`）
- [x] ALOR TLMM pinctrl 驱动编译进内核
- [x] ALOR GCC 时钟驱动编译进内核（vdd-class 目前是兼容桩）
- [ ] ALOR interconnect（vendor 与 7.4 的 `qcom_icc_node` 结构不兼容，暂时禁用）
- [ ] UFS / UFS PHY 设备树与时钟/稳压器
- [ ] USB / DWC3 / QMP PHY
- [ ] PMIC（PMK8850 / PM8550 / PM8010 / PMR735D / PMIH010x）
- [ ] 显示（下游 `sde-kms`，面板 BOE ILI97680A 1264x2780）
- [ ] 触摸、音频、相机、GPU
- [ ] 可启动的 boot.img / initramfs

## 设备事实

- 型号：motorola signature，XT2603-1
- SoC：SM8845，vendor DT compatible `qcom,alor`
- 板级：`vantage`，DTBO root compatible `qcom,alor-qrd`
- 原厂内核：6.12.58-android16-6（GKI）
- 原厂系统：Android 17，`A171SWVH.21-16-16-2`
- 显示：BOE `ili97680A`，1264x2780，DSC CMD
- 存储：UFS 512GB，UFS 控制器 `ufshc@1d84000`
- USB：`ssusb@a600000` / `dwc3@a600000`
- PMIC：PMK8850、PM8550、PM8550VE、PM8010、PMR735D、PMIH010x

## 构建

前置：Linux 7.4-rc6 源码树、Clang/LLVM、make、bc、bison、flex、
pahole、lz4、zstd、cpio、rsync。

```bash
./scripts/build.sh /path/to/linux-7.4-rc6
```

脚本会：

1. 对源码树应用 `patches/0001-prjc-cachy-7.4.patch`（失败处用 overlay 覆盖）
2. 覆盖 `overlay/` 中的 ALOR 驱动与 7.4-rc6 调度器修复
3. 使用 `configs/vantage_defconfig` 生成 `.config`
4. 编译 `arch/arm64/boot/Image`

## 目录

```text
patches/          CachyOS PRJC 7.4 原始补丁
overlay/          需要覆盖到内核树的文件（含 7.4-rc6 手动修复）
configs/          QCOM-only vantage_defconfig
dts/              从官方固件反编译的 vendor_boot.dtb / dtbo_0.dtb
vendor-drivers/   官方 alor 驱动源码（GCC/PINCTRL/ICC/CAMCC）
scripts/          构建、DTB 解析工具
docs/PORTING.md   子系统对齐矩阵
```

## 安全

- 本仓库只用于离线构建和代码对齐。
- 在没有完成 UFS/USB/PMIC/设备树并通过启动验证之前，不要生成或刷入 boot.img。
- 手机当前仍是原厂 Android + KernelSU，数据未动。
