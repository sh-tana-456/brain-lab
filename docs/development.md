# Brain Setup Utility 開発メモ

## ファームウェアのビルド

Linux または WSL で [Dockerfile](../Dockerfile) の依存パッケージを準備し、リポジトリ直下で実行します。Docker を使う場合は [README](../README.md) を参照してください。

~~~sh
make setup
make all preview
~~~

make all は SD 用 U-Boot を生成します。make test はログとメニューのホストテスト、make preview はテストと画面例の生成を行います。Windows CE 経由で起動する場合は [BrainLILO](brainlilo.md) を参照してください。

## Bare Metal の起動仕様

プログラムの開発環境は独立した brain-baremetal リポジトリで管理します。BIOS のビルドにそのソースは必要ありません。任意のツールチェーンで次の条件を満たすプログラムを作成できます。

- 拡張子が .arm のファイルを大文字・小文字を区別せず一覧表示します。vvvf-irq.arm のようにハイフン、アンダースコア、空白や8文字を超える名前も使えます。長い名前は表示だけを省略します。日本語などのファイル名はFATドライバーとフォントの制約があるため、半角の英数字・記号を推奨します。[配置と操作](setup.md#bare-metalから起動する)を参照してください。
- ヘッダのない生のバイナリです。先頭を実行開始位置とし、ARM 命令を配置します。引数や U-Boot の API は渡しません。
- ARM926EJ-S、ARM 命令、リトルエンディアン、ソフトウェア浮動小数点を使用します。
- U-Boot が DRAM と LCD を初期化します。Bare Metal は 4 バイト〜2 MiB のファイルを 0x42000000 に読み、読み込み完了を確認します。内容や機種の照合はしないため、自分で用意したコードだけを実行してください。
- キャッシュを同期し、U-Boot の cleanup_before_linux() で割り込みとキャッシュを停止して先頭へジャンプします。周辺機器はリセット直後の状態とは異なります。
- スタックの設定と BSS の初期化はプログラム側で行います。BIOS への復帰はサポートしません。本体をリセットして終了します。
- ロードは firmware/menu/baremetal_menu.h、実行への移行は firmware/menu/bootselect.c の jump_binary が担当します。ホスト試験ではジャンプを模擬します。

## 入力

### キーボード実装の参照元

PW-SH3 の配線とキー配置は Brainux の [imx28-pwsh3.dts](https://github.com/brain-hackers/linux-brain/blob/a9f534c7f53e7ee6bb2cb3581fd471cc964f1601/arch/arm/boot/dts/imx28-pwsh3.dts#L31-L145)、全列 Low 待機と列選択後の 100 µs 待ちは Takumi Sueda 氏の [brain-kbd-gpio.c](https://github.com/brain-hackers/linux-brain/blob/a9f534c7f53e7ee6bb2cb3581fd471cc964f1601/drivers/input/keyboard/brain-kbd-gpio.c#L42-L86) を参照しました。

firmware/keyboard/keyboard.c が GPIO と入力イベントを扱い、同じディレクトリの keyboard_matrix.h が走査を担当します。Brainux は選択列を High 出力にします。こちらは同じ行の複数キーで出力同士が衝突しないよう、選択列を入力にして行のプルアップを利用します。待機時に Low の行がどの列を選んでも Low のままなら、1 列ずつ Low にして他列を入力に戻し、その行を再判定します。走査後と SD 操作後は全列 Low に戻ります。GPIO2_21 の電気的な役割と SD への影響は実機での確認が必要です。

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
