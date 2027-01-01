# 開発メモ

## 起動の流れ

EBOOT → U-Boot → RAM上のアプリという流れです。Linux、プロセス、libcはありません。CPUはARM926EJ-S、ARM命令、リトルエンディアン、ソフトウェア浮動小数点ABIです。U-Bootの初期化済みDRAM、スタック、タイマー、キーボード、LCDを借ります。リセット直後のクロック、例外ベクタ、割り込みやLCDの初期化はU-Bootの仕事です。戻るにはapp_mainからreturnします。r9はU-Boot用なのでコンパイラで予約します。実行中にSDを抜いたりCPUのモード、MMU、割り込み設定を変更したりしないでください。

## 構成

| 場所 | 内容 |
| --- | --- |
| apps/hello/main.c、apps/pairs/main.c | 1ソースにつき1アプリ |
| sdk/include/brain_api.h | アプリとローダーの共通API |
| sdk/entry.c、sdk/runtime.c、sdk/app.ld | BSS初期化、コンパイラ補助処理、メモリ配置 |
| tools/pack.py | ARMバイナリにヘッダーを付ける |
| firmware/loader/brainapp.c | SD・GPIO・キャッシュ・LCDなど既存環境との接続部分 |
| tests/ | ホスト上の動作テストとファイル検証 |
| build/ | 生成物。SDには.appと起動ファイルのみをコピー |

## ビルド

Gitで取得したリポジトリのルートから実行します。Dockerでの準備は[README](../README.md)を参照してください。Ubuntuに直接導入する場合の依存関係は [Dockerfile](../Dockerfile) に記載しています。

~~~sh
make setup
make apps                 # ARMアプリのみ
make firmware             # U-Bootと起動ファイル
make preview              # ホストテストとプレビュー作成
make all preview          # アプリ、ファームウェア、ホストテスト、プレビュー
arm-linux-gnueabi-size build/*.elf
arm-linux-gnueabi-objdump -d build/hello.elf | less
~~~

BIOSは [firmware](../firmware) にあります。初回は外部のU-Bootと変換ツールをGitのコミットから展開し、[パッチ](../patches/u-boot.patch)を適用します。次回からは内容が変わったファイルだけをコピーし、makeが依存関係に沿って再コンパイルします。サブモジュールの作業ツリーは変更せず、上流側の未コミット変更も取り込みません。

中間生成物はGit管理外の `build/firmware/` に保持します。WSLでWindowsドライブ上のプロジェクトをビルドするときは、大量のファイル操作を高速化するためLinux側の `~/.cache/brain-lab/`（XDG_CACHE_HOME設定時はその配下）を使います。起動時に実際の場所が表示され、完成品はどちらも `build/edsa3exe.bin` に出力されます。

上流のコミット、パッチ、ボード設定スクリプト、ビルドスクリプト、組み込むファイル一覧、GCCのバージョンが変わった場合は再展開します。手動でやり直す場合は `./build.sh --clean` または `make firmware CLEAN=1` を使います。SDイメージやアプリは削除しません。

ボードとの接続は firmware/board/target.sh と brain_board.h、パッチ、キーボードやSDのGPIO処理に依存します。現在の対応機種はPW-SH3です。アプリ側では機種名を指定しません。

## API v1

入口は `int app_main(const struct brain_api *api)` です。APIは呼び出し中だけ有効です。0で正常終了します。

| 呼び出し | 意味 |
| --- | --- |
| api->print("Hello\n") | コンソール出力 |
| api->key() | 入力なしは-1、左2、右6、上16、下14、Enter 13、Esc 27。押下イベントのみ |
| api->millis(0) / api->millis(start) | 時刻と経過時間をミリ秒で取得 |
| api->delay_us(5000) | 約5ミリ秒待機 |
| api->present(pixels, 0, api->height) | 854×480、RGB565の画面を転送。0が成功。部分更新でもポインターは全画面の先頭 |

フレームバッファは819,840バイトなのでstaticで確保します。大きな配列をスタックに置かないでください。APIを互換性なく変える場合はパッカー、起動コード、ローダーのバージョンを同時に更新します。

## ロードの仕組み

SDのFAT第1パーティション（mmc 1:1）を使用します。GPIO共有のため読み込み中だけキーボードを停止し、実行前に戻します。ロード先は既存のLinux読み込み先と同じ0x42000000です。アプリ実行後にLinuxを起動する際はカーネルを読み直します。

| アドレス | 形式 |
| --- | --- |
| 0x42000000 | ASCII BRN1 |
| 0x42000004 | ABI番号1、32ビットLE |
| 0x42000008 | 本体のバイト数、32ビットLE |
| 0x4200000C | 本体のCRC32、32ビットLE |
| 0x42000010 | start、コード、定数、初期化済みデータ |
| 0x42200000未満 | BSSも含む上限。リンク時に検査 |

CRCは転送ミスの検出用です。署名検証やメモリ保護はないので、自分でビルドした信頼できるアプリだけを実行してください。ARM ELFのRWX警告はコードと書き込み用領域を同じRAMに配置しているためです。

## 切り分け

- Unknown command の場合は起動ファイルの更新とhelp appを確認します。
- Cannot load の場合はSD直下のファイル名、.app拡張子、再コピー、FATの順に確認します。.binや.elfを直接実行しません。
- 画面が止まったらQで戻れるか確認し、戻れなければ本体をリセットしてhelloから試します。アプリは自動起動しません。
- ホストテストはゲームロジック、描画、アプリファイルを検査します。ARM実行、SD、実機のキー入力、画面転送は別途確認が必要です。
