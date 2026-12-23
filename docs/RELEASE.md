# 爆裂重构　v1.0.0

在仓库的 **Releases → v1.0.0 → Assets** 中按需下载。想玩游戏只需第一个文件。

| 下载文件 | 内容 |
| --- | --- |
| `Blast-Reset-Windows.zip` | Windows x64 游戏、8 个启动入口和操作说明 |
| `Blast-Reset-4K60.mp4` | 28 秒实机宣传片，3840 × 2160，60p，共 1,680 帧 |
| `Blast-Reset-Model.zip` | Blender 5.3 工程和 GLB 模型 |
| `Blast-Reset-Source.zip` | 包含 UE 5.9、建模脚本与 AI Skill 的完整项目源码快照，外部依赖须另行安装 |
| `Blast-Reset-Skill.zip` | 独立的 build-campus-sandbox，含基础工程模板和两个布局样例 |
| `SHA256SUMS.txt` | 上述五个文件各自的 SHA-256 校验值 |

## 运行

1. 在 Windows 中右键点击游戏 ZIP，选择 **全部解压缩**。
2. 进入解压目录，双击 **启动游戏.cmd**。如需直接运行游戏，打开 `Game/Windows/Campus.exe`。保留 Game 目录的内部结构。
3. 第一次启动时请等待渲染缓存建立。无法正常显示时尝试 **兼容启动_DX11.cmd**。若系统提示缺少 Visual C++ 运行库，游戏目录 `Game/Windows/Engine/Extras/Redist/en-us` 内含相应安装程序。

GitHub 生成的 Source code 文件供开发者使用。想更换校园时，解压 Skill 包，把内含 `SKILL.md` 的整个文件夹交给支持技能的 AI 工具。也能照 [使用说明](../skills/build-campus-sandbox/SKILL.md) 手动生成。AI 不会代替本机所需的引擎和编译工具。

## 可选的文件检查

在下载目录打开 PowerShell，运行 `Get-FileHash .\Blast-Reset-Windows.zip -Algorithm SHA256`。将结果与 `SHA256SUMS.txt` 对应行比较，字母大小写不影响结果。若内容不一致，请重新下载后再打开。
