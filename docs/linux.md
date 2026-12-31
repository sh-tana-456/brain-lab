# Brain Mini — 2GB SDでDebianとSSHを使う

この資料は作成済みの個人用イメージ向けです。Git管理や通常のmake packageには含まれません。既存のWSL作業領域は BRAIN_WORKSPACE、ホストユーザーは BRAIN_USER で指定できます。

## 起動

`build/brain.img` はSD全体に書くディスクイメージです。通常のファイルコピーでは起動しません。書き込みで対象SDの既存パーティションは消えます。WindowsがLinux領域をフォーマットするか尋ねた場合はキャンセルしてください。

| 項目 | 内容 |
|---|---|
| 全体 | 1,760MiB（1,845,493,760バイト）、MBR |
| 第1領域 | 64MiB FAT32。既存の起動ファイル、設定、hello.app、pairs.app、zImage、USBデバイス用DTB |
| 第2領域 | 1,695MiB ext4。Debian 13 trixie armel、GUIなし、192MiBのswapを含む |
| ログイン | ユーザー名 brain。SSHはWSLの専用公開鍵のみ。ローカルログインとsudoは個別パスワード |

1. 起動メニューで **Linux** を選びます。初期選択は現行SDの設定を維持しています。
2. データ通信対応USBケーブルでPCにつなぎます。Linuxの起動を待ちます。
3. WSL Ubuntuで次を実行します。パスワードは本人だけが見える場所で確認してください。

~~~sh
cd ~/Dev/Linux/brain-lab/linux
cat ~/Dev/Linux/brain-mini/brain.pass
~~~

ログイン後の `passwd` で変更できます。WSLのSSH秘密鍵は ~/.ssh/brain_lab、接続先の公開鍵は ~/.ssh/brain_lab_hosts です。このイメージには固有のSSHホスト秘密鍵が入っているため配布しないでください。

## A. Windows標準NCM経由でWSLからSSHとaptを使う

usbipdが使えないときの方法です。WindowsがUSB NCMアダプターに169.254.x.xを自動割り当てするまで待ちます。USBはWindows側に接続したままにします。PowerShellの `Get-NetIPConfiguration` で確認できます。

~~~sh
# WSL
cd ~/Dev/Linux/brain-lab/linux
bash ssh-windows.sh
~~~

SSHログインしたBrainのシェルで実行します。

~~~sh
date
free -h
df -h /
sudo apt -o Acquire::https::Proxy=socks5h://127.0.0.1:1080 update
sudo apt -o Acquire::https::Proxy=socks5h://127.0.0.1:1080 install curl
~~~

このSSHセッション中だけ、Brainのループバック上の1080番を介してHTTPSの取得と名前解決をWSLに任せます。設定済みのDebian取得元は両方ともHTTPSです。一般の外向き通信も共有する場合はBを使います。接続できない場合は、Windowsで `Test-NetConnection 169.254.77.2 -Port 22` を試します。Windowsからだけ到達できる場合はWSLのNATやVPNのリンクローカル経路を確認します。

## B. USBをWSLに直接渡し、WSLでIPv4とDNSを共有する

今回のPCではusbipd-win 5.3.0のVBoxUSBMonが未登録でした。Windowsの「インストールされているアプリ」でusbipd-winを修復後、`Get-Service VBoxUSBMon,usbipd` と `usbipd list` で確認します。管理者権限が必要です。

[MicrosoftのUSB接続手順](https://learn.microsoft.com/ja-jp/windows/wsl/connect-usb) に従い、WSLを起動したままPowerShellで操作します。以下の1-2は例です。必ずBrainのUSB NCMのBUSIDに置き換えます。カードリーダーは選びません。

~~~powershell
usbipd list
usbipd bind --busid 1-2
usbipd attach --wsl --busid 1-2
~~~

bindは未共有の場合だけ管理者PowerShellで実行します。attach後はWindowsからこのUSB機器が見えなくなります。再接続時はBUSIDを確認してattachをやり直します。

~~~sh
# WSL
cd ~/Dev/Linux/brain-lab/linux
sudo bash share.sh
ping -c 3 192.168.77.2
bash ssh.sh
~~~

~~~sh
# Brain
ip -br addr
ip route
getent hosts deb.debian.org
sudo apt update
sudo apt install curl
~~~

共有スクリプトはMACアドレスで本体用NICを特定し、WSL側を192.168.77.1、本体側を192.168.77.2とします。WSLの既存のIPv4転送を使い、本体に限定したiptables転送・NATルールと一時DNSサービスを追加します。既存のDockerルールは消しません。IPv4転送が無効の場合は停止します。

終了時はUSBを抜く前にWSLで `sudo bash share.sh down` を実行します。Brainで `sudo poweroff` を実行し、停止を待ちます。必要ならWindows側で `usbipd detach --busid 1-2` を実行します。

## 困ったとき

- LCDからbrainでログインし、`systemctl status brain-usb ssh`、`ls /sys/class/udc`、`ip -br addr`、`journalctl -b -u brain-usb` を確認します。USBのデバイス名は固定していません。
- HTTPSで証明書やReleaseの時刻エラーが出るときは、WSLの `date -u '+%F %T'` の出力を使い、Brainで `sudo date -u -s 'YYYY-MM-DD HH:MM:SS'` を実行します。
- aptの処理中は応答が遅くなることがあります。強制リセットを避け、別のSSHセッションで `free -h` と `top` を確認してください。容量節約のため推奨パッケージと翻訳の自動取得、定期apt更新は無効です。セキュリティ更新は手動で実施してください。

## 作業用ファイル

WSLの ~/Dev/Linux/brain-mini にrootfs、各パーティション、検証ログ、完成イメージを保存しています。既存のLinuxソースを変更せず、イメージに入れるDTBのUSB0だけをperipheralに変更しました。元のU-Bootが期待するDTBのファイル名は維持しています。

既存rootfsからの再作成にはWSLの `~/Dev/Linux/brain-lab/linux` で `sudo bash image.sh` を使います。出力ファイルを再生成しますが実SDには書きません。入力は今回の環境の既存カーネル、rootfsとbuild/boot-inputの4ファイルです。configure.shは初期設定用で、再実行するとパスワードも再設定するため注意してください。

検証済みの範囲はFATとext4のファイルシステム検査、SHA-256照合、QEMU ARMユーザーモードでのSSH鍵認証とapt更新（直接・SSH中継）です。実機の起動、USB列挙、WindowsとWSLのルーティングは実機接続時に確認します。
