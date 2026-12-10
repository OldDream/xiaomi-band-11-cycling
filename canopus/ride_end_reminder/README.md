# 户外骑行结束提醒

[0.1.0 正式版安装包](https://github.com/OldDream/xiaomi-band-11-cycling/releases/download/ride-end-prompt-v0.1.0/ride_end_prompt-0.1.0.canopus) 适用于小米手环 11 国行标准版 `q66cn`、固件 `4.100.179`、简体中文，已在实体手环上确认可用。模块在 Canopus 管理器里显示为 `ride_end_prompt`，可与实时速度模块 `ride_card_swap` 同时启用，也可单独停用。

它调整户外骑行中的「结束运动 / 暂停 / 忽略」这一版提醒。隐藏自行车图标和重复标题，保留两行问句。按钮为 212 × 122 像素的全宽直角，间距 8 像素，原文和点击处理由固件提供。

![Mirage 中应用新布局的骑行提醒](../../evidence/ride-end-reminder.png)

## 安装与停用

在 Canopus 管理器里选择 `ride_end_prompt`。连接、导入、激活及停用步骤见项目首页。[安装与使用](../../README.md#安装与使用) · [停用与恢复](../../README.md#停用与恢复)

## Mirage 验证

- 使用 `4.100.179` 原厂固件和 Canopus 管理器 2.1.0 安装 ARM 包，确认两个模块都处于激活状态。
- 模拟开始户外骑行，在 UI 线程调用原厂提醒入口，验证图标和标题隐藏、原文保留、颜色和三个原生按钮的尺寸。以原厂按钮左边界外的横坐标 16 分别点按三行，确认命中各自的原厂回调。
- 「忽略」关闭提醒并返回正在记录的骑行页，实时速度模块仍生效。「暂停」进入可继续的状态。「结束运动」保留本次短距离骑行的原厂确认，确认后退出骑行。
- 带自动结束倒计时的提醒，以及将同一提醒传入其他运动模式时，实测仍使用原厂的 148 × 72 像素按钮。
- 单独停用提醒模块并重启后，提醒截图逐像素恢复为原厂画面，实时速度模块继续加载。

Mirage 测试通过原厂入口触发提醒。之后补做了真机试测，确认新版提醒可用。

## 构建

使用 Canopus CLI 0.2.1 和固定 SDK 提交 `252548fe0f79a9ef119db59c890aa61d4b2aac13`，在独立构建目录运行以下命令。源码和清单位于本目录。

```sh
canopus build --target xiaomi-band-11-4.100.179
canopus package
canopus package verify dist/ride_end_prompt-0.1.0.canopus
```

安装包 SHA-256 为 `b8e3e0830eba74d302bbef605ea724f11ea3ce1fa76b350bcb9c0c82f6724fe2`。
