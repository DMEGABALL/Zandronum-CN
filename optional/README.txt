Zandronum 简体中文版 —— 可选文件

默认的 game\zandronum.pk3 已经是 720p 合并版（翻译 + 720p 字库），
下面的文件按需使用。

1) zandronum-full.pk3（约 22.5 MB）
   全量合并版（最高 4K）。改名覆盖 game\zandronum.pk3 即可，双击照常运行。

2) cnfont-full.pk3（约 22 MB）
   cnfont-720.pk3（约 6.5 MB）
   cn-lang.pk3（约 52 KB）
   独立资源包，用于配合“未合并”的 zandronum.pk3，或自带菜单的独立游戏。
   把补丁放在游戏文件之后加载：

       zandronum.exe -iwad <IWAD> -file <游戏 pk3> cnfont-full.pk3 cn-lang.pk3

   注意：cn-lang.pk3 提供的是标准菜单的中文定义，加载后会替换同名的标准菜单，
   游戏自定义的特殊菜单项可能不再出现。

3) 关于自带 MENUDEF 的独立游戏
   很多独立游戏（例如 MM8BDM）会在自己的 pk3 里放一份 MENUDEF.txt，里面是
   硬编码的英文菜单；有的还会自带自己的 zandronum.pk3。这些文件在基础包之后
   加载，会覆盖本包的菜单，所以引擎菜单会保持该游戏的英文。

   要看到中文，只能把 cnfont + cn-lang 放在游戏文件之后（见上面的命令）。
   想保留该游戏的自定义菜单同时汉化，需要单独翻译它的 MENUDEF.txt，
   可以针对具体游戏做补丁。

字库说明：
- 720p 版只包含 8/9/16/18/24/27/30/45 号图集，1280×720 下与全量版逐像素一致；
  1080p 以上会退到邻近字号，字缘略糊。
- 全量版包含到 4K 所需的全部字号。
