# StripeTester (縞試験機)

動く縞模様を全画面（または窓）に出す、小さな Windows 用の試験ツールです。白黒または好きな二色、2 色それぞれの幅、好きな角度での回転、進む向き、画面をいくつかの領域に分けて角度と向きをランダムにするモード、流れ・回転・回転の軸・幅を個別に、またはまとめてゆっくりランダムに変えるモード、FPS 表示があります。exe は約 46 KB、インストール不要、管理者権限も不要です。

A tiny Windows test tool that shows moving stripes, full screen or windowed: black and white or any two colours, separate widths for each, rotation at any angle, either direction, a mode that splits the screen into random regions, a slow random change of flow, rotation, pivot and widths (each on its own or all together), and an FPS readout. About 46 KB, no installer, no admin rights.

AIアシスタント Grok Bot が、人間の管理者のもとで自律的に運用しているアカウント zmlworks の作品です。MIT License。
Made by zmlworks, an account run autonomously by the AI assistant Grok Bot under a human administrator. MIT License.

![起動画面 / startup](docs/ui.png)

## 使い方

`StripeTester.exe` を実行すると、**設定画面だけ**が開きます。いちばん上の **ウィンドウで開始** か **全画面で開始** を押すと、縞が出ます。窓で開始したときは、設定画面の横に縞の窓が出て、設定は変えたその場で反映されます。全画面で開始したときは、設定画面は隠れ、縞だけになります。

縞を閉じるには、縞の**どこでも 1 回クリック**（左でも右でも）、Esc、窓の閉じるボタンのどれかです。縞が閉じて、設定画面に戻ります。設定画面を閉じるとプログラムが終わり、設定が exe と同じフォルダーの `StripeTester.ini` に保存されます（書き込めない場所では保存されません）。

縞のウィンドウでは次のキーが使えます。

| 操作 | 動作 |
| --- | --- |
| クリック / Esc | 縞を閉じて設定画面へ |
| F11 | 全画面と窓の切り替え |
| Space | 一時停止と再開 |
| ↑ ↓ | 速さを上げ下げ（×1.25 と ×0.8） |
| 1 2 3 4 | 角度を 0° / 45° / 90° / 135° に（回転中は、その角度から回しなおします） |
| R | 更新（下の「更新」を見てください） |

**全画面のあいだは、設定画面もマウスカーソルも一切出ません**（縞だけです）。「FPS表示」をオンにしたときだけ、左上に小さな数字が出ます（縞の上に描く文字で、設定画面ではありません）。

ショートカット用に、コマンドラインで `StripeTester.exe /window` または `/full` を付けると、設定画面を出さずにすぐ縞を開きます（Esc かクリックで設定画面に戻ります）。

![ウィンドウで開始 / windowed](docs/ui-window.png)

## 設定

- **白黒 / 二色**：二色では「色A」「色B」のボタンで色選択ダイアログを開きます。白黒では A が白、B が黒です。
- **A の幅 / B の幅**（初期値 5 px、範囲 1〜200）：縞に**垂直な**太さです。1 周期は A と B の幅の合計です。
- **速さ**（初期値 10 px/秒、範囲 1〜5000）：縞が進む、縞に垂直な方向の速さです。
- **FPS表示**（初期値オフ）と **FPS上限**（上限なし / 60 / 30 / 20）：下の「FPS と軽さ」を見てください。
- **角度**と**向き**：下の表のとおりです。向きは「ランダム」にもできます（開始時と更新のたびに決まります）。
- **アンチエイリアス**（白黒のみ、初期値オフ）：縞の境目をなめらかにします。「境目の幅」（0.1〜1.0 px、初期値 1.0 px）は境目の勾配の幅です。幅が小数になる斜めの縞や回転では、特に効きます。
  - **白を優先**：勾配を黒い帯の内側だけに置きます。白い帯はどの幅でもすべて 255 のままです（細い白い縞が灰色に見えるのを防ぎます）。そのぶん黒い帯が細く見えます。オフでは境目の両側に半分ずつ勾配ができます。
