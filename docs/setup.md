# EWI USB × FL Studio

[Reef Winds for Windows](https://github.com/Animnia/Reef-Winds/releases/latest) · [EWI USB Control](https://www.cognitone.com/link.stml?to=ewi) · [FL Studio](https://www.image-line.com/fl-studio-download/)

## 中文

### 第一次接线

将 EWI USB 连接到电脑，启动时手离开触键。把耳机接到电脑或音频接口。EWI 发送手指和气息数据，Reef Winds 把数据变成声音。日常演奏只需 FL Studio 和插件。EWI USB Control 用来设置吹管，硬件已发出 CC2 和 CC1 时可跳到第 4 步。

1. 退出 FL Studio，打开 EWI USB Control。将 **EWI MIDI Port** 设为 **EWI-USB**，将 **Through Output** 设为 **OFF**。点击 **Read Hardware** 读取原设置，截图留存。
2. 把 Breath 的一个输出设为 **002 Breath**，Bite 的一个输出设为 **001 Modulation**。将两块弯音板分别设为 Pitch Bend Up 和 Down。关闭 **Filter Notes (Pure CC Mode)**，让音符和控制数据同时通过。
3. 确认配置后退出控制程序，释放 MIDI 端口。再打开 FL Studio。
4. 按 **F10 → MIDI**。在 **Input** 里选 **EWI-USB**，打开 **Enable**，选择 **(generic controller)**，Port 设为 **21**。停用以前转发这支吹管的虚拟输入。如果 FL 自动匹配同名输出，保持主同步关闭。
5. 解压 Windows 发行包，将 DLL 放进固定的 VST2 目录。在 **Options → Manage plugins** 添加该目录，点击 **Find installed plugins**。按 **F6 → ＋ → More plugins**，搜索 Reef Winds 4。点亮收藏星标，方便以后打开。
6. 点击插件外壳的齿轮，在 Settings 的 MIDI 区将 **Input port** 也设为 **21**，Output port 留空。21 是示例，两端相同即可。按 **F10 → Audio** 选择声卡和输出，可从 256 samples 开始试吹。

### 吹奏和录制

点击顶部 **PRESETS** 或当前音色名，展开曲目子菜单，选择 **Copacabana → 01 Air Lead**。用左右箭头切换相邻音色。换音色前用 **SAVE AS** 保存修改。

吹一个长音。BREATH 随气息变化，OUTPUT 随声音变化。只有 BREATH 亮时，检查 Filter Notes 和音符输入。OUTPUT 亮却听不见时，检查混音轨、主输出和耳机。

保持气流换指，试试两音交替。重新吐音时用舌尖短暂截断气流。GLIDE 控制连奏滑音，SCOOP 控制独立音的上滑。选 **Copacabana → 10 Manual Bite**，轻咬压低音高，放松复位。

点 INIT，从 H1 开始，慢慢加 H2 和 H3。BODY 调厚度，BLOOM 调气息带来的明暗变化，TONGUE 调起音。按住 Shift 拖动可微调，双击恢复当前预设的默认值。选择 SAVE AS 保存 .reef，用 OPEN 载入。

把通道分配给空闲混音轨。保持外部输入为空，点击该轨的磁盘图标，切到 SONG，在主录音菜单选择录音到 Playlist。录完后停止并解除录音待命，回放检查。

## English

### First connection

Plug the EWI into USB with fingers off the keys during startup. Connect headphones to the computer or audio interface. For daily use, open FL Studio with Reef Winds. Use EWI USB Control for sensor configuration. If your EWI already sends breath on CC2 and bite on CC1, skip to step 4.

1. Close FL Studio. In EWI USB Control set **EWI MIDI Port** to **EWI-USB** and **Through Output** to **OFF**. Click **Read Hardware** and capture your settings before editing.
2. Assign a Breath slot to **002 Breath**, a Bite slot to **001 Modulation**, and the thumb plates to Pitch Bend Up and Down. Turn **Filter Notes (Pure CC Mode)** off to pass notes along with controllers.
3. Close the utility to free the MIDI port. Open FL Studio.
4. Press **F10 → MIDI**. Select **EWI-USB** in the **Input** list, turn on **Enable**, choose **(generic controller)** and set Port to **21**. Disable any virtual input that forwards the same EWI. If FL pairs the matching output automatically, leave master sync off.
5. Unzip the Windows release. Put the DLL in a permanent VST2 folder. Add the folder in **Options → Manage plugins** and click **Find installed plugins**. Press **F6 → ＋ → More plugins**, find Reef Winds 4 and mark it as a favorite.
6. Open the wrapper gear menu. Under Settings set MIDI **Input port** to **21** and leave Output port unassigned. Any matching free port works. Under **F10 → Audio** select the interface and try a 256-sample buffer.

### Play and record

Click **PRESETS** or the voice name. Open **Copacabana → 01 Air Lead**. Use the arrows to step through voices. Save edits with **SAVE AS** before changing patches.

Play a long note. If BREATH moves but OUTPUT stays dark, check Filter Notes and the incoming notes. If OUTPUT moves but the headphones are silent, check the mixer routing and audio device.

Alternate two fingerings on one breath. Briefly interrupt the airflow with your tongue to repeat a note. GLIDE slides between connected notes. SCOOP rises into detached notes. Choose **Copacabana → 10 Manual Bite** and gently squeeze the mouthpiece to lower the pitch.

Choose INIT. Add H2 and H3 to the fundamental. Adjust BODY for weight, BLOOM for breath-driven brightness and TONGUE for the attack. Shift-drag for precision. Double-click to restore a control. Use SAVE AS and OPEN for .reef files.

Route the instrument to an empty mixer insert. Leave external input unassigned. Arm disk recording on that insert, select SONG and record audio into the Playlist. Stop and disarm before playback.
