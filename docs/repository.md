# Gitと配布

## 管理対象

- firmware は自作メニュー、入力、ロゴ、コマンドとローダーのソースです。既存のU-Bootファイルに対する変更のみを patches/u-boot.patch に置きます。
- external の2つのGitサブモジュールはコミットで固定しています。確認は git submodule status で行います。上流を更新するときは別ブランチでコミットを指定し、パッチ、ビルド、実機動作を確認してからサブモジュール参照をコミットします。
- sdk、apps、tests、tools と docs は直接管理します。linux は既存のWSL上のrootfs作業を補助する任意のツールで、カーネルとrootfsの取得は別途必要です。
- build はすべてローカル用です。ディスクイメージ、秘密鍵、ログ、個人用設定を公開しないでください。

## GitHubに登録するとき

GitHubで空のリポジトリを作り、公開範囲を選んでから作業します。最初はPrivateを推奨します。履歴と登録済みファイルを確認し、リポジトリ所有者の判断で次を実行します。

~~~sh
git ls-files
git remote add origin <GitHubのリポジトリURL>
git push -u origin main
~~~

Actionsはpush、pull request、手動実行に対応します。Artifactsは動作確認用です。外部にバイナリを配布する際はライセンスと対応ソースの提供条件を確認してください。GitHubの自動生成ソースZIPにはサブモジュールの中身が含まれません。

## ライセンス

U-Boot由来のコードと変更部分については各SPDX表記と [GPL v2](../firmware/COPYING) を参照してください。TJpgDecの著作権表示と再配布条件は firmware/logo/tjpgd.c に残しています。nkbin_maker は同サブモジュールの LICENCE を確認してください。独自アプリとSDK全体の公開ライセンスは未指定です。