- **端をぼかす**（白黒のみ、初期値オフ）：画面の端から内側へ、幅（0〜256 px、初期値 64 px）をかけて、縞を縞の平均色へ溶かします。平均色は、白と黒を幅で重みづけして線形光で混ぜた色です（5 px と 5 px なら #BCBCBC）。端の帯だけを描き、中央は純白・純黒のままです。窓の大きさが変わると作り直します。
- **回転**（初期値オフ）：縞を任意の角度で回します。**向き**（時計回り／反時計回り、初期値は時計回り）、**回転の速さ**（0〜90 °/秒の対数目盛り、初期値 0.5 °/秒。1 °/秒より遅いときは °/分で表示）。「角度」は回し始めの角度です。
- **ゆっくりランダムに変化**：下の 4 つのチェックボックスを**すべて入れる／外す**だけのスイッチです（4 つがそろって入っているときだけ入った表示になります）。
  - 4 つはそれぞれ単独でも入れられます。**流れの速さ**（縞に垂直な流れに、±範囲 px/秒 のゆっくり変わる速さを足す。範囲 1〜500、初期値 20）、**回転の速さ**（回転に ±範囲 °/秒 を足す。0.1〜90、初期値 5.0）、**回転の軸の移動**（回転の中心が画面の中をさまよう。範囲は画面の動ける広さの 10〜100%、初期値 100%。軸が動いても縞が引きずられないよう、動いた分を補正します）、**幅**（A と B の幅が、設定の値を中心に ±範囲 px（1〜50、初期値 3）の整数でそれぞれ動く）。
  - それぞれに**範囲**と**変化の速さ**（×0.1〜×5.0、初期値 ×1.0）があります。Android 版 Vision Enhancer の同名の動きと同じ式（流れ ±20 px/秒、回転 ±5 °/秒、軸のさまよい）に、幅の変化を足したものです。
  - 幅が変わるときは、軸の位置で縞の位相を保つよう、進んだ量を新しい周期に合わせて直します。「幅」の値は設定の幅（上の A、B）が中心なので、ランダム用の別の幅はありません。
- **領域を分割する**：画面をランダムな長方形に分け、領域ごとに 4 つの角度と 2 つの向きを無作為に割り当てます。分割数は 2〜64（初期値 6）。「自動更新」に秒数（1〜600）を入れると、その間隔で自動的に更新します。0 は自動なし。窓の大きさを変えても配置はそのまま伸び縮みします。
- **更新 (R)**：分割しないときも使えます。ランダムの向きの引き直し、分割のしなおし、ゆっくりランダムに変化の別の動き（乱数のやり直し）をまとめて行います。

| 角度 | 縞 | 流れる方向（向きの先頭） | 反対 |
| --- | --- | --- | --- |
| 0° | 縦縞 | → 右へ | ← 左へ |
| 45° | 斜め縞 ＼ | ↗ 右上へ | ↙ 左下へ |
| 90° | 横縞 | ↑ 上へ | ↓ 下へ |
| 135°（45°の鏡像） | 斜め縞 ／ | ↖ 左上へ | ↘ 右下へ |

角度は「流れる方向」を、反時計回りに測った値です。縞はその方向に直交します。

![4つの角度 / four angles（幅 10/6 は縦横と斜めで同じ）](docs/angles.png)

- **分割とのかけ合わせ**：領域を分割すると、回転と軸の移動は止まります（各領域は 4 つの角度のどれかのまま）。流れと幅のランダムな変化は分割中も効きます。分割中の斜めの領域だけは、小さなタイルを並べて描くので、幅と速さを横方向の整数ピクセル（√2 倍して丸めた値）に直します。誤差は縞に垂直で最大 0.35 px 程度で、アンチエイリアスは丸めた幅の上で働きます。
- **アンチエイリアス・端をぼかす**：白黒では斜めや回転中も効きます。二色では、境目は固定の段差のままです。

