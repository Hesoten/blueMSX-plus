# ビデオ入力

ビデオデジタイザーは、ビデオデッキ、テレビ、ビデオカメラなどの映像を取り込んで、MSX の画面の画像にする装置です。blueMSX+ では、PC のビデオキャプチャデバイスの映像を、ビデオデジタイザーに入力する映像として使用します。

[オプション] → [ビデオ入力] で、ビデオデジタイザーに入力する映像の取り込み元を選択します。[ビデオ入力] には、[なし] と、PC に接続されているビデオキャプチャデバイス (Web カメラなど) が表示されます。選択はすぐに反映され、次回の起動時にも使用されます。blueMSX+ の起動後に接続したデバイスは、blueMSX+ を起動し直すと表示されます。

ビデオ入力の映像は、次の 2 つの機器で使用されます。

## Sony HBI-V1 Digitizer { #hbi-v1 }

Sony HBI-V1 Digitizer は、ソニーのビデオデジタイザーのカートリッジです。MSX2 では SCREEN 8 で、MSX2+ と MSXturboR では SCREEN 10〜12 でも画像を取り込めます。使用するには HBI-V1 の ROM イメージが必要です (同梱していません)。ROM イメージを ROM カートリッジとして挿入し、種類が自動で判別されない場合は、挿入ダイアログの [ROM タイプ] 欄で [Sony HBI-V1 Digitizer] を選択します ([ROM ファイルで挿入する機器](overview.md#devices-inserted-as-rom-files) を参照)。

参考リンク:

- [Sony HBI-V1 (MSX Wiki)](https://www.msx.org/wiki/Sony_HBI-V1)

## Philips NMS-8280 Digitizer { #nms-8280 }

Philips NMS-8280 Digitizer は、フィリップスの NMS 8280 が内蔵している、ビデオデジタイザーとスーパーインポーズの機能です。この機能には ROM がありません。同梱のマシン構成 `MSX2 - Philips NMS-8280` と `MSX2 - Philips NMS-8280G` に含まれていますが、これらのマシン構成を使うには NMS 8280 の BIOS が必要です ([実機の BIOS を使用する](../reference/machines-and-bios.md#using-a-real-bios) を参照)。ほかのマシン構成では、[ツール] → [マシン構成編集] でスロットに追加します ([マシン構成編集](../reference/machine-editor.md) を参照)。

参考リンク:

- [Philips NMS 8280 (MSX Wiki)](https://www.msx.org/wiki/Philips_NMS_8280)
