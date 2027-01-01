# Gitと配布

## 管理対象

- firmware は自作メニュー、入力、ロゴ、コマンドとローダーのソースです。既存のU-Bootファイルに対する変更のみを patches/u-boot.patch に置きます。
- external の3つのGitサブモジュールはコミットで固定しています。確認は git submodule status で行います。上流を更新するときは別ブランチでコミットを指定し、パッチ、ビルド、実機動作を確認してからサブモジュール参照をコミットします。
- ベアメタルプログラムの開発環境は別リポジトリの brain-baremetal で管理します。相互のソース依存はありません。両者の接点は [.arm の起動仕様](development.md#bare-metal-の起動仕様) です。
- build はすべてローカル用です。ディスクイメージ、秘密鍵、ログ、個人用設定を公開しないでください。

## GitHubに登録するとき

GitHubで空のリポジトリを作り、公開範囲を選んでから作業します。最初はPrivateを推奨します。履歴と登録済みファイルを確認し、リポジトリ所有者の判断で次を実行します。

~~~sh
git ls-files
git remote add origin <GitHubのリポジトリURL>
git push -u origin main
~~~

GitHub Actions は無効です。再開する場合は `.github/workflows/build.yml.disabled` を `build.yml` に戻します。外部にバイナリを配布する際はライセンスと対応ソースの提供条件を確認してください。GitHubの自動生成ソースZIPにはサブモジュールの中身が含まれません。

## ライセンス

| 対象 | 適用条件 |
| --- | --- |
| firmware/keyboard/keyboard_matrix.h、tools、tests の独自ソース、Makefile、build.sh | `SPDX-License-Identifier: MIT` のあるファイルに [MIT License](../LICENSE) を適用します。コピーや配布物に著作権表示と許諾文を残してください。 |
| 上記を除く firmware の独自コード | 各ファイルの `GPL-2.0+` または `GPL-2.0-or-later` は [GPL v2](../firmware/COPYING) 以降を表します。 |
| patches/u-boot.patch、external/u-boot-brain | 変更対象の上流ファイルごとの条件を維持します。サブモジュールの `Licenses/README` と `Licenses/Exceptions` も参照してください。 |
| firmware/logo/tjpgd/tjpgd.c、tjpgd.h、tjpgdcnf.h | TJpgDec の[著作権表示と条件](../firmware/logo/tjpgd/tjpgd.c)を維持します。 |
| external/brainlilo、patches/brainlilo.patch | Windows CE ローダー。上流の LICENSE（MIT と一部パブリックドメイン）を維持し、生成先にも同梱します。 |
| external/nkbin_maker | ビルド用ツールです。サブモジュールの `LICENCE`（BSD 3-Clause）を参照してください。 |

MIT の指定は、画像、テスト用 JPEG、生成したプレビュー、第三者のコードには一括適用しません。テスト実行時に組み込む U-Boot のコードやフォントには上流の条件が適用されます。

キーボードの配線と走査方式については[参照元と実装の違い](development.md#キーボード実装の参照元)を参照してください。

### バイナリを公開するとき

配布するファイルに応じてライセンス文と著作権表示を添付します。U-Boot を含むファームウェアを公開する場合は、対応するソースも用意してください。

1. 公開する版をコミットし、サブモジュールの固定コミットと作業ツリーに未保存の変更がないことを確認します。
2. その版からビルドし、同じ版のソース一式も用意します。使用したサブモジュールの実体、変更内容、設定、ビルド・インストール用スクリプト、著作権表示と変更日を含めます。GitHub の自動生成 ZIP だけではサブモジュールが欠けます。
3. Web で配布する場合は、バイナリと同じ場所から対応ソース一式も取得できるようにします。[GPL v2 第2条・第3条](../firmware/COPYING) と各ファイルの条件を確認してください。
