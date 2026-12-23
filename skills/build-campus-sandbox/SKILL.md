---
name: build-campus-sandbox
description: 依据虚构校园设定、获准使用的美术草图或布局 JSON 生成《爆裂重构》兼容的 UE 5.9 破碎沙盘游戏。用于新建或改造数字校园、建筑漫游、局部破碎与复原玩法、Blender 和 GLB 导出、Windows 打包与验收。可选择两套预设或编写新布局。
---

# 制作一座可漫游、可破碎的虚拟校园

把本文件所在的文件夹当作技能目录。从该目录运行以下命令。独立发行包自带精简的工程模板。仓库内的版本直接使用仓库根目录。单独移动了技能目录时，可传 `--project "完整源码根目录"`。

## 1. 建立美术布局

使用虚构、无人场景以及可使用的参考图。只提取配色、造型和大致构图。请勿导入经纬度、人物、未公开的测绘资料或监控信息。所有互动都是游戏视觉与物理特效。

- 没指定风格就用 `courtyard`。希望留白更多时用 `terrace`。希望改楼栋时，先复制 `assets/courtyard.json` 到工作区，按 [布局字段](references/layout.md) 编辑副本。
- 选择新的输出目录，保留已有工程。生成器会检查边界、间距、层数、字体字符和重复 ID。按报错修正副本，禁止覆盖已有输出。
- 在 Windows 上使用 Python 3.11 或更高版本。生成工程和 SVG 预览仅需标准库。

```powershell
python scripts/create.py --out ../MyCampus --preset courtyard --name 星海书院 --palette jade --seed 628
```

自定义布局可改用 `python scripts/create.py --out ../MyGarden --spec ../garden.json`。两种写法都保留一份经检查的 `src/school-design.json`。查看生成的 `preview.svg`，确认名称、主楼和步道。布局变化时再次生成到新目录，让十个 Blender 机位和预览一起更新。

## 2. 生成游戏或模型

进入新工程目录，使用同一个 Python 解释器。安装依赖后确认 Node.js 22.12 以上和 npm 可用。在 Windows 上指定已安装的 UE 5.9 和相匹配的 C++ 工具链。中文招牌字体缺失时，设置 `CAMPUS_FONT` 指向本机可用的中文 TrueType 字体。首次生成需要获取锁定版本的 Three.js。

```powershell
python -m pip install -r requirements.txt
python build.py model
python build.py package
```

用 `UE_ROOT` 指向包含 Engine 的目录。可在环境已配好时把 `--build package` 直接加到生成命令后，一次完成新建、编译和模型检查。仅需三维模型时设 `BLENDER` 为 Blender 5.3 可执行文件的完整路径，执行 `python build.py blend`。

## 3. 复测与交付

1. 检查 `work/groups.json` 中所有配置的楼栋都有大于零的 `walls` 和 `floors`，并确认基座和远景植被可见。在技能目录执行 `python scripts/check.py ../MyCampus`，最后一个参数改为你的新工程路径。
2. 启动 `delivery/启动游戏.cmd`。转动并缩放模型。用 V 测试行走，G 测试飞行，Esc 测试菜单。确认落点附近先产生局部碎片、碎片可落稳，B 能开启和停止自动循环，R 可复原。保留观察结果。需要录制时根据新构图调整摄影机，原版实机测试的固定镜头未必适用。
3. 区分已经生成的工程、已经实际编译的游戏和已经在本机试运行的版本。交付新工程、预览、构建记录与用户需要的附件。游戏压缩包保留整个 Game 目录、启动入口和版权文件。排除缓存、用户存档和个人资料。缺少工具时列明实际缺项，仍交付可验证的成果。