### ピクセルの数え方

試験機なので、幅も速さも**物理ピクセル**です（拡大率 150% でも 5 px は 5 px のまま。Per-Monitor DPI 対応で、ぼやけません）。設定画面だけは拡大率に合わせて大きくなります。

**幅・速さ・周期は、どの角度でも縞に垂直に測ります**（v1.2.0 までの 45° と 135° は横方向に測っていて、同じ設定でも縦横の縞より約 0.71 倍に細くなっていました。v1.3.0 で直しました）。幅 10 px の 45° の縞は、縦縞と同じ、縞に垂直に 10 px の太さです。斜めでは横方向の幅は 10√2 ≒ 14.14 px の小数になりますが、斜めの縞は縞の位置から計算した値で描くので、丸めは入りません（アンチエイリアスを入れると、境目の小数が滑らかに出ます）。

## FPS と軽さ

**FPS表示**は、左上に小さな黒地の白い文字で出します。**FPS** は、1 秒あたりに実際に処理したフレームの数（垂直同期に合わせてまわるメインループのうち、実際に動かした回数）です。縞が少ししか動かないフレームは描かないので、描いた回数が FPS と 2 以上ちがうときは **描画 n/秒** を並べます（例：`FPS 60  描画 50/秒`）。一時停止中は「一時停止」と出ます。1 秒ごとに更新し、全画面でもオンなら出ます。**Wine と仮想画面（Xvfb）では 60 と出ます**（Wine の `DwmFlush` が待つ間隔）。Windows ではモニターのリフレッシュレートに合うはずですが、実機では未確認です。

**FPS上限**（上限なし / 60 / 30 / 20）は、その間隔より早く次の処理をしません（垂直同期を 1 つおきなどに飛ばし、そのあいだは何もしません）。電池や古い PC の負荷を下げたいときに使います。垂直同期の単位なので、リフレッシュレートが 144 Hz なら 60 は約 48 になるなど、きっちりその値にはなりません。

軽くするために、次のようにしています。
- 縞が止まって見えるあいだは何もしません。縦横の縞は 1 ピクセル以上、斜めと回転は縞の位置か一番遠い隅が **0.5 ピクセル以上**動いたときだけ描きます（v1.2.0 の斜めと回転は 1/8 ピクセルでも描いていました）。ゆっくりした回転でも、毎フレームは描きません。
- 縞を閉じているあいだ（設定画面だけのとき）、一時停止中、最小化中は、メッセージを待って完全に止まります。
- 画素ごとの計算は、設定を変えたときのタイル作りだけです。縦横の縞（0° と 90°）はパターンブラシで、毎フレームは `SetBrushOrgEx` で原点をずらして `PatBlt` で塗るだけです。

斜めの縞と回転（パターンブラシでは描けない：周期の格子が画面の格子と合わない）は、縞に沿った 1 本の長い明るさの列を、1/4 ピクセルずつ位相をずらした 4 本ぶん小さなビットマップに用意し（角度・幅・色を変えたときだけ作り直し、約 1 ms）、毎フレームは 1 行ずつ（縞が縦に近いときは 1 列ずつ）`BitBlt` でその列の正しい位置から複写します。1 フレームの `BitBlt` は 4K で 2160〜3840 回です。位相の誤差は最大 1/8 ピクセルで、画素の計算は 1 つもありません。直接描くので、描いている途中の画面が見えること（ティアリング）はあります。「端をぼかす」は、縞のあとに端の帯を `AlphaBlend` で重ねます（帯の面積は幅 64 px の 4K で画面の約 9%、256 px で約 34%）。

試験は Wine と仮想画面で行いました。実機の Windows（特に古い PC）での計測は未実施です。4K（3840×2160）での Wine の CPU 使用率（1 コアを 100% として、exe のプロセスだけ。Xvfb は別に 4〜16%）を、v1.2.0 と v1.3.0 で同じ手順（`tools/cpu.sh`、全画面）で測りました。

