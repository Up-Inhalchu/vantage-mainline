# ALOR / vantage 主线移植矩阵

数据来源：

- 官方固件 `vendor_boot.img` 内的 base DTB：`dts/vendor_boot.dts`
  - root：`compatible = "qcom,alor"`，model：`Qualcomm Technologies, Inc. Alor SoC`
- 官方固件 `dtbo.img` 内的板级 overlay：`dts/dtbo_0.dts`
  - root：`model = "vantage"`，`compatible = "qcom,alor-qrd", "qcom,alor", "qcom,qrd"`
- Motorola 公开 `kernel-msm` 分支：`android-17-release-a171wvh.21-16-16`
  - `drivers/clk/qcom/gcc-alor.c`
  - `drivers/pinctrl/qcom/pinctrl-alor.c`
  - `drivers/interconnect/qcom/alor.c`
  - `drivers/clk/qcom/camcc-alor.c`
  - `include/dt-bindings/clock/qcom,alor-gcc.h`
- 主线：Linux 7.4-rc6 的 `sm8750` / `sm8650` 驱动仅作参考，**不能直接套用**。

## 子系统

| 子系统 | vendor 节点/驱动 | 主线 7.4 现状 | 状态 |
|---|---|---|---|
| 调度器 | N/A | CachyOS PRJC，PDS | **已编译** |
| TLMM pinctrl | `pinctrl-alor.c`，`qcom,alor-tlmm` | 无 alor | **已移植编译**，去掉 vendor QUP/wake 扩展 |
| GCC | `gcc-alor.c`，`qcom,alor-gcc`，`clock-controller@100000` | 无 alor | **已编译**，vdd-class 为桩，`clk_branch2_hw_ctl_ops` 暂别名 |
| Camera CC | `camcc-alor.c`，`qcom,alor-camcc` | 无 alor | 未接 |
| Display CC | `qcom,alor-dispcc`，`clock-controller@9ba2000` | sm8750 是 `af00000` | 未接 |
| GPU CC | `qcom,alor-gpucc`，`clock-controller@3d90000` | sm8750 同地址 | 未接 |
| Video CC | `qcom,alor-videocc`，`clock-controller@20f0000` | sm8750 是 `aaf0000` | 未接 |
| Interconnect | `icc-alor.c`，`qcom,alor-*` | 结构不兼容 | **暂时禁用**，保留源码 |
| UFS | `ufshc@1d84000`，`ufsphy_mem@1d80000` | `qcom,sm8750-ufshc` / QMP PHY | DTS/时钟/稳压器未接 |
| USB | `ssusb@a600000`，`dwc3@a600000` | `dwc3-qcom` / QMP | DTS 未接 |
| PMIC | PMK8850、PM8550、PM8550VE、PM8010、PMR735D、PMIH010x | 多数有主线驱动 | DTS 未接 |
| 显示 | `qcom,sde-kms`，DSI v2.10 / PHY v7.2 | 下游 sde 与主线 msm/dpu 不兼容 | 未接 |
| 面板 | `qcom,mdss_dsi_mot_boe_ili97680A_678_1264x2780_dsc_cmd_v1..v4` | 无 | 需要新 panel 驱动/DT |
| 音频 | WCD939x / WCD9378 / WCD937x、LPASS | 部分主线支持 | 未接 |
| 相机 | CSID/CCI 下游 | 部分主线支持 | 未接 |
| GPU | `qcom,kgsl-3d0@3d00000` | 下游 kgsl 与主线 msm 不兼容 | 未接 |

## 已知阻塞点

1. **vdd-class**：vendor `gcc-alor.c` 依赖 `struct clk_vdd_class_data`、
   `DEFINE_VDD_REGULATORS` 和 regulator 投票。当前只在 `clk_regmap` 里加了
   字段和空桩，时钟能注册，但不会做电压投票；高负载下可能不稳。
2. **clock ops**：`clk_branch2_hw_ctl_ops` 暂时映射到 `clk_branch2_ops`。
   如果 UFS/PCIe 时钟门控异常，需要把 vendor `clk-branch.c` 的 hw_ctl 逻辑搬过来。
3. **interconnect**：7.4 与 vendor 的 `qcom_icc_node`、`qcom_icc_qosbox`
   字段完全不同，不能只改 compatible；需要重写 alor 的节点表和 QoS 注册。
4. **显示**：vendor 使用下游 `sde-kms`，主线是 `msm`/`dpu`。不能共用 DTS，
   需要新写 DPU/DSI/panel 节点。
5. **设备树**：公开 kernel-msm 仓库没有 `arch/arm64/boot/dts/vendor/`，
   真正 DTS 只存在于固件 DTB/DTBO 中；目前只能从反编译结果反推。

## 下一步顺序

1. 补齐 `vdd-class` 真正的 regulator 投票（GCC 稳定性）
2. 接 UFS + UFS PHY（先能挂 initramfs）
3. 接 GENI UART（earlycon/console，便于 blind debug）
4. 接 USB DWC3/QMP（adb/serial）
5. 接 PMIC/SPMI/RPMh regulators
6. 接 interconnect（或先写 no-op 节点让驱动不 defer）
7. 最后才是显示/触摸/音频/相机/GPU
8. 全部通过后再生成 boot.img，先在 fastboot 下 `fastboot boot`（若支持）或刷 `boot_a` 测试，保留 stock boot 回滚
