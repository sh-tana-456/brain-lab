# Brain Lab

Linuxを起動せず、U-BootからARMのCプログラムを呼び出します。付属のサンプルは LCD にカラーバーを表示します。

![Bootメニュー](docs/boot.png)

## 別のPCで再現する

対応機種はSHARP Brain PW-SH3です。開発はLinuxまたはWSL2のUbuntuで、Git、Docker Engine、Docker Compose v2を使います。WindowsではWSLのLinuxファイルシステム内にクローンすると高速です。

~~~sh
git clone --recurse-submodules <リポジトリURL> brain-lab
cd brain-lab
docker compose build
docker compose run --rm --user "$(id -u):$(id -g)" builder make all preview
~~~

すでに取得済みでexternalが空なら、先に git submodule update --init --recursive を実行します。Dockerを使わない場合は[開発メモ](docs/development.md)を参照してください。

起動ファイルは `build/edsa3exe.bin`、アプリは `build/*.arm`、メニューのプレビューは `build/menu/` に生成されます。GitHub Actions は無効です。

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

`make baremetal` で `build/bars.arm` を作成します。初回は起動元に合わせて U-Boot も更新してください。

| 起動元 | U-Boot | サンプルのコピー先 |
| --- | --- | --- |
| SD | SD 直下の edsa3exe.bin | SD 直下の bars.arm |
| Windows CE 経由 | アプリ/BrainLILO/u-boot.bin | アプリ/bars.arm |

**Boot → Bare Metal** で bars.arm を選び Enter を押します。左右キーでストレージを切り替えます。画面に8色の縦帯が出たら本体をリセットしてください。プログラムだけ変更した場合は .arm だけを更新できます。

![Bare Metal一覧](docs/baremetal.png)

- [ベアメタルC開発、メモリ配置と実機確認](docs/development.md)

## ライセンス

ベアメタルのサンプル、開発ツール、テストなど、ファイルに MIT と明記したソースには [MIT License](LICENSE) を適用します。U-Boot を組み込んだファームウェアの配布には [GPL v2](firmware/COPYING) が適用されます。第三者コードの条件と対応ソースの提供方法は [Gitと配布](docs/repository.md#ライセンス) を参照してください。
