# 构建与复测

## 在 Windows 上构建

需要 64 位 Windows、可编译 C++ 项目的 UE 5.9 安装、与其兼容的 MSVC 和 Windows SDK、Python 3.11 以上、Node.js 22.12 以上及 npm。Blender 只用于导出可编辑模型，测试版本为 5.3。构建入口为根目录的 `build.py`。

1. 在已解压的仓库根目录打开 PowerShell。运行 `python -m pip install -r requirements.txt`。
2. 检查 `UE_ROOT` 是否指向含有 Engine 子目录的 UE 5.9 安装根目录。若未设置，构建工具会尝试读取 Windows 上的引擎注册信息。单独运行镜头和性能脚本时请设置该变量。
3. 运行 `python build.py package`。初次构建会使用固定的 npm 锁文件获取 Three.js。命令会生成招牌字形、近景和远景数据，编译编辑器模块，导入贴图并生成 Windows 发布版。首次编译着色器需要一定时间。构建完成后，从 `delivery` 启动。
4. 开发测试可改为 `python build.py package --development`。只开发编辑器模块时，运行 `python build.py prepare` 后再打开项目。
5. 需要 Blender 文件和 GLB 时，设置 `BLENDER` 为 Blender 程序的完整路径，运行 `python build.py blend`。输出在 `delivery`。

### 常用目标

| 命令 | 结果 |
| --- | --- |
| `python build.py model` | 生成主模型和远景树木的二进制数据并打印 SHA-256 |
| `python build.py editor` | 编译 CampusEditor 模块 |
| `python build.py textures` | 使用 9 张源贴图创建 UE 纹理资产并检查材质引用 |
| `python build.py prepare` | 依次生成模型、编译模块、导入贴图 |
| `python build.py package` | 运行完整构建流程并生成 Windows 游戏 |
| `python build.py blend` | 通过相同的模型源文件生成 Blender 和 GLB 文件 |

招牌会优先使用系统中文楷体。缺少对应字体时会尝试微软雅黑、宋体，也可通过 `CAMPUS_FONT` 指定支持中文的 TrueType 字体。不同字体将改变招牌轮廓和模型散列。界面图集已经生成。只在需要修改界面时才需要 Pillow、NumPy 和对应 Windows 字体。生成工具是 `src/panel.py`、`src/skin.py` 和 `src/splash.py`。材质和运行所需声音已包含在源码包内。

## 实时测试

游戏提供独立的实时测试路线。它关闭同步，不加载玩家的快捷启动选项或保存个人设置，先进行预热和全景观察，再开始自动循环，停止后继续记录两段落稳过程。命令示例使用已经构建好的 Windows 发布版。

```powershell
python UE/Scripts/bench.py --ship --name balanced --grade 3 --width 1600 --seconds 35 --cap 60 --adaptive
python UE/Scripts/bench.py --ship --name priority --grade 5 --width 2560 --seconds 50 --cap 60 --extra FavorGPU
python UE/Scripts/bench.py --ship --name comparison --grade 5 --width 2560 --seconds 50 --cap 60 --extra DynamicDraw CpuSpecks CpuMist
```

去掉 `--ship` 会启动 UE 编辑器游戏进程。具体宽度按 16∶9 匹配高度。画质编号 0 到 5 依次为极简、节能、流畅、均衡、高画质、极致。默认不限帧、关闭动态调节。用 `--cap` 指定帧率上限，`--adaptive` 表示自动平衡，`--extra FavorGPU` 表示显卡优先。`--extra` 放在命令末尾。

结果在 `work/<名称>/metrics.json`。early 和 late 各占连续运行时间的一半。报告中的 gt、rt、gpu 为主线程、渲染线程、显卡的平均帧耗时，单位毫秒。p95 表示 95% 的帧处于该耗时以内。cpuMs 以 Windows 进程内核态和用户态时间总和除以帧数，包含多个线程，可大于单帧的实际时长。MB 对应进程工作集，单位 MiB。gpuGrains 和 cpuGrains 为阶段末的装饰飞屑数。数据仅用于本地比较。测试会关闭音频和常规玩家输入，复杂场景的实际结果会有波动。

## 功能回归

下列检查使用固定时间步。测量游戏帧率时请使用上方的实时测试。完整命令会分目录保存抽帧和检查结果。

```powershell
python UE/Scripts/render.py -pack -test -window -w=1600 -out=menu -UITest 0
python UE/Scripts/render.py -pack -test -window -w=1280 -out=dx11 -dx11 -UITest 0
python UE/Scripts/render.py -pack -test -window -w=960 -out=groups -ProbeGroups 0
python UE/Scripts/render.py -pack -test -window -w=1280 -out=interaction 0
python UE/Scripts/render.py -pack -test -window -w=1280 -out=particles -GrainPass -Detail 0
python UE/Scripts/render.py -pack -test -window -w=1600 -out=walk -WalkCheck 0
python UE/Scripts/render.py -pack -test -window -w=1600 -out=movement -MoveCheck 0
python UE/Scripts/render.py -pack -test -window -w=1600 -out=terrain -BasinTest -Detail 0
python UE/Scripts/render.py -pack -test -window -w=1600 -out=cycles -Stress -Marathon 0
```

在 `work/<名称>/0/checks.txt` 中查看各项检查。最后一项执行 1,620 次循环事件并验证停止、重启和复原。仅需较短测试时移除 `-Marathon`。编辑器环境的 19 项鼠标键盘检查使用 `python UE/Scripts/render.py -test -window -w=1280 -out=input 10`。

移动测试包含 46 项检查，涵盖跨图飞行、升降、加速、调速、视角间位置保留、跳跃、沿墙横移、翻越、失焦恢复和菜单切换。通过时日志包含 MOVEMENT_FINISHED 46 / 46。将 -dx11 放在镜头编号之前可切换图形后端。

第一人称测试包含 20 项检查，覆盖按键轻触与按住、切换视角、菜单、修改地面、场景复原和连续互动。测试会在第一次使用碎块材质前、复原后和碎块运动中各触发一次完整垃圾回收，同时确认临时对象已释放、两份场景材质仍有效。三次记录都会显示 `purged=1 rubble=1 physics=1`。测试脚本会检查结果，缺少完成标记会返回失败。自动检查使用内部输入。独占鼠标、不同窗口焦点和电源切换还须在目标机器上实机测试。地形测试检查重复凹陷、碰撞、手动与全图的独立性。运行时可加 -FreeView 直接飞行，或加 `-FirstPerson` 直接行走，或加 `-DynamicDraw` 切换到原始绘制路径用于对照。

## 模型镜头

`python UE/Scripts/render.py -test -window -w=1280 -out=review 14 15 16 13` 会从模型输出抽帧预览。若希望生成全部镜头，可在空间充足时运行 `python UE/Scripts/render.py`。固定每秒 60 帧，分辨率 3840 × 2160，文件写入 `work/takes`。这是镜头序列，配乐、字幕和最终 MP4 请使用影片附件。

### 影片机位

14 号镜头以独立构件显示搭建过程。15 号镜头在同一套物理场景中录制多个角度，并由第二台相机同步拍摄两段分屏。16 号镜头采用连续的 360° 环绕轨道。三条时间线分别持续 60 秒、48 秒和 60 秒。已有 1 至 13 号早期镜头以及宣传片和操作演示镜头仍可单独输出。
