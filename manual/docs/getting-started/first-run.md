# 初回起動とマシン選択

## 起動直後の画面 { #screen-after-startup }

起動直後は、エミュレーションが停止した状態でメインウィンドウが表示されます。

![起動直後のメインウィンドウ](../assets/getting-started/main-window.png)

メインウィンドウの各部については [メインウィンドウ](../basics/main-window.md) を参照してください。

表示言語は [オプション] → [言語] で変更できます。

## マシン構成の選択 { #choosing-a-machine }

初回起動時のマシン構成は `MSX - C-BIOS` です。ただし、初回起動の前に実機の BIOS の ROM ファイルを `Machines` フォルダに置いた場合は、別のマシン構成が選択されることがあります。C-BIOS はオープンソースの MSX BIOS で、実機の BIOS を用意しなくてもエミュレーションを開始できます。C-BIOS については [C-BIOS について](cbios.md) を参照してください。

マシン構成は、設定ダイアログの [エミュレーション] タブで選択します。このページの図の番号は、手順の番号に対応します。

1. [オプション] メニューを開きます
2. [エミュレーション] を選択します
3. 設定ダイアログの [エミュレーション] タブで、[一般] グループの [マシン構成] から、使用するマシン構成を選択します
4. [OK] をクリックします

![オプションメニュー](../assets/getting-started/menu-options.png){ .bmx-annotated }

![設定ダイアログのエミュレーションタブ](../assets/getting-started/dialog-emulation.png){ .bmx-annotated }

C-BIOS のマシン構成でフロッピーディスクのソフトウェアを使う場合は、名前に `FDD` を含むマシン構成を選択します ([C-BIOS について](cbios.md) を参照)。

実機の BIOS を使用するマシン構成については、[マシン構成と BIOS](../reference/machines-and-bios.md) を参照してください。

## ソフトウェアの挿入 { #inserting-software }

動かしたいソフトウェアの ROM イメージを、次の手順で挿入します。

1. [ファイル] メニューを開きます
2. [ROMスロット 1] を選択します
3. [挿入] を選択し、表示されるダイアログで ROM イメージのファイルを選択します

![ROM スロット メニュー](../assets/getting-started/menu-rom-slot.png){ .bmx-annotated }

ディスクイメージは、手順 2 で [ディスクドライブ A] を選択して、同じように挿入します。

詳しくは [ROM / ディスク / テープ](../basics/media.md) を参照してください。

## 実行の開始 { #starting-emulation }

次の手順でエミュレーションを開始します。`F9` キーでも開始できます。

1. [実行] メニューを開きます
2. [実行] を選択します

![実行メニュー](../assets/getting-started/menu-run.png){ .bmx-annotated }

ROM カートリッジを挿入した場合は、初期設定では自動的にリセットされ、エミュレーションが開始します。実行中にディスクを挿入した場合は、リセットすると起動します。実行、停止、リセットの操作は [起動・リセット・一時停止](../basics/running.md) を参照してください。
