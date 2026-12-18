# C-BIOS について

[C-BIOS](https://cbios.sourceforge.net/) は、オープンソースの MSX BIOS です。blueMSX+ には C-BIOS を使用するマシン構成を同梱しているため、実機の BIOS を用意しなくても、ROM イメージのソフトウェアを実行できます。

MSX2、MSX2+、MSXturboR のマシン構成で使用している C-BIOS は、blueMSX+ 向けに拡張した特別版です。元の C-BIOS 0.29 に、フロッピーディスクからの起動と MSXturboR への対応を加えています。変更を加えた C-BIOS とドライバのソースコードは、<https://github.com/Hesoten/cbios-nextor_FDD-and-turboR> で公開しています。

名前に `FDD` を含むマシン構成には、フロッピーディスクドライブ (FDD) と、MSX-DOS 互換の OS である Nextor の ROM を配置しています。これらのマシン構成では、フロッピーディスクから起動するソフトウェアも実行できます。

C-BIOS のマシン構成で起動すると、次のロゴが表示されます。

![C-BIOS で起動したときの画面](../assets/getting-started/cbios-logo.png){ width="472" }

## C-BIOS でできないこと { #c-bios-limitations }

- C-BIOS には MSX-BASIC が含まれていません。MSX-BASIC を使用するソフトウェアは実行できません
- カセットテープで販売されたソフトウェアの多くも、MSX-BASIC から読み込む (`BLOAD "CAS:",R`、`CLOAD`、`RUN "CAS:"` など) ため、実行できません
- カートリッジもディスクも挿入せずに実行すると、MSX-BASIC を起動できないため、メッセージを表示して止まります。FDD のないマシン構成では「No cartridge found.」、FDD のあるマシン構成では「ERROR:CALLED NON EXISTING BASIC.」と表示されます

MSX-BASIC を使用するソフトウェアを実行するには、実機の BIOS を使用するマシン構成を選択します ([マシン構成と BIOS](../reference/machines-and-bios.md#using-a-real-bios) を参照)。

## 同梱のマシン構成 { #included-machine-configurations }

マシン構成は、[オプション] → [エミュレーション] の [マシン構成] で選択します ([初回起動とマシン選択](first-run.md#choosing-a-machine) を参照)。

| 系統 | FDD なし | FDD あり |
| --- | --- | --- |
| MSX | `MSX - C-BIOS`<br>`MSX - C-BIOS - JP`<br>`MSX - C-BIOS - EU`<br>`MSX - C-BIOS - BR` | — |
| MSX2 | `MSX2 - C-BIOS`<br>`MSX2 - C-BIOS - JP`<br>`MSX2 - C-BIOS - EU`<br>`MSX2 - C-BIOS - BR` | `MSX2 - C-BIOS FDD`<br>`MSX2 - C-BIOS FDD - JP`<br>`MSX2 - C-BIOS FDD - EU`<br>`MSX2 - C-BIOS FDD - BR` |
| MSX2+ | `MSX2+ - C-BIOS`<br>`MSX2+ - C-BIOS - JP`<br>`MSX2+ - C-BIOS - EU`<br>`MSX2+ - C-BIOS - BR` | `MSX2+ - C-BIOS FDD`<br>`MSX2+ - C-BIOS FDD - JP`<br>`MSX2+ - C-BIOS FDD - EU`<br>`MSX2+ - C-BIOS FDD - BR` |
| MSXturboR | `MSXturboR - C-BIOS` | `MSXturboR - C-BIOS FDD` |

- 名前の末尾に地域のないものは国際版 (60 Hz) です。JP は日本向け、EU は欧州向け (50 Hz)、BR はブラジル向けの版です
- MSX2・MSX2+ の JP のマシン構成と、MSXturboR のマシン構成では、漢字 ROM として A to C 氏制作の「漢字ROM image file for msx emulaters」を使用しています

## バージョンとライセンス { #versions-and-licenses }

MSX のマシン構成では C-BIOS 0.29a を、MSX2、MSX2+、MSXturboR のマシン構成では拡張版の C-BIOS 0.29+ を使用しています。FDD のあるマシン構成の Nextor は、バージョン 2.1.4 です。

ライセンスは、各マシン構成のフォルダにある `cbios.txt` (C-BIOS)、`LICENSE-Nextor.md` と `LICENSE-TC8566AF.txt` (Nextor とフロッピーディスクコントローラー用のドライバ) を参照してください。
