# マシン構成と BIOS

マシン構成の置き場所と、実機の BIOS を使用する方法を説明します。

## Machines フォルダ { #machines-folder }

エミュレーションする機種は「マシン構成」として、`Machines` フォルダに機種ごとのフォルダで格納されています。各フォルダには、その機種のハードウェア構成を記述した `config.ini` が含まれます。`config.ini` の `[Slots]` には、機種が使用する ROM ファイルのパスが書かれています。

マシン構成の選択は、[オプション] → [エミュレーション] の [マシン構成] で行います ([エミュレーション設定](../settings/emulation.md#general) を参照)。

## C-BIOS のマシン構成 { #c-bios-machine-configurations }

同梱のマシン構成のうち、名前に `C-BIOS` を含むものは、オープンソースの MSX BIOS である C-BIOS を使用します。実機の BIOS を用意しなくても使用できますが、MSX-BASIC を使用するソフトウェアは実行できません。同梱の C-BIOS のマシン構成の一覧は、[C-BIOS について](../getting-started/cbios.md) を参照してください。

## 実機の BIOS を使用する { #using-a-real-bios }

同梱のマシン構成のうち、C-BIOS 以外のものは、実機の BIOS ROM を使用します。BIOS ROM は同梱していないため、利用者が自身の MSX から吸い出して用意します。ROM ファイルは、`config.ini` の `[Slots]` に書かれたパスとファイル名で配置します。機種のフォルダ (`Machines/<対象機種>/`) に置くものと、複数の機種で共有する `Machines/Shared Roms/` に置くものがあります。

### 実機からの BIOS の吸い出し { #dumping-the-bios }

実機と同等の環境で使用するには、MSX から機種固有の BIOS 群 (メイン BIOS、SUB ROM、漢字 ROM、DISK ROM、内蔵ソフトなど) を吸い出して用意する必要があります。次は手順の例です。

1. PC と MSX の間でファイルを転送する手段を用意します。フロッピーディスク (PC 側に 2DD のディスクを読み書きできる FDD)、SD カード ([MegaFlashROM SCC+ SD](https://www.msxcartridgeshop.com) など)、Wi-Fi ([ESERAMair](https://github.com/t-bucchi/ESERAMair) など) が使用できます
2. `Machines/<対象機種>/config.ini` の `[Slots]` に書かれた ROM を吸い出します。次のツールが使用できます
    - **BIOSDUMP**: リリースアーカイブの `Tools/BIOSDUMP/` に収録しています。MSX-DOS 上で `config.ini` を読み込み、各 ROM を吸い出します。使い方は同じフォルダの `README.ja.txt` (英語は `README.txt`) を参照してください
    - **[TINY SLOT CHECKER](https://tiny-yarou.com/slotchecker.html)** (TINY野郎氏制作): `config.ini` のスロット番号を見ながら、各スロットの ROM を 1 つずつ保存します
3. ファイル名を `config.ini` の記述と一致させて配置し、[オプション] → [エミュレーション] の [マシン構成] でその機種を選択します

!!! warning "法的注意"
    BIOS ROM は各メーカー等の著作物です。**自身が所有する実機から吸い出し、個人利用の範囲内で使用してください。**吸い出した ROM ファイルの配布・共有・アップロードは行わないでください。

