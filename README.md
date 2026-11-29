# Zandronum 简体中文版（非官方）

> [!IMPORTANT]
> **AI 生成声明**  
> 本项目的**全部译文均由 AI（大语言模型）生成**，人工仅负责制定术语表、提供上下文、校验格式与少量修正。  
> 译文可能存在不准确、生硬或词不达意之处，欢迎通过 Issue / PR 指正。

基于 **Zandronum 3.3-alpha-260925-2352**（上游 hg `0bf8926534b3`）的简体中文本地化分支，
目标是让 Doom 系游戏（Doom / Doom II / Freedoom / Heretic / Hexen / Strife / Chex 等）的
界面、菜单、提示和联机文本都能正常显示中文。

> ⚠️ 这是**非官方**分支，与 Zandronum Development Team 无关，请勿以他们的名义宣传。
> 引擎版权与授权条款见 [LICENSE.txt](LICENSE.txt)。
>
> 本分支的完整版本串为 `3.3-alpha-cn-r260925-2352`，联机握手标识为 `3.3-alpha-cn`。
> 它和官方 `3.3-alpha` 是两套独立的联机版本：服务端和客户端都需要使用本分支版本。

## 快速开始

1. 准备一个合法来源的 IWAD，例如 `doom2.wad`、`freedoom2.wad`。**本仓库不附带游戏数据。**
2. 把 IWAD 放进 `game/`（或任意目录）。
3. 运行：

   ```bat
   game\zandronum.exe -iwad doom2.wad
   ```

   也可以直接双击 `game\zandronum.exe`，让引擎自己找 IWAD。

汉化内容和 **720p 字库**已经合并进 `game\zandronum.pk3`，不需要额外加 `-file`。

系统要求：Windows 10/11 32 位，支持 OpenGL 2.0 以上的显卡。
首次运行时 Windows 防火墙可能询问是否允许 Zandronum 访问网络（联机需要），按需选择。

## 目录结构

| 路径 | 内容 |
| --- | --- |
| `game/` | 可直接运行的本体（720p 合并版，双击即中文） |
| `source/` | 完整引擎源码，已包含本分支全部改动 |
| `localization/` | 翻译源文件、字库生成脚本、合并脚本 |
| `patches/` | 相对上游的补丁（`git diff` 格式） |
| `licenses/` | 第三方许可全文 |
| `optional/` | 4K 全量版、独立字库/翻译补丁（见下） |

## 汉化内容

- 菜单、选项、提示、联机消息全量翻译（`language.enu` 约 1248 条 + `menudef.*`）。
- GB2312 全量字库：6763 个汉字 + 全角符号，每个绘制倍率一份 1:1 图集。
- 中文输入法（IME）输入；控制台/聊天按字符退格、光标移动；Unicode 剪贴板。
- 玩家名支持中文，长度上限仍遵循 31/32 字节的网络协议。
- 游戏内计分板（列名、排名、剩余怪物/秘密、冠军、旁观提示等）已汉化。
- 专用服务器控制台（`-host` 的 Win32 界面）菜单、服务器设置、DMFlags、封禁、统计、地图轮换等界面已汉化，并支持显示中文玩家名。
- 可调菜单缩放、控制台字号（默认或 1~4 级）、中文描边；聊天和通知默认沿用引擎缩放，也可选整数放大。

### 字库版本与可选补丁

默认的 `game\zandronum.pk3` 是 **720p 合并版**（约 7.4 MB）：翻译和 720p 用到的字号
（8/9/16/18/24/27/30/45）都在里面，双击即中文。1280×720 下与全量包**逐像素一致**；
1080p 以上会退到邻近字号，字缘略糊。

