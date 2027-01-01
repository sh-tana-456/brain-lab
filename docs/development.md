# ベアメタルC開発

## 最初のプログラム

WSL または Linux のリポジトリ直下で実行します。GNU Make と ARM 用 GCC、binutils を使います。Ubuntu でベアメタル用だけを導入する場合は `sudo apt install make gcc-arm-none-eabi binutils-arm-none-eabi` で準備できます。U-Boot のビルドには別途 [Dockerfile](../Dockerfile) の依存関係が必要です。

~~~sh
make baremetal
~~~

標準ビルドは付属サンプルだけを対象にし、build/bars.arm を生成します。

## 別リポジトリで開発する

brain-lab と同じ階層に vvvf を置いた例です。vvvf 直下に main.c を用意し、vvvf 側で次を実行します。

~~~sh
cd ~/Dev/vvvf
make -f ../brain-lab/baremetal/Makefile PROJECT=. NAME=vvvf
~~~

生成先は vvvf/build/ です。vvvf 側の .gitignore に /build/ を追加してください。brain-lab の startup.S、linker.ld と lib/ を参照するので、ファイルの複製は不要です。再現性が必要な場合は vvvf 側のサブモジュールとして brain-lab を固定し、上の Makefile のパスを合わせます。

プログラムは main.c の int main(void) から始めます。同じディレクトリの C ファイルもリンクします。NAME は半角英数字1〜8文字にしてください。ツールチェーンは arm-none-eabi- を優先し、なければ arm-linux-gnueabi- を使います。`make baremetal CROSS=arm-none-eabi-` で指定もできます。コンパイルは freestanding で、標準ライブラリや OS は使いません。

`build/vvvf.elf` はシンボル付きの調査用です。`build/vvvf.arm` は objcopy -O binary の出力そのもので、独自ヘッダや API テーブルはありません。起動用の .bin と区別するために拡張子を .arm にしています。

## 起動と終了

[起動元に合わせて配置](../README.md#ベアメタルプログラムを起動する)し、Boot → Bare Metal から実行します。SD 版と内蔵版で同じ .arm を使えます。サンプル bars.arm は画面に8色の縦帯を表示して待機します。終了時は本体をリセットしてください。Windows CE から起動する場合も、プログラム実行中に Windows CE のサービスは利用できません。

## 起動時の状態

- ARM926EJ-S、ARM 命令、リトルエンディアン、ソフトウェア浮動小数点を使用します。
- U-Boot が DRAM と LCD を初期化します。Bare Metal は 4 バイト〜2 MiB のファイルを 0x42000000 に読み、読み込み完了を確認します。内容や機種の照合はしないため、自分で用意したコードだけを実行してください。
- キャッシュを同期し、U-Boot の cleanup_before_linux() で割り込みとキャッシュを停止して先頭へジャンプします。周辺機器はリセット直後の状態とは異なります。
- `baremetal/startup.S` が SVC モードで IRQ と FIQ をマスクし、SP を 0x42200000 に設定して BSS をゼロクリアします。初期値付きデータは実行位置にロード済みです。main が return すると無限ループに入ります。
- `baremetal/linker.ld` はコード、データ、BSS を含む 2 MiB の上端にスタック用の 64 KiB を確保します。割り込みを使う場合はベクタ、各モードのスタック、割り込みコントローラと周辺機器を初期化してから有効化してください。

## LCD を使う場合

`lib/lcd.h` は任意です。i.MX28 の LCDIF_CUR_BUF（0x80030040）から表示中のフレームバッファを取得します。画面は 854 × 480、RGB565 です。左上の1画素を赤くする例です。

~~~c
#include "lcd.h"

int main(void)
{
    volatile uint16_t *fb = lcd_pixels();
    if (fb)
        fb[0] = 0xf800;
    for (;;)
        ;
}
~~~

表示中のメモリへ直接書くため、描画途中の画面が見えることがあります。GPIO やタイマーだけを使うプログラムではこのヘッダを省けます。

## テスト

`make preview` はサンプルのエントリ位置、ホスト上でのメニュー操作と読み込み処理を確認し、build/menu にプレビューを生成します。ARM へのジャンプはホストテストでは模擬します。LCD の動作は実機で確認してください。

## 内蔵ストレージの探索

内蔵 eMMC（mmc 0）の探索は `firmware/menu/internal_storage.h` が担当します。初回は次の順で候補を調べます。

- Tools で今回検出した FAT16 の位置を調べ、次に起動 SD 直下の `DIAG.TXT` から FAT16 の行を読みます。診断結果は候補の位置にだけ使い、毎回実際の管理情報とフォルダを確認します。
- 候補が使えない場合は、1 MiB ごとの先頭 8 KiB を調べます。実機で観測した形式は、最初の表の第1項目が拡張領域を指し、その先の表の第1項目がボリュームを指す構成です。各表の LBA に相対セクタ数を加え、範囲内か確認します。内側の種別が 0x0B でも BPB が FAT16 の場合があります。
- この境界配置は機種共通の保証がないため、見つからなければ先頭から 256 セクタずつ順に読みます。

どの経路でも次の手順で検証します。

1. FAT16 のブートセクタ候補から BPB を読み、512 バイトセクタ、クラスタ数、FAT の大きさ、デバイスの範囲を確認します。
2. ルート先頭 LBA は「候補の LBA ＋ 予約セクタ数 ＋ FAT 数 × FAT 1 個のセクタ数」です。ルートに BOOK と「アプリ」がディレクトリとして存在する最初の候補を使います。「アプリ」は UTF-16LE の長いファイル名と、直後の短い名前のチェックサムを照合します。
3. 検出した開始位置と容量を `fat_set_blk_dev()` に渡します。短い別名を使って U-Boot の FAT ドライバがフォルダを開き、FAT チェーンをたどってファイルを読みます。データ領域先頭はルート先頭にルートのセクタ数を加えた位置です。クラスタ N の先頭はそこから (N − 2) × 1 クラスタのセクタ数だけ進んだ位置です。
4. 起動時に領域とフォルダを再確認します。読込に失敗しても他のストレージの同名ファイルは実行しません。
