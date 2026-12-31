# Brain Lab

Linuxを起動せず、U-BootからARMのCプログラムを呼び出します。最初はHello World、次にSignal Pairs、最後に自作アプリを試します。

![Bootメニュー](docs/boot.png)

## 別のPCで再現する

対応機種はSHARP Brain PW-SH3です。開発はLinuxまたはWSL2のUbuntuで、Git、Docker Engine、Docker Compose v2を使います。WindowsではWSLのLinuxファイルシステム内にクローンすると高速です。

~~~sh
git clone --recurse-submodules <リポジトリURL> brain-lab
cd brain-lab
docker compose build
docker compose run --rm --user "$(id -u):$(id -g)" builder make package
~~~

すでに取得済みでexternalが空なら、先に git submodule update --init --recursive を実行します。Dockerを使わない場合は[開発メモ](docs/development.md)を参照してください。Linux用SDイメージはこのビルドに含みません。

生成物は build/brain-sd.zip と build/menu/ 内のプレビューです。GitHub Actionsも同じコマンドでビルドし、成功時にArtifactsへ保存します。リリース公開は手動です。

- [BIOSの使い方と設定](docs/setup.md)
- [Git管理・上流の更新・配布](docs/repository.md)

## 初回の起動

電源を切った本体から起動SDを取り出し、既存の起動ファイルを必要に応じてPCに退避し、次の3ファイルをFAT領域の直下にコピーします。フォーマットやパーティション操作は不要です。設定やJPEGはそのまま使えます。

| コピー元 | 役割 |
| --- | --- |
| build/edsa3exe.bin | appコマンド入りU-Boot。前の版からの更新は初回のみ |
| build/hello.app | 文字表示・キー入力 |
| build/pairs.app | 描画・キー入力・時間制御 |

すでにアプリがある場合は edsa3exe.bin だけを更新してください。SDを安全に取り外し、Brainの **Boot → Apps** でEnterを押します。SD直下のアプリが名前順に並びます。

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
- [2GB版Debianの起動・USB接続・SSH・apt](docs/linux.md)
