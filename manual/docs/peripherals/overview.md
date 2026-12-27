# 周辺機器の概要

周辺機器の章では、MSX に接続する機器の使い方を説明します。blueMSX+ では、音源・VDP・ストレージなどのカートリッジを「特殊カートリッジ」として ROM スロットに挿入して使用します。プリンターやビデオ入力のように、[オプション] メニューで PC 側の接続先を選択して使用する機器もあります ([プリンター・シリアルポート](printer-serial.md)、[ネットワーク](network.md)、[ビデオ入力](video-in.md) を参照)。

## 特殊カートリッジ { #special-cartridges }

特殊カートリッジは、[ファイル] → [ROMスロット 1] (または [ROMスロット 2]) → [特殊カートリッジ] から挿入します。種類ごとにサブメニューに分かれています。

![特殊カートリッジ サブメニュー](../assets/features/menu-special-cartridges.png)

| サブメニュー | 含まれるカートリッジ |
| --- | --- |
| [音源カートリッジ](sound-cartridges.md) | Joyrex PSG カートリッジ、SCC カートリッジ、SCC-I カートリッジ、FM-PAC カートリッジ、MSX-AUDIO、MoonSound、Yamaha SFG-01、Yamaha SFG-05、Makoto、[Y8960](../features/y8960.md) カートリッジ |
| [VDP カートリッジ](vdp-cartridges.md) | [GFX9000](vdp-cartridges.md#v9990)、[Video9000](vdp-cartridges.md#v9990)、[V9968](../features/v9968.md) カートリッジ |
| [IDE カートリッジ](ide-scsi.md) | Sunrise IDE、Beer IDE、GIDE |
| [SCSI カートリッジ](ide-scsi.md) | MEGA-SCSI、WAVE-SCSI (それぞれ容量を選択)、Gouda SCSI |
| Nowind USB Disk Controller | MSXDOS1、MSXDOS2 |
| MegaFlashROM | MegaFlashROM SCC、MegaFlashROM SCC+、[MegaFlashROM SCC+ SD](mfrsd.md) |
| Flash カートリッジ | ASCII16-X、Yamanooto、Flash-ROM SCC |

[特殊カートリッジ] の直下には、[ゲームリーダーに接続](game-reader.md)、[Rookie Drive NX](rookie-drive.md)、PAC カートリッジ、Sony HBI-55 カートリッジ、[Philips NMS1210 Serial Interface](printer-serial.md#serial-port)、[SM-X WiFi](network.md#sm-x-wifi) があります。外部RAM カートリッジ、メガRAM カートリッジ、似非RAM カートリッジ、似非SCC カートリッジは、それぞれのサブメニューで容量を選択して挿入します。

ほかのページで説明していないカートリッジの概要は次のとおりです。

- Nowind USB Disk Controller: 挿入すると、[ファイル] → [ハードディスク / SDカード] に `Disk 1`〜`Disk 4` が表示され、ディスクイメージを挿入できます。[MSXDOS1] と [MSXDOS2] では、読み込む ROM が異なります ([Shared Roms に置くファイル](#shared-roms) を参照)
- MegaFlashROM SCC、MegaFlashROM SCC+、[Flash カートリッジ] の各カートリッジ: フラッシュメモリを持つカートリッジです。ROM イメージは読み込まず、MSX から書き込んだ内容を使用します
- PAC カートリッジ、Sony HBI-55 カートリッジ: データを保存するためのバッテリーバックアップ RAM (SRAM) を持つカートリッジです。内容は `SRAM` フォルダに保存されます
- 外部RAM カートリッジ、メガRAM カートリッジ: MSX に RAM を追加するカートリッジです
- 似非RAM カートリッジ、似非SCC カートリッジ: SRAM を持つカートリッジです。内容は `SRAM` フォルダに保存されます

マシンが内蔵している機能と同じカートリッジや、2 本同時に挿入できないカートリッジを挿入しようとした場合は、その旨のメッセージが表示されます。フラッシュメモリを持つカートリッジでは、MSX が書き込んだ内容が `SRAM` フォルダに保存され、次回の挿入時に読み込まれます。

## Shared Roms に置くファイル { #shared-roms }

次のカートリッジは、挿入したときに `Machines/Shared Roms/` フォルダから決まった名前のファイルを読み込みます。これらのファイルは同梱していないため、利用者が用意して置きます。

| カートリッジ | ファイル名 | ファイルがない場合 |
| --- | --- | --- |
| FM-PAC カートリッジ | `FMPAC.rom` | blueMSX+ に組み込まれた最小限の ROM で動作します |
| MoonSound | `MOONSOUND.rom` | 波形 ROM の音色は鳴りません (FM 音源とサンプル RAM は動作します) |
| [Yamaha SFG-01](sound-cartridges.md) | `SFG-01.rom` | YM2151 は動作しますが、SFG の BIOS を使うソフトウェアは使用できません |
| [Yamaha SFG-05](sound-cartridges.md) | `SFG-05.rom` | YM2164 は動作しますが、SFG の BIOS を使うソフトウェアは使用できません |
| [Makoto](sound-cartridges.md) | `ym2608_rhythm.rom` | リズム音源が鳴りません |
| [Sunrise IDE](ide-scsi.md) | `SUNRISEIDE.rom` | BIOS がないため、MSX からドライブを使用できません |
| [Beer IDE](ide-scsi.md) | `beeride.rom` | 同上 |
| [Gouda SCSI](ide-scsi.md) | `novaxis.rom` | 同上 |
| [MegaFlashROM SCC+ SD](mfrsd.md) | `mfrsd.rom` | フラッシュメモリが空のため、MSX から SD カードを使用できません |
| [Rookie Drive NX](rookie-drive.md) | `RDFIRMWA.ROM` | フラッシュメモリが空のため、MSX から USB ドライブを使用できません |
| Nowind USB Disk Controller | `nowindDos1.rom` (MSXDOS1 用)、`nowindDos2.rom` (MSXDOS2 用) | カートリッジは動作しません |
| [SM-X WiFi](network.md#sm-x-wifi) | `ESPUNAPI_IO.rom` | BIOS がないため、TCP-IP UNAPI が組み込まれず、ネットワークを使用できません |

ファイルを読み込めなかったときは、「Shared Roms から読み込めませんでした:」の下にカートリッジの名前とファイル名が表示されます。ファイル名の後に「（内容不一致）」が付いている場合は、ファイルはありますが、blueMSX+ が対応している内容と異なるため使用できません。

## ROM ファイルで挿入する機器 { #devices-inserted-as-rom-files }

次の機器は [特殊カートリッジ] にはなく、機器の ROM イメージを ROM カートリッジとして挿入して使用します。[ファイル] → [ROMスロット 1] → [挿入] で ROM イメージを選択し、種類が自動で判別されない場合は、ダイアログの [ROM タイプ] 欄で種類を選択します ([ROM カートリッジ](../basics/media.md#rom-cartridges) を参照)。ROM イメージは同梱していないため、利用者が用意します。

| 機器 | [ROM タイプ] で選ぶ名前 | 必要な ROM |
| --- | --- | --- |
| FDD インターフェース | National Disk Controller、Philips Disk Controller、Microsol Disk Controller、TC8566AF Disk Controller、TC8566AF Turbo-R Disk Controller、Normal + Disk Patch | FDD インターフェースのディスク BIOS |
| MSX-DOS2 カートリッジ | MSXDOS 2 | MSX-DOS2 カートリッジの ROM |
| MSX-AUDIO | MSX-AUDIO | MSX-AUDIO カートリッジ (FS-CA1 など) の ROM |
| [Sony HBI-V1 (ビデオデジタイザー)](video-in.md) | Sony HBI-V1 Digitizer | HBI-V1 の ROM |

FDD インターフェースのカートリッジを挿入すると、FDD を持たないマシン構成でも、[ディスクドライブ A] (または [ディスクドライブ B]) に挿入したディスクを MSX から使用できます。ただし、MSX2・MSX2+・MSXturboR の C-BIOS のマシン構成のうち、名前に FDD が付かないものはドライブが無効に設定されているため、[Normal + Disk Patch] 以外ではディスクを読み書きできません。

[音源カートリッジ] → [MSX-AUDIO] で挿入した MSX-AUDIO には ROM がありません。ROM を使用する場合は、上の手順で ROM イメージを挿入します。

## ジョイスティックポートの機器 { #joystick-port }

ジョイスティック、マウス、光線銃などのジョイスティックポートに接続する機器は、カートリッジとは別に、ポートごとに選択します。選択と、PC のキー・ゲームパッド・マウスの割り当ては、[ツール] → [コントローラー / キーボード構成編集] の [Joystick 1]・[Joystick 2] タブで行います ([入力設定](../settings/input.md) を参照)。DIGIblue SUITE-X2 のテーマでは、[CONTROL のページ](../basics/main-window.md#control-page) の [ONE]・[TWO] からも選択できます。
