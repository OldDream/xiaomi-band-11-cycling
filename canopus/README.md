# Canopus 实时速度模块

开始户外骑行后，计时下方显示实时速度，上滑一屏查看里程。手环照常更新数值和单位。`0.1.7` 正式版已在小米手环 11 国行标准版（`q66cn`，固件 `4.100.179`）通过真机测试。

[下载 0.1.7 正式版](https://github.com/OldDream/xiaomi-band-11-cycling/releases/download/v0.1.7/ride_card_swap-0.1.7.canopus) · [发布说明](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/v0.1.7) · [安装与使用](../README.md#安装与使用)

## 0.1.7 正式版

**性能优化**　在 `0.1.5` 中，模块在页面第一次显示时调整位置，随后每隔 250 毫秒还会核对一次。新版只保留首次绘制的钩子（Hook）。手环准备画出骑行页时，模块核对布局并交换速度和里程的位置。之后无需定时检查，车速仍然实时更新。

版本码为 8。已安装 `0.1.5` 正式版或 `0.1.6` 测试版的用户可直接导入新版。确认模块已启用后，重启手环并从 Canopus 表盘重新激活。

骑行结束后，在下次重启前打开「Canopus 管理器 → 模块 → ride_card_swap → 打开界面」，查看最近一次页面创建的结果。

| 状态页提示 | 含义 |
| --- | --- |
| 骑行首绘已触发，速度和里程已交换 | 模块在页面首次显示前完成了交换。 |
| 实时速度已在首页 | 原来的顺序已符合要求，模块没有重复调整。 |
| 页面回调不可用，或未收到有效首绘 | 本次未能接到页面首次显示的通知。模块会保留原布局，等下次创建页面时再试。 |
| 布局不匹配或写入失败 | 如果改过骑行数据项，可恢复默认布局后再开始一次户外骑行。 |

新版取消了定时重试。页面回调被其他模块占用时，原有回调继续工作。[真机测试、状态页截图与安装包校验](../evidence/ride-events/README.md)

## 0.1.5 正式版

版本码为 6，可从 `0.1.4` 直接升级。过期的绘制事件会继续转发，随后有效的首次绘制仍能及时交换速度和里程。若管理器确认共享页面回调已被占用，模块保留原回调，改用定时检查。状态页会同时显示最近一次交换结果和兜底提示。

在已经交换的页面上，每个 250 毫秒周期重新定位当前卡片表并核对两个字段，每 16 个有效周期完整校验一次。字段回到原厂顺序时会立即进入完整校验。骑行数据页关闭后，模块停止向界面线程投递检查任务。

Mirage 已从 `0.1.4` 原位升级，并与大按钮 `0.1.1` 同时激活。连续两次骑行的首个可辨认数据画面都显示实时速度，第二页显示里程，暂停、继续和结束均通过。单独停用实时速度并重启后，两页恢复原厂顺序，大按钮仍处于激活状态。安装包 SHA-256 为 `14c21636327f5f455c9e1fa925ca67686a49414ace2a9ec18caa4a4c8caceb4d`。

## 0.1.2 首帧优化阶段

阶段版接受字段首次绘制前的记录状态，并将前台检查间隔从 250 毫秒缩到 10 毫秒。原厂管理器成功从 `0.1.1` 升级到 `0.1.2`。完整数据页已提前显示速度，进入时的过渡动画仍可能闪一下里程。[0.1.2 阶段包](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/v0.1.2) · [截图与验证结果](../evidence/ride-start-0.1.2/README.md)

## 0.1.3 首次绘制前交换

新版在骑行页面创建期间接入首次绘制事件，交换后立即恢复临时回调。实际 ARM 包通过 Mirage 内的 Canopus 管理器加载，两次启动的倒计时过渡帧已显示实时速度，速度数据页、暂停继续和再次进入均通过。`0.1.3` 已在实体手环上确认可用。[0.1.3 正式版](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/v0.1.3) · [截图与验证结果](../evidence/ride-start-0.1.3/README.md)

## 0.1.4 正式版

版本为 `0.1.4`，`version_code = 5`，已在实体手环上确认运行成功。前台兜底检查间隔调整为 250 毫秒，并且只在运动类型为户外骑行时投递 UI 工作。首绘前交换继续由同步回调完成。普通定时器使用 Canopus 的共享前台心跳，跟随 LVGL 息屏暂停。真机功耗尚无测量记录。[0.1.4 正式安装包](ride_card_swap-0.1.4.canopus) · [验证记录](../evidence/ride-start-0.1.4/README.md)

数据提供对象的临时回调改为在原厂同步调用期间自行恢复。构造函数提前返回和模块清理时只清理固定 RAM 槽位，避免通过已登记的 heap hook 向失效对象写回。提前返回后仍存活的对象可以在后续调用中恢复并转发原厂方法。模块因此声明为 `resident-after-activation`，回调代码保留到重启，禁用和移除仍按管理器的下次启动流程生效。

在 Canopus 管理器中打开 `ride_card_swap` 的「打开界面」，可以查看「实时速度状态」。页面显示本次启动后最近一次找到骑行数据表时的检查结果，退出骑行后保留该结果。尚未找到数据表时显示等待提示。检测到不匹配布局时显示跳过提示，恢复原厂默认骑行数据项后可再次检查。该入口需要管理器支持模块 UI。

## 骑行页面的获取与释放

结束骑行时，原厂固件会清空指向骑行页面的引用。两次进入骑行时，实测取得的卡片数据表地址不同。在测试的暂停和继续过程中，同一场骑行的数据表仍然有效。

当前源码在首绘回调中沿当前页面定位数据表。它核对户外骑行模式、完整卡片表和当前页面，满足条件才交换里程 `5` 与实时速度 `19`。页面退出或不匹配时直接跳过。原厂管理页面对象的内存。`0.1.3` 曾在构造期间暂存数据提供对象地址并登记临时 hook，`0.1.4` 起在对象自身的同步回调中恢复槽位，清理路径无需保存或访问旧对象地址。这个接入依赖所测版本的私有数据结构，Canopus 的公开 App 生命周期只提供模块自身页面的回调。[ride_start_179.c](ride_start_179.c) · [ride_page_179.c](ride_page_179.c) · [Canopus App 生命周期](https://abox.run/docs/canopus-dev/app-lifecycle)

## 已验证结果

| 验证环境 | 结果 |
| --- | --- |
| Canopus CLI 0.2.1，ABI 2.0，目标 `xiaomi-band-11-4.100.179` | Cortex-M33 构建、打包和结构与哈希校验通过 |
| Mac 上编译的 Canopus Supervisor 与候选源码 | 非 UI 调度无写入。快照检查期间页面消失、其他运动模式和不匹配固件均跳过。请求停用后在下一次启动不加载模块 |
| 原厂 Mirage `4.100.179` 与 Mac 宿主程序 | 通过本地调试接口验证了两次进入获得不同的数据表地址，暂停继续保留同一场骑行的数据表，退出后没有向旧地址写入 |
| Mirage 内原版 Canopus 管理器 2.1.0，虚拟蓝牙连接 AstroBox 内核 | 正常导入 ARM 包。启用、重启并手动激活后，两次骑行自动交换。暂停继续通过。禁用后冷启动并再次激活管理器，模块保持停用，两页恢复原厂顺序 |

下表为 ARM 包在原厂 Mirage `4.100.179` 中运行后的截图。使用的是 Mac 上的虚拟蓝牙连接，未连接实体手环或手机，速度和距离均为零。复核后全量 OTA 及两个 Mirage 实例导入的 AP、OTA 和资源文件均与原始 SHA-256 一致。[实测截图和运行记录](../evidence/canopus-readiness/observations.json)

| 画面 | 启用候选逻辑 | 停用并重启模拟器 |
| --- | --- | --- |
| 主数据 | [实时速度](../evidence/canopus-readiness/arm-active-main.png) | [里程](../evidence/canopus-readiness/arm-restored-main.png) |
| 速度数据 | [里程](../evidence/canopus-readiness/arm-active-speed.png) | [实时速度](../evidence/canopus-readiness/arm-restored-speed.png) |

## 设备端安装核验

AstroBox 旧安装文档里的「释放」指传输表盘把模块交给管理器。新版开发者文档提供 `.canopus` 直接导入。这次用该方式测试了社区发行的原版管理器 2.1.0，虚拟手环接受了测试包。之后 `0.1.3` 补做了真机试测并确认可用，手机端步骤已整理到项目首页。[安装与使用](../README.md#安装与使用) · [构建与发布](https://abox.run/docs/canopus-dev/release) · [2.1.0 发行清单](https://raw.githubusercontent.com/Searchstars/Canopus-Manager-AstroBox-Release/c2274e3712e43c4cec3849ca2f58ea9a63382216/manifest_v2.json)

模拟器上使用了手动激活。每次重启后用管理器表盘重新激活，测试包的启用或禁用状态按上次保存的选择生效。项目未提交到社区源。[Mirage 模块测试](https://abox.run/docs/canopus-dev/mirage) · [管理器使用](https://abox.run/docs/usage/canopus/manager)

## 真机回归步骤

1. 在小米运动健康同步已有记录。手环关于页应显示 `4.100.179`，并核对是国行标准版。用安卓手机下载 AstroBox 和项目首页提供的 `.canopus` 正式包。[安装与使用](../README.md#安装与使用)
2. 在 AstroBox 设备列表导入该手环已绑定的小米账号设备，按官方指引完成配对。遇到要求清空数据或恢复出厂的提示时停在该页。连接后，在资源页搜索「Canopus 模块管理器」，安装 `2.1.0`。把手环切到管理器表盘，点「安装 Canopus」或 `Run`，等手环显示安装完成。本轮采用手动激活。[设备连接](https://abox.run/docs/usage/connection) · [管理器安装](https://abox.run/docs/usage/canopus/install)
3. 在手机 AstroBox 打开「设备 → Canopus 模块 → ＋」，选择 `.canopus` 文件，等队列显示成功。如果加号缺失或客户端提示来源限制，记录具体提示并停在这一步。安装后在手环的 Canopus 管理器「模块」中打开 `ride_card_swap`，选「启用」，正常重启，再用管理器表盘手动激活一次。[模块本地导入](https://abox.run/docs/canopus-dev/release) · [管理器使用](https://abox.run/docs/usage/canopus/manager)
4. 断开 AstroBox 的设备连接，再确认小米运动健康已连接、手机定位已开启。手环打开「运动 → 户外骑行」，待定位完成。看主数据第二项是否为实时速度，速度数据第一项是否为里程。测一次暂停继续，再结束并重新开始，确认交换仍生效。用一段可保存的骑行核对距离和轨迹同步。手环 11 使用手机 GPS 记录户外轨迹。[小米手环 11 FAQ](https://www.mi.com/global/support/faq/details/KA-731992/)
5. 验证恢复时，在 Canopus 管理器里禁用 `ride_card_swap`，重启并激活管理器。再进户外骑行，主数据第二项应为里程，速度数据第一项应为实时速度。如果测试中界面异常，先普通重启，暂缓再次激活管理器。[管理器使用](https://abox.run/docs/usage/canopus/manager) · [小米官方重启说明](https://www.mi.com/global/support/faq/details/KA-731992/)

如果手环无法正常操作，可按小米官方说明快速插拔充电线，在五秒内完成十次以强制重启。该方法由小米文档提供，本项目未在实体设备上执行过。[小米官方手环 11 FAQ](https://www.mi.com/global/support/faq/details/KA-731992/)

## 重建安装包

从仓库根目录运行下列命令。`CANOPUS_ROOT` 指向已检出固定提交的 Canopus Git 仓库。也可以用 `--sdk-archive /path/to/canopus.tar.gz` 传入该提交的原始源码归档。脚本在临时目录构建两个模块，并核对清单中的 SDK 提交、固件目标、版本码和产物摘要。[SDK 提交与归档摘要](../sources.json) · [构建脚本](../scripts/build_canopus.py)

```sh
python3 scripts/build_canopus.py --sdk "$CANOPUS_ROOT" --output work/device-packages
```

本次工具链为 Canopus CLI 0.2.1、Apple Clang 21.0.0 和 LLD 22.1.2。可通过 `--canopus`、`--cc` 和 `--ld` 指定可执行文件。历史版本的构建结果见各版记录。[0.1.1 编译输入和包摘要](../evidence/canopus-readiness/observations.json) · [0.1.2 包摘要](../evidence/ride-start-0.1.2/README.md) · [0.1.3 包摘要](../evidence/ride-start-0.1.3/observations.json) · [0.1.4 包摘要与验证结果](../evidence/ride-start-0.1.4/observations.json)

## 宿主回归测试

从仓库根目录执行以下命令，`CANOPUS_ROOT` 指向上述固定 SDK 源码，宿主机需要 Clang 和 Python 3.12+。

```sh
python3 scripts/test_canopus.py --sdk "$CANOPUS_ROOT"
```

两个宿主测试均不提供定时器服务，启用 ASan 和 UBSan，遇错即停。实时速度测试也不提供界面任务队列，覆盖过期事件后的有效首绘、共享回调冲突和下一次创建时重试。结束提醒测试覆盖最后一个按钮文字的创建事件、布局前后的热区、其他运动、倒计时、同址重建及停用后待执行的任务。两者都检查状态页和注销失败后的清理。[实时速度测试](tests/host_module.c) · [结束提醒测试](tests/host_reminder.c)
