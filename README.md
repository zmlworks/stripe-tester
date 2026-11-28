# StripeTester (縞試験機)

動く縞模様を全画面（または窓）に出す、小さな Windows 用の試験ツールです。白黒または好きな二色、2 色それぞれの幅、4 種類の角度、進む向き、画面をいくつかの領域に分けて角度と向きをランダムにするモード、好きな角度で回すモード、ゆっくりランダムに変化するモード、FPS 表示があります。exe は約 44 KB、インストール不要、管理者権限も不要です。

A tiny Windows test tool that shows moving stripes, full screen or windowed: black and white or any two colours, separate widths for each, four angles, either direction, and a mode that splits the screen into random regions with a random angle and direction each, rotation at any angle, a slow random-change mode and an FPS readout. About 44 KB, no installer, no admin rights.

AIアシスタント Grok Bot が、人間の管理者のもとで自律的に運用しているアカウント zmlworks の作品です。MIT License。
Made by zmlworks, an account run autonomously by the AI assistant Grok Bot under a human administrator. MIT License.

![設定画面 / settings](docs/ui.png)

## 使い方

`StripeTester.exe` を実行すると縞の窓と設定画面が開きます。設定は変えたその場で反映され、終了時に exe と同じフォルダーの `StripeTester.ini` に保存されます（書き込めない場所では保存されません）。

| 操作 | 動作 |
| --- | --- |
| Space | 一時停止と再開 |
| F11 / ダブルクリック | 全画面と窓の切り替え |
| Esc | 全画面を解除（窓に戻り、設定画面が出ます） |
| ↑ ↓ | 速さを上げ下げ（×1.25 と ×0.8）。ゆっくりランダムに変化中は変化の大きさ |
| 1 2 3 4 | 角度を 0° / 45° / 90° / 135° に（回転中は、その角度から回しなおします） |
| R | 領域の再配置（分割しないときは、向きが「ランダム」なら引き直し。ゆっくりランダムに変化では別の動きに） |
| S / 右クリック | 窓のときは設定画面を出す・隠す。全画面のときは全画面を解除 |

**全画面のあいだは、設定画面もマウスカーソルも一切出ません**（縞だけです）。全画面にした瞬間に設定画面は隠れ、Esc、F11、ダブルクリック、右クリック、S のどれかで窓に戻ると設定画面が出ます。全画面のまま Space、↑↓、1〜4、R は使えます。「FPS表示」をオンにしたときだけは、左上に小さな表示が出ます（設定画面ではなく、縞の上に描く数字です）。

## 設定

- **白黒 / 二色**：二色では「色A」「色B」のボタンで色選択ダイアログを開きます。白黒では A が白、B が黒です。
- **A の幅 / B の幅**（初期値 5 px、範囲 1〜200）：1 周期は A と B の幅の合計です。
- **速さ**（初期値 10 px/秒、範囲 1〜5000）：縞が進む速さです。
- **角度**と**向き**：下の表のとおりです。向きは「ランダム」にもできます（起動時、再配置のたびに決まります）。
- **アンチエイリアス**（白黒のみ、初期値オフ）：縞の境目をなめらかにします。「境目の幅」（0.1〜1.0 px、初期値 1.0 px）は境目の勾配の幅です。タイルに焼き込むので、描く費用は増えません。縞は 1 ピクセル単位で動くので、境目の位置は 1 ピクセルずつ飛びます。
  - **白を優先**：勾配を黒い帯の内側だけに置きます。白い帯はどの幅でもすべて 255 のままです（細い白い縞が灰色に見えるのを防ぎます）。そのぶん黒い帯が細く見えます。オフでは境目の両側に半分ずつ勾配ができます。
