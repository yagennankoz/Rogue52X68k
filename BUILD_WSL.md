# WSL 環境でのビルド手順

Windows の WSL2 上の Ubuntu で、本移植（Rogue 5.2 for X68000）を
ソースからビルドする手順です。ビルド済み実行ファイルは `bin/ROGUE52.X`
に同梱されているので、遊ぶだけならビルドは不要です。

## 前提

- Windows 11（または Windows 10）の WSL2
- **Ubuntu 24.04 以降が必須**です。elf2x68k 20261024 版の Linux 向け
  バイナリは glibc 2.38 以上を必要とするため、Ubuntu 22.04
  （glibc 2.35）では `m68k-xelf-gcc` が起動しません。
  `lsb_release -ds` と `ldd --version` で確認できます
  （elf2x68k 公式も WSL2 上の Ubuntu-24.04 で動作確認されています）
- 作業は WSL 側のホームディレクトリ（`~/` 以下）で行うことを推奨します。
  `/mnt/c/` 配下でもビルドできますが、ファイルアクセスが遅く、
  改行コードや実行権限まわりで問題が出やすいためです

WSL2 と Ubuntu が未導入の場合は、Windows の PowerShell（管理者）で
次を実行して再起動してください。

```
wsl --install -d Ubuntu-24.04
```

既に Ubuntu 22.04 を使っている場合は、次のどちらかで 24.04 を用意します。

- 22.04 はそのまま残し、24.04 を別ディストリビューションとして追加する
  （上の `wsl --install -d Ubuntu-24.04`）。既存環境に影響しないため安全です。
  C: に空きが少ない場合は `--location D:\WSL\Ubuntu-24.04` のように
  インストール先を指定できます（古い WSL では `wsl --update` が必要）
- 22.04 を `sudo do-release-upgrade` で 24.04 に上げる。
  数 GB 以上の空き容量が必要で、Python が 3.10 から 3.12 に変わるため
  既存の venv などに影響が出ることがあります。実行前に
  `wsl --export` でのバックアップを推奨します。完了後は PowerShell で
  `wsl --shutdown` を実行して WSL を再起動してください。
  なお、この方法ではディストリビューション名は `Ubuntu-22.04` のまま
  変わりません（`wsl -l -v` で確認できます）

## 1. 必要なパッケージのインストール

Ubuntu のターミナルで実行します。

```
sudo apt update
sudo apt install -y build-essential python3 bzip2 curl unzip
```

- `make`（build-essential に含まれる）: ビルドに使用
- `python3`: リンク時に elf2x68k.py（ELF → X 形式変換）が使用
- `bzip2`: elf2x68k のアーカイブ展開に使用
- `curl` / `unzip`: ダウンロードと zip 展開に使用

## 2. elf2x68k の導入

