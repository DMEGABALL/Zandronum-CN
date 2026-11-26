# 第三方组件与许可

本发布包包含或依赖以下第三方组件。完整许可文本位于 `licenses/`。

| 组件 | 用途 | 许可 | 分发形式 |
| --- | --- | --- | --- |
| Zandronum | 引擎、基础资源 | 4-clause BSD（Sleepycat + No Endorsement） | `source/`、`game/zandronum.exe`、`game/*.pk3` |
| OpenSSL 3.5.4 | TLS / 哈希 | Apache License 2.0 | `game/libcrypto-3.dll` |
| zstd | 网络与存档压缩 | BSD 3-Clause（BSD/GPLv2 双许可，此处按 BSD 使用） | `game/zstd.dll` |
| Noto Sans SC | 渲染中文字形图集 | SIL Open Font License 1.1 | `game/zandronum.pk3` 内的位图 |
| FMOD Ex 4.44 | 音频引擎 | Firelight Technologies 专有许可（非商业免费） | `game/fmodex.dll` |
| Freedoom | 开发测试用 IWAD | BSD 3-Clause | 不包含 |

## 说明

- `game/zandronum.pk3` 与 `optional/zandronum-full.pk3` 是上游基础资源与本地化内容
  （翻译、菜单定义、中文字库）的合并包；`optional/cnfont-*.pk3` 和 `optional/cn-lang.pk3`
  是同样内容的独立资源包。上游资源的版权归 Zandronum 及其贡献者所有，本地化部分
  按同样的许可随源码提供。
- 中文字形图集由 Noto Sans SC 渲染成位图，随包附带该字体的版权声明和 OFL 1.1 全文；
  位图只用于本项目的界面显示，不作为字体文件再分发。
- 本发布包**不包含任何游戏 IWAD**（Doom、Heretic、Hexen、Strife 等）。
  请自行准备合法来源的游戏数据。
- 部分源自 Doom / ZDoom 的代码带有各自的版权声明，详见 `source/` 中对应源文件头部。
- FMOD Ex 是 Firelight Technologies 的专有组件，随包分发的是运行时 `fmodex.dll`；
  SDK（头文件/库）不随源码仓库分发，构建时请从 FMOD 官方或上游 CI 依赖获取并遵守其许可。
- 本项目为非官方分支，不使用 Zandronum Development Team 或其贡献者的名义背书。
