# Rookie Drive NX

Rookie Drive NX は、xavirompe 氏が製作した、USB メモリや USB のハードディスクを MSX で使用するためのカートリッジです。ファームウェアには Nextor が含まれており、USB ドライブを Nextor のドライブとして使用できます。

## 使い方 { #how-to-use }

Rookie Drive NX を使うには、次の手順でファームウェアを用意し、カートリッジと USB ドライブを挿入します。

1. [Rookie Drive のダウンロードページ](https://rookiedrive.com/download/) の Firmware から、Rookie Drive NX のファームウェアの最新版 `RDFIRMWA.ROM` をダウンロードします
2. `RDFIRMWA.ROM` を blueMSX+ の `Machines/Shared Roms/` フォルダに置きます
3. [ファイル] → [ROMスロット 1] (または [ROMスロット 2]) → [特殊カートリッジ] → [Rookie Drive NX] を選択します
4. [ファイル] → [ハードディスク / SDカード] から、USB ドライブとしてイメージを挿入します。空のイメージを作成した場合は、[SD カード・USB メディアの準備](sd-usb-setup.md) を参照してパーティションを作成します

イメージのほかに、[ディレクトリ挿入] で PC のディレクトリを、[物理ドライブを挿入] で PC に接続した USB メディアや SD カードを挿入することもできます ([ハードディスク / SD カード](../basics/media.md#hard-disk-sd-card) を参照)。そのほかの USB 機器の接続と、USB FDD モードには対応していません。

`RDFIRMWA.ROM` は、初めて挿入したときにフラッシュメモリの初期内容として読み込まれます。以後のフラッシュメモリの内容は `SRAM` フォルダの `rookiedrivenx.sram` に保存され、`RDFIRMWA.ROM` は読み込まれません。

参考リンク:

- [Rookie Drive](https://rookiedrive.com/)

## ROM ディスク (参考) { #rom-disk }

Rookie Drive NX のフラッシュメモリには ROM ディスク (ファームウェアでの名前は Disk-ROM) の領域があり、ドライブ A: になります。USB ドライブはドライブ B: です。`RDFIRMWA.ROM` から読み込んだ初期状態では、ROM ディスクは空です。

USB ドライブのルートディレクトリに `FIRST.USB` という名前のファイル (中身は空でかまいません) を作成すると、次に起動したときから USB ドライブがドライブ A:、ROM ディスクがドライブ B: になります。

ROM ディスクの書き込みと消去は、Rookie Drive Recovery の画面で行います。[ハードリセット] (`F12`) を押した直後から `Ctrl + R` を押し続け、画面が表示されたらキーを離します。

- 書き込み: ROM ディスクのイメージ `RDDISK.DSK` を USB ドライブのルートディレクトリに置き、`F2` (「[F2] Install Disk-ROM (RDDISK.DSK)」) を押して `Y` で確定します。イメージは [Rookie Drive のダウンロードページ](https://rookiedrive.com/download/) で配布されています
- 消去: `F3` (「[F3] Erase Disk-ROM」) を押して `Y` で確定します。消去しても ROM ディスクのドライブはなくならず、ドライブの順番も変わりません

処理が終わったら、`Esc` を押してマシンを再起動します。

<span class="bmx-pair">
<span class="bmx-pair__item">![Rookie Drive Recovery の画面](../assets/peripherals/rookie-recovery-menu.png)<span class="bmx-pair__caption">Rookie Drive Recovery の画面</span></span>
<span class="bmx-pair__item">![FIRST.USB を作成した後のドライブ A: の内容](../assets/peripherals/rookie-first-usb.png)<span class="bmx-pair__caption">FIRST.USB を作成した後のドライブ A:</span></span>
</span>

起動時に `H` を押し続けると、そのときに使えるキーの一覧が表示されます。