クロスツールチェーン [elf2x68k](https://github.com/yunkya2/elf2x68k/)
を使います。Linux 向けはビルド済みバイナリが配布されているので、
ソースからビルドする必要はありません。

1. elf2x68k の
   [Release](https://github.com/yunkya2/elf2x68k/releases) ページから
   Linux 版アーカイブ `elf2x68k-Linux-YYYYMMDD.tar.bz2` を
   ダウンロードします（YYYYMMDD はリリース日付。
   本移植の同梱バイナリは 20261024 版、m68k-xelf-gcc 13.5.0 で
   ビルドしています）。
2. ホームディレクトリに展開します。

```
cd ~
curl -LO https://github.com/yunkya2/elf2x68k/releases/download/20261024/elf2x68k-Linux-20261024.tar.bz2
tar xjf elf2x68k-Linux-20261024.tar.bz2
```

展開すると `~/m68k-xelf/` ができ、`~/m68k-xelf/bin/` に
`m68k-xelf-gcc` 等が入ります。

3. 動作確認をします。

```
~/m68k-xelf/bin/m68k-xelf-gcc --version
```

`m68k-xelf-gcc (elf2x68k) 13.5.0` のように表示されれば導入成功です。

なお、アーカイブには Newlib 環境のみが含まれています。本移植は
Newlib 環境でビルドするため、XC ライブラリのインストール
（`install-xclib.sh`）は不要です。

## 3. ソースの取得とビルド

配布 zip を WSL 側のホームディレクトリに置いて展開します。
Windows 側から WSL へファイルを渡す場合は、エクスプローラーで
`\\wsl$\Ubuntu-24.04\home\<ユーザー名>\`（ディストリビューション名は
`wsl -l -v` で表示される名前に読み替えてください）を開いてコピーするか、
WSL 側から `/mnt/c/Users/<ユーザー名>/` 経由でコピーしてください。

```
cd ~
unzip Rogue52X68k.zip
cd Rogue52X68k/src
```

ビルドは次のどちらかで行います。

方法A: TOOLCHAIN でツールチェーンの場所を指定する

```
make TOOLCHAIN=$HOME/m68k-xelf/bin
```

方法B: PATH に追加して make する

```
export PATH=$HOME/m68k-xelf/bin:$PATH
make
```

PATH の追加を恒常化する場合は `~/.bashrc` に次を追記してください。

```
export PATH=$HOME/m68k-xelf/bin:$PATH
```

ビルドが成功すると `src/ROGUE52.X`（と中間生成物 `ROGUE52.X.elf`）が
生成されます。警告（warning）が多数出ますが、エラーでなければ問題
ありません（原作由来の古い C コードのためです）。

やり直す場合は `make clean` で生成物を消してから再度 `make` してください。

## 4. 同梱バイナリとの一致確認

ソースを変更していない状態で、elf2x68k 20261024 版
（m68k-xelf-gcc 13.5.0）を使ってビルドした場合、生成物は同梱の
`bin/ROGUE52.X` と MD5 が一致します。

```
cd ~/Rogue52X68k
md5sum src/ROGUE52.X bin/ROGUE52.X
```

両方とも `a028458f73081ae4f979027cc3f2c365` になれば一致です。
ツールチェーンのバージョンが違う場合は、動作は同じでも MD5 は
一致しないことがあります。

## 5. 動作確認（XM6 等への転送）

エミュレータや ROM、Human68k は同梱していません。各自で用意した
XM6 等の環境、または実機で確認してください。

1. 次のファイルを同じディレクトリに置きます。
   - `ROGUE52.X`（ビルドしたもの、または `bin/` の同梱版）
   - `MESG_E.TXT` / `MESG_J.TXT`（メッセージ定義）
   - `COLOR.TXT`（配色定義）
   - `ROGUE52.OPT`（オプション既定見本）
2. WSL から Windows 側へコピーする場合は、例えば次のようにします。

```
cp ~/Rogue52X68k/src/ROGUE52.X /mnt/c/Users/<ユーザー名>/Desktop/
```

   定義ファイル（`bin/` 配下）も合わせてコピーしてください。
3. XM6 のハードディスクイメージやフロッピーイメージに上記ファイルを
   入れ、Human68k 上で `ROGUE52.X` を実行します。
   日本語で遊ぶ場合は、オプション画面（`o`）でメッセージファイルに
   `MESG_J.TXT` を指定するか、`ROGUE52.OPT` の `mesg =` 行を
   書き換えてください。

定義ファイルが無くても内蔵デフォルト（英語メッセージ・既定配色）で
動作します。

## トラブルシューティング

### `m68k-xelf-gcc: command not found`

ツールチェーンに PATH が通っていないか、TOOLCHAIN の指定が間違って
います。展開先を確認してください。

```
ls ~/m68k-xelf/bin/m68k-xelf-gcc
make TOOLCHAIN=$HOME/m68k-xelf/bin
```

TOOLCHAIN には `m68k-xelf` ではなく、その下の `bin` ディレクトリを
指定します。

### `version 'GLIBC_2.38' not found` で m68k-xelf-gcc が起動しない

```
m68k-xelf-gcc: /lib/x86_64-linux-gnu/libc.so.6: version `GLIBC_2.38' not found
```

Ubuntu 22.04 など、glibc が 2.38 より古い環境で起きます。
`ldd --version` で glibc のバージョンを確認し、「前提」の節を参考に
Ubuntu 24.04 以降の環境を用意してください。

### 24.04 へアップグレード後に curl で `Could not resolve host` になる

`/etc/wsl.conf` で `generateResolvConf = false` にしていた環境では、
アップグレードで `/etc/resolv.conf` が systemd-resolved 用の
シンボリックリンクに置き換わり、DNS サーバーが未設定のまま名前解決
できなくなることがあります。まず `wsl --shutdown` で WSL を再起動し、
それでも直らなければ systemd-resolved に DNS サーバーを指定します
（例はルーターと公開 DNS。環境に合わせてください）。

```
sudo sed -i 's/^#\?DNS=.*/DNS=192.168.1.1 8.8.8.8/' /etc/systemd/resolved.conf
sudo systemctl restart systemd-resolved
getent hosts github.com
```

### リンク時に python3 が見つからない／elf2x68k.py のエラー

リンク時の ELF → X 形式変換で Python 3 が必要です。

```
python3 --version
sudo apt install -y python3
```

`python` ではなく `python3` が PATH にあることを確認してください。

### `tar` でアーカイブが展開できない

bzip2 が入っていない可能性があります。

```
sudo apt install -y bzip2
tar xjf elf2x68k-Linux-20261024.tar.bz2
```

ダウンロードが途中で切れてファイルが壊れている場合は、
再ダウンロードしてください。

### 改行コードの問題

Windows 側のエディタでソースや Makefile を編集すると、改行が CRLF に
なって `make` がエラーになることがあります（`missing separator` 等）。
編集は WSL 側で行うか、エディタの改行コードを LF に設定してください。
なお `bin/` の定義ファイル（`MESG_E.TXT` / `MESG_J.TXT` /
`COLOR.TXT` / `ROGUE52.OPT`）と `src/MESG_E.TXT` は Human68k の
慣習どおり CR,LF が正しく、`.gitattributes` でもそう設定して
あります。これらは LF に直さないでください。
既に CRLF になってしまった場合は次で直せます。

```
sudo apt install -y dos2unix
dos2unix Makefile *.c *.h
```

### ビルドは通るが MD5 が同梱版と一致しない

elf2x68k のバージョン違いが主な原因です。同梱バイナリは 20261024 版
（m68k-xelf-gcc 13.5.0）でビルドしています。バージョンが違っても
通常は問題なく動作します。完全一致が必要な場合は同じ版を使って
ください。

### `/mnt/c/` 配下でビルドが遅い／失敗する

WSL のホームディレクトリ（`~/` 以下）にソースを置いてビルドして
ください。Windows 側ファイルシステム上では、実行権限やシンボリック
リンクの扱いが異なり、問題が出ることがあります。
