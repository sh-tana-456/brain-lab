# Brain Lab

SHARP Brain 用の U-Boot を拡張し、Brain Setup Utility で起動先の選択、設定、診断を行えるようにします。

![Bootメニュー](docs/images/boot.png)

## ディレクトリ構成

| 場所 | 内容 |
| --- | --- |
| firmware/ | U-Boot に組み込むボード設定、メニュー、入力、コマンド、ロゴ |
| external/ と patches/ | 固定した上流サブモジュールとビルド時に適用する差分 |
| tools/ | ビルド、ツールチェーン導入、プレビュー生成 |
| tests/ | ファームウェアのホストテスト |
| docs/ | 手順書と images/ 内の画面例 |
| build/ | Git 管理外の生成物 |

## 別のPCで再現する

対応機種はSHARP Brain PW-SH3です。開発はLinuxまたはWSL2のUbuntuで、Git、Docker Engine、Docker Compose v2を使います。WindowsではWSLのLinuxファイルシステム内にクローンすると高速です。

~~~sh
git clone --recurse-submodules <リポジトリURL> brain-lab
cd brain-lab
docker compose build
docker compose run --rm --user "$(id -u):$(id -g)" builder make all preview
~~~

すでに取得済みでexternalが空なら、先に git submodule update --init --recursive を実行します。Dockerを使わない場合は[開発メモ](docs/development.md)を参照してください。

起動ファイルは `build/edsa3exe.bin`、メニューのプレビューは `build/menu/` に生成されます。GitHub Actions は無効です。

- [BIOSの使い方と設定](docs/setup.md)
- [Git管理・上流の更新・配布](docs/repository.md)

## Windows CE から内蔵版を起動する

SD なしで使用する場合は [BrainLILO の手順](docs/brainlilo.md) に従って CeGCC を用意し、`./build.sh --internal` を実行します。生成した `build/BrainLILO` フォルダを本体メモリーの「アプリ」直下にコピーします。

## WSLからBIOSだけ更新する

WSL Ubuntuでビルドツールを導入済みなら、プロジェクト直下で実行します。

~~~sh
./build.sh                 # BIOSのみ差分ビルド
./build.sh --clean         # BIOSのみフルビルド（--sd と併用可）
./build.sh --sd --dry-run  # ビルド後、Dドライブを確認。書き込みなし
./build.sh --sd            # Dドライブの起動ファイルを更新
./build.sh --sd E:         # Eドライブを指定
~~~

Windows側で認識された書き込み可能なリムーバブルFAT/FAT32で、ラベルがBOOTまたは直下にedsa3exe.binがある場合だけ更新します。更新対象は `edsa3exe.bin` のみです。アプリ、設定、ロゴには触れません。変更があれば旧版を `build/previous-edsa3exe.bin` に1世代保存し、コピー後にSHA-256を照合します。VerifiedまたはAlready verifiedの表示を確認して、Windowsで安全に取り外してください。

## ベアメタルプログラムを起動する

ベアメタルC開発環境と bars.arm サンプルは別リポジトリの brain-baremetal で管理しています。BIOS は単独でビルドできます。

[起動仕様](docs/development.md#bare-metal-の起動仕様)に沿った .arm を SD 直下または本体メモリーの「アプリ」直下に置き、**Boot → Bare Metal** で選びます。左右キーでストレージを切り替え、Enter で実行します。実行後は BIOS に戻れないため、本体をリセットしてください。

![Bare Metal一覧](docs/images/baremetal.png)

## ライセンス

開発ツール、テストなど、ファイルに MIT と明記したソースには [MIT License](LICENSE) を適用します。U-Boot を組み込んだファームウェアの配布には [GPL v2](firmware/COPYING) が適用されます。第三者コードの条件と対応ソースの提供方法は [Gitと配布](docs/repository.md#ライセンス) を参照してください。
