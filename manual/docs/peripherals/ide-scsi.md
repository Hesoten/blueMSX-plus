# IDE・SCSI カートリッジ

IDE・SCSI カートリッジは、IDE や SCSI のハードディスクなどを MSX に接続するためのインターフェースです。blueMSX+ では、ハードディスクの代わりに PC 上のディスクイメージを、カートリッジのドライブに挿入して使用します。

## カートリッジの種類 { #cartridge-types }

| カートリッジ | 内容 |
| --- | --- |
| Sunrise IDE | IDE 機器を 2 台まで接続できる IDE インターフェースです |
| Beer IDE | 8255 を使った IDE インターフェースです。メモリマッパーや MSX-DOS 2 がなくても動作するため、MSX1 でも使用できます |
| GIDE | 時計 (RTC) を搭載した IDE インターフェースです。blueMSX+ は RTC もエミュレートします |
| MEGA-SCSI | ESE Artists' Factory の SCSI インターフェースです。BIOS をカートリッジの SRAM に格納します |
| WAVE-SCSI | blueMSX+ では、MEGA-SCSI に SCC を加えたカートリッジとしてエミュレートします |
| Gouda SCSI | MSX Club Gouda の SCSI インターフェースです |

Sunrise IDE、Beer IDE、Gouda SCSI は、`Machines/Shared Roms/` フォルダに置いた BIOS の ROM ファイルを使用します ([Shared Roms に置くファイル](overview.md#shared-roms) を参照)。

MEGA-SCSI と WAVE-SCSI は、ROM ファイルの代わりにカートリッジの SRAM の BIOS を使用します。SRAM の内容は `SRAM` フォルダに保存されます。初めて挿入したときの SRAM は空で、BIOS がないため、そのままではドライブを使用できません。

## 使い方 { #how-to-use }

IDE・SCSI カートリッジを使うには、カートリッジを挿入してから、そのドライブにディスクイメージを挿入します。

1. [ファイル] → [ROMスロット 1] (または [ROMスロット 2]) → [特殊カートリッジ] から、[IDE カートリッジ] または [SCSI カートリッジ] のサブメニューでカートリッジを選択します
2. [ファイル] → [ハードディスク / SDカード] に、挿入したカートリッジのドライブがサブメニューとして表示されます。ドライブのサブメニューから、イメージを挿入するか、空のイメージを作成して挿入します ([ハードディスク / SD カード](../basics/media.md#hard-disk-sd-card) を参照)

ドライブの名前の数字は、[ROMスロット 1] に挿入したカートリッジでは 0、[ROMスロット 2] では 1 になります。次の表は [ROMスロット 1] に挿入した場合です。

| カートリッジ | [ハードディスク / SDカード] に表示されるドライブ | 実行中のイメージの交換 |
| --- | --- | --- |
| Sunrise IDE | [IDE0  - Sunrise Primary]、[IDE0  - Sunrise Secondary] | 不可 |
| Beer IDE | [IDE0 Beer] | 不可 |
| GIDE | [IDE0 GIDE] | 不可 |
| MEGA-SCSI | [SCSI0 MEGA-SCSI #0] 〜 [SCSI0 MEGA-SCSI #7] | 可 |
| WAVE-SCSI | [SCSI0 WAVE-SCSI #0] 〜 [SCSI0 WAVE-SCSI #7] | 可 |
| Gouda SCSI | [SCSI0 Gouda SCSI #0] 〜 [SCSI0 Gouda SCSI #7] | 可 |

交換が「不可」のカートリッジでは、エミュレーションの実行中はドライブのサブメニューの項目を選択できません。エミュレーションを停止してから挿入・取り出しを行います。「可」のカートリッジでも、[ディレクトリ挿入] で挿入したディレクトリは、実行中には挿入・取り出しができません。SCSI カートリッジのドライブには、PC の CD-ROM ドライブを接続する [CD-ROM挿入] もあります ([CD-ROM](../settings/ports.md#cd-rom) を参照)。

## ディスクの準備 { #preparing-the-disk }

空のイメージを MSX から使用するには、パーティションの作成とフォーマットが必要です。方法とツールはカートリッジの BIOS によって異なるため、それぞれのハードウェアと、そのツールのマニュアルを参照してください。

参考リンク:

- [MSX IDE interfaces (MSX FAQ)](https://faq.msxnet.org/ide.html)
- [MSX SCSI interfaces (MSX FAQ)](https://faq.msxnet.org/scsi.html)
- [BEER IDE (Hans Otten 氏)](https://hansotten.file-hunter.com/do-it-yourself/beer-ide)