`optional\` 里的文件按需使用：

| 文件 | 内容 | 用法 |
| --- | --- | --- |
| `zandronum-full.pk3` | 全量合并版（最高 4K，约 22.5 MB） | 改名覆盖 `game\zandronum.pk3`，同样双击即用 |
| `cnfont-full.pk3` | 独立全量字库（约 22 MB） | 配合**未合并**的 `zandronum.pk3` 或自带菜单的独立游戏使用，用 `-file` 加载 |
| `cnfont-720.pk3` | 独立 720p 字库（约 6.5 MB） | 同上 |
| `cn-lang.pk3` | 独立翻译包（约 52 KB） | 同上 |

```bat
rem 用官方 zandronum.pk3 + 本项目 exe 时的加载方式
zandronum.exe -iwad doom2.wad -file cnfont-full.pk3 cn-lang.pk3
```

注意：`cn-lang.pk3` 会整份替换 `menudef`，游戏自带的菜单/配色可能被覆盖；
使用本包自带的 `game\zandronum.pk3` 时不需要加载它。

**独立游戏 / TC（自带菜单的游戏）**

有些游戏会在自己的 pk3 里带 `MENUDEF.txt`（例如 MM8BDM 的 `MM8BDM-v6a.pk3`），
或者直接带一份自己的 `zandronum.pk3`。这些文件在基础包之后加载，会覆盖本包的菜单定义，
所以引擎菜单会保持该游戏自带的英文。需要中文时，同样用 `-file` 把补丁加载到该游戏之后：

```bat
rem 以 MM8BDM v6a 为例（具体 IWAD/pk3 参数按该游戏的启动方式）
zandronum.exe -iwad freedoom2.wad -file megagame.wad MM8BDM-v6a.pk3 cnfont-full.pk3 cn-lang.pk3
```

注意：`cn-lang.pk3` 提供的是标准菜单的中文定义，加载后只会替换同名的标准菜单；
该游戏额外添加的特殊菜单项可能不再出现在主菜单里。如果要在保留自定义菜单的同时汉化，
需要单独翻译该游戏的 `MENUDEF.txt`（可以按游戏单独做补丁）。

### 常用控制台变量

| 变量 | 说明 |
| --- | --- |
| `cl_cnuiscale 0..6` | 菜单缩放：`0` 自动（引擎原样），`1..6` 限制菜单最大倍率（菜单标签 2~7 倍）；只影响菜单，不影响 HUD/控制台/消息 |
| `cl_cnconscale 0..4` | 控制台字号：`0` 默认（原版 1:1），`1..4` 对应 8/16/24/32px |
| `cl_cnchatscale 0/1` | 说话/信息缩放：`0` 原版（引擎缩放），`1` 整数放大（720p 1x、1080p 2x…） |
| `cl_cnfontshadow 0/1` | 中文合成描边，默认关闭 |

聊天输入提示和左上角通知默认使用引擎原生的缩放逻辑，可在“选项 → 消息 → 文字缩放”
里调整（`con_scaletext`、`con_virtualwidth/height`）。如果更喜欢旧版的大字，把
“说话/信息缩放”设为开即可。

## 构建

工具链：Visual Studio 2022（MSVC x86）、CMake、Ninja、vcpkg。

本发布版的实际配置：

- 音频使用 FMOD Ex 4.44（随包提供 `fmodex.dll`）
- zstd 来自 vcpkg；OpenSSL 3.5.4 x86 动态库（随包提供 `zstd.dll`、`libcrypto-3.dll`）
- 编译选项与上游一致，`/source-charset:windows-1252`（中文字符串不直接写进 C++ 源码）

构建时需要 FMOD Ex 4.44 SDK：按上游 `.github/workflows/ci-windows.yml` 准备依赖，
配置 `FMOD_INCLUDE_DIR` / `FMOD_LIBRARY`；SDK 本身不随源码仓库分发。

### 重新生成汉化资源

```powershell
# 1) 翻译包（开发/测试用的独立 pk3，正式发布时会被合并）
powershell -ExecutionPolicy Bypass -File localization\tools\lang\make-lang-pk3.ps1

# 2) 字库图集（各字号的 -AA / -InkRatio 不同，完整命令见 localization\tools\README.md）
powershell -ExecutionPolicy Bypass -File localization\tools\fontgen\gen-cnfont.ps1 `
    -Sizes 8 -OutDir localization\resources\cnfont

# 3) 合并进 zandronum.pk3：720p 主包 + 全量可选包
powershell -ExecutionPolicy Bypass -File localization\tools\release\make-merged-pk3.ps1 `
    -BasePk3 <构建目录>\zandronum.pk3 -Sizes 8,9,16,18,24,27,30,45 `
    -OutFile game\zandronum.pk3
powershell -ExecutionPolicy Bypass -File localization\tools\release\make-merged-pk3.ps1 `
    -BasePk3 <构建目录>\zandronum.pk3 -OutFile optional\zandronum-full.pk3
```

字库脚本默认使用本机的 `C:\Windows\Fonts\NotoSansSC-VF.ttf`，没有安装 Noto Sans SC 时
需要先安装或改用 `-FontPath` 指向字体文件。

## 已知限制

- 联机版本与官方隔离：需要服务端和客户端都是本分支的 `3.3-alpha-cn` 版本。
- 默认是 720p 合并版，1080p 以上字缘会略糊；需要全清晰度请换成 `optional\zandronum-full.pk3`。
- 自带 `MENUDEF.txt` 的独立游戏（如 MM8BDM）会覆盖基础包的菜单，需要额外用 `-file` 加载汉化补丁（见上）。
- 仅提供 Windows x86 二进制。
- 启动阶段的全屏控制台、Win32 服务器控制台、部分 `I_Error` 文本仍是英文。
- 菜单标题贴图（`M_EPISOD` / `M_SKILL` / `M_LOADG` 等）仍是英文图片。
- Doom 调色板下红色文字的抗锯齿档位较少，这是原版同样存在的现象。
- 未在全部游戏和大量 PWAD 上逐一测试。

## 许可与来源

- **引擎与基础资源**：Zandronum，4-clause BSD（Sleepycat + No Endorsement），见 `LICENSE.txt`。
  完整源码随本仓库 `source/` 提供，满足“必须附带完整源码获取方式”的要求。
- **OpenSSL 3.5.4**：Apache License 2.0，见 `licenses/OpenSSL.txt`。
- **zstd**：BSD 3-Clause，见 `licenses/zstd.txt`。
- **FMOD Ex 4.44**：音频引擎，Firelight Technologies 专有许可（非商业项目免费），
  运行时为 `game/fmodex.dll`，许可全文见 `licenses/FMOD.txt`。
- **Noto Sans SC**：用于渲染中文位图图集，SIL OFL 1.1，见 `licenses/OFL-NotoSansSC.txt`。
- 部分源自 Doom / ZDoom 的代码另受其原始许可约束，详见各源文件头部声明。
- 不使用 Zandronum 开发团队的名义背书。

上游项目：[zandronum.com](https://zandronum.com/) ·
[github.com/Zandronum/zandronum](https://github.com/Zandronum/zandronum)

## 致谢

感谢 Zandronum / Skulltag / ZDoom / GZDoom 的开发者与贡献者，id Software 与 Doom 引擎
开源代码，Noto Sans SC 与 Fusion Pixel Font 项目，以及 Freedoom（测试用 IWAD，未随包分发）。