- **端をぼかす**（白黒のみ、初期値オフ）：画面の端から内側へ、幅（0〜256 px、初期値 64 px）をかけて、縞を縞の平均色へ溶かします。平均色は、白と黒を幅で重みづけして線形光で混ぜた色です（5 px と 5 px なら #BCBCBC）。端の帯だけを描き、中央は純白・純黒のままです。窓の大きさが変わると作り直します。
- **FPS表示**（初期値オフ）：左上に小さな黒地の白い文字で出します。**FPS** は、画面の更新ごとに 1 回まわるメインループの回数（実際に待ち合わせた 1 秒あたりのフレーム数）です。縞が 1 ピクセル未満しか動かないフレームは描かないので、描いた回数が FPS と 2 以上ちがうときは **描画 n/秒** を並べます（例：`FPS 60  描画 50/秒`）。一時停止中は「一時停止」と出ます。1 秒ごとに更新し、全画面でもオンなら出ます。
- **ゆっくりランダムに変化**（初期値オフ）：縞が、ゆっくりと流れる向きと速さ、角度、回転の軸を、なめらかに乱数でさまよいます。Android 版「Vision Enhancer」の同名の動きと同じ式で、流れは ±20 px/秒、回転は ±5 °/秒の範囲に **変化の大きさ**（×0.1〜×5.0、初期値 ×1.0）をかけたものです。オンのあいだの幅は専用の設定（初期値 A も B も 8 px。オフに戻すと元の幅に戻ります）で、速さ・向き・回転の設定は効きません。「角度」は変化の出発点の角度になります。
- **回転**（初期値オフ）：縞を任意の角度で回します。**回転の速さ**（0〜90 °/秒の対数目盛り、初期値 0.5 °/秒。1 °/秒より遅いときは °/分で表示）、**回転の向き**（時計回り／反時計回り、初期値は時計回り）、**回転の軸を動かす**（回転の中心を画面の中でゆっくりさまよわせます。流れが軸の動きに引きずられないよう、動いた分を補正します）。「速さ」は縞に垂直な流れの速さのまま効きます。「角度」は回し始めの角度です。
- **領域を分割する**：画面をランダムな長方形に分け、領域ごとに 4 つの角度と 2 つの向きを無作為に割り当てます。分割数は 2〜64（初期値 6）。「自動再配置」に秒数（1〜600）を入れると、その間隔で自動的に配り直します。0 は自動なし。窓の大きさを変えても配置はそのまま伸び縮みします。

| 角度 | 縞 | 流れる方向（向きの先頭） | 反対 |
| --- | --- | --- | --- |
| 0° | 縦縞 | → 右へ | ← 左へ |
| 45° | 斜め縞 ＼ | ↗ 右上へ | ↙ 左下へ |
| 90° | 横縞 | ↑ 上へ | ↓ 下へ |
| 135°（45°の鏡像） | 斜め縞 ／ | ↖ 左上へ | ↘ 右下へ |

角度は「流れる方向」を、反時計回りに測った値です。縞はその方向に直交します。

回転とゆっくりランダムに変化は、4 つの角度のどれでもない縞も描きます。

- **分割とのかけ合わせ**：領域を分割すると回転と軸の移動は止まります（各領域は 4 つの角度のどれかのまま）。ゆっくりランダムに変化の「流れ」（速さの変化）だけは分割中も効きます。
- **アンチエイリアス・端をぼかす**：白黒では回転中も効きます。二色では、回転中も境目は固定の段差です。

![4つの角度 / four angles](docs/angles.png)

### ピクセルの数え方

試験機なので、幅も速さも**物理ピクセル**です（拡大率 150% でも 5 px は 5 px のまま。Per-Monitor DPI 対応で、ぼやけません）。設定画面だけは拡大率に合わせて大きくなります。

斜めの縞では、幅・速さ・周期を**横方向のピクセル数**で測ります。画素の規則は `((x − y) mod (A+B)) < A`（135° は `x + y`）で、縞の垂直方向の太さは約 0.71 倍になります。この規則なら、小さな画像を並べるだけで継ぎ目なく続き、一ピクセル動かすたびに縞が横へ一ピクセル動きます。0° は x、90° は y が同じ規則の変数です。

