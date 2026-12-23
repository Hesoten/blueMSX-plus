# blueMSX+

**Windows 11 向けにモダン化した MSX エミュレータ**

blueMSX+ は、多くの人に愛用されつつも、長らく更新が止まっている MSX エミュレータ [blueMSX](https://msxblue.com/bluemsx/jindex.htm) の非公式フォークです。Windows 11 向けに UI や音声周りを中心にモダン化し、様々な機能追加や、新しい MSX 規格への対応などを行っています。

**[ダウンロード](https://github.com/Hesoten/blueMSX-plus/releases)** | **[ユーザーズマニュアル](https://hesoten.github.io/blueMSX-plus/)** | [English](README.md)

<table>
<tr>
<td width="50%" align="center" valign="top"><img src="manual/docs/assets/home/hero-main-window.gif" alt="blueMSX+ のメインウィンドウ"><br><a href="https://hesoten.github.io/blueMSX-plus/latest/basics/main-window/">ダークモードに対応したメインウィンドウ</a></td>
<td width="50%" align="center" valign="top"><img src="manual/docs/assets/home/night-raven.gif" alt="NIGHT RAVEN を実行中の blueMSX+"><br><a href="https://hesoten.github.io/blueMSX-plus/latest/features/msx2pp/">MSX2++ 用の VDP、V9968 による 3D 描画</a></td>
</tr>
<tr>
<td width="50%" align="center" valign="top"><img src="manual/docs/assets/home/vdp-viewer.gif" alt="VDP ビューア"><br><a href="https://hesoten.github.io/blueMSX-plus/latest/features/vdp-viewer/">実行中の画面と VRAM を表示する VDP ビューア</a></td>
<td width="50%" align="center" valign="top"><img src="manual/docs/assets/home/mixer-detailed.gif" alt="詳細ミキサー"><br><a href="https://hesoten.github.io/blueMSX-plus/latest/features/mixer/">チャンネルごとに音量を調整できる詳細ミキサー</a></td>
</tr>
</table>


## ユーザーズマニュアル

**<https://hesoten.github.io/blueMSX-plus/>** ([English](https://hesoten.github.io/blueMSX-plus/latest/en/))

インストール方法、設定、各機能、コマンドラインオプションは、マニュアルで説明しています。  
blueMSX+ のメニュー `ヘルプ` → `オンラインマニュアル` で、使用中のバージョンのマニュアルを開きます。


## v3.2.0 の変更点

- V9990 (GFX9000・Video9000) 対応の追加
- V9968 対応の追加 (geo3d 3D コプロセッサを含む)
- Makoto (YM2608)・Y8960 カートリッジ対応の追加
- Rookie Drive NX カートリッジ対応の追加
- SM-X WiFi カートリッジ対応の追加
- ゲームリーダー (MSX Game Reader) 対応の復活 (MSXGr-WinUSB で現在の Windows に対応、SCC の音声の再生)
- 挿入したディレクトリへの書き戻しと、ハードディスクへのディレクトリ挿入に対応
- MegaFlashROM SCC+ SD と Rookie Drive NX への、物理ドライブ (リムーバブルな USB・SD メディア) の挿入に対応
- VDP ビューア、詳細ミキサー、オーディオビューア、コントロールデッキの追加
- 1 フレーム進める・戻す機能の追加と、巻き戻し再生の改善
- 巻き戻し機能有効時のメモリ使用量の削減
- ライブ録画をウィンドウの表示どおりに記録するように変更
- 最高速度での実行と、デバイスアクセス時の高速化の改善
- AI エージェントがエミュレート中の MSX を調べて操作するための MCP サーバーとエージェント制御の追加
- MSX-DOS 用の BIOS ROM 吸い出しツール BIOSDUMP の同梱
- MSX の画面だけを表示するテーマ「なし」の追加
- コマンドラインオプションの拡充
- ROM 自動判別の改善と、データベースの更新
- エミュレーション精度の向上 (VDP・音源・CPU など)
- その他、多数の細かな修正・改善

すべての変更履歴は [`blueMSX/changes.txt`](blueMSX/changes.txt) (リリースアーカイブでは `changes.txt`) を参照してください。


## オリジナル blueMSX に対する主な改善点

- **Windows 11 ネイティブ対応**
  - 64bit アプリケーションで、UI のダークモードと高解像度ディスプレイに対応
- **Direct3D 12 による描画**
  - HDR 出力と拡大フィルタに対応
- **FM 音源の複数のバックエンド**
  - MSX-MUSIC と MSX-AUDIO に、Nuked-OPLL、emu2413、emu8950 などの高音質な FM 音源エミュレータを使用可能 (実行中に切り替えて聴き比べ可能)
- **MP4 での録画**
  - ライブ録画と、リプレイからの動画書き出しに対応
- **新しく対応した周辺機器**
  - MegaFlashROM SCC+ SD、Rookie Drive NX、SM-X WiFi、GFX9000・Video9000 (V9990)、Makoto (YM2608) など
- **新しいマッパーと ROM の判別**
  - NEO-8、NEO-16、Yamanooto、ASCII16-X などのマッパーに対応し、ROM の種類の自動判別と同梱のデータベースを改善
- **VDP ビューア**
  - 画面分割、パターン、スプライト、VRAM の使用状況を表示
- **詳細ミキサーとオーディオビューア**
  - 音源のチャンネルごとの音量の調整とミュート、波形や音程の表示
- **MSX2++ に向けた対応**
  - MSX2++ 用の VDP の V9968 と、音源カートリッジの Y8960 をエミュレート
- **MCP サーバー** (後述)
  - AI エージェントが、動作中の MSX を調べてプログラムをデバッグ可能


## 動作環境

- Windows 11: 64bit 版 blueMSX+ の主要な機能が動くことを確認しています
- Windows 10 (64bit): 動作する見込みですが、確認していません
- Windows 10 (32bit): 32bit 版 blueMSX+ が動作する可能性がありますが、確認していません
- Direct3D 12 対応 GPU と HDR 対応ディスプレイを推奨します


## 注意事項・免責事項

- MSX は MSX ライセンシングコーポレーションの登録商標です。

- blueMSX+ は正常動作を保証しない、**無保証**のソフトウェアです。本ソフトウェアの使用によって生じたいかなる損害 (データ消失・ハードウェア損傷・経済的損失等を含み、これらに限られない) について、**blueMSX+ およびオリジナル版 blueMSX の開発者・コントリビューターは一切の責任を負いません。**

- blueMSX+ は blueMSX の**非公式フォーク**です。**本ソフトウェアに関する問い合わせをオリジナル版 blueMSX の開発チームや、MSX 関連各社・各団体に行わないでください**。


## ライセンス

- GPLv2 ライセンスのソースコードを含むため、blueMSX+ 全体としては GPLv2 でライセンスされます。誰でも自由に複製、改変、配布できますが、改変した実行ファイルを配布する場合は、改変後のソースコードを公開するなど、GPL に準拠した扱いが必要です。
- GPLv2 の全文は [`LICENSE`](LICENSE) (リリースアーカイブでは `LICENSE.txt`) にあります。
- C-BIOS 利用マシン構成に同梱のファイルは、それぞれ以下のライセンスに従います。
  - C-BIOS: 各 C-BIOS マシン構成フォルダの `cbios.txt`
  - Nextor: C-BIOS FDD 版マシン構成フォルダの `LICENSE-Nextor.md`
  - TC8566AF FDC ドライバ: C-BIOS FDD 版マシン構成フォルダの `LICENSE-TC8566AF.txt`
- 「漢字ROM image file for msx emulaters」のライセンスは `Machines/Shared Roms/LICENSE-KANJI.txt` を参照してください。
- Y8960 カートリッジのプリセット音色 (`y8960_opll_voices.bin`) のライセンスは `Machines/Shared Roms/LICENSE-y8960_opll_voices.txt` を参照してください。
- blueMSX+ に含まれるその他のサードパーティ製コンポーネントのライセンス文書は [`licenses`](licenses) フォルダにあります。


## インストール

リリースアーカイブは [Releases](https://github.com/Hesoten/blueMSX-plus/releases) からダウンロードできます。  
インストール方法と、既存の blueMSX・blueMSX+ の設定を引き継ぐ方法は、ユーザーズマニュアルの [インストール](https://hesoten.github.io/blueMSX-plus/latest/getting-started/install/) を参照してください。


## AI エージェントでのデバッグ (MCP)

付属の MCP サーバー `Tools\bluemsx-mcp.exe` を使うと、Claude Code などの AI エージェントがエミュレート中の MSX の状態を調べたり、操作したりできます。設定と使い方は [`blueMSX/McpServer/README.ja.md`](blueMSX/McpServer/README.ja.md) (リリースアーカイブでは `Tools\bluemsx-mcp.ja.md`) にあります。


## ビルド方法

- **Visual Studio 2022** または **Visual Studio 2026** で対応するソリューションファイル (`blueMSX/Make/msvc2022/blueMSX.sln` または `blueMSX/Make/msvc2026/blueMSX.sln`) を開いてビルドしてください。


## 今後追加したい機能 (候補)

- デバッグ関連機能の拡充 (デバッガのトレーサーなど)
- データレコーダ UI の追加
- 巻き戻し再生 UI (OSD など) の追加
- エミュレーション速度の改善
- VGM 形式での録音
- [(Web 版..?)](https://x.com/hesoten_msx/status/2135695089339076885)


## 謝辞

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

この README の画面写真には、次のソフトウェアを使用させていただきました。

- [乙女烈拳ブンガルア](https://www.msxdev.org/2024/10/25/msxdev24-13-maidens-extreme-fist-bun-ga-rua/): MSXdev24 総合第 1 位・ベストサウンド第 1 位、RETROMIXIS GAMES (むらかた とうじ氏)
- [NIGHT RAVEN](https://github.com/kanon-ai/V9968_Geo3D_SampleDemo): V9968 Geo3D サンプルデモ、Kanon 氏

MSX Resource Center や GitHub などでフィードバックや要望をくださった皆様にも御礼申し上げます。

blueMSX+ の改良コードは Claude Code で開発しています。  
求める機能追加や不具合修正を次々に実現していく能力に、驚きと畏怖の念を覚えます。
