# ライセンスと謝辞

## ライセンス { #license }

- GPLv2 ライセンスのソースコードを含むため、blueMSX+ 全体としては GPLv2 でライセンスされます。誰でも自由に複製、改変、配布できますが、改変した実行ファイルを配布する場合は、改変後のソースコードを公開するなど、GPL に準拠した扱いが必要です
- GPLv2 の全文は、リリースアーカイブの `LICENSE.txt` にあります (ソースコードでは [`LICENSE`](https://github.com/Hesoten/blueMSX-plus/blob/main/LICENSE))
- C-BIOS のマシン構成に同梱のファイルは、それぞれ次のライセンスに従います
    - C-BIOS: 各 C-BIOS マシン構成のフォルダの `cbios.txt`
    - Nextor: C-BIOS FDD 版のマシン構成のフォルダの `LICENSE-Nextor.md`
    - TC8566AF FDC ドライバ: C-BIOS FDD 版のマシン構成のフォルダの `LICENSE-TC8566AF.txt`
- 「漢字ROM image file for msx emulaters」のライセンスは `Machines/Shared Roms/LICENSE-KANJI.txt` を参照してください
- Y8960 カートリッジのプリセット音色 (`y8960_opll_voices.bin`) のライセンスは `Machines/Shared Roms/LICENSE-y8960_opll_voices.txt` を参照してください
- blueMSX+ に含まれるその他のサードパーティ製コンポーネントのライセンス文書は、リリースアーカイブとソースコードの [`licenses`](https://github.com/Hesoten/blueMSX-plus/tree/main/licenses) フォルダにあります

MSX は MSX ライセンシングコーポレーションの登録商標です。

## 謝辞 { #credits }

素晴らしい MSX エミュレータを開発された、Daniel Vik 氏をはじめとするオリジナル blueMSX の開発チームおよびコントリビューターの皆様に深く感謝いたします。

blueMSX+ の機能拡張やデバッグにあたっては、openMSX を参考にさせていただきました。  
継続的に素晴らしい MSX エミュレータの開発を続けられている開発メンバーおよびコントリビューターの皆様にも、敬意と感謝を表します。

Nuked-OPLL は Nuke.YKT 氏の著作物です。  
emu2413 および emu8950 は Mitsutaka Okazaki 氏の著作物です。  
TMS9918A パッチは uniskie 氏の著作物です。  
Makoto (YM2608)・Y8960 カートリッジ、MSX-AUDIO の修正などは madscient 氏にご提供いただきました。  
MSX Game Reader 対応の復活と SCC の音声の再生は、Sebbeug 氏にご提供いただきました。  
V9968 の geo3d 3D コプロセッサは Alexander Marra Moncks 氏の著作物です。  
V9968 の EPAL の修正は nnkgw 氏にご提供いただきました。  
これらの素晴らしい機能を blueMSX+ に取り込ませていただきました。心より御礼申し上げます。

blueMSX+ には、オープンソースの MSX BIOS 実装である C-BIOS をベースに MSXturboR やディスク起動への対応を加えたマシン構成を同梱しています。  
これにより、MSX 実機の BIOS ROM を用意しなくても多くのソフトウェアを実行できます。

C-BIOS の詳細については、Machines フォルダの C-BIOS 利用マシン構成に同梱の `cbios.txt` および
<https://cbios.sourceforge.net/> を参照してください。  
BouKiCHi、Reikan、Maarten ter Huurne、Albert Beevendorp、Patrick van Arkel、Manuel Bilderbeek、Joost Yervante Damad、Jussi Pitkänen、Eric Boon の各氏をはじめとする C-BIOS プロジェクトの皆様に、このような素晴らしい互換 BIOS を開発していただき、また自由に再配布可能な形で公開していただいていることに感謝申し上げます。

C-BIOS FDD 版のマシン構成では、ディスクカーネルとして **Nextor** を使用しています。  
Nextor を開発され、継続的に改良を続けられ、またこのようなプロジェクトが成立する形でソースコードを公開していただいている Nestor Soriano Vilchez (Konamiman) 氏に、心より御礼申し上げます。

C-BIOS の MSX2・MSX2+ の JP 版および MSXturboR のマシン構成には、A to C 氏制作の「漢字ROM image file for msx emulaters」を使用しています。
パブリックドメインの jiskan16 フォントに MSX 固有グリフを手描きで加えた、自由に再配布可能な漢字フォント ROM を制作された A to C 氏に御礼申し上げます。

このマニュアルの画面写真には、次のソフトウェアを使用させていただきました。

- [乙女烈拳ブンガルア](https://www.msxdev.org/2024/10/25/msxdev24-13-maidens-extreme-fist-bun-ga-rua/): MSXdev24 総合第 1 位・ベストサウンド第 1 位、RETROMIXIS GAMES (むらかた とうじ氏)
- [WHIZだもんね♥](https://www.mameson.com/beforeweb/before_web_frame.html): MSX・FAN 1990年8月号掲載、Maeda Mameo 氏
- [NIGHT RAVEN](https://github.com/kanon-ai/V9968_Geo3D_SampleDemo): V9968 Geo3D サンプルデモ、Kanon 氏

MSX Resource Center や GitHub などでフィードバックや要望をくださった皆様にも御礼申し上げます。

blueMSX+ の改良コードは Claude Code で開発しています。  
求める機能追加や不具合修正を次々に実現していく能力に、驚きと畏怖の念を覚えます。
