# 小米手环 11 户外骑行界面研究

目标设备为小米手环 11 国行标准版，产品代号 `miwear.watch.q66cn`，固件 `4.100.179`。本次要把主数据页第二项的里程与速度数据页第一项的实时速度互换。

## 两项互换预览

| 屏幕 | 互换后的顺序 |
| --- | --- |
| 主数据 | 运动时长 → 实时速度（km/h）→ 心率与区间 |
| 速度数据 | 里程（米）→ 热量 → 平均速度 |

[离线预览](prototype/index.html) 默认显示互换后的两页。可切换到原厂字段顺序，也可切换骑行和无手机连接的示例数据。切换时数值、标签和单位一起移动。截图与测试记录见 [预览截图](evidence/prototype.png) 和 [验证记录](evidence/validation.md)。

简体中文资源表中有独立的 `dsc_speed.sport`（实时速度）、`name_distance.sport`（距离）和 `unit_meter.sport`（米）。Canopus 测试版 `0.1.1` 已通过交叉编译和打包校验。该 ARM 包已在 Mirage 里由原版管理器安装并运行，通过自动交换、暂停继续、退出后再进入和停用重启恢复的检查。[Canopus 实测包](canopus/ride_card_swap-0.1.1.canopus) · [源码与复测记录](canopus/README.md) · [只读分析结果](evidence/ota-inspection.json)

## 可安装性核验

