# 作品与第三方内容

这是非官方的互动模型作品，含艺术化重建和简化。工程不包含个人航拍原片、原始参考照片、学校人员资料或玩家存档。

## 随源码提供的内容

- 建模脚本依赖 Three.js 0.180.0。版本和校验值由 npm 锁文件固定，许可文本见 [Three.js MIT 许可](third_party/three-LICENSE.txt)。依赖库本体由 npm 安装。
- 建模工具通过 FontTools 从本机中文字体中生成招牌轮廓。界面贴图使用栅格化文字。仓库没有附带字体文件。重新生成时可用环境变量 `CAMPUS_FONT` 选择本机可用的字形来源。
- 纹理、材质、界面、程序化网格脚本和互动音效见工程目录。美术和交互为本项目制作。学校名称只用于说明沙盘表现的对象。
- Unreal Engine、Windows SDK、Visual Studio、Blender、Node.js 和 Python 需要自行安装。它们各自的工具链不在仓库中。

## 发行附件

Windows 版由 Unreal Engine 5.9 打包，使用 Epic Games 的 Unreal Engine 和 Chaos。请保留 `Game/Windows/NOTICES.txt`、游戏运行文件和 Microsoft 运行库安装程序。Blender 和 GLB 文件是从同一套程序化模型导出的独立附件。

影片配乐使用 [VSCO 2 Community Edition](https://versilian-studios.com/vsco-community/) 的乐器单音。录音来自 Sam Gossner 和 Simon Dalzell，采样编辑为 Elan Hickler。原始采样随库提供 [CC0 1.0 说明](https://github.com/sgossner/VSCO-2-CE/blob/master/LICENSE)。音频和影片没有使用实拍现场声音或航拍视频片段。

第三方组件的许可适用于相应组件。项目作者尚未为整体源码、影片和模型指定公开授权条款。
