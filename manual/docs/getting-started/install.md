# インストール

## ダウンロード { #download }

[Releases](https://github.com/Hesoten/blueMSX-plus/releases) (GitHub の Hesoten/blueMSX-plus リポジトリ) から、リリースアーカイブ (zip ファイル) をダウンロードします。通常は 64bit 版のアーカイブ (`x64`) を、32bit 版が必要な場合は `Win32` のアーカイブを選択してください。

[ダウンロード (GitHub Releases)](https://github.com/Hesoten/blueMSX-plus/releases){ .md-button .md-button--primary }

## 新しくインストールする場合 { #new-installation }

1. リリースアーカイブを任意のフォルダに展開します
2. (任意) MSX 実機の BIOS を使用する場合は、BIOS ファイルを `Machines` フォルダ内の該当機種のフォルダに配置します ([実機の BIOS を使用する](../reference/machines-and-bios.md#using-a-real-bios) を参照)
3. 展開したフォルダ内の `blueMSX+.exe` を起動します

!!! tip "BIOS がなくても動作します"
    blueMSX+ には C-BIOS を使用するマシン構成が同梱されているため、実機の BIOS を用意しなくても多くのソフトウェアを実行できます。ただし、C-BIOS には MSX-BASIC が含まれていないため、MSX-BASIC を使用するソフトウェアは実行できません。詳しくは [C-BIOS について](cbios.md) を参照してください。

## 既存環境から移行する場合 { #migration }

既存の blueMSX、または旧バージョンの blueMSX+ の設定を引き継ぐ場合は、次の手順で移行します。

1. 既存のフォルダのバックアップを取ります
2. リリースアーカイブの内容を、**フォルダ構成を保ったまま**既存のフォルダへ上書きコピーします
3. `blueMSX+.exe` を起動します

`blueMSX+.exe` を起動すると、設定ファイル (`*.ini`) が blueMSX+ 用に更新されます。更新後は、同じフォルダの `blueMSX.exe` が正常に動作しなくなることがあります。オリジナルの blueMSX と併用する場合は、フォルダを分けてください。

## リリースアーカイブの内容 { #folders }

![展開したフォルダの内容](../assets/getting-started/install-folder.png)

リリースアーカイブに含まれる主なファイルは次のとおりです。

| ファイル | 内容 |
|---|---|
| `blueMSX+.exe` | blueMSX+ の本体 |
| `README.md`、`README.ja.md` | 概要と変更点 |
| `changes.txt` | すべての変更履歴 |
| `LICENSE.txt` | blueMSX+ のライセンス (GPLv2) の全文 |

リリースアーカイブには、次のフォルダが含まれています。

| フォルダ | 内容 |
| --- | --- |
| `Databases` | ROM・ディスク・テープのデータベース (ROM タイプの判別などに使用) |
| `Keyboard Config` | [ツール] → [コントローラー / キーボード構成編集] で使う画像。キー割り当ての構成も、初回起動時にこのフォルダに作成されます |
| `licenses` | 同梱コンポーネントのライセンス文書 |
| `Machines` | マシン構成。複数の機種で共有する ROM は `Machines/Shared Roms/` に置きます |
| `Properties` | [ツール] → [ミキサー] のウィンドウの外観に使う画像 |
| `Shortcut Profiles` | ショートカットの割り当ての構成 |
| `Themes` | ウィンドウのテーマ |
| `Tools` | デバッガなどのツール、MCP サーバー `bluemsx-mcp.exe` とその説明書、BIOS 吸い出しツール `BIOSDUMP` |
| `Tools/Cheats` | トレーナーのチートデータ (`.mcf`) |

次のフォルダは、blueMSX+ が起動時に作成します。

| フォルダ | 内容 |
| --- | --- |
| `Audio Capture` | 録音したファイルの初期設定の保存先 |
| `Video Capture` | 録画したファイルとリプレイの初期設定の保存先 |
| `Screenshots` | スクリーンショットの初期設定の保存先 |
| `QuickSave` | クイックセーブしたステート |
| `SRAM` | カートリッジや本体のバッテリーバックアップ RAM、フラッシュメモリの内容 |
| `Casinfo` | テープイメージごとのテープの位置 |

録音・録画・スクリーンショット・リプレイの保存先は、[オプション] → [録画・録音] で変更できます ([録画・録音](../features/recording.md) を参照)。

## 設定ファイルの保存場所 { #settings-location }

設定ファイルは、`blueMSX+.exe` と同じフォルダにある `bluemsx.ini` と `bluemsx_history.ini` です。`bluemsx_history.ini` には、最近使用したファイルなどが保存されます。

`blueMSX+.exe` と同じフォルダに書き込めない場合 (Program Files 以下に配置した場合など)、設定ファイル、起動時に作成するフォルダ、`Keyboard Config`、`Shortcut Profiles` は、ドキュメントフォルダ内の `blueMSX Temporary Files` フォルダに作成されます。そのほかのフォルダは、`blueMSX+.exe` と同じフォルダから読み込まれます。

blueMSX+ を別の場所へ移す場合や、バックアップを取る場合は、次のファイルとフォルダを保存してください。

- `bluemsx.ini`、`bluemsx_history.ini`
- `SRAM`、`QuickSave`
- `Keyboard Config`、`Shortcut Profiles` (割り当てを作成・変更した場合)
- `Machines` (実機の BIOS を置いた場合や、マシン構成を編集した場合)
- `Audio Capture`、`Video Capture`、`Screenshots` (保存先を変更していない場合)

!!! note "元の Machines フォルダが使用される場合"
    `bluemsx.ini` を別のフォルダに移動またはコピーすると、移動先やコピー先でも、元のフォルダの `Machines` が使用されることがあります。v3.1.0 と v3.1.1 では、`Machines` フォルダの場所が `bluemsx.ini` に自動的に保存されるためです。移動先やコピー先で v3.2.0 以降を使用しても、保存された場所は残ります。`blueMSX+.exe` と同じフォルダの `Machines` を使用するには、blueMSX+ を終了した状態で、`bluemsx.ini` から `emulation.machinesDir` の行を削除してください。
