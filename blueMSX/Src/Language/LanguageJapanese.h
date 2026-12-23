/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Language/LanguageJapanese.h,v $
**
** $Revision: 1.68 $
**
** $Date: 2009-04-04 20:57:19 $
**
** More info: http://www.bluemsx.com
**
** Copyright (C) 2003-2006 Daniel Vik
**
** Modified 2026 by Hesoten for blueMSX+ fork.
** See https://github.com/Hesoten/blueMSX-plus for change history.
**
** This program is free software; you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation; either version 2 of the License, or
** (at your option) any later version.
** 
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with this program; if not, write to the Free Software
** Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
**
******************************************************************************
*/

#ifndef LANGUAGE_JAPANESE_H
#define LANGUAGE_JAPANESE_H

#include "LanguageStrings.h"

void langInitJapanese(LanguageStrings* ls) 

{
    //----------------------
    // Language lines
    //----------------------

    ls->langCatalan             = "Catalan";
    ls->langChineseSimplified   = "中国語(簡体字)";
    ls->langChineseTraditional  = "中国語(繁体字)";
    ls->langDutch               = "オランダ語";
    ls->langEnglish             = "英語";
    ls->langFinnish             = "フィンランド語";
    ls->langFrench              = "フランス語";
    ls->langGerman              = "ドイツ語";
    ls->langItalian             = "イタリア語";
    ls->langJapanese            = "日本語";
    ls->langKorean              = "韓国語";
    ls->langPolish              = "ポーランド語";
    ls->langPortuguese          = "ポルトガル語";
    ls->langRussian             = "Russian";            // v2.8
    ls->langSpanish             = "スペイン語";
    ls->langSwedish             = "スウェーデン語";


    //----------------------
    // Generic lines
    //----------------------

    ls->textDevice              = "デバイス:";
    ls->textFilename            = "ファイル名:";
    ls->textFile                = "ファイル";
    ls->textNone                = "なし";
    ls->textUnknown             = "不明";


    //----------------------
    // Warning and Error lines
    //----------------------

    ls->warningTitle            = "blueMSX+ - 警告";
    ls->warningDiscardChanges   = "構成が失われますが、よろしいですか?";
    ls->warningOverwriteFile    = "このファイルに上書きしてもよろしいですか:"; 
    ls->warningStateOldFormat   = "古い形式のステートセーブをロードしようとしています。正常に再開できない可能性があります。ロードしますか?";
    ls->errorTitle              = "blueMSX+ - エラー";
    ls->errorEnterFullscreen    = "フルスクリーンモードにできません。          \n";
    ls->errorDirectXFailed      = "DirectX オブジェクトを作成できません。          \nGDIを代わりに使用します。\nグラフィックカードの設定を確認してください。";
    ls->errorNoRomInZip         = "zipファイルの中に.romファイルが見つかりません。";
    ls->errorNoDskInZip         = "zipファイルの中に.dskファイルが見つかりません。";
    ls->errorCreateDiskImage    = "ディスクイメージファイルを作成できませんでした。";
    ls->errorCreateTapeImage    = "テープイメージファイルを作成できませんでした。";
    ls->errorNoCasInZip         = "zipファイルの中に.casファイルが見つかりません。";
    ls->errorUnknownFileType    = "ファイルを開けません。ファイルの種類が不明です。";
    ls->errorCartV9968WithV9990 = "V9968 カートリッジと GFX9000・Video9000 は、どちらも画面を切り換えるため同時には挿せません。先にもう一方のカートリッジを取り出してください。";
    ls->errorCartTwice          = "%s カートリッジは、どちらも同じ I/O ポートを使うため 2 本同時には挿せません。先にもう一方のカートリッジを取り出してください。";
    ls->errorCartTwiceSaveFile  = "%s カートリッジは、どちらも同じセーブファイルを使うため 2 本同時には挿せません。先にもう一方のカートリッジを取り出してください。";
    ls->errorCartTwiceEthernet  = "%s カートリッジは、どちらも同じイーサネット インターフェースを使うため 2 本同時には挿せません。先にもう一方のカートリッジを取り出してください。";
    ls->errorCartBuiltIn        = "この機種は %s を内蔵しているため、カートリッジとしては挿入できません。";
    ls->errorCartBuiltInRemoved = "この機種は %s を内蔵しているため、カートリッジを取り外しました。";
    ls->errorDirDiskTooLarge    = "%d 個のファイルがディスクに収まらず除外されました。";
    ls->errorDirDiskOnline      = "%d 個のオンラインのみのファイルが除外されました。含めるには、このデバイス上で利用できるようにしてください。";
    ls->errorDirDiskSubdirs     = "%d 個のサブディレクトリが、選択した形式では扱えないため除外されました。";
    ls->errorDirDiskUnreadable  = "ディレクトリを読み取れなかったため、挿入に失敗しました:\n%s";
    ls->dlgDirWriteSummary      = "MSX がこのディレクトリの内容を変更しました:\n%s\n\n新規ファイル: %d\n変更されたファイル: %d\n削除されたファイル (.blueMSX-trash へ移動): %d\nスキップ: %d\n\n変更をディレクトリへ書き込みますか？";
    ls->dlgDirWriteMass         = "ほとんどのファイルが削除されています。MSX 側でボリュームがフォーマットされた可能性があります。";
    ls->dlgDirWriteApply        = "書き込む";
    ls->dlgDirWriteDiscard      = "破棄";
    ls->dlgDirWriteDiscardSure  = "MSX が加えた変更を本当に破棄しますか？破棄した変更は元に戻せません。";
    ls->errorDirWriteInvalid    = "MSX 側のディスクのファイル管理情報（FAT やディレクトリ）が書きかけの状態か壊れているため、MSX がこのディレクトリに加えた変更を書き込めません:\n%s\n\nMSX がディスクへ書き込んでいる途中だった可能性がある場合は、「いいえ」を選び、書き込みが終わってから（MSX-DOS ならプロンプト、BASIC なら Ok が出てから）やり直してください。MSX 側でフォーマットや区画の作り直しをした場合は、変更を書き込めません。\n\n変更を破棄しますか？";
    ls->errorDirWriteFailed     = "%d 個の項目を書き戻せませんでした。次のディレクトリの log.txt に一覧があります:\n%s";
    ls->errorDirWriteHost       = "MSX での変更をこのディレクトリへ書き込めませんでした:\n%s\n\nディレクトリが読み取り専用か、ディスクの空きが不足している可能性があります。\n\n変更を破棄しますか？";
    ls->infoDirWriteState       = "MSX は保存したステートから動作しています。MSX の電源を入れ直すまで、このディレクトリへの変更は反映されません。";
    ls->infoDirMemory           = "ディレクトリへの変更の保持に必要なメモリが %d MB を超えました。";
    ls->errorNoHelp             = "blueMSX+ のマニュアルを開けませんでした。";
    ls->errorStartEmu           = "blueMSX+ の開始に失敗しました。";
    ls->errorStartEmuNoMachine           = "エミュレートするマシンが設定されていません。 オプション → エミュレーション → マシン構成 から選択してください。";
    ls->errorStartEmuMachinesDirMissing  = "Machines フォルダが見つかりません。";
    ls->errorStartEmuUseOwnMachinesDir   = "今後は次の Machines フォルダを使用しますか?";
    ls->errorStartEmuMachineNotFound     = "選択されたマシン構成 '%s' が見つかりません。";
    ls->errorStartEmuConfigInvalid       = "マシン構成 '%s' の config.ini を読み込めませんでした。ファイルが破損しているか、非互換のバージョンの可能性があります。";
    ls->errorMissingFiles       = "以下のファイルが読み込めませんでした:";
    ls->errorSharedRomsFailed   = "Shared Roms から読み込めませんでした:";
    ls->errorFileUnusable       = "（内容不一致）";
    ls->errorFlashInvalid       = "「%s」のセーブデータが壊れているため、読み込めませんでした。";
    ls->errorFlashSramSize      = "「%s」のセーブデータのサイズが合わないため、読み込めませんでした。";
    ls->errorFlashUnreadable    = "「%s」のセーブデータを開けませんでした。ほかのプログラムが使用中の可能性があります。";
    ls->errorFlashNotKept       = "このまま起動はできますが、セーブしても保存されません。";
    ls->errorFlashFixFile       = "解決するには、以下のファイルを削除または退避してから、起動しなおしてください。";
    ls->errorFlashFixInUse      = "解決するには、以下のファイルを使っているプログラムを閉じてから、起動しなおしてください。";
    ls->errorFlashUnwritable    = "「%s」のセーブデータを書き込めませんでした。";
    ls->errorFlashFixWritable   = "解決するには、以下のファイルに書き込めるようにしてから、起動しなおしてください。";
    ls->errorPortableReadonly   = "ポータブルデバイスは読込専用です。";
    ls->errorMidiOpenFailed     = "MIDI デバイス '%s' の open に失敗しました。他のアプリケーションが使用中の可能性があります。";
    ls->infoTitle                  = "blueMSX+ 情報";
    ls->infoGameReaderNoDll        = "MSX Game Reader を使うには MSXGr.dll が必要です。\nASCII 純正の DLL は現在の Windows では動作しないため、MSXGr-WinUSB (Sebbeug 氏開発)をインストールするか、あるいは MSX Game Reader - Web Dumper (Kunihiko Ohnaka 氏作成) を利用してください。";
    ls->infoGameReaderNoDevice     = "カートリッジスロット %d 用の MSX Game Reader が見つかりません。正しく接続されているか確認してください。";
    ls->dlgGameReaderGetDll        = "MSXGr-WinUSB の入手ページを開く";
    ls->dlgGameReaderWebDumper     = "Web Dumper を開く";
    ls->infoColorDepth             = "blueMSX+ は 16 または 32 ビット色深度で最も適切に動作します。";
    ls->errorKeyboardThemeMissing  = "キーボードエディターのテーマが見つかりません。";
    ls->errorMixerThemeMissing     = "ミキサーのテーマが見つかりません。";
    ls->errorRecorderTitle      = "blueMSX+ - リプレイ録画";
    ls->errorRecorderSaveReplay = "リプレイファイルの保存に失敗しました:\n  %s\n\n保存先ディレクトリが存在し書き込み可能か確認してください。";
    ls->errorRecorderReplayMissing = "リプレイファイルが見つかりません:\n  %s\n\nまずリプレイを録画するか、Load から既存の .cap ファイルを選択してください。";
    ls->errorRecorderRequiresDX12      = "ビデオドライバを Direct3D 12 に切り換えて録画を開始しますか?";
    ls->errorRecorderRequiresDX12Title = "blueMSX+ - ビデオドライバの変更";
    ls->infoRecorderComplete    = "動画ファイルを保存しました:\n  %s";
    ls->infoToastSaved          = "保存しました: %s";
    ls->infoToastAlreadyRecording  = "既に記録中です";
    ls->errorRecorderStopped       = "エラーのため録画を停止しました";
    ls->infoRecorderNothingSaved   = "映像・音声が記録されていないため、録画を保存しませんでした";
    ls->errorRecorderStillSaving   = "録画の保存が終わっていないため、リプレイから動画を書き出せませんでした";
    ls->infoToastMouseConnected    = "PC のマウスを MSX に接続しました";
    ls->infoToastMouseDisconnected = "PC のマウスの MSX への接続を解除しました";
    ls->propControlsMouseSens      = "感度:";
    ls->dlgRecorderPickTitle       = "blueMSX+ - リプレイから動画書き出し";
    ls->dlgRecorderPickSourceCap   = "動画化するリプレイファイル (.cap):";
    ls->dlgRecorderPickOutputMp4   = "出力先動画ファイル (.mp4):";
    ls->menuFileRecordVideo        = "録画開始";
    ls->menuFileStopRecordVideo    = "録画終了";
    ls->shortcutRecordVideoStart   = "動画録画: 開始";
    ls->shortcutRecordVideoStartAs = "動画録画: 名前を付けて開始";
    ls->shortcutRecordVideoStop    = "動画録画: 停止";
    ls->shortcutRecordVideoToggle  = "動画録画: 開始/停止";
    ls->shortcutAudioCaptureAs     = "サウンド録音: 名前を付けて開始";
    ls->shortcutVideoRecordAs      = "リプレイ: 名前を付けて記録開始";
    ls->shortcutScreenshotAs       = "スクリーンショット: 名前を付けて保存";

    ls->propCapture                = "録画・録音";
    ls->propCaptureAudioGB         = " 録音 ";
    ls->propCaptureVideoGB         = " 録画 ";
    ls->propCaptureScreenshotGB    = " スクリーンショット ";
    ls->propCaptureReplayGB        = " リプレイ記録 ";
    ls->propCaptureSaveDir         = "保存先:";
    ls->propCaptureFormat          = "形式:";
    ls->propCaptureCodec           = "コーデック:";
    ls->propCaptureAutoName        = "自動でファイル名を付ける";
    ls->propCapturePromptName      = "保存時にファイル名を指定";
    ls->propCaptureShowToast       = "保存完了時にトーストを表示する";
    ls->propCaptureSpeed           = "エミュレーション速度変更時:";
    ls->propCaptureSpeedShown      = "見たままの速度で録画";
    ls->propCaptureSpeedNormal     = "通常速度の映像として録画";


    //----------------------
    // File related lines
    //----------------------

    ls->fileRom                 = "ROM イメージ";
    ls->fileAll                 = "全てのファイル";
    ls->fileCpuState            = "CPU ステート";
    ls->fileVideoCapture        = "ビデオのキャプチャ"; 
    ls->fileDisk                = "ディスクイメージ";
    ls->fileCas                 = "テープイメージ";
    ls->fileAvi                 = "ビデオ クリップ";    


    //----------------------
    // Menu related lines
    //----------------------

    ls->menuNoRecentFiles       = "(使用ファイルなし)";
    ls->menuInsert              = "挿入";
    ls->menuEject               = "取り出し";

    ls->menuCartGameReader      = "ゲームリーダーに接続";
    ls->menuCartIde             = "IDE カートリッジ";
    ls->menuCartBeerIde         = "Beer IDE";
    ls->menuCartGIde            = "GIDE";
    ls->menuCartSunriseIde      = "Sunrise IDE";
    ls->menuCartScsi            = "SCSI カートリッジ";          // New in 2.7
    ls->menuCartMegaSCSI        = "MEGA-SCSI";                  // New in 2.7
    ls->menuCartWaveSCSI        = "WAVE-SCSI";                  // New in 2.7
    ls->menuCartGoudaSCSI       = "Gouda SCSI";                 // New in 2.7
    ls->menuJoyrexPsg           = "Joyrex PSG カートリッジ"; // New in 2.9
    ls->menuCartSCC             = "SCC カートリッジ";
    ls->menuCartSCCPlus         = "SCC-I カートリッジ";
    ls->menuCartFMPac           = "FM-PAC カートリッジ";
    ls->menuCartPac             = "PAC カートリッジ";
    ls->menuCartHBI55           = "Sony HBI-55 カートリッジ";
    ls->menuCartInsertSpecial   = "特殊カートリッジ";
    ls->menuCartMegaRam         = "メガRAM カートリッジ";
    ls->menuCartExternalRam     = "外部RAM カートリッジ"; 
    ls->menuCartEseRam          = "似非RAM カートリッジ";       // New in 2.7
    ls->menuCartEseSCC          = "似非SCC カートリッジ";       // New in 2.7
    ls->menuCartMegaFlashRom    = "MegaFlashROM";             // New in 2.7
    ls->menuCartFlashCart       = "Flash カートリッジ";
    ls->menuCartSound           = "音源カートリッジ";
    ls->menuCartVdp             = "VDP カートリッジ";

    ls->menuDiskInsertNew       = "新規ディスクイメージを挿入";
    ls->menuDiskInsertPhysical  = "物理ドライブを挿入";
    ls->menuDiskInsertCdrom     = "CD-ROM挿入";          // New in 2.7
    ls->menuDiskDirInsert       = "ディレクトリ挿入";
    ls->menuDiskAutoStart       = "挿入/取り出し後リセット";
    ls->menuCartAutoReset       = "挿入/取り出し後リセット";

    ls->menuCasInsertNew         = "新規テープイメージを挿入";
    ls->menuCasRewindAfterInsert = "挿入後巻き戻す";
    ls->menuCasSaveMonitor       = "セーブ中もモニター音を鳴らす";
    ls->menuCasUseReadOnly       = "テープを読み込み専用にする";
    ls->lmenuCasSaveAs           = "テープを別名で保存...";
    ls->menuCasSetPosition      = "テープ位置セット";
    ls->menuCasRewind           = "巻き戻し";

    ls->menuVideoLoad           = "ファイルから再生...";
    ls->menuVideoPlay           = "直前の記録を再生";
    ls->menuVideoRecord         = "記録開始";
    ls->menuVideoRecording      = "記録中...";
    ls->menuVideoRecAppend      = "追記開始";
    ls->menuVideoStop           = "記録終了";
    ls->menuVideoRender         = "動画ファイルに書き出し...";
    
    ls->menuPrnFormfeed         = "紙送り"; 

    ls->menuZoom1x              = "1倍サイズ";
    ls->menuZoom2x              = "2倍サイズ";
    ls->menuZoom3x              = "3倍サイズ";
    ls->menuZoom4x              = "4倍サイズ";
    ls->menuZoom5x              = "5倍サイズ";
    ls->menuZoom6x              = "6倍サイズ";
    ls->menuZoom7x              = "7倍サイズ";
    ls->menuZoom8x              = "8倍サイズ";
    ls->menuZoomFullscreen      = "フルスクリーン";
    
    ls->menuPropsEmulation      = "エミュレーション";
    ls->menuPropsVideo          = "ビデオ";
    ls->menuPropsSound          = "サウンド";
    ls->menuPropsMidi           = "MIDI";
    ls->menuPropsControls       = "コントロール";
    ls->menuPropsEffects        = "エフェクト";
    ls->menuPropsSettings       = "その他";
    ls->menuPropsFile           = "ファイル";
    ls->menuPropsDisk           = "ディスク";            // New in 2.7
    ls->menuPropsLanguage       = "言語";
    ls->menuPropsPorts          = "ポート";
    ls->menuPropsCapture        = "録画・録音";
    
    ls->menuVideoChipAutodetect = "ビデオチップの自動認識";
    ls->menuVideoSource         = "ビデオ出力";
    ls->menuVideoSourceDefault  = "ビデオ出力が見つかりません";
    ls->menuVideoInSource       = "ビデオ入力";
    ls->menuVideoInBitmap       = "ビットマップファイル";
    
    ls->menuEthInterface        = "イーサネット インターフェース"; 
    ls->menuEthAcceptOthers     = "他の機器からの接続を受け付ける";

    ls->menuHelpHelp            = "オンラインマニュアル";
    ls->menuHelpAbout           = "blueMSX+ について";

    ls->menuFileCart            = "ROMスロット";
    ls->menuFileDisk            = "ディスクドライブ";
    ls->menuFileCas             = "カセットテープ";
    ls->menuFilePrn             = "プリンター"; 
    ls->menuFileLoadState       = "CPUステート読込";
    ls->menuFileSaveState       = "CPUステート保存";
    ls->menuFileQLoadState      = "クイックロード";
    ls->menuFileQSaveState      = "クイックセーブ";
    ls->menuFileCaptureAudio    = "録音開始";
    ls->menuFileStopAudio       = "録音終了";
    ls->menuFileCaptureVideo    = "リプレイ機能";
    ls->menuFileScreenShot      = "スクリーンショット撮影";
    ls->menuFileExit            = "終了";

    ls->menuFileHarddisk        = "ハードディスク / SDカード";
    ls->menuFileHarddiskNoPesent= "ハードディスクは無効です";
    ls->menuFileHarddiskRemoveAll= "ハードディスクを全て取り出す"; // New in 2.7

    ls->menuRunRun              = "実行";
    ls->menuRunPause            = "一時停止";
    ls->menuRunStop             = "停止";
    ls->menuRunSoftReset        = "ソフトリセット";
    ls->menuRunHardReset        = "ハードリセット";
    ls->menuRunCleanReset       = "クリーンリセット";

    ls->menuToolsMachine         = "マシン構成編集";
    ls->menuToolsShortcuts      = "ショートカット構成編集";
    ls->menuToolsCtrlEditor     = "コントローラー / キーボード構成編集"; 
    ls->menuToolsMixer          = "ミキサー";
    ls->menuToolsMixerDetailed  = "詳細ミキサー";
    ls->menuToolsAudioViewer    = "オーディオビューア";
    ls->menuToolsVdpViewer      = "VDP ビューア";
    ls->menuToolsControlDeck    = "コントロールデッキ";
    ls->menuToolsDebugger       = "デバッガ";
    ls->menuToolsTrainer        = "トレーナー";
    ls->menuToolsTraceLogger    = "トレースロガー";
    ls->menuToolsLoadMemory     = "メモリ読み込み";
    ls->menuToolsAgentControl   = "エージェント制御";
    ls->menuToolsAgentActivity  = "エージェントの操作履歴...";
    ls->menuAgentOff            = "許可しない";
    ls->menuAgentReadOnly       = "読み取りのみ";
    ls->menuAgentFull           = "書き込みも許可";
    ls->activityTitle        = "blueMSX+ エージェントの操作履歴";
    ls->activityListening    = "127.0.0.1:%d で待ち受け中     権限: %s";
    ls->activityNotListening = "待ち受けていません。ツール → エージェント制御 で「読み取りのみ」か「書き込みも許可」を選んでください。";
    ls->activityStillClosing = "「許可しない」を選ぶ前のリクエストが処理中のため、まだ待ち受けていません。少し待ってから「読み取りのみ」か「書き込みも許可」を選び直してください。";
    ls->activityNoTool       = "接続しているツールはありません。";
    ls->activityRevokedTag   = "遮断中";
    ls->activityConnected    = "接続中: %s";
    ls->activityColTime      = "時刻";
    ls->activityColClient    = "クライアント";
    ls->activityColOperation = "操作";
    ls->activityColTarget    = "対象";
    ls->activityColResult    = "結果";
    ls->activityFailed       = "失敗";
    ls->activityFailedWhy    = "失敗 (%s)";
    ls->activityWhyNoMachine = "エミュレータ停止中";
    ls->activityWhyNotPaused = "一時停止していない";
    ls->activityWhyBusy      = "エミュレータ側で操作中";
    ls->activityWhyBadAddress = "アドレスが不正";
    ls->activityWhyOutOfRange = "値が範囲外";
    ls->activityNotKeptSame  = "反映されず (%s のまま)";
    ls->activityNotKeptRom   = "ROM のため反映されず (%s のまま)";
    ls->activityNotKeptChange = "反映されず (%s)";
    ls->activityWhyReadOnly  = "権限が「読み取りのみ」";
    ls->activityWhyCutOff    = "接続を遮断中";
    ls->activityWasNow       = "変更前 %s 変更後 %s";
    ls->activityNow          = "変更後 %s";
    ls->activityWas          = "変更前 %s";
    ls->activityRefused      = "拒否 (%s)";
    ls->activityTimedOut     = "待ち時間切れ";
    ls->activityInstructions = "%u 命令";
    ls->activityCandidates   = "候補 %u 個";
    ls->activityLeft         = "残り %u 個";
    ls->activityDropped      = "破棄した古い行: %u";
    ls->activityVerbRead       = "読み取り";
    ls->activityVerbWrite      = "書き込み";
    ls->activityVerbRun        = "実行再開";
    ls->activityVerbPause      = "一時停止";
    ls->activityVerbStep       = "ステップ実行";
    ls->activityVerbReset      = "ハードリセット";
    ls->activityVerbBreakSet   = "ブレーク設定";
    ls->activityVerbBreakClear = "ブレーク解除";
    ls->activityVerbWatchSet   = "ウォッチ設定";
    ls->activityVerbWatchClear = "ウォッチ解除";
    ls->activityVerbHuntStart  = "値の検索開始";
    ls->activityVerbHuntRefine = "値の絞り込み";
    ls->activityVerbHuntList   = "候補の表示";
    ls->activityVerbHuntEnd    = "値の検索終了";
    ls->activityVerbConnect    = "接続";
    ls->activityVerbDisconnect = "切断";
    ls->activityVerbRevoked    = "権限変更で遮断";
    ls->activityVerbKeyTap     = "キーを押して離す";
    ls->activityVerbLoadSymbols = "シンボル読み込み";
    ls->activityVerbUndo       = "書き込みの取り消し";
    ls->activityVerbSnapshot   = "スナップショットを取る";
    ls->activityVerbRegWrite   = "レジスタ変更";
    ls->activityVerbBankSwitch = "バンク切り替え";
    ls->activityVerbScreenSave = "スクリーンショット保存";
    ls->activityVerbType       = "文字列入力";
    ls->activityVerbResetSoft  = "ソフトリセット";
    ls->activityVerbKeyPress   = "キーを押す";
    ls->activityVerbKeyRelease = "キーを離す";
    ls->activityVerbSnapshotRestore = "スナップショットに戻す";
    ls->activityVerbStepOver   = "ステップオーバー";
    ls->activityVerbStepOut    = "ステップアウト";
    ls->activityVerbRunUntilStop = "停止まで実行";
    ls->activityVerbBreakClearAll = "ブレークをすべて解除";
    ls->activityVerbScreenText = "画面の文字を読む";
    ls->activityVerbSnapshotDelete = "スナップショットを削除";
    ls->activityVerbMemorySave = "メモリを保存";

    ls->menuFile                = "ファイル";
    ls->menuRun                 = "実行";
    ls->menuWindow              = "ウィンドウ";
    ls->menuOptions             = "オプション";
    ls->menuTools                = "ツール";
    ls->menuHelp                = "ヘルプ";


    //----------------------
    // Dialog related lines
    //----------------------

    ls->dlgOK                   = "OK";
    ls->dlgOpen                  = "開く";
    ls->dlgCancel               = "キャンセル";
    ls->dlgYes                  = "はい";
    ls->dlgNo                   = "いいえ";
    ls->dlgSave                 = "保存";
    ls->dlgSaveAs               = "別名保存...";
    ls->dlgRun                  = "起動";
    ls->dlgClose                = "閉じる";

    ls->dlgLoadRom              = "blueMSX+ - romイメージを選択";
    ls->dlgLoadDsk              = "blueMSX+ - dskイメージを選択";
    ls->dlgLoadCas              = "blueMSX+ - casイメージを選択";
    ls->dlgLoadRomDskCas        = "blueMSX+ - rom, dsk, またはcasイメージを選択";
    ls->dlgLoadRomDesc          = "読み込むromイメージ:";
    ls->dlgLoadDskDesc          = "読み込むdskイメージ:";
    ls->dlgLoadCasDesc          = "読み込むcasイメージ:";
    ls->dlgLoadRomDskCasDesc    = "読み込むrom, dsk, casイメージ:";
    ls->dlgLoadState            = "CPUステート 読み込み";
    ls->dlgLoadVideoCapture     = "キャプチャ映像の読み込み";      
    ls->dlgSaveState            = "CPUステート 保存";
    ls->dlgSaveCassette          = "blueMSX+ - テープを保存";
    ls->dlgSaveVideoClipAs      = "ビデオクリップを別名で保存...";      
    ls->dlgSaveCaptureAudio     = "録音ファイルを名前を付けて保存";
    ls->dlgSaveCaptureVideo     = "録画ファイルを名前を付けて保存";
    ls->dlgSaveCaptureReplay    = "リプレイを名前を付けて保存";
    ls->dlgSaveCaptureScreenshot = "スクリーンショットを名前を付けて保存";      
    ls->dlgAmountCompleted      = "進捗:";          
    ls->dlgInsertRom1           = "ROM イメージをスロット1に挿入";
    ls->dlgInsertRom2           = "ROM イメージをスロット2に挿入";
    ls->dlgInsertDiskA          = "ディスクイメージをドライブAに挿入";
    ls->dlgInsertDiskB          = "ディスクイメージをドライブBに挿入";
    ls->dlgInsertHarddisk       = "ハードディスクを挿入";                   
    ls->dlgInsertCas            = "カセットテープを挿入";
    ls->dlgCreateCas            = "新しいテープイメージを作成";
    ls->dlgRomType              = "ROM タイプ:"; 
    ls->dlgDiskSize             = "ディスク容量:";             

    ls->dlgTapeTitle            = "blueMSX+ - カセットテープ";
    ls->dlgTapeFrameText        = "テープ位置";
    ls->dlgTapeCurrentPos       = "現在位置";
    ls->dlgTapeTotalTime        = "トータルタイム";
    ls->dlgTapeSetPosText        = "テープ位置:";
    ls->dlgTapeCustom            = "カスタムファイルを表示";
    ls->dlgTabPosition           = "位置";
    ls->dlgTabType               = "タイプ";
    ls->dlgTabFilename           = "ファイル名";
    ls->dlgZipReset             = "挿入後リセット";

    ls->dlgPhysDriveTitle       = "blueMSX+ - 物理ドライブ";
    ls->dlgPhysDriveChoose      = "挿入するリムーバブルドライブを選択してください:";
    ls->dlgPhysDriveNone        = "リムーバブルドライブが見つかりません。";
    ls->dlgPhysDriveWarning     = "物理ドライブへ直接アクセスするには管理者権限が必要です。\n\n"
                                  "blueMSX+ に挿入している間は、Windows からこのドライブにアクセスできなくなります。MSX 側の操作のほか、"
                                  "エミュレータの不具合や書き込み中の異常終了によっても、ドライブ上のファイルシステムや"
                                  "データが破損・消去されるおそれがあります。大切なデータは事前にバックアップしてください。\n\n"
                                  "取り出す前にドライブを抜かないでください。";
    ls->dlgPhysDriveNoWarning   = "今後この警告を表示しない";
    ls->dlgPhysDriveContinue    = "続行";
    ls->dlgPhysDriveInUse       = "ドライブは Windows または他のプログラムが使用中です。使用しているファイルやウィンドウを閉じてから、もう一度お試しください。";
    ls->dlgPhysDriveFailed      = "ドライブを開けませんでした。";
    ls->infoRewindNoMedium      = "物理ドライブの挿入中、または MSX がディレクトリに加えた変更をまだ反映していない間は巻き戻し再生を使えません。";
    ls->infoRewindNoNetwork     = "ネットワークで通信している間、または通信した直後は巻き戻し再生を使えません。";

    ls->dlgAboutTitle           = "blueMSX+ について";

    ls->dlgLangLangText         = "blueMSX+ で使用する言語を選択してください";
    ls->dlgLangLangTitle        = "blueMSX+ - 言語";

    ls->dlgAboutAbout           = "このソフトについて\r\n===========";
    ls->dlgAboutVersion         = "バージョン:";
    ls->dlgAboutBuildNumber     = "ビルド:";
    ls->dlgAboutBuildDate       = "ビルド日付:";
    ls->dlgAboutForkNote        = "このソフトウェアは blueMSX 2.8.3 をベースに Windows 11 向けに改良を加えたものです。\r\n\r\n"
                                  "製作:\tHesoten\r\n\r\n"
                                  "詳しい説明については、https://github.com/Hesoten/bluemsx-plus をご覧ください。\r\n\r\n"
                                  "オリジナルの blueMSX については、https://msxblue.com/bluemsx をご覧ください。";
    ls->dlgAboutOrigDevel       = "オリジナルの blueMSX について\r\n"
                                  "==================\r\n\r\n"
                                  "オリジナルの blueMSX 2.8.3 は以下の開発者達によって開発されました:";
    ls->dlgAboutCbios           = "C-BIOS について\r\n"
                                  "==========\r\n\r\n"
                                  "blueMSX+ はオープンソースの MSX BIOS 実装である C-BIOS を利用しています。\r\n"
                                  "C-BIOS は以下の方々によって開発されました:\r\n\r\n"
                                  "BouKiCHi\r\n"
                                  "Reikan\r\n"
                                  "Maarten ter Huurne\r\n"
                                  "Albert Beevendorp\r\n"
                                  "Patrick van Arkel\r\n"
                                  "Manuel Bilderbeek\r\n"
                                  "Joost Yervante Damad\r\n"
                                  "Jussi Pitkänen\r\n"
                                  "Eric Boon\r\n\r\n"
                                  "詳細およびライセンス全文については、同梱の cbios.txt および "
                                  "https://cbios.sourceforge.net/ を参照してください。";
    ls->dlgAboutCreat           = "製作:\tDaniel Vik";
    ls->dlgAboutDevel           = "開発者\r\n=====";
    ls->dlgAboutThanks          = "ご協力いただいた方々\r\n=============";       // New in 2.7 (retranslate, see english)
    ls->dlgAboutLisence         = "ライセンス\r\n"
                                  "======\r\n\r\n"
                                  "このソフトウェアは現状をそのままの状態で配布するものであり、明示的または"
                                  "黙示的を問わず一切の保証はありません。また、このソフトウェアの使用の結果生じた"
                                  "いかなる損害についても、作者は責任を負いません。";

    ls->dlgSavePreview          = "プレビュー表示";
    ls->dlgSaveDate             = "セーブ時刻:";

    ls->dlgRenderVideoCapture   = "blueMSX+ - リプレイ動画を書き出し中...";  


    //----------------------
    // Properties related lines
    //----------------------

    ls->propTitle               = "blueMSX+ - 設定";
    ls->propEmulation           = "エミュレーション";
    ls->propVideo               = "ビデオ";
    ls->propSound               = "サウンド";
    ls->propControls            = "コントロール";
    ls->propPerformance         = "パフォーマンス";
    ls->propEffects             = "エフェクト";
    ls->propD3D                 = "Direct3D";
    ls->propSettings            = "その他";
    ls->propFile                = "ファイル";
    ls->propDisk                = "ディスク";            // New in 2.7
    ls->propPorts               = "ポート";
    ls->propMidi                = "MIDI";
    
    ls->propEmuGeneralGB        = " 一般 ";
    ls->propEmuFamilyText       = "マシン構成:";
    ls->propEmuMemoryGB         = " メモリ ";
    ls->propEmuRamSizeText      = "メインRAM:";
    ls->propEmuVramSizeText     = "VRAM:";
    ls->propEmuSpeedGB          = " エミュレーションスピード ";
    ls->propEmuSpeedText        = "エミュレータコア:";
    ls->propEmuVdpCmdSpeedText  = "VDPコマンド待ち時間:";
    ls->propEmuFrontSwitchGB     = " パナソニックスイッチ "; 
    ls->propEmuFrontSwitch       = " 前面[内蔵ソフト]スイッチ"; 
    ls->propEmuNoSpriteLimits   = " スプライト数制限を解除";
    ls->propEnableMsxKeyboardQuirk = " MSX キーボードの癖をエミュレート";
    ls->propEmuBoostText        = "デバイスアクセス時に高速化:";
    ls->propEmuFdcTiming        = " FDD";
    ls->propEmuCasBoost         = " カセットテープ";
    ls->propEmuHddSdBoost       = " HDD/SDカード";
    ls->propEmuReversePlay      = " 巻き戻し再生を有効化";
    ls->propEmuPauseSwitch      = " ポーズスイッチ";
    ls->propEmuAudioSwitch       = " MSX-AUDIO カートリッジスイッチ"; 
    ls->propVideoFreqText       = "ビデオ周波数:";
    ls->propVideoFreqAuto       = "自動";
    ls->propSndOversampleText   = "サンプリング:";
    ls->propSndOpllAnalogText   = "アナログフィルタ:";
    ls->propSndOpllAnalogLpfText = "LPF カットオフ:";
    ls->enumOpllFilterOff       = "オフ";
    ls->enumOpllFilterBright    = "ブライト (LPF 12 kHz)";
    ls->enumOpllFilterClear     = "クリア (LPF 8 kHz)";
    ls->enumOpllFilterStandard  = "標準 (LPF 5 kHz)";
    ls->enumOpllFilterSoft      = "ソフト (LPF 3.5 kHz)";
    ls->enumOpllFilterMellow    = "メロウ (LPF 2.3 kHz)";
    ls->enumOpllFilterCustom    = "カスタム";
    ls->propSndYkInGB           = " YK-01/YK-10/YK-20 イン ";
    ls->propSndMidiInGB         = " MIDI イン ";
    ls->propSndMidiOutGB        = " MIDI アウト ";
    ls->propSndMidiChannel      = "MIDI チャンネル:";
    ls->propSndMidiAll          = "全て";

    ls->propMonMonGB            = " モニター ";
    ls->propMonTypeText         = "モニターの種類:";
    ls->propMonEmuText          = "モニターエミュレーション:";
    ls->propVideoTypeText       = "映像方式:";
    ls->propMonHorizStretch      = " 水平方向に拡大";
    ls->propMonVertStretch       = " 垂直方向に拡大";
    ls->propMonDeInterlace      = " インターレース除去";
    ls->propBlendFrames         = " 前後フレームを合成表示";
    ls->propMonBrightness       = "明るさ:";
    ls->propMonContrast         = "コントラスト:";
    ls->propMonSaturation       = "彩度:";
    ls->propMonGamma            = "ガンマ:";
    ls->propMonScanlines        = " スキャンライン:";
    ls->propMonScanlinesBright  = "輝度補正:";
    ls->propMonScanlinesBrightAuto = " 自動";
    ls->propMonScanlinesShape   = "プリセット:";
    ls->propMonScanlinesDepth   = "深さ:";
    ls->propMonScanlinesSharpness = "鋭さ:";
    ls->enumScanShapeGentle     = "穏やか";
    ls->enumScanShapeStandard   = "標準";
    ls->enumScanShapeSharp      = "鋭い";
    ls->enumScanShapeTrinitron  = "トリニトロン";
    ls->enumScanShapeCustom     = "カスタム";
    ls->propMonHdrEnable        = " HDR";
    ls->propMonHdrPaperWhite    = "白の明るさ:";
    ls->propMonHdrSystemMode    = "現在の HDR モード:";
    ls->propMonHdrRestartHint   = "HDR モードの変更を反映するには blueMSX+ を再起動してください。";
    ls->propMonHdrRecord        = " HDR で録画";
    ls->propMonColorGhosting    = " RFモジュレータ:";
    ls->propMonEffectsGB        = " エフェクト "; 

    ls->propPerfVideoDrvGB      = " ビデオドライバ ";
    ls->propPerfVideoDispDrvText= "ディスプレイドライバ:";
    ls->propPerfFrameSkipText   = "フレームスキップ:";
    ls->propPerfAudioDrvGB      = " サウンドドライバ ";
    ls->propPerfAudioDrvText    = "サウンドドライバ:";
    ls->propPerfAudioBufSzText  = "サウンドバッファ:";
    ls->propPerfAudioBufSzActualFmt = "(実バッファ: %u ms)";
    ls->propPerfEmuGB           = " ビデオのエミュレーション ";
    ls->propPerfSyncModeText    = "同期モード:";
    ls->propFullscreenResText   = "フルスクリーンの解像度:";

    ls->propSndChipEmuGB        = " サウンドのエミュレーション ";
    ls->propSndMsxMusic         = " MSX-MUSIC";
    ls->propSndMsxAudio         = " MSX-AUDIO";
    ls->propSndMoonsound         = " MoonSound";
    ls->propSndMt32ToGm         = " MT-32の音色をGM音源に割り当て"; 
    ls->propSoundChipsActive    = "出音バックエンド:";
    ls->propSoundChipsHint      = "複数のバックエンドを有効にした場合、実行中に切替(聴き比べ)が可能です。";
    ls->propSoundChipsYm2413GB  = " MSX-MUSIC バックエンド ";
    ls->propSoundChipsY8950GB   = " MSX-AUDIO バックエンド ";

    ls->propPortsLptGB          = " パラレルポート ";
    ls->propPortsComGB          = " シリアルポート ";
    ls->propPortsLptText        = "ポート:";
    ls->propPortsCom1Text       = "ポート 1:";
    ls->propPortsNone           = "なし";
    ls->propPortsSimplCovox     = "SiMPL / Covox DAC";
    ls->propPortsFile           = "ログファイルへ出力";
    ls->propPortsComFile        = "ログファイルへ出力";
    ls->propPortsOpenLogFile    = "ログファイルを開く";
    ls->propPortsEmulateMsxPrn  = "エミュレート:";

    ls->propSetFileHistoryGB    = " ファイルヒストリ ";
    ls->propSetFileHistorySize  = "ファイルヒストリの個数:";
    ls->propSetFileHistoryClear = "ヒストリの消去";
    ls->propFileTypes           = " 拡張子 .rom/.dsk/.cas/.sta を「プログラムから開く」に登録";
    ls->propOpenDefaultApps     = "Windows の既定アプリ設定を開く";
    ls->propWindowsEnvGB        = " Windows ";
    ls->propSetScreenSaver      = " blueMSX+ 動作中は画面オフ/スリープ/スクリーンセーバを抑制";
    ls->propPriorityBoost       = " Windows のゲームスケジューラ (MMCSS) を使用";
    ls->propScreenshotPng       = " スクリーンショットを PNG 形式で取得する";
    ls->propEjectMediaOnExit    = " blueMSX+ 終了時にメディアを取り出す";
    ls->propClearHistory        = "ヒストリの消去を実行してよろしいですか?";
    ls->propOpenRomGB           = " ROM イメージ ";
    ls->propDefaultRomType      = "デフォルトROMタイプ:";
    ls->propGuessRomType        = "ROMタイプを自動判定";

    ls->propSettDefSlotGB       = " ドラッグ＆ドロップ "; 
    ls->propSettDefSlots        = "ROM を挿入するスロット:"; 
    ls->propSettDefSlot         = " スロット";
    ls->propSettDefDrives       = "ディスクを挿入するドライブ:"; 
    ls->propSettDefDrive        = " ドライブ";

    ls->propThemeGB             = " テーマ ";
    ls->propTheme               = "テーマ:";
    ls->propThemeNone           = "なし (ウィンドウのみ表示)";
    ls->propMenuBar             = "メニューバー:";
    ls->propMenuBarAlways       = "常に表示";
    ls->propMenuBarHover        = "カーソルが上端にあるとき表示";
    ls->propMenuBarHidden       = "表示しない";
    ls->sysMenuShowMenuBar      = "メニューバーを表示";

    ls->propCdromGB             = " CD-ROM ";       // New in 2.7
    ls->propCdromMethod         = "アクセス方式:";  // New in 2.7
    ls->propCdromMethodNone     = "なし";           // New in 2.7
    ls->propCdromMethodIoctl    = "IOCTL";          // New in 2.7
    ls->propCdromMethodAspi     = "ASPI";           // New in 2.7
    ls->propCdromDrive          = "ドライブ:";      // New in 2.7

    ls->propD3DParametersGB         = " パラメータ ";
    ls->propD3DAspectRatioText      = "アスペクト比:";
    ls->propD3DScalingFilterText     = "拡大フィルタ:";
    ls->propD3DExtendBorderColorText    = " ボーダー色を拡張";

    ls->propD3DCroppingGB               = " クロッピング ";
    ls->propD3DCroppingTypeText         = "クロッピング種別:";
    ls->propD3DCroppingLeftText         = "左:";
    ls->propD3DCroppingRightText        = "右:";
    ls->propD3DCroppingTopText          = "上:";
    ls->propD3DCroppingBottomText       = "下:";

    //----------------------
    // Dropdown related lines
    //----------------------

    ls->enumVideoMonColor       = "カラー";
    ls->enumVideoMonGrey        = "モノクロ";
    ls->enumVideoMonGreen       = "グリーン";
    ls->enumVideoMonAmber       = "アンバー";

    ls->enumVideoTypePAL        = "PAL";
    ls->enumVideoTypeNTSC       = "NTSC";

    ls->enumVideoEmuNone        = "なし";
    ls->enumVideoEmuYc          = "Y/Cケーブル (鮮明)";
    ls->enumVideoEmuMonitor     = "モニター";
    ls->enumVideoEmuYcBlur      = "Y/Cケーブル＋ノイズ (鮮明)";
    ls->enumVideoEmuComp        = "コンポジット (不鮮明)";
    ls->enumVideoEmuCompBlur    = "コンポジット＋ノイズ (不鮮明)";
    ls->enumVideoEmuScale2x     = "Scale 2x";
    ls->enumVideoEmuHq2x        = "Hq2x";


    ls->enumVideoDrvDirectDrawHW= "DirectDraw ハードウェア";
    ls->enumVideoDrvDirectDraw  = "DirectDraw ソフトウェア";
    ls->enumVideoDrvGDI         = "GDI";
    ls->enumVideoDrvD3D         = "Direct3D";

    ls->enumVideoFrameskip0     = "なし";
    ls->enumVideoFrameskip1     = "1フレーム";
    ls->enumVideoFrameskip2     = "2フレーム";
    ls->enumVideoFrameskip3     = "3フレーム";
    ls->enumVideoFrameskip4     = "4フレーム";
    ls->enumVideoFrameskip5     = "5フレーム";

    ls->enumD3DARAuto           = "自動";
    ls->enumD3DARStretch        = "引き伸ばし";
    ls->enumD3DARPAL            = "PAL";
    ls->enumD3DARNTSC           = "NTSC";
    ls->enumD3DAR11             = "1:1";
    ls->enumD3DScaleNearest          = "ニアレスト";
    ls->enumD3DScaleBilinear         = "バイリニア";
    ls->enumD3DScaleSharp            = "シャープバイリニア";
    ls->enumD3DScalePrescaled     = "バイリニア(2xプリスケール)";

    ls->enumD3DCropNone         = "なし";
    ls->enumD3DCropMSX1         = "MSX1";
    ls->enumD3DCropMSX1Plus8    = "MSX1+8";
    ls->enumD3DCropMSX2         = "MSX2";
    ls->enumD3DCropMSX2Plus8    = "MSX2+8";
    ls->enumD3DCropCustom       = "カスタム";

    ls->enumSoundDrvNone        = "なし";
    ls->enumSoundDrvWMM         = "WMM";
    ls->enumSoundDrvDirectX     = "DirectX";
    ls->enumSoundDrvWasapi      = "WASAPI";
    
    ls->enumEmuSync1ms          = "MSXに同期"; 
    ls->enumEmuSyncAuto         = "オート(高速)";
    ls->enumEmuSyncNone         = "なし";
    ls->enumEmuSyncVblank       = "Windowsに同期";
    ls->enumEmuAsyncVblank      = "非同期";

    ls->enumControlsJoyNone     = "なし";
    ls->enumControlsJoyMouse    = "マウス";
    ls->enumControlsJoyTetris2Dongle = "テトリス2 ドングル";
    ls->enumControlsJoyTMagicKeyDongle = "MagicKey ドングル";
    ls->enumControlsJoy2Button = "2ボタン ジョイスティック";
    ls->enumControlsJoyGunstick  = "ガンスティック";
    ls->enumControlsJoyAsciiLaser="ASCII Plus-X ターミネーターレーザー";
    ls->enumControlsArkanoidPad  ="Arkanoid Pad";                   // New in 2.7.1
    ls->enumControlsJoyColeco = "ColecoVision ジョイスティック";

    ls->enumDiskMsx35Dbl9Sect    = "MSX 3.5インチ 2DD (9セクタ)";
    ls->enumDiskMsx35Dbl8Sect    = "MSX 3.5インチ 2DD (8セクタ)";
    ls->enumDiskMsx35Sgl9Sect    = "MSX 3.5インチ 2D (9セクタ)";
    ls->enumDiskMsx35Sgl8Sect    = "MSX 3.5インチ 2D (8セクタ)";
    ls->enumDiskSvi525Dbl        = "SVI-328 5.25インチ 2DD";
    ls->enumDiskSvi525Sgl        = "SVI-328 5.25インチ 2D";
    ls->enumDiskSf3Sgl           = "Sega SF-7000 3インチ 2D";  
    ls->enumDiskSize             = "ディスク容量";
    ls->enumDiskFormat           = "フォーマット:";
    ls->enumDiskFormatUnformatted= "未フォーマット";


    //----------------------
    // Configuration related lines
    //----------------------

    ls->confTitle                = "blueMSX+ - マシン構成編集";
    ls->confConfigText           = "マシン構成:";
    ls->confSlotLayout           = "スロット";
    ls->confMemory               = "メモリ";
    ls->confChipEmulation        = "チップ";
    ls->confChipExtras          = "その他";

    ls->confOpenRom             = "ROMイメージを開く"; 
    ls->confSaveTitle            = "blueMSX+ - マシン構成編集の終了";
    ls->confSaveText             = "現在の構成が失われますが、よろしいですか?";
    ls->confSaveAsTitle         = "別名で保存...";
    ls->confSaveAsMachineName    = "構成名:";
    ls->confDiscardTitle         = "blueMSX+ - マシン構成編集";
    ls->confExitSaveTitle        = "blueMSX+ - マシン構成編集の終了";
    ls->confExitSaveText         = "現在の構成が失われますが、よろしいですか?";

    ls->confSlotLayoutGB         = " スロット構成 ";
    ls->confSlotExtSlotGB        = " 外部スロット ";
    ls->confBoardGB             = " 基盤 ";
    ls->confBoardText           = "基盤タイプ:";
    ls->confSlotPrimary          = "基本";
    ls->confSlotExpanded         = "拡張(4つの拡張スロット)";

    ls->confSlotCart             = "カートリッジ";
    ls->confSlot                = "スロット";
    ls->confSubslot             = "拡張スロット";

    ls->confMemAdd               = "追加...";
    ls->confMemEdit              = "編集...";
    ls->confMemRemove            = "削除";
    ls->confMemSlot              = "スロット";
    ls->confMemAddresss          = "アドレス";
    ls->confMemType              = "タイプ";
    ls->confMemRomImage          = "ROM イメージ";
    
    ls->confChipVideoGB          = " ビデオ ";
    ls->confChipVideoChip        = "ビデオチップ:";
    ls->confChipVideoRam         = "ビデオ RAM:";
    ls->confChipSoundGB          = " サウンド ";
    ls->confChipPsgStereoText    = " PSG ステレオの切り替え";

    ls->confCmosGB                = " CMOS "; 
    ls->confCmosEnable            = " CMOS有効"; 
    ls->confCmosBattery           = " 内蔵バッテリー有効";

    ls->confCpuFreqGB            = " CPU 周波数 ";
    ls->confZ80FreqText          = "Z80 周波数:";
    ls->confR800FreqText         = "R800 周波数:";
    ls->confFdcGB                = " フロッピーディスクコントローラー ";
    ls->confCFdcNumDrivesText    = "ドライブの数:";

    ls->confEditMemTitle         = "blueMSX+ - マッパの編集";
    ls->confEditMemGB            = " マッパの詳細 ";
    ls->confEditMemType          = "タイプ:";
    ls->confEditMemFile          = "ファイル:";
    ls->confEditMemAddress       = "アドレス:";
    ls->confEditMemSize          = "サイズ:";
    ls->confEditMemSlot          = "スロット:";


    //----------------------
    // Shortcut lines
    //----------------------

    ls->shortcutKey             = "機能"; 
    ls->shortcutDescription     = "ショートカット"; 

    ls->shortcutSaveConfig      = "blueMSX+ - 構成の保存";
    ls->shortcutOverwriteConfig = "ショートカット構成を上書きしてよろしいですか?:";
    ls->shortcutCreateConfig    = "ショートカット構成を新規保存してよろしいですか?:";
    ls->shortcutExitConfig      = "blueMSX+ - ショートカット構成編集の終了";
    ls->shortcutDiscardConfig   = "現在の構成が失われますが、よろしいですか?";
    ls->shortcutSaveConfigAs    = "blueMSX+ - ショートカット構成を別名で保存";
    ls->shortcutConfigName      = "構成名:";
    ls->shortcutNewProfile      = "< 新規プロファイル >";
    ls->shortcutConfigTitle     = "blueMSX+ - ショートカット構成編集";
    ls->shortcutAssign          = "割り当て";
    ls->shortcutPressText       = "ショートカットキー入力欄:";
    ls->shortcutHotkeyHint      = "(3つまでキーを入力)";
    ls->keyboardMappedHint      = "(3つまでキーを入力)";
    ls->shortcutTooltipAlsoBound = "他の割り当て先: ";
    ls->keyboardKeyFormat       = "%s キー";
    ls->keyconfigResetTab       = "このタブのキー割り当てを\n既定に戻す";
    ls->shortcutScheme          = "構成名:";
    ls->shortcutCartInsert1     = "カートリッジ1 挿入";
    ls->shortcutCartRemove1     = "カートリッジ1 取り出し";
    ls->shortcutCartInsert2     = "カートリッジ2 挿入";
    ls->shortcutCartRemove2     = "カートリッジ2 取り出し";
    ls->shortcutSpecialMenu1    = "カートリッジ1のその他メニューの表示";
    ls->shortcutSpecialMenu2    = "カートリッジ2のその他メニューの表示";
    ls->shortcutCartAutoReset   = "カートリッジ 挿入/取り出し後リセット";
    ls->shortcutDiskInsertA     = "ディスクA 挿入";
    ls->shortcutDiskDirInsertA  = "ディレクトリをディスクAとして挿入"; 
    ls->shortcutDiskRemoveA     = "ディスクA 取り出し";
    ls->shortcutDiskChangeA     = "ディスクA 入れ替え(v-DRIVE)";
    ls->shortcutDiskAutoResetA  = "ディスクA 挿入/取り出し後リセット";
    ls->shortcutDiskInsertB     = "ディスクB 挿入";
    ls->shortcutDiskDirInsertB  = "ディレクトリをディスクBとして挿入";
    ls->shortcutDiskRemoveB     = "ディスクB 取り出し";
    ls->shortcutCasInsert       = "テープ 挿入";
    ls->shortcutCasEject        = "テープ 取り出し";
    ls->shortcutCasAutorewind   = "テープ 挿入後巻き戻す";
    ls->shortcutCasReadOnly     = "テープを読み込み専用にする";
    ls->shortcutCasSetPosition  = "テープ位置セット";
    ls->shortcutCasRewind       = "テープ巻き戻し";
    ls->shortcutCasSave         = "テープイメージ保存";
    ls->shortcutPrnFormFeed     = "プリンター紙送り"; 
    ls->shortcutCpuStateLoad    = "CPUステート読み込み";
    ls->shortcutCpuStateSave    = "CPUステート保存";
    ls->shortcutCpuStateQload   = "クイックロード";
    ls->shortcutCpuStateQsave   = "クイックセーブ";
    ls->shortcutCpuStateQsaveUndo = "クイックセーブの取り消し";
    ls->shortcutAudioCapture    = "サウンド録音の実行/停止";
    ls->shortcutScreenshotOrig  = "スクリーンショット";
    ls->shortcutScreenshotSmall = "無フィルター標準サイズ スクリーンショット";
    ls->shortcutScreenshotLarge = "無フィルター2倍サイズ スクリーンショット";
    ls->shortcutQuit            = "blueMSX+ の終了";
    ls->shortcutRunPause        = "エミュレーションの実行/一時停止";
    ls->shortcutStop            = "停止";
    ls->shortcutResetHard       = "ハードリセット";
    ls->shortcutResetSoft       = "ソフトリセット";
    ls->shortcutResetClean      = "クリーンリセット";
    ls->shortcutSize1x          = "1倍サイズ";
    ls->shortcutSize2x          = "2倍サイズ";
    ls->shortcutSize3x          = "3倍サイズ";
    ls->shortcutSize4x          = "4倍サイズ";
    ls->shortcutSize5x          = "5倍サイズ";
    ls->shortcutSize6x          = "6倍サイズ";
    ls->shortcutSize7x          = "7倍サイズ";
    ls->shortcutSize8x          = "8倍サイズ";
    ls->shortcutSizeFullscreen  = "フルスクリーン";
    ls->shortcutSizeMinimized   = "ウィンドウ 最小化";
    ls->shortcutToggleFullscren = "フルスクリーン切替";
    ls->shortcutMenuBarToggle   = "メニューバーの表示切り替え";
    ls->shortcutVolumeIncrease  = "ボリュームを上げる";
    ls->shortcutVolumeDecrease  = "ボリュームを下げる";
    ls->shortcutVolumeMute      = "ミュート";
    ls->shortcutVolumeStereo    = "モノラル/ステレオの切り替え";
    ls->shortcutYm2413BackendCycle = "MSX-MUSIC 出音バックエンドの切替";
    ls->shortcutY8950BackendCycle  = "MSX-AUDIO 出音バックエンドの切替";
    ls->shortcutSwitchMsxAudio  = "MSX-AUDIO カートリッジスイッチ";
    ls->shortcutSwitchFront     = "パナソニック系 前面[内蔵ソフト]スイッチ";
    ls->shortcutSwitchPause     = "パナソニック系 ポーズスイッチ";
    ls->shortcutToggleMouseLock = "PC のマウスを MSX に接続/解除";
    ls->shortcutEmuSpeedMax     = "エミュレーション実行速度を最速化";
    ls->shortcutEmuPlayReverse  = "巻き戻し再生";
    ls->shortcutEmuFrameAdvance = "1 フレーム進める";
    ls->shortcutEmuAdvanceToChange = "次の画面更新まで進める";
    ls->shortcutEmuBackFrame    = "1 フレーム戻す";
    ls->shortcutEmuBackToChange = "前の画面更新まで戻す";
    ls->shortcutEmuSpeedToggle  = "最速動作の有無";
    ls->shortcutEmuSpeedNormal  = "エミュレーション実行速度を標準化";
    ls->shortcutEmuSpeedInc     = "エミュレーション速度を加速";
    ls->shortcutEmuSpeedDec     = "エミュレーション速度の減速";
    ls->shortcutThemeSwitch     = "テーマの切り替え";
    ls->shortcutShowEmuProp     = "エミュレーション設定画面の表示";
    ls->shortcutShowVideoProp   = "ビデオ設定画面の表示";
    ls->shortcutShowAudioProp   = "サウンド設定画面の表示";
    ls->shortcutShowCtrlProp    = "コントロール設定画面の表示";
    ls->shortcutShowEffectsProp = "エフェクト設定画面の表示";
    ls->shortcutShowSettProp    = "その他設定画面の表示";
    ls->shortcutShowPorts       = "ポート設定画面の表示";
    ls->shortcutShowLanguage    = "言語ダイアログの表示";
    ls->shortcutShowMachines    = "マシン構成編集の表示";
    ls->shortcutShowShortcuts   = "ショートカットエディターの表示";
    ls->shortcutShowKeyboard    = "キーボード構成編集の表示";
    ls->shortcutShowMixer       = "ミキサーの表示"; 
	ls->shortcutShowDebugger    = "デバッガ表示";
    ls->shortcutShowTrainer     = "トレーナー表示";
    ls->shortcutShowHelp        = "オンラインマニュアルの表示";
    ls->shortcutShowAbout       = "blueMSX+ についての表示";
    ls->shortcutShowFiles       = "ファイルダイアログを表示";
    ls->shortcutToggleSpriteEnable = "スプライトの表示/非表示";
    ls->shortcutToggleFdcTiming = "FDDアクセス高速化の有効/無効";
    ls->shortcutToggleHddSdBoost = "HDD/SDアクセス高速化の有効/無効";
    ls->shortcutToggleNoSpriteLimits = "スプライト数制限の有効/無効";
    ls->shortcutEnableMsxKeyboardQuirk = "MSX キーボードの癖をエミュレート";
    ls->shortcutToggleCpuTrace  = "CPUトレースの有効/無効";
    ls->shortcutVideoLoad       = "リプレイ: ファイルから読み込み";             
    ls->shortcutVideoPlay       = "リプレイ: 直前の記録を再生";   
    ls->shortcutVideoRecord     = "リプレイ: 記録開始";              
    ls->shortcutVideoStop       = "リプレイ: 停止";                
    ls->shortcutVideoRender     = "リプレイ: 動画ファイルに書き出し";   


    //----------------------
    // Keyboard config lines
    //----------------------
    
    ls->keyconfigSelectedKey    = "選択キー:";
    ls->keyconfigMappedTo       = "対象キー:";
    ls->keyconfigMappingScheme  = "構成名:";


    
    //----------------------
    // Rom type lines
    //----------------------

    ls->romTypeStandard         = "Standard";
    ls->romTypeZenima80         = "Zemina 80 in 1";
    ls->romTypeZenima90         = "Zemina 90 in 1";
    ls->romTypeZenima126        = "Zemina 126 in 1";
    ls->romTypeSccMirrored      = "SCC mirrored";
    ls->romTypeSccExtended      = "SCC extended";
    ls->romTypeKonamiGeneric    = "Konami Generic";
    ls->romTypeMirrored         = "Mirrored ROM";
    ls->romTypeNormal           = "Normal ROM";
    ls->romTypeDiskPatch        = "Normal + Disk Patch";
    ls->romTypeCasPatch         = "Normal + Cassette Patch";
    ls->romTypeTc8566afFdc      = "TC8566AF Disk Controller";
    ls->romTypeTc8566afTrFdc    = "TC8566AF Turbo-R Disk Controller";
    ls->romTypeMicrosolFdc      = "Microsol Disk Controller";
    ls->romTypeNationalFdc      = "National Disk Controller";
    ls->romTypePhilipsFdc       = "Philips Disk Controller";
    ls->romTypeSvi707Fdc        = "SVI-707 Disk Controller";
    ls->romTypeSvi738Fdc        = "SVI-738 Disk Controller";
    ls->romTypeMappedRam        = "Mapped RAM";
    ls->romTypeMirroredRam1k    = "1kB Mirrored RAM";
    ls->romTypeMirroredRam2k    = "2kB Mirrored RAM";
    ls->romTypeNormalRam        = "Normal RAM";
    ls->romTypeTurborPause      = "Turbo-R Pause";
    ls->romTypeF4deviceNormal   = "F4 Device Normal";
    ls->romTypeF4deviceInvert   = "F4 Device Inverted";
    ls->romTypeTurborTimer      = "Turbo-R Timer";
    ls->romTypeNormal4000       = "Normal 4000h";
    ls->romTypeNormalC000       = "Normal C000h";
    ls->romTypeExtRam           = "External RAM";
    ls->romTypeExtRam16         = "16kB External RAM";
    ls->romTypeExtRam32         = "32kB External RAM";
    ls->romTypeExtRam48         = "48kB External RAM";
    ls->romTypeExtRam64         = "64kB External RAM";
    ls->romTypeExtRam512        = "512kB External RAM";
    ls->romTypeExtRam1mb        = "1MB External RAM";
    ls->romTypeExtRam2mb        = "2MB External RAM";
    ls->romTypeExtRam4mb        = "4MB External RAM";
    ls->romTypeSvi328Cart       = "SVI-328 Cartridge";
    ls->romTypeSvi328Fdc        = "SVI-328 Disk Controller";
    ls->romTypeSvi328Prn        = "SVI-328 Printer";
    ls->romTypeSvi328Uart       = "SVI-328 Serial Port";
    ls->romTypeSvi328RsIde      = "SVI-328 RS IDE";
    ls->romTypeSvi328col80      = "SVI-328 80 Column Card";
    ls->romTypeSvi727col80      = "SVI-727 80 Column Card";
    ls->romTypeColecoCart       = "Coleco Cartridge";
    ls->romTypeSg1000Cart       = "SG-1000 Cartridge";
    ls->romTypeSc3000Cart       = "SC-3000 Cartridge";
    ls->romTypeV9968Cart        = "V9968 カートリッジ";
    ls->romTypeY8960Cart        = "Y8960 カートリッジ";
    ls->romTypeMsxPrinter       = "MSX Printer";
    ls->romTypeTurborPcm        = "Turbo-R PCM Chip";
    ls->romTypeNms8280Digitiz   = "Philips NMS-8280 Digitizer";
    ls->romTypeHbiV1Digitiz     = "Sony HBI-V1 Digitizer";
    
    
    //----------------------
    // Debug type lines
    // Note: Only needs translation if debugger is translated
    //----------------------

    ls->dbgMemVisible           = "Visible Memory";
    ls->dbgMemRamNormal         = "Normal";
    ls->dbgMemRamMapped         = "Mapped";
    ls->dbgMemYmf278            = "YMF278 Sample RAM";
    ls->dbgMemAy8950            = "AY8950 Sample RAM";
    ls->dbgMemScc               = "Memory";

    ls->dbgCallstack            = "Callstack";

    ls->dbgRegs                 = "Registers";
    ls->dbgRegsCpu              = "CPU Registers";
    ls->dbgRegsYmf262           = "YMF262 Registers";
    ls->dbgRegsYmf278           = "YMF278 Registers";
    ls->dbgRegsAy8950           = "AY8950 Registers";
    ls->dbgRegsYm2413           = "YM2413 Registers";

    ls->dbgDevRamMapper         = "RAM Mapper";
    ls->dbgDevRam               = "RAM";
    ls->dbgDevF4Device          = "F4 Device";
    ls->dbgDevKorean80          = "Korean 80";
    ls->dbgDevKorean90          = "Korean 90";
    ls->dbgDevKorean128         = "Korean 128";
    ls->dbgDevFdcMicrosol       = "Microsol FDC";
    ls->dbgDevPrinter           = "Printer";
    ls->dbgDevSviFdc            = "SVI FDC";
    ls->dbgDevSviPrn            = "SVI Printer";
    ls->dbgDevSvi80Col          = "SVI 80 Column";
    ls->dbgDevRtc               = "RTC";
    ls->dbgDevTrPause           = "TR Pause";


    //----------------------
    // Tool windows
    //----------------------

#define TS(id, en, ja) if (*ja) ls->tool[TS_##id] = ja;
#include "LanguageToolStrings.h"
#undef TS


    //----------------------
    // Debug type lines
    // Note: Can only be translated to european languages
    //----------------------

    ls->aboutScrollThanksTo     = "Special thanks to: ";
    ls->aboutScrollAndYou       = "and Support wo shitekureru user no minasama  !!!!";
};

#endif
