# Windows CE から SD なしで Brain Lab を起動する

対象は PW-SH3（Windows CE 内部名 ED-SH3）です。電源投入後に通常どおり Windows CE を起動し、アプリ一覧で BrainLILO を選びます。EBOOT や内蔵の起動パーティションは書き換えません。U-Boot へ制御を移した後、Windows CE に戻るには本体を再起動します。

## ビルド

Ubuntu / WSL で通常のファームウェア用の依存パッケージに加えて curl、unzip、sha256sum が必要です。プロジェクト直下で実行します。

~~~sh
make setup
bash tools/get-cegcc.sh
./build.sh --internal
make internal-test
~~~

[CeGCC のリリース](https://github.com/brain-hackers/cegcc-build/releases/tag/2026-04-14-154823) を build/cegcc に展開します。取得した ZIP は SHA-256 を照合します。別のインストールを使うときは CEGCC_PREFIX に bin の親ディレクトリを指定します。通常の ./build.sh と ./build.sh --sd には CeGCC は不要です。--internal と --sd は併用できません。

## 実機へのコピー

1. Windows CE で作業中のファイルを保存し、他のアプリを終了します。既存の同名フォルダがあれば上書きせずに退避します。
2. PC で本体メモリーを開き、build/BrainLILO フォルダ全体を本体の「アプリ」フォルダの直下にコピーします。index.din は空のままで必要です。
3. ベアメタルアプリも使う場合は 別リポジトリ brain-baremetal で作った bars.arm などを「アプリ」の直下に置きます。
4. USB 接続を安全に解除し、電源を切って SD を抜きます。通常起動して Windows CE のアプリ一覧で BrainLILO を選びます。初回は Brain Setup Utility の表示と Boot → Bare Metal で Internal が開くことを確認します。bars.arm を置いた場合はカラーバーの表示も確認できます。

~~~text
本体メモリー/
└── アプリ/
    ├── BrainLILO/
    │   ├── AppMain.exe
    │   ├── BrainLILO.dll
    │   ├── BrainLILODrv.dll
    │   ├── BrainLILO-LICENSE.txt
    │   ├── index.din
    │   └── u-boot.bin
    └── bars.arm
~~~

## 内蔵版と SD 版の違い

- 起動時に内蔵の `アプリ/BrainLILO/BRNSETUP.INI` を読みます。フォルダ名は BrainLILO のままにしてください。設定がない場合や内容が不正な場合は初期値を使います。ロゴは組み込み画像です。
- Setup または Advanced で変更し、左右キーで別タブに移ると、設定を保存して読み戻します。Esc で変更を破棄できます。保存中はリセットしないでください。更新時には既存の BRNSETUP.INI を残してください。
- Startup Script を有効にすると同じフォルダの指定ファイル（初期値は AUTOEXEC.CMD）を読みます。信頼できるスクリプトのみ使用してください。SD の設定やスクリプトは読みません。
- Bare Metal では内蔵ストレージから表示します。アプリの実行に SD は不要です。SD 一覧への切り替え、診断ログ保存など SD を指定する操作にはカードが必要です。
- SD 用 edsa3exe.bin は EBOOT 用の形式です。内蔵版は生の u-boot.bin と専用ドライバを使います。旧版の固定 CRC 照合付きドライバから移行するときは、今回の build/BrainLILO の中身をまとめて上書きし、本体を再起動してください。以後、U-Boot だけを変更した場合は ./build.sh --internal で生成した build/BrainLILO/u-boot.bin だけを差し替えます。

## 実装と確認範囲

[BrainLILO 4.1.0](https://github.com/brain-hackers/brainlilo/tree/2ec8f7827e40ec8dfe6b7f5b0200e1effaf1b855) を external/brainlilo で固定し、ビルド用のコピーに patches/brainlilo.patch を適用します。起動用 DLL が自身のパスから同じディレクトリの u-boot.bin を指定します。Windows CE 側のドライブ名やユーザー領域の物理アドレスは固定しません。

上流の仕組みに沿ってドライバを Windows CE の \Windows\LabLILODrv.dll にコピーし、LIN0: として登録します。機種名を \NAND\version.txt で照合します。上流版と同じくファイルサイズを取得して ReadFile の成否を確認します。サイズ上限、読み込みバイト数の一致、CRC32 は確認しません。対象機種向けにビルドしたファイルだけを使用し、コピーが完了してから起動してください。RAM 上の実行先は 0x40200000 で、ビルド時に ELF のエントリポイントと照合します。

make internal-test は 内蔵版のビルドと、SD なしでの設定保存・内蔵アプリ呼び出しを含むメニューのホスト試験を実行します。実機での CE ドライバ登録、メモリ切り替え、液晶やキーボード動作は実機試験が必要です。既存ドライバが残っているときや差し替え後は本体を再起動してください。起動に失敗した場合は表示されたメッセージと停止位置を確認してください。