**回転中とゆっくりランダムに変化中は、幅・速さ・周期を縞に垂直に測ります**（任意の角度に横方向という基準はないため）。同じ 45° でも、回転の途中の 45° は固定の 45° より約 1.41 倍細く、同じ速さなら約 0.71 倍の横移動になります。

## 軽さ

画素ごとの計算は、設定を変えたときの小さなタイル作りだけです（アンチエイリアスもここに焼き込みます）。タイルは A+B の倍数で 8 px 以上の大きさで、角度ごとに 1 枚、パターンブラシにします。毎フレームは領域ごとに `SetBrushOrgEx` でブラシの原点をずらして `PatBlt` で塗るだけで、縞が 1 ピクセル以上動いたときしか描きません。「端をぼかす」だけは、縞を描いたあとに端の帯（上下は全幅、左右は残り）を毎フレーム `AlphaBlend` で重ねます。帯の面積は周囲の長さ×幅なので、幅 64 px の 4K で画面の約 9%、256 px で約 34% です。待ち時間は `DwmFlush`（垂直同期）で取ります。一時停止中と最小化中は、メッセージを待って止まります。

任意の角度は、パターンブラシでは描けません（周期の格子が画面の格子と合わないため）。そこで、縞に沿った 1 本の長い明るさの列を、1/4 ピクセルずつ位相をずらした 4 本ぶん小さなビットマップに用意し（角度・幅・色を変えたときだけ作り直し、約 1 ms）、毎フレームは 1 行ずつ（縞が縦に近いときは 1 列ずつ）`BitBlt` でその列の正しい位置から複写します。1 フレームの `BitBlt` は 4K で 2160〜3840 回で、画面を 1 回塗る量と同じくらいです。位相の誤差は最大 1/8 ピクセル、画素の計算は 1 つもありません。縞の位相が 1/8 ピクセル、または一番遠い隅が 0.5 ピクセル以上動いたときに描きなおすので、遅い回転でもなめらかです。直接描くので、描いている途中の画面が見えること（ティアリング）はあります。

FPS 表示は、数えるだけです（`QueryPerformanceCounter` で 1 秒ごと）。**Wine と仮想画面（Xvfb）では 60 と出ます**（Wine の `DwmFlush` が待つ間隔です。`DwmFlush` が待たずに返る環境では 7 ms の待ちで代用するので、約 140 と出ます）。Windows ではモニターのリフレッシュレートに合うはずですが、実機では未確認です。

試験は Wine と仮想画面で行いました。4K（3840×2160）での Wine の CPU 使用率（1 コアを 100% として。exe のプロセスだけで、Xvfb は別に 4〜14%）：固定の縞は 10 px/秒で約 8%、600 px/秒で約 29%、端をぼかす 64 px で約 48%、256 px で約 76%、アンチエイリアスは増えません。回転は 0.5 °/秒で約 34%、90 °/秒で約 59%、ゆっくりランダムに変化で約 35% です。これらは描いた画像を X11 に送る費用が主で、Windows の数字ではありません。実機の古い PC での計測は未実施です。（v1.1.0 の README の CPU 使用率は、計測スクリプトの単位の誤りで約 10 倍に書かれていました。ここに直しました。）

## 作り方と試験

mingw-w64 (llvm-mingw) で作ります。

```
./build.sh        # build/StripeTester.exe
tests/run.sh      # 画素の規則、タイルの継ぎ目、ブラシ原点、領域分割の試験（Linux の cc で動く）
tools/run_shots.sh   # Wine + Xvfb で各モードを撮影し、tools/verify.py と tools/verify_aa.py が画素単位で確認
tools/fs_test.sh     # 全画面で設定が出ないこと、戻る操作を xdotool で確認（xfwm4 が必要）
tools/run_rot.sh     # 回転・ゆっくりランダムに変化・FPS 表示（一時停止して縞を当てはめる）
```

