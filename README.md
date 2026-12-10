# 小米手环 11 户外骑行实时速度模块

| 开始骑行后的主数据页 | 上滑一屏后的速度页 |
| :---: | :---: |
| <img src="evidence/canopus-readiness/arm-active-main.png" width="140" alt="计时下方显示实时速度"> | <img src="evidence/canopus-readiness/arm-active-speed.png" width="140" alt="速度页顶部显示里程和米"> |
| 运动时长 → **实时速度（km/h）** → 心率和心率区间 | **里程（米）** → 热量 → 平均速度 |

*模块启用后的 Mirage 模拟器截图。模拟时未连接手机，速度和里程显示为 0。*

骑车时抬腕就能在第一页看到当前速度。这个模块会把小米手环 11「户外骑行」里的实时速度和里程对调。开始骑行后，计时下方直接显示实时速度。想看骑了多远，从主数据页上滑一屏即可。

**当前是 `0.1.3` 试测版，目标设备为小米手环 11 国行标准版（`q66cn`），固件 `4.100.179`。** 模块已在 Mirage 模拟器上通过安装、启用、首绘前交换、暂停继续和停用恢复测试。以下用小米 13 举例说明安卓真机流程，手机端本地导入、真机骑行和记录同步还待实测。[模拟器实测记录](evidence/ride-start-0.1.3/observations.json)

