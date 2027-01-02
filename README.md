# SPY ARROW

矢印の上を歩く監視ロボットをかわして、決められた手数で扉までたどり着くパズルゲームです。
C言語と[raylib](https://www.raylib.com/)で作っています。

## 遊び方

- スパイは1手で上下左右に1マス動きます。その場にとどまることはできません。
- ロボットは、いるマスの矢印の向きに同時に1マス動きます。
- 動いたあとに赤いマスにいると、見つかって失敗です。
- 自分がいるマスの矢印を反転できます。手数は使いませんが、回数に限りがあり、同じマスは1回だけです。盤面の外を向く反転はできません。
- 残り手数が0になる前に扉に着けばクリアです。

| ロボット | 見える範囲 |
| --- | --- |
| 十字ロボット | 上下左右の1マス |
| 矢印ロボット | いるマスの矢印の先すべて |
| 斜めロボット | 斜めの1マス |
| 回転灯 | 光の先すべて。動かず、1手ごとに光が時計回りに回る |

どのロボットも、自分のいるマスは見えています。

## 画面の流れ

タイトル画面から「はじめる」を選ぶと、ステージ選択に進みます。1つのSTAGEは最大6問です。

- STAGE 2は、STAGE 1の問題をすべてクリアすると開きます。
- STAGE 3からは、1つ前のSTAGEの問題を3つクリアすると開きます。

クリア記録と設定は、ゲームと同じ場所の`save/`に自動で保存されます。`save/progress.txt`を消すと、最初からになります。

## 操作

メニューは矢印キーで選び、Enterで決定、Escで戻ります。マウスでも選べます。プレイ中は画面右のボタンでも操作できます。

| キー | 動き |
| --- | --- |
| 矢印キー / WASD | 移動 |
| F / Space | 反転 |
| Z / X | 戻す / 進む |
| R | 最初から |
| H | ヒント |
| Shift(押している間) | 矢印だけを表示 |
| Enter | クリア後に次へ進む |
| Esc | メニュー |

## 動かし方

macOS:

```
xcode-select --install
make run
```

`xcode-select --install`はCコンパイラとmakeを入れるコマンドで、最初の1回だけ必要です。raylibは`make`が自動で`vendor/`にダウンロードします。

Linux(raylib 4.0以降が必要):

```
make run
```

Linuxでraylibが標準の場所にないときは、`include`と`lib`があるフォルダを指定します。

```
make run RAYLIB_DIR=/path/to/raylib
```

問題を選んで始めるときは、`./spy_arrow 2-1`のように番号を付けます。

## テスト

```
make test
```

ルールの動き、保存と読み込み、STAGEの開放条件を確かめます。`stages/`の全問題について、答えの手順でクリアできることと、解が1つだけであることも確かめます。

## フォルダの中身

| 場所 | 内容 |
| --- | --- |
| `src/game.c` | ルールと判定 |
| `src/stage.c` | 問題ファイルの読み込み |
| `src/stage_list.c` | 問題の一覧 |
| `src/progress.c` `src/settings.c` `src/save_file.c` | クリア記録、設定、ファイルへの保存 |
| `src/main.c` | 起動と画面の切り替え |
| `src/title_screen.c` `src/select_screen.c` `src/play_screen.c` `src/settings_screen.c` | 各画面 |
| `src/board_view.c` `src/menu.c` | 盤面の表示、縦に並ぶメニュー |
| `src/ui.c` `src/text.c` `src/sprite.c` | ウィンドウとボタン、日本語と英語の文字、画像 |
| `stages/` | 問題ファイル |
| `assets/` | 画像とフォント |
| `tests/` | テスト |

## 問題の追加

`stages/`に`3-1.txt`のような名前で置くと、自動で読み込まれます。番号は続きにします。1つのSTAGEに置けるのは6問までです。

```
# Stage 1-1
turns 5
flips 0
board
RRDRL
RLDUD
DDLLL
RURLU
spy 3 2
door 0 0
robot plus 1 2
answer LLUUU
```

- `board`は1文字が1マスで、`U` `D` `L` `R`が矢印の向き、`.`はマスなしです。
- 位置は行、列の順で、0から数えます。
- `robot`の種類は`plus` `arrow` `diagonal` `lamp`です。`lamp`だけ、最後に光の向きを書きます。
- `answer`は`U` `D` `L` `R`が移動、`F`が反転です。

## フォント

[DotGothic16](https://github.com/fontworks-fonts/DotGothic16)(SIL Open Font License 1.1)
