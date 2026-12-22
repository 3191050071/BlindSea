# 盲海 · SOUNDINGS

一部可以参与的深海短片，一座可以演奏的海底舞台，以及一封可以亲手写下的信。

仓库包含 Windows 版的 C++ 源码、HLSL 着色器、鲸声采样和构建工具。程序、影片和原声可在本地生成，克隆源码无需 Git LFS。

按[从源码重建](#从源码重建)生成 `release/BlindSea.exe` 后，双击打开，按空格开始。走到鲸骨里，等画面提示，再告诉海底一个你自己记得住的节奏。前两声紧一点，最后一声故意慢一点。

完整操作与文件保存位置见[开始之前](tools/开始之前.txt)。

## 四种体验

**开始下潜**　通过空格、单击或数字键 1 到 7 回应画面。潜艇会等待四次操作。第二次请在四秒内敲完三下。程序记录音高和两段时间间隔，重新安排后面的声音、光波和片尾标记。结束后可重看、按 S 保存，或按 L 把刚才的节奏带到信里。保存时保留关键敲击，剪去等待，把镜头收回原构图。额外的自由敲击和临时转动镜头只影响现场。

**自由潜航**　按 F。Tab 和左右键切换初见、石门、鲸落、灯海、回望和归途。左拖环绕，右拖平移，滚轮变焦，WASD 移动，Q 和 E 控制深浅，Shift 加速，R 复位。1 到 7 有各自的音调和颜色。停止演奏约一秒后，海会回答。声像会随视角移动。可以按 B 熄灯，看光波重新勾出鲸的轮廓。

- T 定格后可以从过去八秒里选取时刻，同时转动镜头。按左右键以 0.025 秒步长微调。再按 T 回到实时。
- J 慢速，O 环绕，H 隐藏界面，P 拍干净画面的照片，G 保存最近一段潜航，最长二十秒。保留镜头、演奏、位置与切换，略去操作界面。
- 此处的八秒按海中流逝的时间计算，二十秒按实际参与的时间计算。慢速和定格会体现在回放里。

**观看短片**　按 V。无需操作。空格暂停与继续。保留字幕和结尾片名。菜单里的建议是使用耳机，也可以按 M 静音，观察蓝色与金色光波间的关系。

**给海写信**　按 L。左键写字或画画。Z 撤销，Delete 清空，空白时可选小帆船或一句问候。按空格寄出、暂停或继续，P 拍照，G 保存整段十八秒，Esc 回去修改。信会在本机播放，应用不访问网络、麦克风或摄像头。笔迹仅在本次运行内保留。

通用快捷键包括 F1 帮助、F11 全屏、M 静音、加减号调节音量、Esc 暂停或返回。暂停时按退格键回到主画面。切到其他应用会暂停活动时间。

## 照片和视频

- 照片由第二个渲染器生成，保存到 Windows「图片」下的 `BlindSea` 文件夹。宽 3840 像素，16∶9 时为 3840 × 2160。为适应极端窗口比例，高度限制在 1080 到 2880。
- 个人短片、信与潜航回放使用 Windows Media Foundation，在 Windows「视频」下的 `BlindSea` 中生成 H.264 / AAC、1920 × 1080、30 帧的 MP4。可以取消，完成后可打开文件夹。系统重定向目录时以屏幕路径为准。
- 测试环境为 Windows x64 和 NVIDIA GeForce RTX 3060 Laptop GPU。建议具有 Direct3D 11 硬件加速和系统媒体组件的 Windows 10/11 电脑。高分辨率下若播放较慢，可以缩小窗口。

## 制作说明

视觉和听觉是一段关于回声的虚构故事。鲸的比例、发光、水下传播速度、音调和声场均做过艺术处理。自由潜航以拍摄和观察为主，岩壁在遮挡远景时会局部隐去，近身避让使用简化的碰撞形体。

- `src/leviathan.h`、`craft.h`、`abyss.h` 和 `shoal.h` 按截面、曲面、管线和参数化网格生成鲸、潜艇、海沟、鲸骨、鱼和水母。鳍和尾巴在顶点着色器里随身体一起运动。
- `shaders/` 和 `src/renderer.h` 负责三维表面、深度、传播中的球面波、发光颗粒、光柱、纹理、泛光和最终着色。4K 成片为每帧四次亚像素采样，再在高动态范围内累加。
- `src/director.h` 把相机、鲸和潜艇的路线与关键时刻编排在一起。`src/dive.h` 驱动现场互动、回看和短时历史记录。`src/clearance.h` 使用鲸骨、岩体的三角形索引与鲸身轮廓做靠近检测。
- `src/letter.h` 沿真实笔迹的弧长分布光点，再按幼鲸三角形的面积选择落点。`src/greeting.h` 逐笔定义《欢迎回家》的字、浪、船和飞鸟。
- `tools/music.py` 以振荡器、滤波噪声、自制混响响应和处理过的鲸录音合成 23 条立体声音轨。`src/audio.h` 负责实时混音，按镜头和声源的相对位置处理左右声道的音量和短延迟。`src/movie.h` 同时负责视频与高分辨率照片的离线导出。
- 前期使用 image_gen 制作概念草图。程序实时生成三维画面，构建时无需草图。

鲸声录音出自 Spyrogumas 的 [Humpbackwhale2.ogg](https://commons.wikimedia.org/wiki/File:Humpbackwhale2.ogg)，以 [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) 发布。源文件在 `art/`。使用时做了剪裁、变速、滤波、混响，并叠加了合成音。

## 从源码重建

在 Windows x64 下使用带桌面 C++ 工具和 Windows SDK 的 Visual Studio，需有 `cl.exe`、`rc.exe` 和 `fxc.exe`。脚本通过 vswhere 查找安装。以下命令在本目录用 PowerShell 运行。本次制作使用 Python 3.13.2、NumPy 2.4.4、SciPy 1.18.1 和 imageio-ffmpeg 0.8.2。

```powershell
New-Item -ItemType Directory -Path build,checks,release -Force | Out-Null
python -m pip install --target build\py -r requirements-build.txt
python tools\icon.py
python tools\music.py
.\tools\compile.ps1 -Clean
.\tools\package.ps1 -Playthrough
```

若声音包与图标已经位于 `build`，可以从编译步骤开始。正常使用成品无需安装开发环境。以下命令会用同一套模型和程序重新渲染两部母版。命令默认使用 NVENC，缺少该编码器时可加 `--cpu` 改用 x264。

```powershell
python tools\render.py release\TheFourthNote-4K60.mp4 --oversample 4
python tools\render.py release\WelcomeHome-4K60.mp4 --letter --oversample 4
python tools\check_media.py release\TheFourthNote-4K60.mp4 --ref build\TheFourthNote-4K60_stereo.wav
python tools\check_media.py release\WelcomeHome-4K60.mp4 --duration 18 --ref build\WelcomeHome-4K60_stereo.wav
```

运行 `tools\album.ps1` 可以从程序中导出两条 FLAC。此脚本会截取两个正方形机内画面作封面，并核对编解码前后的 PCM 哈希。已存在同名音频时会停止。

## 复测

```powershell
& .\build\BlindSea.exe --snapshot | Out-Null
Get-Content checks\BlindSea--snapshot.log
.\tools\clearance.ps1
& .\build\BlindSea.exe --reel checks\new-take.mp4 | Out-Null
python tools\check_media.py checks\new-take.mp4 --duration 20 --size 1920x1080 --fps 30
```

测试导出路径请使用新文件名。`--snapshot` 在隐藏的 Win32 窗口模拟按键和鼠标输入，保存各场景画面并调用照片渲染器。`--playtest` 会实际等待影片和四处交互的时间。`--selftest` 快速验证状态与显示。`--personal` 导出自定义节奏版本，`--letter` 导出示例信。影像检测统计亮度、转场、画面变化、声道与采样偏移，剧情中的黑场和有意遮挡需要结合具体镜头解读。