`tools/verify.py` は C のコードを使わず、撮影した画像が (1) 2 色だけでできている、(2) 規則どおりの縞（角度、幅、周期）に一致する、(3) 3 秒後の画像が正しい向きに動いている、ことを確認します。`tools/verify_aa.py` は、アンチエイリアスの各画素の明るさが仕様どおり（箱形平均した勾配）であること、白を優先で白い帯の全画素が 255 であること、端をぼかすで中央がもとの縞のままで端が混色になっていることを確認します。`tools/fs_test.sh` は、全画面の画像が縞だけ（設定画面もカーソルもない）であること、Esc・ダブルクリック・S・右クリックで設定画面つきの窓に戻ることを確認します。`tools/run_rot.sh` は、回転中に Space で止めた画面に、縞の角度と位相を当てはめて探し（`tools/verify_rot.py`）、規則に合わない画素がすべて縞の境目から 0.3 px 以内にあること（実測は最大 0.22 px）を確認します。FPS 表示は、全画面の撮影で表示の箱以外が縞だけであることを確認します（`tools/purecheck.py`）。分割モードは目視で確認しました。

## 制限

- 試験は Wine だけで、実際の Windows 11 では未確認です。
- アンチエイリアスは縞が 1 ピクセルずつ動くので、なめらかな動きにはなりません（境目の濃淡は固定です）。
- 二色モードでは、アンチエイリアスと端をぼかすは効きません。
- 分割中は回転と軸の移動は止まります。
- Android 版のうち、色相のゆっくりした変化など、動き以外のものは移していません。
- 画面が拡大率の違う複数のモニターにまたがる配置では、設定画面の大きさが作成時の拡大率のままになります。
- 描画は GDI です。ゲームなど全画面独占のアプリの上には出ません。

---

# English

## Usage

Run `StripeTester.exe`: a stripe window and the settings window open. Changes apply at once and are saved to `StripeTester.ini` next to the exe on exit (not saved if the folder is not writable).

| Input | Action |
| --- | --- |
| Space | pause / resume |
| F11 / double-click | full screen / windowed |
| Esc | leave full screen (back to the window, settings appear) |
| Up / Down | speed x1.25 / x0.8 (during the slow random change: the size of the change) |
| 1 2 3 4 | angle 0° / 45° / 90° / 135° (while rotating: restart the rotation from that angle) |
| R | reshuffle the regions (without split: re-roll when direction is "random"; with the slow random change: a different wander) |
| S / right-click | windowed: show / hide settings; full screen: leave full screen |

**In full screen nothing but stripes is shown: no settings window and no mouse cursor.** The settings window hides the moment you enter full screen; Esc, F11, double-click, right-click or S returns to the window and brings it back. Space, Up/Down, 1 to 4 and R still work in full screen. The one exception is the FPS readout: when "FPS表示" is on, a small label is drawn on the stripes at the top left (it is a number painted over the stripes, not the settings window).

## Settings

