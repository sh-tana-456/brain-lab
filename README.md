# Brain Lab

Linuxを起動せず、U-BootからARMのCプログラムを呼び出します。最初はHello World、次にSignal Pairs、最後に自作アプリを試します。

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

起動ファイルは `build/edsa3exe.bin`、アプリは `build/*.app`、メニューのプレビューは `build/menu/` に生成されます。GitHub Actions は無効です。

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

## 初回の起動

電源を切った本体から起動SDを取り出し、既存の起動ファイルを必要に応じてPCに退避し、次の3ファイルをFAT領域の直下にコピーします。フォーマットやパーティション操作は不要です。設定やJPEGはそのまま使えます。

| コピー元 | 役割 |
| --- | --- |
| build/edsa3exe.bin | appコマンド入りU-Boot。前の版からの更新は初回のみ |
| build/hello.app | 文字表示・キー入力 |
| build/pairs.app | 描画・キー入力・時間制御 |

すでにアプリがある場合は edsa3exe.bin だけを更新してください。SDを安全に取り外し、Brainの **Boot → Apps** でEnterを押します。最初は SD 直下のアプリが名前順に並びます。左右キーで [内蔵ストレージの「アプリ」フォルダ](docs/setup.md#appsから起動する) に切り替えられます。

![Apps一覧](docs/apps.png)

上下で選びEnterで起動します。付属アプリはQで終了して一覧に戻ります。Rで再読み込み、EscまたはQでBootに戻ります。Setup → Start item でAppsを選ぶと、次回からAppsにカーソルが合います。

### コマンドで起動する場合

Brainで **U-Boot Command Console** を選びます。

~~~text
help app
app hello
~~~

「Hello from ARM!」が出たらQで戻ります。次に以下を実行します。

~~~text
app pairs
~~~

同じマークが縦か横に3個以上並ぶと消え、上のタイルが落ちます。連鎖すると得点倍率が上がります。左右で移動、上で回転、下で1段、スペースで着地、Rで再開、QまたはEscでコンソールに戻ります。メニューへ戻るコマンドは `brainmenu` です。

![Signal PairsのPC上の描画結果](docs/pairs.png)

## 自分のプログラムを追加する

~~~sh
mkdir apps/demo
cp apps/hello/main.c apps/demo/main.c
# apps/demo/main.c のメッセージなどを書き換える
make build/demo.app
~~~

SD直下へ `demo.app` だけをコピーし、`app demo` を実行します。ファイル名の本体は半角小文字英数字1〜8文字です。アプリ変更時にU-Bootの再ビルドは不要です。

- [開発環境、API、メモリ配置、テストと復旧](docs/development.md)

## ライセンス

独自のアプリ、SDK、開発ツール、テストなど、ファイルに MIT と明記したソースには [MIT License](LICENSE) を適用します。U-Boot を組み込んだファームウェアの配布には [GPL v2](firmware/COPYING) が適用されます。第三者コードの条件と対応ソースの提供方法は [Gitと配布](docs/repository.md#ライセンス) を参照してください。
