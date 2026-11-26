# Zandronum CN 工具与构建说明

本目录只放**构建/资源生成脚本**，不含游戏本体。源码在 `..\source\zandronum-3.3-alpha-260925-2352`，
发行版本体在 `..\ZandroDev3.3-260925-2352`（保持原样，不要往里写文件）。

## 1. 环境

| 组件 | 位置/版本 | 说明 |
| --- | --- | --- |
| VS Build Tools 2022 | `D:\VSBuildTools` | MSVC 14.44，Win10 SDK 10.0.26100 |
| CMake | 4.x | 配置时加 `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` |
| Ninja | 随 VS / vcpkg | |
| vcpkg | `D:\vcpkg` | 已 bootstrap，triplet `x86-windows`，只需 `zstd` |
| Python 3 | `D:\python-embed\python.exe` | `protocolspec` 代码生成用（embeddable 版即可） |
| OpenSSL | `D:\openssl-3.5.4\x86` | FireDaemon 预编译包，见下 |
| 字库源 | `C:\Windows\Fonts\NotoSansSC-VF.ttf` | OFL 1.1，可再分发 |
| GDI+ | Windows 自带 | 字库生成器用它把字形栅格化 |

### 依赖获取

```bat
call "D:\VSBuildTools\VC\Auxiliary\Build\vcvars32.bat"
set "PATH=%PATH%;C:\Program Files\Git\usr\bin;C:\Program Files\NASM"
D:\vcpkg\vcpkg.exe install zstd:x86-windows
```

