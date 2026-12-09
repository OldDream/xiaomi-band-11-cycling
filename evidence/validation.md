# 2026-12-10 本地验证记录

## 主机和产物

| 检查 | 实测结果 |
| --- | --- |
| 主机 | Apple Silicon（arm64），macOS 27.2.1 |
| 固件文件 | ZIP 各成员读取成功。原始 OTA SHA-256、AP 哈希和资源版本通过脚本校验 |
| 只读脚本 | 重放产生相同 JSON，错误输入和输入输出同址都被拒绝 |
| Rust 工具链 | Rust 和 Cargo 1.95.0，Canopus ABI 和两个绑定库构建成功 |
| ARM 目标文件 | `ELF 32-bit LSB relocatable, ARM, EABI5`，来自 `libcanopus_target_private.rlib` |
| Mirage 工具链 | Swift 6.4.2 构建 `miragectl`，QEMU 11.1.2 列出 `q66` 板型 |
| 固件实际运行 | 命令行导入 `4.100.179`，匹配 `q66`。虚拟触控、设置页、原厂骑行及暂停均复现 |
| 原型浏览器 | Chrome 159.0.8154.58，930、768、390、360 像素窗口，页面离线加载，无 HTTP(S) 请求和脚本错误 |
| 原型交互 | 两个 212 × 520 预览中，里程和实时速度带着数值及单位成对交换，原厂字段顺序可恢复。用骑行和未连接手机两档样例验证了六项数据 |

## 模拟器构建与运行

源码提交与下载归档摘要固定在 [sources.json](../sources.json)。本机用 macOS Command Line Tools 构建 MirageKit 的命令行产物。Mirage 的 macOS 图形应用需要完整 Xcode，本轮使用命令行查看和操作虚拟屏幕。[Mirage 构建说明](https://github.com/AstralSightStudios/Mirage/blob/c830b46fe9c1fe683231b04320c85f73819adce9/README.md)

- 从 Mirage 的固定提交构建 `swift build --package-path <Mirage源码>/Packages/MirageKit --scratch-path <本地构建目录> --product miragectl`。本机生成的命令位于 `work/swift-build/out/Products/Debug/miragectl`。
- 从相应的 qemu-miwear 提交构建 `qemu-system-arm`。配置用 `--target-list=arm-softmmu --without-default-features --enable-system --enable-tcg --enable-vnc --enable-pixman --disable-werror --disable-debug-info --enable-strip`，再用 Ninja 构建。本机使用 glib 2.88.1、pixman 0.46.4 和本地 pkgconf 3.0.11。
- 用 `MIRAGE_LIBRARY` 指定本地临时库，用 `MIRAGE_QEMU` 指定上述 QEMU。运行 `miragectl firmware import <全量OTA>` 后，`firmware list` 输出 `Xiaomi Smart Band 11 4.100.179 best1503 134 MB profiles: q66`。
- 本轮虚拟实例使用 `q66` 和 Mirage 默认的虚拟设备数据，Shell 注入和蓝牙桥接关闭，QEMU 来宾网卡禁用。启动后用 `miragectl tap`、`swipe` 和 `screenshot` 操作并抓取 212 × 520 原始帧。
- 从表盘上滑，进入「运动 → 户外骑行」。在未连接手机提示中确认，按 GO，再确认无定位记录。主数据页上滑可见速度与热量，从数据页右滑可见暂停、结束。点击暂停后出现继续，长按结束出现距离过短、记录将不保存的确认页。骑行开始前另检查了齿轮设置列表至底部。

原始 OTA 与模拟器导入的 AP、OTA 和资源分区在运行前后摘要一致。本轮虚拟会话关闭后才交付。图标与截图的像素对照值列在 [observations.json](stock/observations.json)。