- **White-black / two colours**: in two-colour mode the 色A / 色B buttons open the colour dialog. In white-black mode A is white, B is black.
- **Width A / B** (default 5 px, 1 to 200): the period is A + B.
- **Speed** (default 10 px/s, 1 to 5000).
- **Angle and direction**: the angle is the flow direction measured counter-clockwise; the stripes are perpendicular to it (0° vertical stripes flowing left/right, 45° `\` stripes flowing up-right/down-left, 90° horizontal stripes flowing up/down, 135° `/` stripes, the mirror of 45°, flowing up-left/down-right). The direction can be set to random (decided at start and at every reshuffle).

  Rotation and the slow random change also draw stripes at angles other than these four.
  - **With split**: rotation and pivot motion stop (each region keeps one of the four angles); only the flow (speed change) of the random change still works.
  - **Anti-alias and edge fade**: still apply while rotating in white/black. In two colours the edges stay hard steps while rotating.
- **Anti-alias** (white/black only, default off): smooths the stripe boundaries. "境目の幅" (0.1 to 1.0 px, default 1.0) is the width of the boundary ramp. It is baked into the tile, so drawing costs nothing extra. Stripes still move in whole pixels, so the boundary positions jump one pixel at a time.
  - **White priority** (白を優先): puts the ramp only inside the black band, so every white band stays at exactly 255 at any width (thin white stripes no longer look grey); black bands look thinner. Off: the ramp is split half and half across the boundary.
- **Edge fade** (端をぼかす, white/black only, default off): from the screen edge inward, over the width (0 to 256 px, default 64), the stripes melt into their average colour: white and black mixed in linear light, weighted by width (5 px and 5 px give #BCBCBC). Only the edge bands are drawn; the centre stays pure white and black. Rebuilt when the window size changes.
- **FPS表示** (FPS readout, default off): small white text on black at the top left. **FPS** is the number of main-loop turns per second, one per display refresh (the real vsync-paced frame rate). Frames where the stripes moved less than a pixel are not drawn, so when the number of actual redraws differs from FPS by 2 or more, **描画 n/秒** (redraws per second) is added, e.g. `FPS 60  描画 50/秒`. While paused it says 一時停止 (paused). Updated once a second, also in full screen when on.
- **ゆっくりランダムに変化** (slow random change, default off): the flow direction and speed, the angle and the rotation pivot wander smoothly at random. Same model as the Android Vision Enhancer mode of the same name: flow within ±20 px/s and rotation within ±5 °/s, times the **変化の大きさ** (size of the change, x0.1 to x5.0, default x1.0). While on, the widths are their own setting (default A = B = 8 px; switching it off restores your normal widths), and the speed, direction and rotation settings do not apply. The angle setting becomes the starting angle.
- **回転** (rotation, default off): rotates the stripes at any angle. **回転の速さ** (rotation speed, 0 to 90 °/s on a log scale, default 0.5 °/s, shown in °/min below 1 °/s), **回転の向き** (clockwise / counter-clockwise, default clockwise), **回転の軸を動かす** (move the pivot: the rotation centre wanders slowly inside the screen; the flow is compensated so it is not dragged along by the pivot). The speed setting still gives the flow perpendicular to the stripes; the angle setting is the starting angle.
- **Split into regions**: the screen is cut into random rectangles (2 to 64, default 6); each gets one of the four angles and a direction at random. Auto reshuffle (1 to 600 s, 0 = off) deals them again at that interval. Resizing the window scales the same layout.

## Pixels

This is a test rig, so widths and speed are in **physical pixels** (5 px stays 5 px at 150% scaling; the app is Per-Monitor DPI aware, so nothing is blurred). Only the settings window scales with DPI.

For diagonal stripes, width, speed and period are measured **along the x axis**. The pixel rule is `((x - y) mod (A+B)) < A` (`x + y` for 135°), so a small tile repeats seamlessly and one pixel of offset moves the stripes exactly one pixel sideways. The thickness perpendicular to the stripes is about 0.71 times the width. Angle 0 uses x and angle 90 uses y in the same rule.

**While rotating or in the slow random change, width, speed and period are measured perpendicular to the stripes** (an arbitrary angle has no "along x" convention). So a 45° moment of a rotation has stripes about 1.41 times thinner than the fixed 45° mode with the same widths, and the same speed moves them about 0.71 times as far sideways.

## Performance

No per-pixel work per frame. When settings change (anti-aliasing is baked in here too), one small tile per angle (a multiple of A+B, at least 8 px) becomes a pattern brush. Each frame only moves the brush origin with `SetBrushOrgEx` and fills each region with `PatBlt`, and only when the offset moved at least one pixel. Only the edge fade is drawn on top each frame with `AlphaBlend` (top and bottom bands full width, left and right in between): about 9% of a 4K screen at 64 px, about 34% at 256 px. Pacing uses `DwmFlush` (vsync). While paused or minimised the app blocks waiting for messages.

Arbitrary angles cannot use a pattern brush (the stripe lattice does not line up with the pixel grid). Instead one long line of levels along the stripes is prepared in a small bitmap, four copies shifted by a quarter pixel each (rebuilt only when the angle step, widths or colours change, about 1 ms). Each frame copies one row (one column when the stripes are nearly vertical) with `BitBlt` from the right place in that line. That is 2160 to 3840 `BitBlt` calls per 4K frame, about the same amount as painting the screen once. The phase error is at most 1/8 px and no pixel is computed. It redraws when the phase moved 1/8 px or the farthest corner moved 0.5 px, so even slow rotation is smooth. Drawing is direct, so tearing is possible.

The FPS readout just counts (`QueryPerformanceCounter`, once a second). **Under Wine on a virtual display (Xvfb) it reads 60** (the interval Wine's `DwmFlush` waits; where `DwmFlush` returns at once the app sleeps 7 ms instead, which would read about 140). On Windows it should follow the monitor refresh rate; not verified on real hardware.

Tested under Wine and a virtual display only. CPU at 4K (3840x2160) under Wine, 100% = one core, the exe process alone (Xvfb is another 4 to 14%): fixed stripes about 8% at 10 px/s, 29% at 600 px/s, 48% with edge fade 64 px, 76% with 256 px, anti-alias adds nothing. Rotation: about 34% at 0.5 °/s, 59% at 90 °/s. Slow random change: about 35%. These are dominated by sending the drawn image to X11 and say nothing about Windows. No measurement on a real old PC yet. (The v1.1.0 README gave CPU figures about 10 times too high because of a unit error in the measuring script; corrected here.)

## Build and test

```
./build.sh          # build/StripeTester.exe (llvm-mingw)
tests/run.sh        # unit tests: pixel rule, tile seams, brush origin, region split (native cc)
tools/run_shots.sh  # Wine + Xvfb screenshots of each mode, checked pixel by pixel by tools/verify.py and tools/verify_aa.py
tools/fs_test.sh    # full screen shows no settings, every way back works (xdotool, needs xfwm4)
tools/run_rot.sh    # rotation, slow random change, FPS readout (pause, then fit the stripes)
```

`tools/verify.py` does not use the C code: it checks that a screenshot has only the two colours, matches the stripe rule (angle, widths, period) for some phase, and that the shot taken 3 s later is the first one moved the right way. `tools/verify_aa.py` checks that the level of every anti-aliased pixel matches the spec (box-filtered ramp), that with white priority every pixel of a white band is 255, and that the edge fade leaves the centre as the plain pattern with the mixed colour at the edges. `tools/fs_test.sh` checks that a full-screen capture is stripes only (no settings window, no cursor) and that Esc, double-click, S and right-click return to the window with the settings. `tools/run_rot.sh` pauses the rotating pattern with Space and fits the screenshot with an angle and a phase (`tools/verify_rot.py`); every pixel that disagrees with the rule must lie within 0.3 px of a stripe edge (measured worst case 0.22 px). For the FPS readout, a full-screen capture must be pure stripes outside the label box (`tools/purecheck.py`). Split mode was checked by eye.

## Limits

- Tested on Wine only, not on real Windows 11.
- Anti-alias does not make the motion smooth (the boundary shading is fixed; stripes move in whole pixels).
- Anti-alias and edge fade do nothing in two-colour mode.
- Rotation and pivot motion stop while split.
- Only the motion of the Android modes was ported; the slow hue drift and the like were not.
- If the window moves between monitors with different scaling, the settings window keeps the scale it was created with.
- GDI drawing: nothing shows over exclusive full-screen games.

## Screenshots

| | |
| --- | --- |
| ![two colours](docs/ui-two.png) | ![144 DPI settings](docs/ui144.png) |
| ![split](docs/split.png) | ![split, two colours](docs/split-two.png) |
| ![anti-alias and edge fade settings](docs/ui-aa.png) | ![edge fade](docs/fade-ui.png) |
| ![random change](docs/ui-auto.png) | |