`0.1.2` 阶段版把交换提前到了页面过渡期间。三次模拟启动的第一张完整数据页都显示速度，动画中仍可短暂看到里程。[0.1.2 Release](https://github.com/OldDream/xiaomo-band-11-riding/releases/tag/v0.1.2) · [首帧验证记录](evidence/ride-start-0.1.2/README.md)

`0.1.3` 试测包已接入首次绘制事件。两次 Mirage 启动中，倒计时「1」淡出时已显示实时速度，速度数据页、暂停继续和再次进入通过。包可按第 5 步从手机本地导入，实体手环表现待试测。[0.1.3 Release](https://github.com/OldDream/xiaomo-band-11-riding/releases/tag/v0.1.3) · [首绘验证记录](evidence/ride-start-0.1.3/README.md)

## 1. 核对手环和手机

1. 在**手环**上从表盘上滑，打开「设置 → 关于」，确认固件版本是 **`4.100.179`**。用包装或订单确认是**国行标准版**。型号或版本不一致时先停在这里，保持现有固件。[手环版本示例](evidence/mirage-about.png) · [小米手环 11 使用说明](https://www.mi.com/tw/support/faq/details/KA-732433/)
2. 在**手机**上打开「小米运动健康」，在「设备」页确认手环已连接，等已有运动记录同步完成。首次使用手环，可以在手机应用商店搜索安装「小米运动健康」，也可以扫描手环开机时的下载二维码。打开 App 后登录小米账号，进入「设备 → 添加设备」，选中手环并在手机和手环上确认配对。[小米官方配对说明](https://www.mi.com/tw/support/faq/details/KA-732433/)
3. 手机需要能运行 AstroBox 安卓版。可在手机「设置 → 关于手机」查看 Android 版本，官网标注 **Android 10 或更新版本**。[AstroBox 下载页](https://abox.run/)

## 2. 下载手机 App 和骑行模块

| 要准备的东西 | 从哪里拿 | 用在哪里 |
| --- | --- | --- |
| **AstroBox 安卓版**（`.apk`） | [AstroBox 安卓下载与安装页](https://abox.run/docs/usage/install#android) | 安装在手机上，用来连接手环和发送模块 |
| **骑行模块 `0.1.3`**（`.canopus`） | [0.1.3 Release](https://github.com/OldDream/xiaomo-band-11-riding/releases/tag/v0.1.3) | 当前试测版，在首次绘制前交换实时速度和里程 |
| **骑行模块 `0.1.1`**（`.canopus`） | [0.1.1 Release](https://github.com/OldDream/xiaomo-band-11-riding/releases/tag/v0.1.1) | 按下文步骤试装，用 AstroBox 导入手环 |
| **骑行模块 `0.1.2`**（`.canopus`） | [0.1.2 Release](https://github.com/OldDream/xiaomo-band-11-riding/releases/tag/v0.1.2) | 试测进入骑行时提前显示速度，导入步骤相同 |
| **Canopus 模块管理器** | 连上手环后，在 AstroBox 的资源页搜索 | 安装在手环上，用来启用或停用模块 |

1. **安装 AstroBox。** 用手机浏览器打开上表的 AstroBox 页面，点「下载 Android 版 AstroBox」。下载后到「文件管理 → 下载（Download）」打开 `.apk` 并点「安装」。如果手机弹出「允许安装来自此来源的应用」，按提示进入设置，为打开安装包的浏览器或文件管理器授权，再返回完成安装。[AstroBox 安装图解](https://abox.run/docs/usage/install)
2. **打开 AstroBox。** 跟着首次启动向导操作。打开手机蓝牙和定位，并按提示允许 AstroBox 使用「附近设备」和「精确位置」。[AstroBox 权限说明](https://abox.run/docs/usage/install)
3. **把模块存到手机。** 打开 `0.1.3` 的 Release，在页面底部的 **Assets（附件）** 中点 `ride_card_swap-0.1.3.canopus`。试装早期版本时，从对应 Release 下载同版本的 `.canopus` 文件。把文件保存到手机「下载」文件夹，保留 `.canopus` 后缀，留到第 5 步选择。如果手机上打不开 Release 页面，可以用电脑下载，再把原文件传到手机。[查看全部 Releases](https://github.com/OldDream/xiaomo-band-11-riding/releases)

## 3. 用 AstroBox 连接手环

1. **手机**打开 AstroBox，点底部的「设备」卡片，再点页面上方的切换设备按钮，打开设备列表。
2. 点「导入设备」，选择小米账号登录。使用刚才在小米运动健康里绑定手环的**同一个小米账号**，登录后在列表里找到你的手环。
3. **手环**打开「设置」，在「系统」或设备相关设置里找到「连接新手机」，按屏幕提示确认。**手机**回到 AstroBox 设备列表，点手环。手环弹出请求时点勾，手机有蓝牙配对弹窗时点「配对」或「绑定」，也可以在通知栏内确认。
4. 等 AstroBox 的设备卡片显示已连接，再继续安装。若界面提示清空数据或恢复出厂，先停在该页。[AstroBox 设备导入与配对图解](https://abox.run/docs/usage/connection)

## 4. 在手环上安装并激活 Canopus 管理器

1. **手机**打开 AstroBox 的「资源」页，搜索 **Canopus 模块管理器**，进入详情页点下载或安装，保持手环在手机旁边。模拟器试测使用的是管理器 **`2.1.0`**。[管理器安装图解](https://abox.run/docs/usage/canopus/install)
2. **手环**回到显示时间的表盘，长按当前表盘，上下滑找到新装的 **Canopus** 表盘，点一下切换过去。[小米官方表盘切换说明](https://www.mi.com/tw/support/faq/details/KA-732433/)
3. 在 Canopus 表盘点「**安装 Canopus**」或「**Run**」，等手环显示「安装完成」或发出激活成功提示。回到表盘后上滑，应用列表里能打开「Canopus 管理器」就可以继续。[手环安装按钮截图](evidence/canopus-readiness/arm-enabled-run-screen.png) · [安装完成截图](evidence/canopus-readiness/arm-enabled-activation.png) · [管理器使用说明](https://abox.run/docs/usage/canopus/manager)

## 5. 把骑行模块传到手环并启用

1. **手机**在 AstroBox 里进入「**设备 → Canopus 模块**」，点右上角「**＋**」。在手机的文件选择器里打开「下载」，选中刚才从 Release 下载的 `.canopus` 文件。
2. 打开 AstroBox 的安装队列，等任务显示成功。如果找不到「＋」，或者出现「仅支持官方源」等来源限制提示，记录提示并停在这里。管理器发行说明有官方源限制，手机能否直接导入仍待实测。[AstroBox 本地导入说明](https://abox.run/docs/canopus-dev/release) · [管理器发行说明](https://raw.githubusercontent.com/Searchstars/Canopus-Manager-AstroBox-Release/c2274e3712e43c4cec3849ca2f58ea9a63382216/manifest_v2.json)
3. **手环**从表盘上滑打开「Canopus 管理器」，点「模块 → `ride_card_swap`」，向下滑到「**启用**」，点下并确认。
4. 在**手环**上打开「设置 → 系统 → 重启」。重启后切回 Canopus 表盘，再点一次「安装 Canopus」或「Run」，等激活完成。**以后每次手环重启，都要用这个表盘再激活一次。** 可以保留它，平时用自己喜欢的表盘。[管理器启用与重启说明](https://abox.run/docs/usage/canopus/install) · [小米官方重启说明](https://www.mi.com/tw/support/faq/details/KA-732433/)

## 6. 开始第一次户外骑行

1. 在**手机**上断开 AstroBox 与手环的连接，保持蓝牙开启。打开小米运动健康，确认「设备」页显示手环已连接。开启手机定位，并允许小米运动健康使用精确位置。手环借用手机定位来记录户外轨迹，骑行时把手机带在身上。[小米官方定位说明](https://www.mi.com/ng/support/faq/details/KA-731992/)
2. 在**手环**上从表盘上滑，点「运动 → 户外骑行」。到户外等定位就绪，点「GO」开始。
3. 对照文首截图，看计时下方是否出现「**实时速度（km/h）**」。向上滑一屏，确认最上方显示**里程**，单位是「米」。刚开始或原地停着时，可以先用标签和单位确认位置。
4. 要暂停，向右滑到操作页，点绿色按钮。再点绿色按钮即可继续。要结束，长按红色按钮，再按屏幕提示确认。第一次可试一次暂停和继续，再结束并重新开始，确认实时速度仍在第一页。[模拟器操作记录](evidence/validation.md) · [启用后的测试记录](evidence/canopus-readiness/observations.json)
5. 骑完后打开手机上的「小米运动健康」，等手环同步，从运动记录打开这次骑行，检查距离和轨迹。试骑太短时，手环可能提示本次记录无法保存。[距离过短提示](evidence/stock/05-end-confirm.png)

## 停用模块，恢复原厂顺序

1. 先结束当前骑行。打开手环上的「Canopus 管理器 → 模块 → `ride_card_swap`」，下滑点「**禁用**」并确认。以后都不用这个模块时，也可以在同一页点「移除」。
2. 重启手环，切回 Canopus 表盘重新激活管理器。再次进入「户外骑行」，主数据页计时下方应显示**里程**，上滑一屏后顶部应显示**实时速度**。[管理器停用说明](https://abox.run/docs/usage/canopus/manager) · [恢复后的主数据页](evidence/canopus-readiness/arm-restored-main.png) · [恢复后的速度页](evidence/canopus-readiness/arm-restored-speed.png)

## 遇到问题怎么办

| 看到的情况 | 先检查什么 |
| --- | --- |
| Release 页面显示 `404` | 从 Releases 列表重新选择版本，再从 Assets 下载 `.canopus` 文件。[查看全部 Releases](https://github.com/OldDream/xiaomo-band-11-riding/releases) |
| AstroBox 找不到手环 | 检查小米账号是否和小米运动健康一致，并确认手机蓝牙、定位和 AstroBox 的「附近设备」权限已开启。 |
| 模块装好了，骑行第一页还是里程 | 确认进入的是「户外骑行」，检查模块是否已启用，以及重启后是否重新激活了 Canopus 管理器。 |
| 速度和距离一直为零，或运动记录没有轨迹 | 检查小米运动健康是否已连上手环、手机定位和精确位置权限是否开启，并带手机到开阔处等定位完成。 |
| 启用后手环界面异常 | 先通过手环「设置 → 系统 → 重启」重启手环，暂缓再次激活 Canopus。屏幕无法操作时，可按小米官方说明，在 5 秒内快速连接和断开手环充电线 10 次以强制重启。[小米官方重启说明](https://www.mi.com/tw/support/faq/details/KA-732433/) |

[模块源码与构建说明](canopus/README.md) · [固件分析与研究记录](evidence/research.md)
