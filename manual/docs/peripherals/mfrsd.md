# MegaFlashROM SCC+ SD

MegaFlashROM SCC+ SD は、Manuel Pazos 氏が開発したカートリッジです。フラッシュメモリに書き込んだ ROM イメージを実行する MegaFlashROM SCC+ に SD カードのスロットが加わっており、SD カードを Nextor のドライブとして使用できます。コナミの SCC+ も搭載しています。blueMSX+ は、1 MB の MegaFlashROM SCC+、512 KB のメモリマッパー、2 つの SD カードスロットをエミュレートします。

## 使い方 { #how-to-use }

MegaFlashROM SCC+ SD を使うには、次の手順でファームウェアを用意し、カートリッジと SD カードを挿入します。

1. [MSX Cartridge Shop](https://www.msxcartridgeshop.com) の Flash → MegaFlashROM SCC+ SD → openMSX ROM から、openMSX 用ファイル `mfrsd.zip` をダウンロードします
2. `mfrsd.zip` を展開し、中の `mfrsd.rom` を blueMSX+ の `Machines/Shared Roms/` フォルダに置きます
3. [ファイル] → [ROMスロット 1] (または [ROMスロット 2]) → [特殊カートリッジ] → [MegaFlashROM] → [MegaFlashROM SCC+ SD] を選択します
4. [ファイル] → [ハードディスク / SDカード] から、SD カードとしてイメージを挿入します。空のイメージを作成した場合は、[SD カード・USB メディアの準備](sd-usb-setup.md) の手順でパーティションを作成します

イメージのほかに、[ディレクトリ挿入] で PC のディレクトリを、[物理ドライブを挿入] で PC に接続した SD カードや USB メディアを挿入することもできます ([ハードディスク / SD カード](../basics/media.md#hard-disk-sd-card) を参照)。

`mfrsd.rom` は、初めて挿入したときにフラッシュメモリの初期内容として読み込まれます。以後のフラッシュメモリの内容は `SRAM` フォルダの `megaflashromsccplussd.sram` に保存され、`mfrsd.rom` は読み込まれません。blueMSX+ が対応する版と異なる `mfrsd.rom` は読み込まれません ([Shared Roms に置くファイル](overview.md#shared-roms) を参照)。

カートリッジの PSG ポートで本体の PSG ポートを置き換える機能には対応していません。

## ROM ディスクを削除する { #deleting-the-rom-disk }

`mfrsd.rom` から読み込んだ初期状態のフラッシュメモリには、MSX-DOS やファイル管理ソフトウェアの MM を収めた ROM ディスクがあります。初期状態では ROM ディスクがドライブ A:、SD カードがドライブ B: になり、ROM ディスクから起動します。SD カードから起動するには、ROM ディスクを削除します。削除すると、SD カードスロット 1 の SD カードがドライブ A: になります。

1. [ハードリセット] (`F12`) を押した直後から、カーソルキーの `↑` を押し続けます
2. 「MegaFlashROM SCC+ SD recovery」の画面が表示されたら `↑` を離し、`F3` を押します (「F3 - Erase ROM disk」)
3. 「Are you sure (Y/N)?」で `Y` を押します。「Erased successfully!」と表示されたら削除は完了です
4. [ハードリセット] (`F12`) でマシンをリセットします

<span class="bmx-pair">
<span class="bmx-pair__item">![MegaFlashROM SCC+ SD の recovery の画面](../assets/peripherals/mfrsd-recovery-menu.png)<span class="bmx-pair__caption">recovery の画面</span></span>
<span class="bmx-pair__item">![ROM ディスクを削除した画面](../assets/peripherals/mfrsd-recovery-erase.png)<span class="bmx-pair__caption">F3 で削除した画面</span></span>
</span>

リセット後は、SD カードに MSX-DOS のシステムファイルがなければ MSX-BASIC が起動します。

ROM ディスクを元に戻すには、blueMSX+ を終了してから `SRAM` フォルダの `megaflashromsccplussd.sram` を削除します。次に挿入したときに `mfrsd.rom` が読み込まれ、フラッシュメモリ全体が初期状態に戻ります。