* **OpenSSL 不走 vcpkg**：vcpkg 的 openssl 端口在 Windows 上需要原生 Perl
  （Strawberry，安装包约 300 MB），而 OpenSSL 3.x 还明确拒绝 Cygwin/MSYS 的
  Perl（“doesn't produce Windows like paths”）。改用
  [FireDaemon OpenSSL](https://download.firedaemon.com/FireDaemon-OpenSSL/)
  的预编译包（约 42 MB），解压后 `x86` 目录里有 `include/` 和 `lib/*.lib`。
  `tools/fetch-parallel.ps1` 可以四路并行下载，比单线程快很多。
* 运行时需要把 `x86\bin` 里的 `libcrypto-3.dll`（以及 `libssl-3.dll`）和
  `zstd.dll` 放到 exe 旁边。
* ZDoom 自带的 `zlib` / `libjpeg` / `bzip2` / `gme` 在找不到系统库时会自动用
  内部版本（配置日志里的 “Using internal ...”），不用额外装包。
* SQLite 由 `sqlite/CMakeLists.txt` 在配置阶段从 sqlite.org 下载。国内太慢时，
  可以先把 amalgamation 的 `sqlite3.c/sqlite3.h/sqlite3ext.h` 放进
  `source/.../sqlite/`，CMake 检测到就不再下载（当前用的是 3.44.2）。
* NASM 不在 PATH 里时 CMake 会自动 `NO_ASM`（只影响 tmap 汇编优化），

## 2. 编译

```powershell
powershell -ExecutionPolicy Bypass -File tools\build.ps1              # 客户端，无声
powershell -ExecutionPolicy Bypass -File tools\build.ps1 -ServerOnly  # 服务端
powershell -ExecutionPolicy Bypass -File tools\build.ps1 -Sound       # 需要 FMOD Ex 4.44 SDK
```

产物在 `D:\zandronum-cn-build\zandronum.exe`（以及同目录的 `zandronum.pk3`）。

### 编码相关的两个坑（重要）

1. 上游源码混用 CP-1252 / UTF-8，而**中文 Windows 的默认代码页是 936**。
   MSVC 会把 CP-1252 里的高位字节当成 DBCS 引导字节，例如 `a_bridge.cpp`
   注释里的 `180°` 会吞掉下一行的 `if`。因此根 `CMakeLists.txt` 统一加了
   `/source-charset:windows-1252 /execution-charset:windows-1252`，
   与官方英文 Windows 构建保持一致。
2. `/utf-8` 与 `/source-charset:...` 互斥（D8016）。本项目**新增**的含中文注释
   的文件一律保存为 **UTF-8 with BOM**，MSVC 按 BOM 处理，不额外加 `/utf-8`；
   修改过的上游文件只写英文注释，保持纯 ASCII。

另外上游只在非 Windows 分支里把 `NO_SOUND` 变成宏，Windows 下即使
`-DNO_SOUND=1` 仍会包含 `fmod.hpp`。已在 `src/CMakeLists.txt` 补上。

## 3. 中文字库

### 3.1 生成

```powershell
# 控制台 ConFont（行高 8）：1x 用 8，2x 用 16（InkRatio 0.94 让中文和 2 倍英文等高）
powershell -ExecutionPolicy Bypass -File tools\fontgen\gen-cnfont.ps1 `
    -Sizes 8 -OutDir resources\cnfont
powershell -ExecutionPolicy Bypass -File tools\fontgen\gen-cnfont.ps1 `
    -Sizes 16 -AA -InkRatio 0.94 -OutDir resources\cnfont
# 控制台 3x（行高 8 × 3 = 24）
powershell -ExecutionPolicy Bypass -File tools\fontgen\gen-cnfont.ps1 `
    -Sizes 24 -AA -InkRatio 1.0 -OutDir resources\cnfont
# SmallFont（行高 9）在 2/3/4/6 倍下的图集
powershell -ExecutionPolicy Bypass -File tools\fontgen\gen-cnfont.ps1 `
    -Sizes 18,27,36,54 -AA -InkRatio 1.0 -OutDir resources\cnfont
# BigFont（行高 15/16）在 2/3/4/6 倍下的图集
powershell -ExecutionPolicy Bypass -File tools\fontgen\gen-cnfont.ps1 `
    -Sizes 30,45,60,90,32,48 -AA -InkRatio 0.8 -OutDir resources\cnfont
```

* 字符集：GB2312 全角符号 + 6763 汉字 + `U+FFFD` 替换字形。
* 字号选择规则在 `v_glyphfont.cpp` 的 `ForFont`/`FindAtlas`：图集格子必须正好等于
  `行高 × 绘制倍率`，按 1:1 采样，不做重采样。
  - 控制台用 `cl_cnconscale`（菜单「控制台字号」，0 = 原版 1:1，
    1~4 级 = 8/16/24/32px），不再按分辨率自动取值；
  - 聊天输入提示和左上角通知默认恢复引擎原生缩放（`con_scaletext` +
    `con_virtualwidth/height` 的虚拟屏幕），不再用 `DTA_FontScale` 覆盖；
    `cl_cnchatscale = 1`（菜单「说话/信息缩放」）可切回旧版的整数放大
    （720p 1 倍、1080p 2 倍、1440p 3 倍）；
  - 菜单用独立的 `MenuXfac/MenuYfac`（`cl_cnuiscale`，菜单「菜单缩放」）：
    只在 `M_Drawer` 和 `DMenu::Responder` 里临时替换
    `CleanXfac/CleanYfac`（以及选项菜单用的 `_1` 版本），HUD、控制台、
    消息仍保持引擎比例；
  - 菜单等按当前 `CleanXfac` 选图集。注意 ZDoom 的 `CleanXfac` 相对
    **320×200**：1280×720 为 3，1920×1080 为 4（不是 2）。
    图集尺寸是 `行高 × 倍率`：9→18/27/36/54，15→30/45/60/90（6 倍对应 1440p）。
* 只有 CJK 字形加 1px 黑色描边（`cl_cnfontshadow`，默认**关**，≥9px 才画）。
  引擎自带字体本身已有阴影，再叠加会显得过粗；描边固定 1 屏幕像素，
  不会随 `DTA_Clean` 放大。
* 中英混排时 CJK 会向上抬 ~1/8 em，与拉丁基线（英文底部）对齐。
* 列表菜单保持引擎默认的 `Font "BigFont", "Untranslated"`，颜色由游戏自己的
  `menufontcolor_*` 决定，不硬编码颜色。
* `-InkRatio`（菜单图集 0.8）：字形只占格子的 80%，配合
  `OptionMenuSettings { Linespacing 15 }` 留出行间空隙。
* 统一用 `-AA`：在这类尺寸下不开抗锯齿的笔画边缘会形成明显断口。
* 只有图集格子正好等于屏幕像素时才开点采样（`gl_info.bNoFilter`）。
* 每个字号一张或多张 1024×1024 覆盖度图集。

### 3.2 改头文件后必须清 obj

源码在非 ASCII 路径下（`F:\项目\...`），ninja 的依赖扫描抓不到部分头文件
变化（例如 `src/menu/optionmenuitems.h`）。改了头文件却没看到效果时：

```powershell
Remove-Item D:\zandronum-cn-build\src\CMakeFiles\zdoom.dir\menu\*.obj -Force
```

或者删掉整个 obj 目录做一次干净构建。

### 3.3 打包

```powershell
# 全量（720p–4K，约 22 MB）
powershell -ExecutionPolicy Bypass -File tools\fontgen\make-cnfont-pk3.ps1

# 720p 专用（约 6.5 MB，只含 720p 会用到/可覆盖到的字号）
powershell -ExecutionPolicy Bypass -File tools\fontgen\make-cnfont-pk3.ps1 `
    -Sizes 8,9,16,18,24,27,30,45 -OutFile resources\cnfont-720.pk3
```

720p（`CleanXfac=3`）实际用到：控制台 `8`（`cl_cnconscale` 可到 `16`/`24`）、
SmallFont `9`/`18`/`27`、BigFont `30`/`45`；其余字号是给 1080p 以上用的。
所以在 720p 下两个 pk3 的截图逐像素相同，而 1080p 用 720p 包会退到邻近字号
（能看到轻微发虚）。同一目录不要同时加载两个包。

**CNF 文件必须在 pk3 根目录**，引擎按全局 lump 查找；放进子目录就变成不可访问的 lump。

发布时建议把翻译和字库合并进基础包 `zandronum.pk3`（见 3.5），这样双击 exe 就是中文，
并且游戏/PWAD 自带的 `menudef` 仍然后加载、优先生效。

### 3.4 资源格式（自有二进制）

索引 `CNF<cell>IDX`，小端：

```
char[4] "CNF1"
u16 version = 1
u16 cell         单字方格边长
u16 pageW, pageH
u16 pageCount
u16 reserved
u32 glyphCount
glyphCount * 12 字节记录（按码点升序）：
  u32 codepoint
  u16 page, u16 x, u16 y
  u16 reserved
```

图集页 `CNF<cell>P<n>`：`pageW * pageH` 字节，行优先，`0` = 透明，`1..255` = 覆盖率。
不用 PNG 是因为引擎导入 PNG 会走基色板最近色匹配，灰度会被压扁。

### 3.5 合并进 zandronum.pk3（发布用）

`cn-lang.pk3` 用 `-file` 加载时会整份替换 `menudef`，把游戏自带的菜单定义和配色一起盖掉。
正式发布把翻译和字库直接合并进基础包：

```powershell
# 720p 主包（默认发布形态）
powershell -ExecutionPolicy Bypass -File tools\release\make-merged-pk3.ps1 `
    -BasePk3 <构建目录>\zandronum.pk3 -Sizes 8,9,16,18,24,27,30,45 `
    -OutFile release\game\zandronum.pk3

# 全量可选包（最高 4K）
powershell -ExecutionPolicy Bypass -File tools\release\make-merged-pk3.ps1 `
    -BasePk3 <构建目录>\zandronum.pk3 -OutFile release\optional\zandronum-full.pk3
```

脚本会把 `language.enu` / `menudef.*` 替换进基础包，再追加 `CNF*` 图集。
合并后不再需要 `cnfont.pk3` / `cn-lang.pk3`，也不需要启动参数。

## 4. 运行时行为

* `FFont::GetChar` / `GetCharWidth` 在 `code >= 0x100` 时走 `FGlyphSet` 回退；
  字形像素映射到 `1..ActiveColors-1`，文字颜色、`CR_UNTRANSLATED`、控制台配色
  全部沿用原逻辑。OpenGL 与软件渲染都已验证。
* 字号选择：`GetGlyphSet(scale)` 按 `行高 × 倍率` 精确匹配图集；缺失时向上再向下
  找最接近的一份（只应发生在没有打包对应字号的情况下）。
* `src/v_text.cpp`、`src/c_console.cpp` 的排版/折行按 UTF-8 码点迭代。
* 非 UTF-8 文本（老 mod 的 CP-1252）退化为单字节 Latin-1，渲染效果不变。

### 中文输入

* `win32/i_input.cpp` 的 `WM_CHAR`：窗口是 ANSI 的，中文 Windows 下 DBCS 字符
  分两次到达。代码把引导字节/尾字节拼回，用 `MultiByteToWideChar(CP_ACP)` +
  `WideCharToMultiByte(CP_UTF8)` 转成 UTF-8，再逐字节投递 `EV_GUI_Char`。
  输入法（IME）提交的字符同样走这条路径。
* 控制台、聊天、菜单文本框的退格/删除/左右移动都按码点处理；控制台光标位置
  用可见前缀的真实像素宽度计算。
* 玩家名允许非 ASCII，截断到 `MAXPLAYERNAME`/`MAXPLAYERNAMEBUFFER` 时不会劈开
  多字节序列；长度上限仍是 32/96 字节，**不改网络协议**。
* 剪贴板优先用 `CF_UNICODETEXT`，并保留一份 `CF_TEXT` 给老程序。

## 5. 测试

```powershell
powershell -ExecutionPolicy Bypass -File tools\tests\run-utf8-test.ps1
```

独立编译 `utf8_util` 并跑 43 项边界检查（严格解码、非法序列回退、安全截断、
按码点回退等），不依赖引擎。

### 游戏内截图验证

Zandronum 的键盘走 DirectInput / Raw Input，`SendKeys` / `PostMessage` 都不会
触发游戏内按键，所以测试脚本用**外部窗口截图**：

```powershell
# 打开选项菜单（核对 MENUDEF 中文），GL / 软件渲染各跑一次
powershell -ExecutionPolicy Bypass -File tools\tests\shot-menu.ps1 -Ini z-gl.ini -Out menu-gl.png
powershell -ExecutionPolicy Bypass -File tools\tests\shot-menu.ps1 -Ini z-sw.ini -Out menu-sw.png

# 启动过程全屏控制台连拍
powershell -ExecutionPolicy Bypass -File tools\tests\capture-window.ps1 -Tag cap
```

测试目录示例：`D:\zandronum-cn-test`，里面放 `zandronum.exe`、`zandronum.pk3`、
`zstd.dll`、`libcrypto-3.dll`、`libssl-3.dll`、`freedoom2.wad`（或任意 IWAD）、
`cnfont.pk3`、`cn-lang.pk3`，以及 `z-gl.ini`/`z-sw.ini`（用 `-config` 指定，
避免污染用户配置）。

注意：**启动阶段的全屏控制台是 Win32 进度窗口**，不经过游戏字体渲染，
截图时不要拿它判断中文效果；要看真正的游戏渲染，请用菜单/游戏内画面。

## 6. 现状与待办

已完成：

* `menudef.txt` / `menudef.za` / `menudef.z` 全量翻译（主菜单改为 TextItem）。
* `language.enu` 全量翻译（1248/1343 键；音乐 lump 名等保留英文）。
* 服务器浏览器、玩家设置、手柄配置、调色板、机器人设置、提示框的硬编码
  文本全部改走 `GStrings`。
* 中文字体：每个绘制倍率一份 1:1 图集（720p–4K）；控制台字号为 1~4 级可选，
  菜单缩放独立，聊天/通知沿用引擎缩放；合成描边由 `cl_cnfontshadow` 控制，默认关。
* 中文输入、按码点编辑、Unicode 剪贴板、玩家名 UTF-8 安全截断。

待办：

* 菜单标题贴图（M_EPISOD / M_SKILL / M_LOADG / M_SAVEG、PLAYER 横幅）
  仍是英文图，可改成 StaticText 或另做中文图。
* 服务器控制台（Win32 对话框）与部分 `I_Error` 文本未翻译。
* 中文输入只能人工验证：Zandronum 键盘走 DirectInput，自动化工具无法注入按键。
* 4K/超宽屏的极端倍率（行高 × 倍率 > 90）仍会退到最大图集，可按需补字号。
* 发布版已用 `tools\release\make-merged-pk3.ps1` 把翻译和字库合并进 `zandronum.pk3`
  （见 3.5）；`cnfont.pk3` / `cn-lang.pk3` 只用于开发测试。