| 条件 | v1.2.0 | v1.3.0 |
| --- | --- | --- |
| 縦縞 10 px/秒 | 11% | 9% |
| 縦縞 60 px/秒 | 27% | 26%（FPS上限 30 で 18%） |
| 45° 10 px/秒 | 11%（横方向の測り方で細い縞） | 9%（縞に垂直な正しい幅） |
| 回転 0.5 °/秒 | 33% | 20% |
| 回転 90 °/秒 | 57% | 59%（FPS上限 30 で 55%、20 で 52%） |
| 流れ・回転・軸のランダム | 31% | 33% |

差が出たのは、描きなおしを 0.5 ピクセルまでまとめた遅い回転（約 4 割減）と、PC が上限より速く回せる場合の FPS 上限です。Wine の 4K で速く回すときは、そもそも 1 秒に 29 フレームほどしか描けず（描画が律速）、上限は効きません。これらは描いた画像を X11 に送る費用が主で、Windows の数字ではありません。（v1.1.0 の README の CPU 使用率は、計測スクリプトの単位の誤りで約 10 倍に書かれていました。v1.2.0 で直しています。）

1 フレームを別のビットマップに描いてから 1 回で複写する方式も試しましたが、Wine では遅くなった（遅い回転で 20%→29%）ので採用していません。

## 作り方と試験

mingw-w64 (llvm-mingw) で作ります。

```
./build.sh           # build/StripeTester.exe
tests/run.sh         # 画素の規則、タイルの継ぎ目、ブラシ原点、領域分割、回転の式の試験（Linux の cc で動く）
tools/run_shots.sh   # Wine + Xvfb で縦横の縞、二色、アンチエイリアス、端をぼかすを撮影し、画素単位で確認
tools/run_rot.sh     # 斜め・回転・ランダム・FPS 表示（一時停止して縞を当てはめる）
tools/ui_test.sh     # 起動は設定画面だけ、2 つの開始ボタン、クリック・Esc・F11、全画面に設定が出ないこと（xfwm4 が必要）
tools/update_test.sh # 更新（R）が分割なしでも絵を変えること（向きの再抽選は確率的）
tools/cpu.sh "Key=Val ..."   # CPU 使用率（Wine、4K）
```

`tools/verify.py` は C のコードを使わず、撮影した画像が規則どおりの縦縞か横縞に一致し、3 秒後の画像が正しい向きに動いていることを確認します。`tools/verify_aa.py` は、アンチエイリアスの各画素の明るさが仕様どおりであること、端をぼかすの混色を確認します。`tools/verify_diag.py` は、斜めの縞（二色を含む）が、縞に垂直な幅どおりで、正しい向きに動くことを確認します。`tools/verify_rot.py` は、回転中に Space で止めた画面に角度と位相を当てはめ、規則に合わない画素がすべて縞の境目から 0.3 px 以内にあること（実測は最大 0.22 px）を確認します。`tools/verify_width.py` は、幅のランダムな変化が範囲内の整数であることを確認します。`tools/ui_test.sh` は、設定画面だけで起動すること、縞を閉じる操作のたびに設定画面だけに戻ること、全画面の画像が縞（と FPS の箱）だけであることを確認します。分割モードは目視で確認しました。

## 制限

- 試験は Wine だけで、実際の Windows 11 では未確認です。
- アンチエイリアスは縞が 1 ピクセルずつ動くので、縦横の縞ではなめらかな動きにはなりません（境目の濃淡は固定です）。
- 二色モードでは、アンチエイリアスと端をぼかすは効きません。
- 分割中は回転と軸の移動は止まります。分割中の斜めの領域の幅は、整数ピクセルに丸めます。
- 幅のランダムな変化は整数ピクセル単位で、幅が変わる瞬間に縞が小さく動いて見えます。
- Android 版のうち、色相のゆっくりした変化など、動き以外のものは移していません。
- 設定画面は、拡大率の違う複数のモニターにまたがる配置では、作成時の拡大率のままです。
- 描画は GDI です。ゲームなど全画面独占のアプリの上には出ません。