小米为手环 11 公开的系统更新流程是通过小米运动健康检查和安装厂商固件。此设备的全量 OTA 内含签名元数据，目前尚未查到适用于该型号的公开自制 OTA 签发渠道，也未验证启动失败时的恢复途径。[小米手环 11 固件更新说明](https://www.mi.com/global/support/faq/details/KA-731992/) · [已校验 OTA 内容](evidence/ota-inspection.json)

AstroBox 的本地导入流程已通过 `4.100.179` Mirage 实例和社区发行的原版 Canopus 管理器 2.1.0 验证。小米 13 的 Android 客户端导入、真机界面、实际定位和运动记录同步仍待实测。社区发行清单注明来源限制，按手册中的步骤保留手机端导入结果。[真机试测步骤](canopus/README.md#小米-13-真机试测) · [开发者测试文档](https://abox.run/docs/canopus-dev/release) · [2.1.0 发行清单](https://raw.githubusercontent.com/Searchstars/Canopus-Manager-AstroBox-Release/c2274e3712e43c4cec3849ca2f58ea9a63382216/manifest_v2.json)

## 原厂界面观察

在 Apple Silicon Mac 上用 Mirage 启动了该版本的原厂固件，实际打开户外骑行、滚动查看速度、进入操作页并暂停。以下为原厂界面对照。

![4.100.179 默认骑行主数据、速度、骑行操作与暂停操作四屏](evidence/stock-cycling.png)

| 画面 | 默认内容与进入方式 |
| --- | --- |
| [主数据](evidence/stock/01-main.png) | 启动后首先显示时长、距离、心率和心率区间 |
| [速度数据](evidence/stock/02-speed.png) | 主数据页上滑，看到实时速度、热量和平均速度 |
| [骑行中操作](evidence/stock/03-controls.png) | 从数据页右滑，看到绿色暂停和红色结束 |
| [已暂停操作](evidence/stock/04-paused.png) | 点击暂停，绿色按钮变成继续，红色结束位置相同 |

截图采自未连接手机的虚拟设备。原厂启动提示说明，这个状态下无法记录骑行轨迹、距离和速度。模拟截图中距离和速度为零，心率没有读数。小米的手环 11 FAQ 也列有这些数据项和按设置显示的目标页。[小米手环 11 FAQ](https://www.mi.com/tw/support/faq/details/KA-732433/)

在户外骑行开始前点击齿轮，可见运动目标、间歇训练、运动提醒和自动暂停。滑到该列表底部时仍未发现数据重排或字号设置。短按红色结束未退出，长按后出现距离过短的确认页。[骑行设置截图](evidence/stock/06-settings.png) · [结束确认截图](evidence/stock/05-end-confirm.png)

## 固件、SDK 与模拟器核验

### 原厂 OTA

从社区固件档案下载了国行标准版全量包 `miwear.watch.q66cn_v4.100.179_full_a93678a9.bin`。文件为 66,683,899 字节，SHA-256 为 `a93678a9bfff68dfa36fe3ff59f8ae2c4040156c75d7559bd3fe2ab2e90ac951`，与发布资产记录一致。内部是 ZIP 格式，含 `vela_ap.bin`、`vela_ota.bin`、`vela_resource.bin`、OTA 脚本与签名元数据。这里核对的是档案发布哈希、内容与构建标识。小米签发信任链未独立验证。[国行标准版全量 OTA 发布](https://github.com/AstralSightStudios/MiWearFirmwareArchives/releases/tag/firmware-miwear.watch.q66cn-v4.100.179-06b04b64) · [档案馆设备代号](https://github.com/hrk666666/firmware-archives-public/blob/ebfbb1e56ba6e7a214dff13f06c67fc0e5cbd912/README.md)

该档案对 `q66nfc`、`q66tc` 和 `q66u` 的同版本全量资产也记录了相同的完整 SHA-256。这解释了 Corona 源码为何引用 `q66tc` 文件名，却记录了与本地 `q66cn` 文件一致的 AP 哈希。这里的相等关系限于这批全量包。[NFC 版](https://github.com/AstralSightStudios/MiWearFirmwareArchives/releases/tag/firmware-miwear.watch.q66nfc-v4.100.179-db9a8873) · [陶瓷版](https://github.com/AstralSightStudios/MiWearFirmwareArchives/releases/tag/firmware-miwear.watch.q66tc-v4.100.179-a2c989c3) · [全金属版](https://github.com/AstralSightStudios/MiWearFirmwareArchives/releases/tag/firmware-miwear.watch.q66u-v4.100.179-a88f0ed5)

### Canopus 和 Corona

Canopus 的公开目标包指向 `board_revision = "q66cn"`、`4.100.179`、Cortex-M33 和目标包 revision 2。目标清单里的 AP SHA-256 与本地文件相等，构建字符串 `user-4.100.179-cn-202609302100` 也在 AP 中出现。Rust 的生成绑定、目标门面和 ABI 库已用 Rust 1.95.0 交叉编译，目标为 `thumbv8m.main-none-eabi`，库内检查到 ARM EABI5 目标文件。现有目标清单的能力数组为空，移植记录仍有受限和待验证的条目。可编译这一结果适用于 SDK 绑定。[Canopus 目标清单](https://github.com/AstralSightStudios/Canopus/blob/252548fe0f79a9ef119db59c890aa61d4b2aac13/targets/xiaomi-band-11-4.100.179/target.toml) · [Rust SDK 对照表](https://github.com/AstralSightStudios/Canopus/blob/252548fe0f79a9ef119db59c890aa61d4b2aac13/sdk/rust/README.md) · [Canopus 安装支持表](https://abox.run/docs/usage/canopus/install)

AstroBox 的 Corona 使用文档将国行手环 11 系列的 `4.100.179` 列为支持。Corona 当前公开源码将同一个目标标为静态适配、实机 `NOT_PROBED`，并要求 revision 2 或更新的目标包。本次没有加载 Corona，骑行按钮的替换效果仍待实测。[Corona 使用文档](https://abox.run/docs/usage/canopus/corona) · [Corona .179 适配记录](https://github.com/AstralSightStudios/Canopus-Module-Corona/blob/314f3a9c6056e82dc60a176fdf31dfc1fc10d2f9/targets/xiaomi-band-11-4.100.179/README.md)

### 模拟器

DDlhy 的 Mi Band QEMU Simulator 发布案例为 Windows 上的手环 11 NFC，参考固件为 `4.100.139`，板型为 `q66nfc`。[项目说明](https://github.com/DDlhy/Miband-qemu-simulator/blob/aa2af3d2ce9d3d053c3ed939fc191a41b8a15eb7/README.md) · [参考固件清单](https://github.com/DDlhy/Miband-qemu-simulator/blob/aa2af3d2ce9d3d053c3ed939fc191a41b8a15eb7/firmware/band11/manifest.json)

本机用 Swift 构建了 Mirage 的 `miragectl`，并构建了该提交指定的 `qemu-miwear` 11.1.2。导入国行标准版 OTA 后，Mirage 实际选中 `q66` 配置，启动原厂界面并显示 [关于页的 4.100.179](evidence/mirage-about.png)。未绑定实例可操作语言菜单和关于页。采集骑行截图时使用 Mirage 默认的虚拟设备状态，手机、蓝牙桥接和来宾网络均断开，调试 Shell 注入关闭。对比了启动前后的 OTA 与导入分区摘要。[Mirage 测试文档](https://abox.run/docs/canopus-dev/mirage) · [Mirage 的 q66 配置](https://github.com/AstralSightStudios/Mirage/blob/c830b46fe9c1fe683231b04320c85f73819adce9/Packages/MirageKit/Sources/MirageKit/Models/DeviceProfile.swift)

## 按钮资源与改动范围

包内 `vela_resource.bin` 是 ROMFS，内置版本为 `4.100.179`。只读遍历得到 5,116 个条目，其中 `/app/sports/` 有 1,297 个普通文件，实时界面子目录有 27 个文件。下表列出已解码的 LVGL I8 图片。四个实时界面候选路径各在 AP 中出现一次。[ROMFS 格式](https://docs.kernel.org/filesystems/romfs.html) · [LVGL 图片头](https://github.com/lvgl/lvgl/blob/v9.2.2/src/draw/lv_image_dsc.h) · [资源检查 JSON](evidence/ota-inspection.json)

| 资源路径 | 图片像素 | 证据 |
| --- | --- | --- |
| `/app/sports/realtime/pause.bin` | 96 × 96 | 对应实录操作页的绿色暂停图 |
| `/app/sports/realtime/resume.bin` | 96 × 96 | 对应实录暂停后的绿色继续图 |
| `/app/sports/realtime/end.bin` | 96 × 96 | 对应两种状态中的红色结束图 |
| `/app/sports/realtime/change_item_ride.bin` | 64 × 64 | 解码为自行车图案，具体调用场景待定位 |
| `/app/sports/setting/auto_pause.bin` | 64 × 64 | 解码为自动暂停图案 |
| `/app/sports/icon/64/ride_outdoor.bin` | 64 × 64 | 解码为户外骑行图案 |

截屏像素对照定位了前三张图。暂停与继续的图片左上角为 `(58, 112)`，结束为 `(58, 299)`。每张图的 7,096 个全不透明像素在对应截图中各通道差值均不超过 8。这里验证的是默认贴图与位置。Corona 能否在这版实际换图、能否放大控件触区、能否改动原厂数据页的排序或布局，均待单独验证。[截图摘要与像素对照](evidence/stock/observations.json)

原厂骑行计时与暂停已在虚拟设备上看到。带手机定位、腕上心率、原厂运动记录及小米运动健康同步的完整验证仍待进行。本轮操作限于 Mac 本地的资源读取、构建、虚拟运行和预览。

## 本地复现

以下命令从仓库根目录执行，使用 Python 3.12+。先将 [sources.json](sources.json) 中的原厂 OTA 下载到 `work/firmware/`。下载和工具构建缓存放在本地 `work/`。

```sh
ota=work/firmware/miwear.watch.q66cn_v4.100.179_full_a93678a9.bin
python3 scripts/inspect_ota.py "$ota" --output work/ota-replay.json --icons work/resource-preview
python3 scripts/check_sdk.py --cache work
```

`inspect_ota.py` 先校验完整 OTA 哈希，再验证 ZIP 和 AP 标识，并解析 ROMFS。可选的 `--icons` 在指定目录生成 PNG。SDK 脚本需要本机 Rust、Cargo 和 curl，使用工作区内的缓存与交叉编译组件，产物为 Rust 库。

模拟器命令行构建、镜像导入和运行记录见 [validation.md](evidence/validation.md)。原始帧保存在 `evidence/stock/`，四屏总览加有标题和页签。
