# 小米手环 11 骑行实时速度与结束提醒大按钮 · Xiaomi Smart Band 11 Cycling Mods

骑行时，抬腕就能在计时下方看到**实时速度**，上滑一屏看里程。停下来时，**结束提醒大按钮**把「结束运动」「暂停」「忽略」放大到整屏宽，更容易点中。两个 Canopus 模块通过 AstroBox 安装，可以单独使用，也可以同时启用。

*English summary: [see below](#english).*

**适用设备为小米手环 11 国行标准版（`q66cn`），固件 `4.100.179`。** 下文使用安卓手机安装。表中的两个正式版已在实体手环上确认可用。

## 模块一览

| 模块 | 功能 | 安装包 |
| --- | --- | --- |
| **实时速度** `ride_card_swap` | 在户外骑行首页显示车速，保留手环原有的数值和单位。 | [下载 0.1.7 正式版（.canopus）](https://github.com/OldDream/xiaomi-band-11-cycling/releases/download/v0.1.7/ride_card_swap-0.1.7.canopus) |
| **结束提醒大按钮** `ride_end_prompt` | 放大「结束运动」「暂停」「忽略」，让「忽略」贴合屏幕下沿。适用于简体中文界面。 | [下载 0.1.7 正式版（.canopus）](https://github.com/OldDream/xiaomi-band-11-cycling/releases/download/ride-end-prompt-v0.1.7/ride_end_prompt-0.1.7.canopus) |

**升级方法**　已安装旧版的用户可用 AstroBox 直接导入对应的新包。确认模块已启用后，重启手环，再从 Canopus 表盘激活管理器。安装两个模块时，可以都导入后再重启一次。

| 实时速度 · 骑行首页 | 实时速度 · 上滑一屏 | 结束提醒大按钮 |
| :---: | :---: | :---: |
| <img src="evidence/canopus-readiness/arm-active-main.png" width="120" alt="计时下方显示实时速度"> | <img src="evidence/canopus-readiness/arm-active-speed.png" width="120" alt="页面顶部显示里程，单位为米"> | <img src="evidence/ride-end-reminder-0.1.7.png" width="120" alt="结束运动、暂停和延伸到屏幕底边的浅绿色忽略按钮"> |

截图来自 Mirage。模拟时未连接手机，实时速度和里程显示为 0。

## 结束提醒大按钮 0.1.7 有哪些变化

**按住按钮上下滑，提醒页不再跟着滚动。** 问句和三个按钮都留在原位。骑行数据页仍能正常上下翻页。[查看滑动时的画面对比](canopus/ride_end_reminder/README.md#017-正式版)

**「忽略」更容易点中。** 浅绿色按钮延伸到屏幕底边，贴合手环下沿的弧度。想继续记录骑行时，靠近屏幕底部轻点一下就能关掉提醒。

这次只需下载 `ride_end_prompt-0.1.7.canopus`。已安装的实时速度模块无需重装。

## 安装与使用

### 1. 核对设备并准备文件

1. 在手环上打开「设置 → 关于」，确认固件为 **`4.100.179`**。用包装或订单确认手环是国行标准版。型号或固件版本不一致时，先停在这一步。
2. 在手机上打开小米运动健康，确认手环已连接，并等已有运动记录同步完成。首次配对可登录小米账号，再进入「设备 → 添加设备」。[小米官方使用说明](https://www.mi.com/tw/support/faq/details/KA-732433/)
3. 下载 AstroBox 安卓版，在手机「文件管理 → 下载」中打开 `.apk` 安装。若系统询问是否允许从此来源安装，按提示授权。首次打开时开启蓝牙和定位，授予「附近设备」和「精确位置」权限。[AstroBox 安卓安装与系统要求](https://abox.run/docs/usage/install#android)
4. 从[模块一览](#模块一览)下载所需的安装包，把文件保存在手机上，并保留 `.canopus` 后缀。安装两个模块时准备两个文件。

### 2. 在 AstroBox 连接手环

1. 打开 AstroBox 的「设备」页，点上方的切换设备按钮，再点「导入设备」。使用绑定手环时的小米账号登录。
2. 在手环的「设置」中找到「连接新手机」，按提示确认。回到 AstroBox 选择手环，在手机和手环上确认蓝牙配对。
3. 等 AstroBox 显示已连接。若界面要求清空数据或恢复出厂，先停在该页。[AstroBox 设备连接图解](https://abox.run/docs/usage/connection)

### 3. 安装并激活 Canopus 管理器

1. 在 AstroBox 的「资源」页搜索「**Canopus 模块管理器**」，打开详情页下载安装。[管理器安装图解](https://abox.run/docs/usage/canopus/install)
2. 在手环上长按表盘，滑动并切换到 **Canopus** 表盘。点「**安装 Canopus**」或「**Run**」，等激活完成。
3. 从表盘上滑，确认能从应用列表打开「Canopus 管理器」。[管理器使用说明](https://abox.run/docs/usage/canopus/manager)

### 4. 导入并启用所选模块

1. 在 AstroBox 进入「**设备 → Canopus 模块 → ＋**」，选择下载好的 `.canopus` 文件，然后在安装队列确认导入成功。若没有「＋」或提示「仅支持官方源」，先停在这一步。[AstroBox 本地导入说明](https://abox.run/docs/canopus-dev/release#真机测试)
2. 在手环打开「**Canopus 管理器 → 模块**」，按[模块一览](#模块一览)找到对应的模块 ID，进入后点「**启用**」。安装两个模块时分别启用。
3. 在「设置 → 系统 → 重启」重启手环，切回 Canopus 表盘，再点一次「安装 Canopus」或「Run」。**每次重启都需要这一步。** 激活后可以切回常用表盘。[管理器启用与重启说明](https://abox.run/docs/usage/canopus/install)

### 5. 开始骑行并检查效果

在 AstroBox 断开手环，保持手机蓝牙开启。打开小米运动健康，确认手环已连接并允许使用精确位置。骑行时带上手机，手环会借用手机定位记录户外轨迹。打开手环的「**运动 → 户外骑行**」，等定位完成后点「GO」。[小米官方定位说明](https://www.mi.com/ng/support/faq/details/KA-731992/)

| 模块 | 生效时的表现 |
| --- | --- |
| **实时速度** | 计时下方显示「实时速度（km/h）」，上滑一屏后在顶部看到「里程（米）」。静止时可看标签和单位确认位置。 |
| **结束提醒大按钮** | 骑行中停下来，等手环弹出「结束运动／暂停／忽略」提醒。问句下方的三个按钮与屏幕同宽，浅绿色的「忽略」一直延伸到屏幕底边。带「立即结束」和倒计时的提醒保持原样。 |

骑行时也可以右滑到原厂操作页，点绿色按钮暂停或继续，长按红色按钮结束。骑完后可在小米运动健康查看已同步的距离和轨迹。骑行距离过短时，手环可能无法保存记录。

### 6. 查看模块是否生效

骑行结束后，在下次重启前打开「**Canopus 管理器 → 模块 → 选择对应模块 → 打开界面**」。这里会保留最近一次的处理结果。

| 模块 | 成功时的提示 |
| --- | --- |
| 实时速度 | 骑行首绘已触发，速度和里程已交换。 |
| 结束提醒大按钮 | 按钮创建已触发，三个按钮已放大。 |

「首绘」就是手环第一次画出骑行页面。若没有出现过三按钮提醒，大按钮模块显示「等待户外骑行的三按钮提醒」属于正常情况。[查看状态页截图](evidence/ride-events/README.md#如何判断是哪次事件生效)

## 停用与恢复

1. 在「**Canopus 管理器 → 模块**」中选择要停用的模块，点「**禁用**」并确认。以后都不用时，也可以点「移除」。
2. 重启手环，再用 Canopus 表盘重新激活管理器。两个模块独立控制，只需禁用想恢复的那一个。[管理器停用说明](https://abox.run/docs/usage/canopus/manager)

| 停用的模块 | 恢复后的原厂表现 |
| --- | --- |
| **实时速度** | 计时下方显示里程，实时速度在上滑后的页面。 |
| **结束提醒大按钮** | 「结束运动／暂停／忽略」提醒恢复自行车图标和标题，按钮恢复为 148 × 72 像素的圆角样式。 |

## 常见问题

| 遇到的问题 | 可以检查什么 |
| --- | --- |
| 找不到安装包下载入口 | 打开对应的发布页，从底部「Assets（附件）」下载 `.canopus` 文件。[实时速度发布页](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/v0.1.7) · [结束提醒大按钮发布页](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/ride-end-prompt-v0.1.7) |
| AstroBox 找不到手环 | 核对小米账号，确认手机蓝牙、定位及 AstroBox 的「附近设备」权限已开启。 |
| 模块显示启用，界面仍和原厂一样 | 确认进入的是「户外骑行」，重启后已经用 Canopus 表盘重新激活。检查大按钮时，还要核对手环语言和提醒的三个按钮文案。 |
| 自定义骑行数据项后，首页仍显示里程 | 模块只处理已验证的默认布局。恢复默认骑行数据项，下次开始骑行时再看首页。[实时速度状态说明](canopus/README.md#017-正式版) |
| 打开界面后提示未收到有效首绘，或提醒已经关闭 | 本次会保留原厂布局。新版已取消定时重试，下一次创建骑行页或弹窗时才会再尝试。 |
| 为什么显示「激活后常驻」 | 两个模块都需要在本次开机期间接收界面通知。常驻时也不会定时检查界面。禁用或移除后，重启手环即可生效。 |
| 速度和里程一直是 0，或者没有骑行轨迹 | 确认手环已连接小米运动健康，手机已开启定位并授予精确位置权限。带上手机，到开阔处等定位完成。 |
| 启用后手环界面异常 | 在「设置 → 系统 → 重启」重启手环，暂缓重新激活 Canopus。屏幕无法操作时，小米提供的强制重启方式是在 5 秒内快速连接和断开充电线 10 次。[小米官方重启说明](https://www.mi.com/tw/support/faq/details/KA-732433/) |

## 版本记录

| 模块 | 版本 | 更新 |
| --- | --- | --- |
| 结束提醒大按钮 | 0.1.7 正式版 | 按住按钮上下滑动时，问句和按钮保持在原位。「忽略」延伸到屏幕底边，贴合手环弧度。[发布说明](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/ride-end-prompt-v0.1.7) |
| 结束提醒大按钮 | 0.1.4 正式版 | 「忽略」按钮向下加大，靠近下边缘也更容易点中。其他类型的提醒弹出时，减少不必要的检查。[发布说明](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/ride-end-prompt-v0.1.4) |
| 实时速度 | 0.1.7 正式版 | 骑行页第一次显示时调整速度和里程的位置，取消之后的定时检查。状态页能看到本次是否交换成功。[发布说明](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/v0.1.7) |
| 结束提醒大按钮 | 0.1.3 正式版 | 手环创建提醒按钮时才放大，取消定时检查。新增状态页，能看到上一次提醒是否放大成功。[发布说明](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/ride-end-prompt-v0.1.3) |
| 实时速度 | 0.1.5 正式版 | 修复进入骑行首页时可能错过首次速度显示的问题。页面稳定后减少整表读取，遇到共享回调冲突时自动改用定时检查。[发布说明](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/v0.1.5) |
| 结束提醒大按钮 | 0.1.1 正式版 | 首次检测到三按钮提醒时即安排放大，弹窗持续显示时减少重复检查，重新弹出时会再次应用布局。[发布说明](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/ride-end-prompt-v0.1.1) |
| 实时速度 | 0.1.4 正式版 | 优化前台兜底轮询和临时回调恢复，新增管理器状态页，已在实体手环上确认运行成功。[发布页](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/v0.1.4) · [验证记录](evidence/ride-start-0.1.4/README.md) |
| 实时速度 | 0.1.3 正式版 | 骑行倒计时「1」淡出时即可显示实时速度。[发布页](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/v0.1.3) |
| 实时速度 | 0.1.2 试测版 | 第一张完整数据页已显示速度，过渡动画中仍可能短暂显示里程。[发布页](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/v0.1.2) |
| 实时速度 | 0.1.1 试测版 | 首次实现实时速度与里程位置互换。[发布页](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/v0.1.1) |
| 结束提醒大按钮 | 0.1.0 正式版 | 首次发布独立安装包，已在实体手环上确认可用。[发布页](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/ride-end-prompt-v0.1.0) · [源码与验证记录](canopus/ride_end_reminder/README.md) |

## English

Both Canopus modules have been tested on a **Xiaomi Smart Band 11 (Mi Band 11)**, China standard edition (`q66cn`), firmware `4.100.179`. Other models and firmware versions have not been tested.

- [**Live speed 0.1.7**](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/v0.1.7) puts speed below the timer when the cycling page first appears. Swipe up for distance. The band keeps updating your speed as usual.
- [**Bigger end-ride buttons 0.1.7**](https://github.com/OldDream/xiaomi-band-11-cycling/releases/tag/ride-end-prompt-v0.1.7) keeps the question and all three full-width buttons in place when you drag a finger up or down. Ignore now reaches the curved bottom edge of the screen, making it easier to tap. Simplified Chinese UI only.

Both modules now respond to events from the band. This removes repeated checks for layout changes. Battery life has not been measured.

Connect the band with [AstroBox](https://abox.run/), install **Canopus Manager** from the AstroBox resources page and activate it from the Canopus watch face. Download the `.canopus` file from [Releases](https://github.com/OldDream/xiaomi-band-11-cycling/releases), import it under Device → Canopus Modules → +, and enable the module in Canopus Manager on the band. Reboot the band and activate Canopus from its watch face after each reboot.

## 开发者信息

- [实时速度的源码与构建说明](canopus/README.md) · [0.1.4 回归与真机验证](evidence/ride-start-0.1.4/README.md) · [0.1.3 首次绘制验证](evidence/ride-start-0.1.3/README.md) · [0.1.2 首帧验证](evidence/ride-start-0.1.2/README.md) · [0.1.1 安装与停用验证](evidence/canopus-readiness/observations.json)
- [结束提醒大按钮的源码、构建与 Mirage 验证](canopus/ride_end_reminder/README.md)
- [固件分析与研究记录](evidence/research.md) · [Canopus 管理器 2.1.0 发行清单](https://raw.githubusercontent.com/Searchstars/Canopus-Manager-AstroBox-Release/c2274e3712e43c4cec3849ca2f58ea9a63382216/manifest_v2.json)

## 许可证

本项目的源码与文档以 [GPL-3.0 许可证](LICENSE) 发布。修改后再分发（包括上架到资源平台）时，须同样以 GPL-3.0 公开源码并保留原作者署名。Canopus 本身为 AGPL-3.0，其[模块豁免](https://github.com/AstralSightStudios/Canopus#模块豁免)允许模块自选许可证。截图中的界面来自小米手环原厂固件，「小米」及相关商标归小米公司所有，本项目与小米公司无关。