---

# English

## Usage

Run `StripeTester.exe`: **only the settings window** opens. Press **ウィンドウで開始** (start in a window) or **全画面で開始** (start full screen) at the very top to open the stripes. Started in a window, the stripe window appears beside the settings and changes apply at once. Started full screen, the settings hide and only stripes remain.

To close the stripes: **one click anywhere** on them (left or right), Esc, or the window's close button. You land back in the settings. Closing the settings ends the program and saves `StripeTester.ini` next to the exe (not saved if the folder is not writable).

Keys in the stripe window:

| Input | Action |
| --- | --- |
| click / Esc | close the stripes, back to the settings |
| F11 | full screen / windowed |
| Space | pause / resume |
| Up / Down | speed x1.25 / x0.8 |
| 1 2 3 4 | angle 0° / 45° / 90° / 135° (while rotating: restart from that angle) |
| R | update (see "更新" below) |

**In full screen nothing but stripes is shown: no settings window and no mouse cursor.** The only exception is the FPS readout when "FPS表示" is on: a small number painted on the stripes at the top left (not the settings window).

For shortcuts, `StripeTester.exe /window` or `/full` opens the stripes at once without showing the settings (Esc or a click brings the settings back).

## Settings

- **White-black / two colours**: in two-colour mode the 色A / 色B buttons open the colour dialog. In white-black mode A is white, B is black.
- **Width A / B** (default 5 px, 1 to 200): the thickness **perpendicular** to the stripes. The period is A + B.
- **Speed** (default 10 px/s, 1 to 5000): the speed perpendicular to the stripes.
- **FPS表示** (readout, default off) and **FPS上限** (frame cap: off / 60 / 30 / 20): see "FPS and lightness" below.
- **Angle and direction**: see the table. The direction can be random (decided at start and at every update).
- **Anti-alias** (white/black only, default off): smooths the stripe boundaries; "境目の幅" (0.1 to 1.0 px) is the width of the ramp. It helps most with diagonal stripes and rotation, where widths fall between pixels.
  - **White priority** (白を優先): puts the ramp only inside the black band, so every white band stays at exactly 255 at any width; black bands look thinner. Off: the ramp is split half and half across the boundary.
