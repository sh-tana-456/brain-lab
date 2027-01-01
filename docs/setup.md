# PW-SH3 自作U-Boot 設定ガイド

## 起動ロゴと Brain Setup Utility

![標準の起動ロゴ](logo.png)

起動時に約1.5秒表示します。任意のキーでスキップできます。コマンド画面から `brainmenu` で戻ったときは再表示しません。

好きな画像を表示するには、起動用SDの第1パーティション（FAT）の直下に、`edsa3exe.bin` と並べて **`logo.jpg`** を置きます。`logo.jpeg` も使えます。両方あるときは `logo.jpg` が優先です。画像の変更だけなら再ビルドは不要です。

- 推奨は横854×縦480ピクセルのベースラインJPEG（1 MiB以下）です。プログレッシブJPEGは非対応です。スマートフォンの写真は向きを確定して書き出してください。
- 小さい画像は中央に等倍表示します。大きい画像は収まるまで縦横を1/2、1/4、1/8に縮小し、余白を黒にします。幅4,096、高さ3,840ピクセルを超える画像は対象外です。
- 画像がない場合や読み込みに失敗した場合は内蔵ロゴを使います。画像を外すにはSD上の両方のファイル名を変更します。
- デコードには [TJpgDec R0.03](https://elm-chan.org/fsw/tjpgd/00index.html) を使用しています。起動時に読み込むため、信頼できる画像を使ってください。

![Bootタブ](boot.png)

## 設定の選択とロゴのオン・オフ

![UIフォントの選択](popup.png)

Setupで Boot logo を選び、Enterで一覧を開きます。上下で Enabled（表示）または Disabled（非表示）を選び、Enterで確定します。Escで一覧を閉じると選択前の値に戻ります。Setupで左右キーで別タブへ移動すると適用されます。

## SDへの設定保存

Setup または Advanced から左右キーで別タブへ移動すると、変更がある場合またはDで初期化した場合にSD直下の `BRNSETUP.INI` に全6項目を保存し、読み戻して確認します。EscでSetupを抜けると変更を破棄します。Dで初期値に戻した場合も左右キーで適用します。Disabledでは次回起動からJPEGと内蔵ロゴの両方を省略します。

```ini
[Brain]
console_font=8x16
ui_font=12x24
start_item=console
boot_logo=enabled
startup_script=disabled
startup_script_file=AUTOEXEC.CMD
```

- フォントは `8x16`、`12x24`、起動時の選択位置は `windows_ce`、`console`（U-Boot Command Console）、`linux`、`apps`、ロゴは `enabled`、`disabled` です。
- 手動編集はUTF-8（BOMなし）、1023バイト以内、上記の大文字小文字で全項目を1回ずつ記述します。保存時にコメントは消えます。
- `BRNSETUP.INI` は専用ファイルです。書式が不正な場合は初期値で起動します。保存時は以前の内容に関係なく上書きします。D は現在のタブの設定だけを初期値に戻します。左右キーで保存します。Escで取り消せます。

## Tools で内蔵ストレージを調べる

Boot から左キーで Tools を開きます。右キーで Boot に戻ります。

![Tools の表示例。テスト用の仮想データ](tools.png)

- **Scan internal eMMC** で Enter を押すと、内蔵 eMMC（mmc 0）のユーザー領域を先頭から読みます。128 KiB ごとに処理し、Esc または Q で中断できます。電源に余裕のある状態で実行してください。
- 512 バイト境界で FAT16、FAT32、exFAT、MBR、Windows CE ROM の目印を探します。結果は候補で、ファイルシステムの正常性や用途は確定できません。256 件に達するか読み取りに失敗すると停止します。
- N / P で次・前の 5 件を表示します。L → Y で SD 直下の `DIAG.TXT` を作成または上書きします。中断した場合も保存できます。状態、処理済みセクタ数、総セクタ数、候補の LBA（16 進数）と種類を記録します。再スキャンや再起動で未保存の結果は消えます。
- **Reset** で Enter → Y を押すと U-Boot の `reset` を実行します。Y 以外で取り消します。

## Startup Script で起動時にコマンドを実行する

![Advanced タブで有効にした例](advanced.png)

Boot から右キーを2回押して Advanced を開きます。Startup Script File で Enter を押すと、既定の `AUTOEXEC.CMD` と `STARTUP.CMD` から選べます。

1. 信頼できる起動 SD の直下に `AUTOEXEC.CMD` を用意します。[前回の3セクタを読む例](AUTOEXEC.CMD) は通常の `LOGnnn.TXT` に出力します。ビルド時には自動コピーされません。
2. Advanced → Startup Script → Enabled を選んで Enter で確定し、左右キーで適用します。初期値は Disabled です。
3. 次の起動時に Startup Script の表示中に任意のキーを押すと、その回だけスキップします。2 秒待つと順に実行します。コンソールから `brainmenu` で戻っても再実行しません。

ファイルは BOM なしの ASCII で 1023 バイト以内、1 行に 1 コマンドを記述します。LF と CRLF に対応します。空行と先頭が # または ; の行は無視します。エラーで後続行を中止します。サンプルが途中で止まった場合はコンソールで `mmc dev 1` と `logsave` を実行してください。Startup Script は通常の U-Boot 権限で動くので、書き込みコマンドや再起動ループを招く reset を入れないよう注意してください。

## Infoとログ保存

BootでIを押すとInfoを開きます。Rで再取得、EscでBootに戻ります。CPUとSoCの名称、画面仕様はボード定義です。クロック、RAM、起動時間、入力、初期化済みのストレージ容量はU-Bootの値です。表示例の数値はホストテスト用です。ビルド日時は再現用の固定値です。

![Info](info.png)

U-Boot Command Consoleで次のように使います。

~~~text
logstart
brain
clocks
mmc list
mmc dev 0
mmc info
mmc part
fatls mmc 0:1 /
logsave
~~~

logstartから最大約64KiBを記録します。logsaveで記録を止め、起動SD直下のLOG001.TXT〜LOG999.TXTの最初の空き番号に保存します。保存に失敗したらlogsaveで再試行します。logstartを再実行すると以前の記録は消えます。記録には入力エコーも含まれるため公開時は内容を確認してください。

## Appsから起動する

BootのAppsを選んでEnterを押すと、SDの第1パーティション直下にある.appファイルを名前順に表示します。拡張子を除いて英数字1〜8文字の名前が対象です。ディレクトリは検索しません。起動時に既存のappコマンドで形式とCRCを検査します。自分で用意した信頼できるアプリを使用してください。

![アプリ一覧](apps.png)

上下で移動、Enterで実行、Rで再読込、EscまたはQでBootに戻ります。付属のhelloとpairsはQで終了すると一覧に戻ります。SetupのStart itemでAppsを選ぶと次回の初期選択になります。

## 文字を大きくする

1. Bootで **→** を押し、Setupに切り替えます。コマンド画面にいる場合は先に `brainmenu` を実行します。
2. 上下キーで **Console font** を選び、Enterで一覧を開き、上下でサイズを選んでEnterで確定します。右側のItem Help欄でプレビューを確認できます。
3. メニュー、右側の説明、画面下端のキーガイドは **UI font** でまとめて変更します。
4. **←** で変更を適用してBootに戻ります。**U-Boot Command Console** を選ぶと、変更した文字サイズでコマンドを入力できます。

![SETUPで12×24を選択したプレビュー](setup.png)

設定は再起動後も維持されます。内蔵ストレージには書き込みません。

| 項目 | 選択肢 | 標準の初期値 |
| --- | --- | --- |
| Console font | 8×16（106列30行）、12×24（71列20行） | 8×16 |
| UI font | 8×16、12×24 | 12×24 |
| Start item | Windows CE、U-Boot Command Console、Linux、Apps | U-Boot Command Console |
| Boot logo | Disabled、Enabled | Enabled |
| Startup Script | Disabled、Enabled | Disabled |
| Startup Script File | AUTOEXEC.CMD、STARTUP.CMD | AUTOEXEC.CMD |

**Start item** は最初にカーソルを合わせる項目です。自動起動はしません。

## キー操作

| 操作 | 起動メニュー | SETUP |
| --- | --- | --- |
| ↑ / ↓ または K / J | 起動先を選択 | 設定項目を選択 |
| ← / → または Tab | 左でTools、右またはTabでSetup | 適用後、左でBoot、右またはTabでAdvanced |
| 決定（Enter） | 選択した環境に進む | 一覧を開く・選択を確定 |
| ↑ / ↓（一覧表示中） | — | 候補を選択 |
| S | SETUPを開く | — |
| D | — | 現在のタブをビルド時の初期値に戻す。左右キーで適用 |
| Q | コマンド画面に移動 | 変更を破棄して戻る |
| 戻る（Esc） | — | 変更を破棄して戻る |

## 起動先

- **U-Boot Command Console** では `help` でコマンド一覧、`brain` で本体情報を表示します。`keytest` はキーの押下と解放を表示し、Qで終了します。`cls` で画面を消去します。
- **Windows CE** では案内画面が出たらSDカードを抜き、Yで再起動します。カードを挿したままだと再びU-Bootが起動します。Y以外のキーでメニューに戻れます。
- **Linux** にはSDの第1パーティション（FAT）に `zImage` と `imx28-pwsh3.dtb`、第2パーティション（ext4）にDebianのルートファイルシステムが必要です。U-Bootだけを入れたカードでは起動できません。

## ビルドと初期値

[README](../README.md) の手順でビルドした build/edsa3exe.bin をSD直下にコピーします。普段の設定変更はSetupから行います。ビルド時の初期値を変える場合は次の例のように指定します。

~~~sh
make firmware BRAIN_FONT=12 BRAIN_MENU=2 BRAIN_FIRST=1
~~~

BRAIN_FONT は8または12、BRAIN_MENU は2（8×16）または3（12×24）です。BRAIN_FIRST は0から順にWindows CE、コンソール、Linux、Appsを指します。保存済みの設定が優先されます。

## フォントを拡大しても文字化けしない仕組み

**元の文字データは8×16のまま、画面に描くときだけ拡大します。** 文字の大きさを変えたいときはSETUPか、上記のビルド変数を使います。`include/video_font_data.h` の `VIDEO_FONT_WIDTH` と `VIDEO_FONT_HEIGHT` は8と16のままにしてください。

### ヘッダーの数値だけを変えると何が起きるか

PW-SH3では `include/configs/pwsh3.h` で共通設定の `CONFIG_VIDEO_FONT_6X11` を解除し、`include/video_font.h` 経由で標準の8×16ビットマップを選んでいます。文字の形は `video_fontdata[]` に格納されています。1行は8ビット（1バイト）、1文字は16行（16バイト）です。

例えば、ある行のデータが `0x3C` なら、左から順に次のように描きます。1が文字色、0が背景色です。

```text
ビット       0 0 1 1 1 1 0 0
等倍         · · ■ ■ ■ ■ · ·
横2倍        ·· ·· ■■ ■■ ■■ ■■ ·· ··
```

`drivers/video/cfb_console.c` の `video_putchar()` では、次の式で文字データの先頭を探します。

```c
const u8 *glyph = video_fontdata + c * VIDEO_FONT_HEIGHT;
```

例えば `A` の文字コードは65です。

| 高さの定義 | 読み出し開始位置 | 結果 |
| --- | --- | --- |
| 16 | 65 × 16 = 1,040バイト目（先頭を0とする） | Aの先頭 |
| 24 | 65 × 24 = 1,560バイト目 | 元の配列では文字コード97の9行目 |

高さだけを24にすると、読む位置が変わり、複数の文字の断片が混ざります。幅だけを変えた場合も、1行に格納された8ビットは増えません。文字を置く間隔と実際に描く幅が合わなくなります。

### SETUPからコンソールに反映されるまで

1. `firmware/menu/bootselect.c` の `edit_setup()` が選択値を一時的に保持し、左右キーかTabで戻るときに `settings[]` に反映します。
2. コンソールに移るときに `brain_set_font(8 + settings[TEXT_SIZE] * 4)` を呼びます。選択値0、1がそれぞれ幅8、12になります。
3. `drivers/video/cfb_console.c` では、画面上で1文字に使う領域を `CELL_W = cell_width`、`CELL_H = cell_width * 2` として扱います。カーソル、折り返し、行の消去、スクロールにもこの寸法を使います。

8×16では標準の描画処理を使います。12×24では、描画先の各ピクセルから元の8×16のどの点を読むかを逆算します。これを**最近傍法**といいます。次は実装の計算を読みやすく書き直したものです。

```c
// x, y は拡大後の文字の左上を (0, 0) とした座標
int src_x = x * 8 / CELL_W;
int src_y = y * 16 / CELL_H;
u8 bits = glyph[src_y];
dst[x] = (bits & (0x80 >> src_x)) ? fgx : bgx;
```

例えば12×24の右下 `(11, 23)` は整数除算で元の `(7, 15)` に対応します。12×24は1.5倍なので、線によって太さが少し異なる場合があります。

### 起動メニューの文字は別に設定する

`firmware/menu/menu_graphics.h` の `text_cells()` は、元の8×16の文字をUIフォントの幅に合わせて描きます。項目の高さは文字の高さ＋2ピクセルです。行間の追加余白はなく、8×16では18ピクセル、12×24では26ピクセルごとに並びます。

### 変更後の確認

コンソールで `cls` を実行し、左上にプロンプトが戻ることを確認します。続いて `help` を実行して、最下行までの表示とスクロールを確認します。`brainmenu` で起動メニューに戻ると、Sで別のサイズも試せます。
