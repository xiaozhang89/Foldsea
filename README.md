# 折海 · FOLDSEA

**跑到断桥尽头，把竖在云里的那段路翻到脚下。**

[**下载 Windows 版 · 153 MiB**](https://github.com/xiaozhang89/Foldsea/releases/download/v1.2.1/Foldsea-Win64.zip)　·　[实机预告 · 38 秒](https://github.com/xiaozhang89/Foldsea/releases/download/v1.2.1/Foldsea-Preview.mp4)　·　[版本与校验值](https://github.com/xiaozhang89/Foldsea/releases/tag/v1.2.1)　·　[按键说明](Dev/Manual.txt)

![实机演示。纸狐翻转云桥、踏鲲起飞、并肩展翼、反弹龙火](Docs/Foldsea.webp)

你是一只披着红围巾的纸狐。跳进金环后向下俯冲，海上会开出一朵能踩住的纸莲。路在前方竖起时，翻转九十度继续跑。第一次飞上云端，记得抬头找那三道环。

*Foldsea is a paper-craft parkour game built with Unreal Engine 5.9. Flip gravity, ride the sky, and turn a dragon’s fire into a phoenix. Six modes, including local co-op on one keyboard. Windows x64, offline play, Chinese interface.*

## 第一次玩

下载 [Foldsea-Win64.zip](https://github.com/xiaozhang89/Foldsea/releases/download/v1.2.1/Foldsea-Win64.zip)，完整解压，双击 **Foldrunner.exe**。游玩无需安装虚幻编辑器。GitHub 的 **Code → Download ZIP** 提供源工程。

使用主键区的 **1** 选择「归潮之旅」，按**空格**启程。游戏会自动向前跑。如果你想先看看全程，主菜单按 **V** 可以观摩当前航线。

| 眼前的路 | 按键 | 小窍门 |
|---|---|---|
| 红栏、断桥 | 空格 | 长按会滑翔。跳进金环后按 S 能点水生花。 |
| 蓝门 | S | 在地面滑铲，在空中俯冲。 |
| 青色晶墙 | Shift | 冲碎晶墙，还能吸引附近的金鸟。 |
| 黑色封印 | A 或 D | 沿金鸟换道。跨两格可连按或长按。 |
| 道路竖在左侧或右侧 | Q 或 E | 按 W 自动选主路。两个方向都能去时，走金边支路可得双倍动作和收集分。 |
| 能量满，左下方亮起 | F | 踏鲲起飞。用 A、D 穿过三道空环，落地还留两成能量。 |

看到「准备」时先认按键。等白色菱形进入彩条、按键变亮再动手。归潮默认会在难点放慢速度，失误后自动回溯。任何时候都可以按 **Esc** 暂停，在暂停页按 **M** 返回主菜单。

[完整游玩说明](Dev/Manual.txt) 包含手柄键位、六套装束的解锁条件和存档路径。

![归潮之旅的纸狐，实机画面](Docs/Voyage.png)

## 六条航线

| 选择 | 航线 | 目标 |
|---|---|---|
| 1 | 归潮之旅 | 跑过十二段山海，找到四条金边支路。 |
| 2 | 风暴竞速 | 约 4.05 公里的高速路线，只能回溯一次。 |
| 3 | 无尽长卷 | 新开局生成新路，按 R 可从头重试原路线。 |
| 4 | 今日一卷 | 由本地日期决定关卡，每天有独立的当日最佳成绩。 |
| 5 | 逐龙解印 | 跑到终点前反弹八颗火珠，解开缠住龙的封印。 |
| 6 | 比翼双行 | 一个人双手操作，或两人共用同一张键盘，跟着音乐踏过 48 组机关。 |

### 逐龙解印

![逐龙解印，金凤破印](Docs/Dragon.png)

听到龙吟后，等 **F** 亮起再反弹。迎面而来的火珠会折成金凤飞回去。整卷至多有十二次机会，漏珠会断连。每三次完美反弹能补一次回溯。第八道锁脱落时，F 就能再次召唤坐骑。解印后还要跑到终点，才会解锁「烛龙」。

### 比翼双行

![比翼双行，两只纸狐之间的金线展开双翼](Docs/Duet.png)

左边用 **W** 跳、**S** 滑。右边用 **↑** 跳、**↓** 滑。也可以共用一只手柄，左边用十字键上下，右边用 Y、A。红栏要跳，蓝门要滑。两人先轮流练习，随后会遇到一人跳、另一人滑的组合。一起跃过断桥，两只纸狐间的金线就会变成一对翅膀。

两边共享五颗心，同一拍最多失去一颗。动作都对，按键时差在约 0.13 秒以内，会算作合拍。连续三次合拍补一颗心。

## 进度与显示

- **C** 试穿装束，**J** 打开海印册，**O** 调整音乐、动作音量、提示、慢速引导、镜头、影子与细节。**F11** 在窗口和无边框全屏之间切换。
- 归潮、风暴、今日和逐龙会保存最快通关的影子。观摩不会增加收集或覆盖纪录。所有游玩数据都在本机。
- 请把游戏放在可写目录。迁移进度时，先退出游戏，复制玩家包内的 `Foldrunner\Saved\Foldsea` 文件夹。记录文件为 `tidebook.sav`，备份为 `tidebook.bak`。
- 若提示缺少 Visual C++ 运行组件，玩家包内附有 `Engine\Extras\Redist\en-us\vc_redist.x64.exe`。

## 完整实机录像

以下三场由游戏内观摩模式自动跑完。录像保留操作提示和游戏原声，支持 MP4 章节的播放器可直接跳转到各个动作。

| 下载录像 · 1080p / 60 fps | 值得一看的瞬间 |
|---|---|
| [归潮之旅](https://github.com/xiaozhang89/Foldsea/releases/download/v1.2.1/Foldsea-Run.mp4) | 00:05 点水生花 · 00:12 第一次翻面 · 00:20 断桥接起飞 |
| [逐龙解印](https://github.com/xiaozhang89/Foldsea/releases/download/v1.2.1/Foldsea-Dragon.mp4) | 00:05 第一次反弹 · 00:49 连破两道龙锁 |
| [比翼双行](https://github.com/xiaozhang89/Foldsea/releases/download/v1.2.1/Foldsea-Duet.mp4) | 00:11 两次齐跳 · 00:16 一跳一滑 · 01:12 最后六拍 |

## 打开源工程

Windows x64，虚幻引擎 5.9，PowerShell 7。开发机使用 MSVC 14.50.35741、Windows SDK 10.0.26100.0 和 .NET Framework SDK 4.8。源码包包含游戏所需的关卡、材质、图集、音频和 C++，引擎和编译器需另行安装。玩家包可以独立运行。

使用 PowerShell 7 克隆工程并构建。示例使用引擎的默认安装位置，若安装在其他目录，请调整 FOLD_ENGINE。工程缓存和编译日志保存在 Dev 下。

~~~powershell
git clone https://github.com/xiaozhang89/Foldsea.git
Set-Location -LiteralPath .\Foldsea
$env:FOLD_ENGINE = Join-Path $env:ProgramFiles 'Epic Games\UE_5.9'
.\Dev\OpenEditor.ps1 -Build
~~~

启动地图 **Sea** 是空场景。点击编辑器中的 **Play** 后，`AFoldPlayer` 才会创建纸狐、轨道与天空。直接双击 `Foldrunner.uproject` 时，如果其他机器无法识别工程关联，选择本机安装的 UE 5.9 即可。

### 编译和打包

```powershell
.\Dev\MakeGame.ps1 -Jobs 2 -Folder 'Dev\Distribution'
python .\Dev\Deliver.py player --stage Dev/Distribution/Windows --extract
```

第一步生成 `Dev\Distribution\Windows\Foldrunner.exe`。第二步只用 Python 标准库，将干净的游戏目录打成 `Release\Foldsea-Win64.zip`，校验每项并解压比对。再次校验时用 `--test-subdir` 指向一个新的 Dev 子目录。请使用未运行过的打包目录，避免将存档带入压缩包。

### 项目结构

| 位置 | 内容 |
|---|---|
| `Source/Foldrunner/FoldCourse.cpp`、`FoldRun.cpp` | 路线生成、四面重力、跳跃滑翔、碰撞判定、分数、飞行与回溯 |
| `FoldDuet.cpp`、`FoldDuetHUD.cpp` | 双人的节拍表、独立轨迹、按键缓存、合拍及左右提示 |
| `FoldGame.cpp`、`FoldPlay.cpp` | UE 入口、菜单与手柄输入、存档迁移、影子和 120 Hz 模拟 |
| `FoldScene.cpp`、`FoldMesh.h`、`FoldRoad.cpp` | 运行时场景、三角面、赛道与机关 |
| `FoldHero.cpp`、`FoldRay.cpp`、`FoldDragon.cpp`、`FoldPearl.cpp` | 角色、坐骑、龙、火珠与金凤 |
| `FoldVista.cpp`、`FoldIsles.cpp`、`FoldCranes.cpp`、`FoldThread.cpp` | 山海景观、仙鹤、系绳和双翼 |
| `FoldMenu.cpp`、`FoldHUD.cpp`、`FoldPrint.h` | 菜单、动作提示和中文图集绘制 |
| `FoldAudio.cpp`、`Content/Folio/Audio` | 48 kHz 立体声混音、四首曲目和 30 种动作音效 |
| `FoldProof.cpp`、`Dev/Tests` | 打包版的自动验证、录制入口、独立逻辑与输入测试 |

### 自动验证

独立 C++ 测试可以从已配置 `cl.exe` 的 x64 开发者 PowerShell 运行。无需启动编辑器。

```powershell
.\Dev\Test.ps1 -Mechanics
.\Dev\Test.ps1 -Cases 2200
.\Dev\Tests\Feel.ps1 -Cases 112
.\Dev\Tests\Package.ps1 -Benchmark
```

最后一条自动解压玩家包，在独立副本中验证按键事件、存档、成就、回放、资源和 3D 画面。可选的 `-Benchmark` 会逐个测试六种模式的帧率。测试图像和临时存档保存在该副本的 `Foldrunner\Dev\Shots` 中。各测试的范围、测量方法和结果见[验证记录](Docs/QA.md)。

### 可选的资源再生成和录制

资源已随工程提供。只有在修改相关内容时才需要以下工具。

- 增加中文标签后运行 `python Dev\Typeset.py`，需要 Pillow 和 fonttools。也可给打包命令加 `-UpdateLabels`。
- `Dev\MakeArt.ps1` 使用编辑器 Python 重新建立顶点色材质。`Dev\Hero\MakeIcon.cjs` 可用 Node.js 生成纸狐徽标，交付图标在 `Build\Windows\Application.ico`。
- `Dev\Mix.py` 使用 NumPy 和 soundfile 从立体声母带制作曲目。`Dev\Sfx.py` 生成动作音效，`Dev\BeatCheck.py` 用于检查节拍。两者用到 NumPy 和 SciPy。
- `Dev\Capture.ps1` 使用打包版的实际 3D 视口和游戏混音录制，需可执行的 FFmpeg、ffprobe 及 Python 的 NumPy、lz4。每次录制前保留约 18 GiB 工作空间。`-CleanFrames` 在整段解码验证和选帧成功后清除该次临时帧。
- 在三条完整录像均已生成后，运行 `python Dev\Trailer.py` 重新剪辑预告。完整录像保留原始游戏混音，预告使用同一游戏的配乐和对应镜头的音效。

```powershell
foreach ($name in 'Run','Dragon','Duet') {
    .\Dev\Capture.ps1 -Name $name -Stage 'Dev\Distribution\Windows' -CleanFrames
}
python .\Dev\Trailer.py
python .\Dev\Deliver.py source
```

## 制作与许可

纸雕网格、景物、动作、界面、路线和玩法均为本项目制作。音乐由 OpenAI Sound 为本作生成，四首器乐曲为《Drift》《Flight》《Unbound》《Together》。动作音效通过程序合成。引擎为 Epic Games 的 Unreal Engine 5.9。

使用 [Ma Shan Zheng](https://github.com/google/fonts/tree/main/ofl/mashanzheng)、[Noto Sans SC](https://github.com/google/fonts/tree/main/ofl/notosanssc) 和 [Barlow Condensed](https://github.com/google/fonts/tree/main/ofl/barlowcondensed)。相应的 SIL Open Font License 文本保存在 `Content/Folio/Fonts` 及玩家包的 `Licenses` 下。随引擎分发的组件说明见玩家包内的 `NOTICES.txt`。