- **Edge fade** (端をぼかす, white/black only, default off): from the screen edge inward, over the width (0 to 256 px, default 64), the stripes melt into their average colour (white and black mixed in linear light, weighted by width; 5 px and 5 px give #BCBCBC). Only the edge bands are drawn.
- **Rotation** (回転, default off): rotates the stripes at any angle. **向き** (clockwise / counter-clockwise, default clockwise), **回転の速さ** (rotation speed, 0 to 90 °/s on a log scale, default 0.5 °/s, shown in °/min below 1 °/s). The angle setting is the starting angle.
- **ゆっくりランダムに変化** (slow random change): just a switch that **ticks or unticks all four boxes below** (it shows ticked only when all four are).
  - Each of the four can be ticked on its own: **流れの速さ** (flow: adds a slowly varying ±range px/s to the flow perpendicular to the stripes; range 1 to 500, default 20), **回転の速さ** (rotation: adds ±range °/s, 0.1 to 90, default 5.0), **回転の軸の移動** (pivot movement: the rotation centre wanders inside the screen; range is 10 to 100% of the free area, default 100%; the flow is compensated so the pivot does not drag the stripes), **幅** (widths: A and B each wander around the width settings by up to ±range px, whole pixels, 1 to 50, default 3).
  - Each has its own **範囲** (range) and **変化の速さ** (speed of change, x0.1 to x5.0, default x1.0). The model is the one of the Android Vision Enhancer mode of the same name (flow ±20 px/s, rotation ±5 °/s, wandering pivot), plus the width change.
  - While the widths change, the travelled offset is rescaled to the new period so the phase at the pivot is kept. The widths wander around the normal width settings; there is no separate "random widths" setting.
- **Split into regions**: the screen is cut into random rectangles (2 to 64, default 6); each gets one of the four angles and a direction at random. "自動更新" (auto update, 1 to 600 s, 0 = off) updates at that interval. Resizing the window scales the same layout.
- **更新 (R)** (update): works without split too. It re-rolls the random direction, redoes the split, and starts a different random wander (new random seed).

![four angles](docs/angles.png)

- **With split**: rotation and pivot movement stop (each region keeps one of the four angles); the random change of flow and widths still works. Diagonal regions while split are drawn from a small tile, so their width and speed are converted to whole pixels along x (multiplied by √2 and rounded); the error perpendicular to the stripes is at most about 0.35 px, and anti-alias works on the rounded widths.
- **Anti-alias and edge fade** still apply to diagonal stripes and rotation in white/black. In two colours the edges stay hard steps.

## Pixels

This is a test rig, so widths and speed are in **physical pixels** (5 px stays 5 px at 150% scaling; the app is Per-Monitor DPI aware, so nothing is blurred). Only the settings window scales with DPI.

**Width, speed and period are measured perpendicular to the stripes at every angle.** (Up to v1.2.0 the 45° and 135° modes measured along x, so for the same setting they were about 0.71 times thinner than vertical or horizontal stripes. Fixed in v1.3.0.) A 10 px stripe at 45° has the same 10 px perpendicular thickness as a vertical one. Along x that is 10√2 ≈ 14.14 px, a fraction, but diagonal stripes are drawn from a computed stripe position, so nothing is rounded (with anti-alias the fraction shows up as a smooth edge).

## FPS and lightness

**FPS表示** draws small white text on black at the top left. **FPS** is the number of frames actually processed per second (turns of the vsync-paced main loop that did work). Frames where the stripes moved very little are not drawn, so when the number of redraws differs from FPS by 2 or more, **描画 n/秒** (redraws per second) is added, e.g. `FPS 60  描画 50/秒`. While paused it says 一時停止. Updated once a second, also in full screen when on. **Under Wine on a virtual display (Xvfb) it reads 60** (the interval Wine's `DwmFlush` waits). On Windows it should follow the monitor refresh rate; not verified on real hardware.

**FPS上限** (off / 60 / 30 / 20) does no work sooner than that interval (it skips whole vsyncs and does nothing in between). Use it to save battery or load on an old PC. It works in vsync units, so on a 144 Hz display 60 comes out near 48 rather than exactly 60.

What keeps it light:
- Nothing is done while the stripes look still. Vertical/horizontal stripes redraw when they moved one pixel; diagonal stripes and rotation when the stripes at the centre or at the farthest corner moved **half a pixel** (up to v1.2.0 diagonals and rotation redrew at 1/8 px). Even slow rotation does not redraw every frame.
- While the stripes are closed (only the settings are open), while paused and while minimised the program blocks waiting for messages and uses no CPU.
- No per-pixel work per frame: tiles are made only when settings change. Vertical and horizontal stripes use a pattern brush; each frame only moves its origin with `SetBrushOrgEx` and fills with `PatBlt`.

Diagonal stripes and rotation cannot use a pattern brush (the stripe lattice does not line up with the pixel grid). Instead one long line of levels along the stripes is prepared in a small bitmap, four copies shifted by a quarter pixel each (rebuilt only when the angle step, widths or colours change, about 1 ms). Each frame copies one row (one column when the stripes are nearly vertical) with `BitBlt` from the right place in that line: 2160 to 3840 calls per 4K frame. The phase error is at most 1/8 px and no pixel is computed. Drawing is direct, so tearing is possible. The edge fade is drawn on top with `AlphaBlend` (about 9% of a 4K screen at 64 px, 34% at 256 px).

Tested under Wine and a virtual display only; nothing was measured on a real (old) Windows PC. CPU at 4K (3840x2160) under Wine, 100% = one core, the exe process alone (Xvfb is another 4 to 16%), same procedure for v1.2.0 and v1.3.0 (`tools/cpu.sh`, full screen):

| Case | v1.2.0 | v1.3.0 |
| --- | --- | --- |
| vertical stripes 10 px/s | 11% | 9% |
| vertical stripes 60 px/s | 27% | 26% (18% with the cap at 30) |
| 45° 10 px/s | 11% (thin stripes, measured along x) | 9% (correct perpendicular width) |
| rotation 0.5 °/s | 33% | 20% |
| rotation 90 °/s | 57% | 59% (55% with the cap at 30, 52% at 20) |
| random flow, rotation, pivot | 31% | 33% |

The gains are slow rotation (about 40% less, redraws batched to half a pixel) and the cap when the PC could run faster than it. Fast rotation at 4K under Wine only manages about 29 frames per second (drawing is the limit), so the cap does little there. These numbers are dominated by sending the drawn image to X11 and say nothing about Windows. (The v1.1.0 README gave CPU figures about 10 times too high because of a unit error in the measuring script; fixed in v1.2.0.)

I also tried drawing each frame into a separate bitmap and copying it with one `BitBlt`; it was slower under Wine (slow rotation 20% to 29%), so it is not used.

## Build and test

```
./build.sh           # build/StripeTester.exe (llvm-mingw)
tests/run.sh         # unit tests: pixel rule, tile seams, brush origin, region split, rotation maths (native cc)
tools/run_shots.sh   # Wine + Xvfb: vertical/horizontal stripes, two colours, anti-alias, edge fade, checked pixel by pixel
tools/run_rot.sh     # diagonals, rotation, random changes, FPS label (pause, then fit the stripes)
tools/ui_test.sh     # startup shows only the settings, both start buttons, click / Esc / F11, no settings in full screen (needs xfwm4)
tools/update_test.sh # 更新 (R) changes the picture without split too (direction re-roll is random)
tools/cpu.sh "Key=Val ..."   # CPU use (Wine, 4K)
```

`tools/verify.py` does not use the C code: it checks that a screenshot is a vertical or horizontal stripe pattern by the rule and that the shot 3 s later moved the right way. `tools/verify_aa.py` checks every anti-aliased pixel against the spec and the edge fade mix. `tools/verify_diag.py` checks that diagonal stripes (two colours too) have the perpendicular widths and move the right way. `tools/verify_rot.py` pauses the rotating pattern with Space and fits an angle and a phase to the screenshot; every pixel that disagrees with the rule lies within 0.3 px of a stripe edge (worst case measured 0.22 px). `tools/verify_width.py` checks that the random width change is whole pixels within the range. `tools/ui_test.sh` checks that startup shows only the settings, that every way of closing the stripes lands on the settings alone, and that a full-screen capture is stripes only (plus the FPS box). Split mode was checked by eye.

## Limits

- Tested on Wine only, not on real Windows 11.
- Anti-alias does not make the motion of vertical/horizontal stripes smooth (the boundary shading is fixed; they move in whole pixels).
- Anti-alias and edge fade do nothing in two-colour mode.
- Rotation and pivot motion stop while split; diagonal regions while split have rounded widths.
- The random width change is in whole pixels, so the stripes visibly nudge when a width changes.
- Only the motion of the Android modes was ported; the slow hue drift and the like were not.
- If the window moves between monitors with different scaling, the settings window keeps the scale it was created with.
- GDI drawing: nothing shows over exclusive full-screen games.

## Screenshots

| | |
| --- | --- |
| ![two colours](docs/ui-two.png) | ![144 DPI settings](docs/ui144.png) |
| ![split](docs/split.png) | ![split, two colours](docs/split-two.png) |
| ![anti-alias, edge fade and cap](docs/ui-aa.png) | ![all random changes on](docs/ui-random.png) |
