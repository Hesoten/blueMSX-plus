# ゲームリーダー

ゲームリーダー (MSX Game Reader) は、実物の MSX カートリッジを USB で PC に接続する装置です。2004 年に日本のアスキーが発売し、ヨーロッパでは Sunrise が同じ機能の製品を発売しました。ゲームリーダーを使うと、手持ちのカートリッジを、ROM イメージを作らずに blueMSX+ で使用できます。[特殊カートリッジ] → [ゲームリーダーに接続] を選択すると、ゲームリーダーに差したカートリッジをスロットに挿入した状態になります。

## MSXGr.dll の配置 { #placing-msxgr-dll }

ゲームリーダーを使用するには、ライブラリ `MSXGr.dll` が必要です。アスキー純正の DLL は現在の Windows では動作しないため、Sebbeug 氏が開発した MSXGr-WinUSB の `MSXGr.dll` を使用します。この DLL は blueMSX+ には含まれていません。

1. [MSXGr-WinUSB のリリースページ](https://github.com/Sebbeug/MSXGr-WinUSB/releases) から、使用する blueMSX+ (64bit 版または 32bit 版) に対応する `MSXGr.dll` をダウンロードします
2. ダウンロードした `MSXGr.dll` を、`blueMSX+.exe` と同じフォルダに置きます

`MSXGr.dll` がない状態で [ゲームリーダーに接続] を選択すると、ダイアログが表示されます。ダイアログの [MSXGr-WinUSB の入手ページを開く] から、リリースページを開くことができます。

![MSXGr.dll がないときのダイアログ](../assets/features/dialog-game-reader-no-dll.png)

!!! note "Web Dumper について"
    DLL を使用しない方法として、Kunihiko Ohnaka 氏が作成した [MSX Game Reader - Web Dumper](https://kunichiko.github.io/MSX-GameReader-web/?lang=ja) もあります。上記のダイアログの [Web Dumper を開く] から開くことができます。

## 使い方 { #how-to-use }

`MSXGr.dll` を置いたら、次の手順でゲームリーダーのカートリッジを挿入します。

1. ゲームリーダーにカートリッジを差し、PC に接続します
2. [ファイル] → [ROMスロット 1] (または [ROMスロット 2]) → [特殊カートリッジ] → [ゲームリーダーに接続] を選択します

ゲームリーダーが見つからない場合は、その旨のメッセージが表示されます。

!!! note "SCC の音声について"
    ゲームリーダーはカートリッジの音声を PC に送らないため、blueMSX+ が SCC のレジスタへの書き込みから SCC の音声を合成します。

参考リンク:

- [MSX Game Reader (psxdev 氏)](https://psxdev.github.io/msxgamereader.html)
- [MSXGr-WinUSB (Sebbeug 氏)](https://github.com/Sebbeug/MSXGr-WinUSB)
- [MSX Game Reader - Web Dumper (Kunihiko Ohnaka 氏)](https://kunichiko.github.io/MSX-GameReader-web/?lang=ja)
