# 小米手环 11 户外骑行实时速度模块

开始户外骑行后，抬腕就能在计时下方看到实时速度。想看里程，向上滑一屏即可。

## 安装与使用

**适用设备为小米手环 11 国行标准版，固件 `4.100.179`，安装需要安卓手机。** 当前提供 **0.1.3 试测版**。安卓手机本地导入、实体手环骑行和运动记录同步仍待验证。

[下载骑行模块 0.1.3（.canopus）](https://github.com/OldDream/xiaomo-band-11-riding/releases/download/v0.1.3/ride_card_swap-0.1.3.canopus) · [下载 AstroBox 安卓版](https://abox.run/docs/usage/install#android)

### 1. 核对设备并准备安装

1. 在手环上打开「设置 → 关于」，确认固件是 **`4.100.179`**，并用包装或订单核对手环是**国行标准版**。型号或固件版本不一致时，先停在这一步。
2. 在手机上打开「小米运动健康」，确认手环已连接，并等已有运动记录同步完成。首次配对可在 App 里登录小米账号，再进入「设备 → 添加设备」。[小米官方使用说明](https://www.mi.com/tw/support/faq/details/KA-732433/)
3. 用上方链接下载 AstroBox 安卓版，在手机的「文件管理 → 下载」中打开 `.apk` 安装。如果系统询问是否允许从此来源安装，按提示授权后继续。首次打开 AstroBox 时，开启蓝牙和定位，并允许「附近设备」和「精确位置」权限。[AstroBox 安卓安装与系统要求](https://abox.run/docs/usage/install#android)
4. 下载骑行模块，把 `ride_card_swap-0.1.3.canopus` 保存在手机上，保留 `.canopus` 后缀。如果直链打不开，可从发布页底部的「Assets（附件）」下载同一个文件。[0.1.3 发布页](https://github.com/OldDream/xiaomo-band-11-riding/releases/tag/v0.1.3)

### 2. 在 AstroBox 连接手环

1. 打开 AstroBox 的「设备」页，点上方的切换设备按钮，再点「导入设备」。用**小米运动健康绑定手环时使用的同一个小米账号**登录。
2. 在手环的「设置」中找到「连接新手机」，按提示确认。回到 AstroBox 的设备列表选择手环，在手环和手机上确认蓝牙配对。
3. 等 AstroBox 显示已连接。若界面要求清空数据或恢复出厂，先停在该页。[AstroBox 设备连接图解](https://abox.run/docs/usage/connection)

### 3. 安装并激活 Canopus 模块管理器

1. 在手机 AstroBox 的「资源」页搜索「**Canopus 模块管理器**」，打开详情页下载安装。[管理器安装图解](https://abox.run/docs/usage/canopus/install)
2. 回到手环表盘，长按表盘并滑动，找到并切换到 **Canopus** 表盘。
3. 点「**安装 Canopus**」或「**Run**」。等激活完成后，从表盘上滑，确认应用列表里能打开「Canopus 管理器」。[管理器使用说明](https://abox.run/docs/usage/canopus/manager)

### 4. 导入并启用骑行模块

1. 在手机 AstroBox 进入「**设备 → Canopus 模块**」，点右上角的「**＋**」，选择下载好的 `.canopus` 文件。在安装队列中确认任务成功。如果没有「＋」或提示「仅支持官方源」，先停在这一步。[AstroBox 本地导入说明](https://abox.run/docs/canopus-dev/release#真机测试)
2. 在手环上打开「**Canopus 管理器 → 模块 → ride_card_swap**」，下滑点「**启用**」并确认。
3. 在手环上打开「设置 → 系统 → 重启」。重启后切到 Canopus 表盘，再点一次「安装 Canopus」或「Run」。**以后每次手环重启，都要用 Canopus 表盘重新激活。** 激活后可以切回平时使用的表盘。[管理器启用与重启说明](https://abox.run/docs/usage/canopus/install)

### 5. 开始骑行并确认效果

1. 在 AstroBox 断开手环，保持手机蓝牙开启。打开小米运动健康，确认手环已连接，并允许小米运动健康使用精确位置。骑行时带上手机，手环会借用手机定位记录轨迹。[小米官方定位说明](https://www.mi.com/ng/support/faq/details/KA-731992/)
2. 在手环上打开「运动 → 户外骑行」，到户外等定位完成后点「GO」。计时下方应显示「**实时速度（km/h）**」，向上滑一屏后，页面顶部应显示「**里程（米）**」。刚开始或原地停着时，可以用标签和单位确认位置。
3. 要暂停或结束骑行，向右滑到操作页。点绿色按钮可暂停或继续，长按红色按钮可结束。骑完后打开小米运动健康，等记录同步后可查看距离和轨迹。骑行距离过短时，手环可能无法保存该次记录。

### 停用模块，恢复原厂显示

如果你不想继续使用这个模块，想恢复手环原来的数据显示顺序，请按以下步骤停用模块。

1. 在手环上打开「Canopus 管理器 → 模块 → ride_card_swap」，下滑点「**禁用**」并确认。以后都不用时，也可以在同一页点「移除」。
2. 重启手环，用 Canopus 表盘重新激活管理器。再次进入户外骑行时，计时下方应显示**里程**，向上滑一屏后可查看**实时速度**。[管理器停用说明](https://abox.run/docs/usage/canopus/manager)

### 常见问题

| 遇到的问题 | 可以检查什么 |
| --- | --- |
| 下载链接打不开 | 从发布页的「Assets（附件）」下载 `.canopus` 文件。[查看全部发布版本](https://github.com/OldDream/xiaomo-band-11-riding/releases) |
| AstroBox 找不到手环 | 核对小米账号，并确认手机蓝牙、定位和 AstroBox 的「附近设备」权限已开启。 |
| 骑行第一页还是里程 | 确认进入的是「户外骑行」，模块已启用，手环重启后也已从 Canopus 表盘重新激活。 |
| 速度和里程一直是零，或骑行记录没有轨迹 | 确认手环已连上小米运动健康，手机已开启定位和精确位置权限。带上手机到开阔处等定位完成。 |
| 启用后手环界面异常 | 在「设置 → 系统 → 重启」重启手环，暂缓重新激活 Canopus。如果屏幕无法操作，可按小米官方说明，在 5 秒内快速连接和断开充电线 10 次以强制重启。[小米官方重启说明](https://www.mi.com/tw/support/faq/details/KA-732433/) |

## 发布记录

| 版本 | 更新内容 |
| --- | --- |
| 0.1.3 试测版 | 提前到骑行倒计时「1」淡出时显示实时速度。[发布页](https://github.com/OldDream/xiaomo-band-11-riding/releases/tag/v0.1.3) |
| 0.1.2 试测版 | 第一张完整数据页已显示实时速度，进入动画中仍可能短暂显示里程。[发布页](https://github.com/OldDream/xiaomo-band-11-riding/releases/tag/v0.1.2) |
| 0.1.1 试测版 | 首次发布，户外骑行首页显示实时速度，上滑一屏查看里程。[发布页](https://github.com/OldDream/xiaomo-band-11-riding/releases/tag/v0.1.1) |

## 开发者信息

- [模块源码与构建说明](canopus/README.md)
- [固件分析与研究记录](evidence/research.md)
- [0.1.3 首次绘制验证](evidence/ride-start-0.1.3/README.md) · [0.1.2 首帧验证](evidence/ride-start-0.1.2/README.md) · [0.1.1 安装与停用验证](evidence/canopus-readiness/observations.json)

目标设备为 `q66cn`，固件为 `4.100.179`。Mirage 测试使用 Canopus 管理器 `2.1.0`，已覆盖安装、启用、进入骑行、暂停继续及停用恢复。管理器发行清单标注了官方源限制，安卓手机导入本项目的本地包仍待实测。[管理器 2.1.0 发行清单](https://raw.githubusercontent.com/Searchstars/Canopus-Manager-AstroBox-Release/c2274e3712e43c4cec3849ca2f58ea9a63382216/manifest_v2.json)

下图为 Mirage 中启用模块后的页面。模拟时未连接手机，速度和里程显示为 0。

| 骑行主数据页 | 上滑一屏后 |
| :---: | :---: |
| <img src="evidence/canopus-readiness/arm-active-main.png" width="140" alt="计时下方显示实时速度"> | <img src="evidence/canopus-readiness/arm-active-speed.png" width="140" alt="页面顶部显示里程，单位为米"> |
