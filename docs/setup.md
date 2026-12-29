# EWI USB × FL Studio

[Reef Winds for Windows](https://github.com/Animnia/Reef-Winds/releases/latest) · [EWI USB Control](https://www.cognitone.com/link.stml?to=ewi) · [LoopBe30](https://www.nerds.de/en/loopbe30.html) · [FL Studio](https://www.image-line.com/fl-studio-download/)

## 中文

### 第一次接线

将 EWI USB 连接到电脑，启动时手离开触键。把耳机接到电脑或音频接口。EWI 发送手指和气息数据，Reef Winds 把数据变成声音。安装上方三个配套工具。LoopBe30 是独立的商业软件。

1. 打开 EWI USB Control。把 **EWI MIDI Port** 设为 **EWI-USB**，点击 **Read Hardware**，截图记录当前配置。
2. 将 Breath 的一个输出设为 **002 Breath**，Bite 设为 **001 Modulation**，两块弯音板分别设为 Pitch Bend Up 和 Down。关闭 **Filter Notes**。保留控制程序运行。
3. 在 LoopBe30 中确认 **01. Internal MIDI** 没有勾选 Mute。将控制程序的 **Through Output** 指向它。
4. 在 FL Studio 按 **F10 → MIDI**，选中同名 Input，启用 **Enable**，选择 **(generic controller)**，Port 设为 **21**。只启用这一路吹管输入，避免重复收音。不要将 MIDI 再送回同一条虚拟线。
5. 解压 Windows 发行包，将 DLL 放进固定的 VST2 目录。在 **Options → Manage plugins** 添加该目录，点击 **Find installed plugins**。按 **F6 → ＋ → More plugins**，搜索 Reef Winds 4。点亮收藏星标，方便以后打开。
6. 点击插件外壳的齿轮，在 Settings 的 MIDI 区将 **Input port** 也设为 **21**，Output port 留空。21 是示例，两端相同即可。按 **F10 → Audio** 选择声卡和输出，可从 256 samples 开始试吹。

### 吹奏和录制

先用 01 吹长音。BREATH 随气息变化，OUTPUT 随声音变化。只有 BREATH 亮时，检查 Filter Notes 和音符输入。OUTPUT 亮却听不见时，检查混音轨、主输出和耳机。

保持气流换指，试试两音交替。重新吐音时用舌尖短暂截断气流。GLIDE 控制连奏滑音，SCOOP 控制独立音的上滑。选 10，轻咬压低音高，放松复位。

点 INIT，从 H1 开始，慢慢加 H2 和 H3。BODY 调厚度，BLOOM 调气息带来的明暗变化，TONGUE 调起音。按住 Shift 拖动可微调，双击恢复当前预设的默认值。选择 SAVE AS 保存 .reef，用 OPEN 载入。

把通道分配给空闲混音轨。保持外部输入为空，点击该轨的磁盘图标，切到 SONG，在主录音菜单选择录音到 Playlist。录完后停止并解除录音待命，回放检查。

## English

### First connection

Plug the EWI into USB with fingers off the keys during startup. Connect headphones to the computer or audio interface. Install the linked tools. LoopBe30 is a separate commercial driver.

1. In EWI USB Control choose **EWI-USB** for **EWI MIDI Port**. Click **Read Hardware** and capture your settings before editing.
2. Assign a Breath slot to **002 Breath**, Bite to **001 Modulation**, and the thumb plates to Pitch Bend Up and Down. Turn **Filter Notes** off.
3. Unmute **01. Internal MIDI** in LoopBe30. Select that cable for **Through Output** in EWI USB Control. Keep the utility open.
4. In FL Studio press **F10 → MIDI**. Enable that cable under Input as a **(generic controller)** and set Port to **21**. Use a single input path for the EWI. Keep MIDI output to the same cable disabled to avoid feedback.
5. Unzip the Windows release. Put the DLL in a permanent VST2 folder. Add the folder in **Options → Manage plugins** and click **Find installed plugins**. Press **F6 → ＋ → More plugins**, find Reef Winds 4 and mark it as a favorite.
6. Open the wrapper gear menu. Under Settings set MIDI **Input port** to **21** and leave Output port unassigned. Any matching free port works. Under **F10 → Audio** select the interface and try a 256-sample buffer.

### Play and record

Play a long note on 01. If BREATH moves but OUTPUT stays dark, check Filter Notes and the incoming notes. If OUTPUT moves but the headphones are silent, check the mixer routing and audio device.

Alternate two fingerings on one breath. Briefly interrupt the airflow with your tongue to repeat a note. GLIDE slides between connected notes. SCOOP rises into detached notes. Try 10 and gently squeeze the mouthpiece to lower the pitch.

Choose INIT. Add H2 and H3 to the fundamental. Adjust BODY for weight, BLOOM for breath-driven brightness and TONGUE for the attack. Shift-drag for precision. Double-click to restore a control. Use SAVE AS and OPEN for .reef files.

Route the instrument to an empty mixer insert. Leave external input unassigned. Arm disk recording on that insert, select SONG and record audio into the Playlist. Stop and disarm before playback.