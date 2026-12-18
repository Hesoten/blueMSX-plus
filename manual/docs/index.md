# blueMSX+ について

<div class="bmx-hero" markdown>

<div class="bmx-hero__text" markdown>

blueMSX+ は、多くの人に愛用されつつも、長らく更新が止まっている MSX エミュレータ [blueMSX](https://msxblue.com/bluemsx/) の非公式フォークです。Windows 11 向けに UI や音声周りを中心にモダン化し、現在の PC でも快適に使えるようにしています。様々な機能追加や、新しい MSX 規格への対応などを行っています。

初めて使う場合は、[インストール](getting-started/install.md) と [初回起動とマシン選択](getting-started/first-run.md) を参照してください。やりたいことから説明を探す場合は、[目的別索引](guide.md) を参照してください。

</div>

![blueMSX+ のメインウィンドウ](assets/home/hero-main-window.gif){ .bmx-hero__shot }

</div>

## 主な特徴 { #main-features }

オリジナルの blueMSX との主な違いは次のとおりです。

<div class="grid cards bmx-cards" markdown>

-   ![Classic Dark テーマのタイトルバーとオプションメニュー](assets/home/card-main-window.png)

    **Windows 11 ネイティブ対応**

    64bit アプリケーションで、UI のダークモードと高解像度ディスプレイに対応しています。

    [:octicons-arrow-right-24: インストール](getting-started/install.md)

-   ![ビデオ設定](assets/settings/dialog-video.png)

    **Direct3D 12 による描画**

    HDR 出力と拡大フィルタを使えます。

    [:octicons-arrow-right-24: ビデオ設定](settings/video.md)

-   ![サウンド設定](assets/settings/dialog-sound.png)

    **FM 音源の複数のバックエンド**

    MSX-MUSIC と MSX-AUDIO に、Nuked-OPLL、emu2413、emu8950 などの高音質な FM 音源エミュレータを使えます。実行中に切り替えて聴き比べられます。

    [:octicons-arrow-right-24: サウンド設定](settings/sound.md)

-   ![録画・録音の設定](assets/settings/dialog-capture.png)

    **MP4 での録画**

    ライブ録画と、リプレイからの動画書き出しに対応しています。

    [:octicons-arrow-right-24: 録画・録音](features/recording.md)

-   ![特殊カートリッジのメニュー](assets/features/menu-special-cartridges.png)

    **新しく対応した周辺機器**

    MegaFlashROM SCC+ SD、Rookie Drive NX、SM-X WiFi、GFX9000・Video9000 (V9990)、Makoto (YM2608) などに対応しています。

    [:octicons-arrow-right-24: 周辺機器の概要](peripherals/overview.md)

-   ![ROM イメージを開くダイアログの ROM タイプの一覧](assets/home/card-rom-type.png)

    **新しいマッパーと ROM の判別**

    NEO-8、NEO-16、Yamanooto、ASCII16-X などのマッパーに対応し、ROM の種類の自動判別と同梱のデータベースを改善しています。

    [:octicons-arrow-right-24: ROM カートリッジ](basics/media.md#rom-cartridges)

-   ![VDP ビューア](assets/home/vdp-viewer.gif)

    **VDP ビューア**

    画面分割、パターン、スプライト、VRAM の使用状況を表示します。

    [:octicons-arrow-right-24: VDP ビューア](features/vdp-viewer.md)

-   ![詳細ミキサー](assets/home/mixer-detailed.gif)

    **詳細ミキサーとオーディオビューア**

    音源のチャンネルごとに音量の調整とミュートができ、波形や音程を表示します。

    [:octicons-arrow-right-24: ミキサーとオーディオビューア](features/mixer.md)

-   ![NIGHT RAVEN を実行中の blueMSX+](assets/home/card-msx2pp.png){ .bmx-card-whole }

    **MSX2++ に向けた対応**

    MSX2++ 用の VDP の V9968 と、音源カートリッジの Y8960 をエミュレートします。

    [:octicons-arrow-right-24: MSX2++ について](features/msx2pp.md)

-   ![エージェントの操作履歴](assets/features/agent-history.png)

    **MCP サーバー**

    AI エージェントが、動作中の MSX を調べてプログラムをデバッグできます。

    [:octicons-arrow-right-24: MCP サーバー](features/mcp-server.md)

</div>

## 動作環境 { #system-requirements }

- Windows 11: 64bit 版 blueMSX+ の主要な機能が動くことを確認しています
- Windows 10 (64bit): 動作する見込みですが、確認していません
- Windows 10 (32bit): 32bit 版 blueMSX+ が動作する可能性がありますが、確認していません
- Direct3D 12 対応 GPU と HDR 対応ディスプレイを推奨します

## 注意事項・免責事項 { #notes-and-disclaimer }

- MSX は MSX ライセンシングコーポレーションの登録商標です。
- blueMSX+ は正常動作を保証しない、**無保証**のソフトウェアです。本ソフトウェアの使用によって生じたいかなる損害 (データ消失・ハードウェア損傷・経済的損失等を含み、これらに限られない) について、**blueMSX+ およびオリジナル版 blueMSX の開発者・コントリビューターは一切の責任を負いません。**
- blueMSX+ は blueMSX の**非公式フォーク**です。**本ソフトウェアに関する問い合わせを、オリジナル版 blueMSX の開発チームや、MSX 関連各社・各団体に行わないでください。**
