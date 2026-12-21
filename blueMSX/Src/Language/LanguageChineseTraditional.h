/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Language/LanguageChineseTraditional.h,v $
**
** $Revision: 1.52 $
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
#ifndef LANGUAGE_CHINESE_TRADITIONAL_H
#define LANGUAGE_CHINESE_TRADITIONAL_H

#include "LanguageStrings.h"
 
void langInitChineseTraditional(LanguageStrings* ls) 
{
    //----------------------
    // Language lines
    //----------------------

    ls->langCatalan             = "Catalan";
    ls->langChineseSimplified   = "中文 (簡體)";
    ls->langChineseTraditional  = "中文 (繁體)";
    ls->langDutch               = "荷蘭文";
    ls->langEnglish             = "英文";
    ls->langFinnish             = "芬蘭文";
    ls->langFrench              = "法文";
    ls->langGerman              = "德文";
    ls->langItalian             = "義大利文";
    ls->langJapanese            = "日文";
    ls->langKorean              = "韓文";
    ls->langPolish              = "波蘭文";
    ls->langPortuguese          = "葡萄牙文";
    ls->langRussian             = "Russian";            // v2.8
    ls->langSpanish             = "西班牙文";
    ls->langSwedish             = "瑞典文";


    //----------------------
    // Generic lines
    //----------------------

    ls->textDevice              = "裝置:";
    ls->textFilename            = "檔案名稱:";
    ls->textFile                = "檔案";
    ls->textNone                = "無";
    ls->textUnknown             = "未知的";                            


    //----------------------
    // Warning and Error lines
    //----------------------

    ls->warningTitle            = "blueMSX+ - 警告";
    ls->warningDiscardChanges   = "您確定要放棄變更嗎？";
    ls->warningOverwriteFile    = "您確定要覆寫檔案:"; 
    ls->warningStateOldFormat   = "這是舊格式的即時存檔，可能無法正確恢復。仍要載入嗎？";
    ls->errorTitle              = "blueMSX+ - 錯誤";
    ls->errorEnterFullscreen    = "無法進入全螢幕模式。           \n";
    ls->errorDirectXFailed      = "無法建立 DirectX 物件。           \n替代為使用 GDI。\n請檢查視訊內容。";
    ls->errorNoRomInZip         = "無法在 zip 壓縮檔案中找出 .rom 檔案。";
    ls->errorNoDskInZip         = "無法在 zip 壓縮檔案中找出 .dsk 檔案。";
    ls->errorCreateDiskImage    = "無法建立磁碟鏡像檔案。";
    ls->errorCreateTapeImage    = "無法建立磁帶映像檔。";
    ls->errorNoCasInZip         = "無法在 zip 壓縮檔案中找出 .cas 檔案。";
    ls->errorUnknownFileType    = "無法開啟檔案：檔案類型不明。";
    ls->errorCartV9968WithV9990 = "V9968 卡匣無法與 GFX9000 或 Video9000 同時插入，因為兩者都會接管畫面。請先取出另一個卡匣。";
    ls->errorCartTwice          = "%s 卡匣無法同時插入兩個插槽，因為兩者會使用相同的 I/O 埠。請先取出另一個卡匣。";
    ls->errorCartTwiceEthernet  = "%s 卡匣無法同時插入兩個插槽，因為兩者會使用同一個乙太網路介面。請先取出另一個卡匣。";
    ls->errorCartTwiceSaveFile  = "%s 卡匣無法同時插入兩個插槽，因為兩者會使用同一個存檔檔案。請先取出另一個卡匣。";
    ls->errorCartBuiltIn        = "此機型已內建 %s，因此無法作為卡匣插入。";
    ls->errorCartBuiltInRemoved = "此機型已內建 %s，因此已移除該卡匣。";
    ls->errorDirDiskTooLarge    = "%d 個檔案無法放入磁碟，已被排除。";
    ls->errorDirDiskOnline      = "已排除 %d 個僅限線上的檔案。若要包含它們，請讓它們可在此裝置上使用。";
    ls->errorDirDiskSubdirs     = "所選格式無法容納，已排除 %d 個目錄。";
    ls->errorDirDiskUnreadable  = "無法讀取目錄，因此插入失敗：\n%s";
    ls->dlgDirWriteSummary      = "MSX 變更了此目錄的內容:\n%s\n\n新檔案: %d\n已變更的檔案: %d\n已刪除的檔案 (移至 .blueMSX-trash): %d\n已略過: %d\n\n要將變更寫入目錄嗎？";
    ls->dlgDirWriteMass         = "大部分檔案已被刪除。MSX 可能格式化了該磁碟區。";
    ls->dlgDirWriteApply        = "寫入";
    ls->dlgDirWriteDiscard      = "捨棄";
    ls->dlgDirWriteDiscardSure  = "確定要捨棄 MSX 所做的變更嗎？捨棄的變更無法復原。";
    ls->errorDirWriteInvalid    = "磁碟上的檔案系統（FAT 和目錄）尚未寫完或已損毀，因此無法寫入 MSX 對此目錄所做的變更:\n%s\n\n如果 MSX 可能仍在寫入磁碟，請選擇「否」，等寫入完成（出現 MSX-DOS 提示字元或 BASIC 的 Ok）後再試一次。如果 MSX 已將磁碟格式化或重新分割，則無法寫入這些變更。\n\n要捨棄這些變更嗎？";
    ls->errorDirWriteFailed     = "有 %d 個項目無法寫回。此目錄中的 log.txt 列出了這些項目:\n%s";
    ls->errorDirWriteHost       = "無法將 MSX 所做的變更寫入此目錄:\n%s\n\n目錄可能是唯讀的，或磁碟空間不足。\n\n要捨棄這些變更嗎？";
    ls->infoDirWriteState       = "MSX 正從已儲存的狀態執行。在關閉並重新開啟 MSX 電源之前，對此目錄的變更不會寫回。";
    ls->infoDirMemory           = "保存對目錄的變更所需的記憶體已超過 %d MB。";
    ls->errorNoHelp             = "無法開啟 blueMSX+ 手冊。";
    ls->errorStartEmu           = "無法啟動 MSX 模擬器。";
    ls->errorStartEmuNoMachine           = "尚未設定用於模擬的 MSX 機器。請在 選項 -> 模擬 -> MSX 機種 中選擇一個。";
    ls->errorStartEmuMachinesDirMissing  = "找不到 Machines 資料夾。";
    ls->errorStartEmuUseOwnMachinesDir   = "今後是否使用以下 Machines 資料夾？";
    ls->errorStartEmuMachineNotFound     = "找不到所選的機器組態 '%s'。";
    ls->errorStartEmuConfigInvalid       = "無法讀取機器組態 '%s' 的 config.ini。該檔案可能已損壞，或來自不相容的版本。";
    ls->errorMissingFiles       = "無法載入以下檔案：";
    ls->errorSharedRomsFailed   = "無法從 Shared Roms 載入：";
    ls->errorFileUnusable       = "（內容不符）";
    ls->errorFlashInvalid       = "「%s」的存檔已損毀，無法載入。";
    ls->errorFlashSramSize      = "「%s」的存檔大小不符，無法載入。";
    ls->errorFlashUnreadable    = "無法開啟「%s」的存檔，可能有其他程式正在使用。";
    ls->errorFlashNotKept       = "仍可以啟動，但之後儲存的內容不會保留。";
    ls->errorFlashFixFile       = "若要解決，請刪除或移走下列檔案，然後重新啟動。";
    ls->errorFlashFixInUse      = "若要解決，請關閉正在使用下列檔案的程式，然後重新啟動。";
    ls->errorFlashUnwritable    = "無法寫入「%s」的存檔。";
    ls->errorFlashFixWritable   = "若要解決，請確認下列檔案可以寫入，然後重新啟動。";
    ls->errorPortableReadonly   = "可攜式裝置為唯讀屬性";        
    ls->errorMidiOpenFailed     = "無法開啟 MIDI 裝置 '%s'。可能有其他應用程式正在使用它。";
    ls->infoTitle               = "blueMSX+ 資訊";
    ls->infoGameReaderNoDll     = "使用 MSX Game Reader 需要 MSXGr.dll。\nASCII 公司的原版 DLL 無法在目前的 Windows 上運作，請安裝 MSXGr-WinUSB (Sebbeug 製作)，或使用 MSX Game Reader - Web Dumper (Kunihiko Ohnaka 製作)。";
    ls->infoGameReaderNoDevice  = "找不到用於卡匣插槽 %d 的 MSX Game Reader。請檢查是否已正確連接。";
    ls->dlgGameReaderGetDll     = "開啟 MSXGr-WinUSB 下載頁面";
    ls->dlgGameReaderWebDumper  = "開啟 Web Dumper";
    ls->infoColorDepth          = "blueMSX+ 在 16 或 32 位元色深下運行最佳。";
    ls->errorKeyboardThemeMissing = "無法找到鍵盤編輯器佈景主題。";
    ls->errorMixerThemeMissing    = "無法找到混音器佈景主題。";
    ls->errorRecorderTitle      = "blueMSX+ - 錄製器";
    ls->errorRecorderSaveReplay = "無法儲存回放檔案：\n  %s\n\n請確認目標目錄存在且可寫入。";
    ls->errorRecorderReplayMissing = "找不到回放檔案：\n  %s\n\n請先錄製回放，或使用載入選擇現有的 .cap 檔案。";
    ls->errorRecorderRequiresDX12   = "切換視訊驅動到 Direct3D 12 並開始錄製？";
    ls->errorRecorderRequiresDX12Title = "blueMSX+ - 視訊驅動變更";
    ls->infoRecorderComplete    = "視訊檔案已儲存：\n  %s";
    ls->infoToastSaved          = "已儲存：%s";
    ls->infoToastAlreadyRecording   = "已在錄製中";
    ls->errorRecorderStopped        = "錄影因錯誤而停止";
    ls->infoRecorderNothingSaved    = "未錄製到任何內容，因此未儲存檔案。";
    ls->errorRecorderStillSaving    = "視訊錄製仍在儲存中，因此無法將回放轉換為視訊。";
    ls->infoToastMouseConnected    = "PC 滑鼠已連接到 MSX";
    ls->infoToastMouseDisconnected = "PC 滑鼠已從 MSX 中斷連接";
    ls->propControlsMouseSens      = "靈敏度:";
    ls->dlgRecorderPickTitle        = "blueMSX+ - 將回放轉換為視訊";
    ls->dlgRecorderPickSourceCap    = "要轉換的回放檔案 (.cap)：";
    ls->dlgRecorderPickOutputMp4    = "輸出視訊檔案 (.mp4)：";
    ls->menuFileRecordVideo         = "錄製視訊";
    ls->menuFileStopRecordVideo     = "停止錄製視訊";
    ls->shortcutRecordVideoStart    = "錄製視訊：開始";
    ls->shortcutRecordVideoStartAs  = "錄製視訊：另存為開始";
    ls->shortcutRecordVideoStop     = "錄製視訊：停止";
    ls->shortcutRecordVideoToggle   = "錄製視訊：切換";
    ls->shortcutAudioCaptureAs      = "錄製音訊：另存為開始";
    ls->shortcutVideoRecordAs       = "回放：另存為錄製";
    ls->shortcutScreenshotAs        = "螢幕擷取：另存為";

    ls->propCapture                 = "錄製";
    ls->propCaptureAudioGB          = " 音訊錄製 ";
    ls->propCaptureVideoGB          = " 視訊錄製 ";
    ls->propCaptureScreenshotGB     = " 螢幕擷取 ";
    ls->propCaptureReplayGB         = " 回放記錄 ";
    ls->propCaptureSaveDir          = "儲存目錄：";
    ls->propCaptureFormat           = "格式：";
    ls->propCaptureCodec            = "編解碼：";
    ls->propCaptureAutoName         = "自動命名檔案";
    ls->propCapturePromptName       = "提示輸入檔名";
    ls->propCaptureShowToast        = "錄製完成時顯示通知";
    ls->propCaptureSpeed            = "變更模擬速度時：";
    ls->propCaptureSpeedShown       = "按顯示的速度錄製";
    ls->propCaptureSpeedNormal      = "錄製為正常速度影片";


    //----------------------
    // File related lines
    //----------------------

    ls->fileRom                 = "ROM 映像檔";
    ls->fileAll                 = "所有檔案";
    ls->fileCpuState            = "CPU 狀態";
    ls->fileVideoCapture        = "擷取視訊"; 
    ls->fileDisk                = "磁碟映像檔";
    ls->fileCas                 = "磁帶映像檔";
    ls->fileAvi                 = "裁剪視訊";    


    //----------------------
    // Menu related lines
    //----------------------

    ls->menuNoRecentFiles       = "- 沒有最近的檔案 -";
    ls->menuInsert              = "插入";
    ls->menuEject               = "退出";

    ls->menuCartGameReader      = "遊戲讀取器";                        
    ls->menuCartIde             = "IDE";                                
    ls->menuCartBeerIde         = "Beer";                               
    ls->menuCartGIde            = "GIDE";                               
    ls->menuCartSunriseIde      = "Sunrise";                              
    ls->menuCartScsi            = "SCSI";                // New in 2.7
    ls->menuCartMegaSCSI        = "MEGA-SCSI";           // New in 2.7
    ls->menuCartWaveSCSI        = "WAVE-SCSI";           // New in 2.7
    ls->menuCartGoudaSCSI       = "Gouda SCSI";          // New in 2.7
    ls->menuJoyrexPsg           = "Joyrex PSG 卡匣"; // New in 2.9
    ls->menuCartSCCPlus         = "SCC + 卡匣";
    ls->menuCartSCC             = "SCC 卡匣";
    ls->menuCartFMPac           = "FM-PAC 卡匣";
    ls->menuCartPac             = "PAC 卡匣";
    ls->menuCartHBI55           = "SONY HBI-55 卡匣";
    ls->menuCartInsertSpecial   = "插入特殊檔案";                     
    ls->menuCartMegaRam         = "MegaRAM";                            
    ls->menuCartExternalRam     = "外部 RAM";
    ls->menuCartEseRam          = "Ese-RAM";             // New in 2.7
    ls->menuCartEseSCC          = "Ese-SCC";             // New in 2.7
    ls->menuCartMegaFlashRom    = "MegaFlashROM";      // New in 2.7
    ls->menuCartFlashCart       = "快閃卡帶";
    ls->menuCartSound           = "音源卡帶";
    ls->menuCartVdp             = "VDP 卡帶";

    ls->menuDiskInsertNew       = "插入新的磁碟映像檔";              
    ls->menuDiskInsertPhysical  = "插入實體磁碟機";
    ls->menuDiskInsertCdrom     = "Insert CD-Rom";       // New in 2.7
    ls->menuDiskDirInsert       = "插入目錄";
    ls->menuDiskAutoStart       = "插入之後重置";
    ls->menuCartAutoReset       = "插入/移除之後重置";
    
    ls->menuCasInsertNew         = "插入新的磁帶映像檔";
    ls->menuCasRewindAfterInsert = "插入之後迴帶";
    ls->menuCasSaveMonitor       = "儲存時播放監聽聲音";
    ls->menuCasUseReadOnly       = "使用磁帶映像檔唯讀";
    ls->lmenuCasSaveAs           = "另存磁帶映像檔為...";
    ls->menuCasSetPosition      = "設定位置";
    ls->menuCasRewind           = "迴帶";

    ls->menuVideoLoad           = "載入...";             
    ls->menuVideoPlay           = "播放上次的擷取";   
    ls->menuVideoRecord         = "錄製";              
    ls->menuVideoRecording      = "正在錄製";           
    ls->menuVideoRecAppend      = "錄製 (附加)";     
    ls->menuVideoStop           = "停止";                
    ls->menuVideoRender         = "渲染視訊檔案";   

    ls->menuPrnFormfeed         = "換頁";

    ls->menuZoom1x              = "1x 視窗";
    ls->menuZoom2x              = "2x 視窗";
    ls->menuZoom3x              = "3x 視窗";
    ls->menuZoom4x              = "4x 視窗";
    ls->menuZoom5x              = "5x 視窗";
    ls->menuZoom6x              = "6x 視窗";
    ls->menuZoom7x              = "7x 視窗";
    ls->menuZoom8x              = "8x 視窗";
    ls->menuZoomFullscreen      = "全螢幕";
    
    ls->menuPropsEmulation      = "模擬";
    ls->menuPropsVideo          = "視訊";
    ls->menuPropsSound          = "音效";
    ls->menuPropsMidi           = "MIDI";
    ls->menuPropsControls       = "控制器";
    ls->menuPropsEffects        = "特效";               // New in 2.9
    ls->menuPropsSettings        = "設定";
    ls->menuPropsFile           = "檔案";
    ls->menuPropsDisk           = "Disks";               // New in 2.7
    ls->menuPropsLanguage       = "語言";
    ls->menuPropsPorts          = "連接埠";
    ls->menuPropsCapture        = "錄製";
    
    ls->menuVideoSource         = "視訊輸出來源";                   
    ls->menuVideoSourceDefault  = "沒有視訊輸出來源連線";      
    ls->menuVideoChipAutodetect = "自動偵測視訊晶片";
    ls->menuVideoInSource       = "視訊輸入來源";                    
    ls->menuVideoInBitmap       = "點陣圖檔";                        
    
    ls->menuEthInterface        = "Ethernet"; 
    ls->menuEthAcceptOthers     = "接受來自其他裝置的連線";

    ls->menuHelpHelp            = "線上手冊";
    ls->menuHelpAbout           = "關於 blueMSX+";

    ls->menuFileCart            = "卡匣插槽";
    ls->menuFileDisk            = "磁碟機";
    ls->menuFileCas             = "磁帶機";
    ls->menuFilePrn             = "印表機";
    ls->menuFileLoadState       = "載入 CPU 狀態";
    ls->menuFileSaveState       = "儲存 CPU 狀態";
    ls->menuFileQLoadState      = "快速載入狀態";
    ls->menuFileQSaveState      = "快速儲存狀態";
    ls->menuFileCaptureAudio    = "擷取音訊";
    ls->menuFileStopAudio       = "停止音訊";
    ls->menuFileCaptureVideo    = "擷取視訊"; 
    ls->menuFileScreenShot      = "儲存螢幕抓圖";
    ls->menuFileExit            = "結束";

    ls->menuFileHarddisk        = "硬碟機 / SD 卡";                          
    ls->menuFileHarddiskNoPesent= "沒有硬碟機顯示";             
    ls->menuFileHarddiskRemoveAll= "Eject All Harddisk";    // New in 2.7

    ls->menuRunRun              = "執行";
    ls->menuRunPause            = "暫停";
    ls->menuRunStop             = "停止";
    ls->menuRunSoftReset        = "軟體重置";
    ls->menuRunHardReset        = "硬體重置";
    ls->menuRunCleanReset       = "一般重置";

    ls->menuToolsMachine        = "機種編輯器";
    ls->menuToolsShortcuts      = "快速鍵編輯器";
    ls->menuToolsCtrlEditor     = "控制器 / 鍵盤編輯器"; 
    ls->menuToolsMixer          = "混合器";
    ls->menuToolsMixerDetailed  = "詳細混合器";
    ls->menuToolsAudioViewer    = "音訊檢視器";
    ls->menuToolsVdpViewer      = "VDP 檢視器";
    ls->menuToolsControlDeck    = "模擬控制列";
    ls->menuToolsLoadMemory     = "載入記憶體";
    ls->menuToolsAgentControl   = "代理控制";
    ls->menuToolsAgentActivity  = "代理活動...";
    ls->menuAgentOff            = "關閉";
    ls->menuAgentReadOnly       = "唯讀";
    ls->menuAgentFull           = "完全存取";
    ls->activityTitle        = "blueMSX+ 代理活動";
    ls->activityListening    = "正在監聽 127.0.0.1:%d     權限: %s";
    ls->activityNotListening = "未在監聽。請在 工具 → 代理控制 中選擇「唯讀」或「完全存取」。";
    ls->activityStillClosing = "尚未開始監聽：關閉代理控制之前的要求仍在結束中。請稍後重新選擇「唯讀」或「完全存取」。";
    ls->activityNoTool       = "沒有已連線的工具。";
    ls->activityRevokedTag   = "已切斷";
    ls->activityConnected    = "已連線: %s";
    ls->activityColTime      = "時間";
    ls->activityColClient    = "用戶端";
    ls->activityColOperation = "操作";
    ls->activityColTarget    = "對象";
    ls->activityColResult    = "結果";
    ls->activityFailed       = "失敗";
    ls->activityFailedWhy    = "失敗 (%s)";
    ls->activityWhyNoMachine = "模擬器已停止";
    ls->activityWhyNotPaused = "未暫停";
    ls->activityWhyBusy      = "模擬器忙碌中";
    ls->activityWhyBadAddress = "位址無效";
    ls->activityWhyOutOfRange = "超出範圍";
    ls->activityNotKeptSame  = "未生效 (仍為 %s)";
    ls->activityNotKeptRom   = "未生效: ROM (仍為 %s)";
    ls->activityNotKeptChange = "未生效 (%s)";
    ls->activityWhyReadOnly  = "權限為「唯讀」";
    ls->activityWhyCutOff    = "連線已切斷";
    ls->activityWasNow       = "原為 %s 現為 %s";
    ls->activityNow          = "現為 %s";
    ls->activityWas          = "原為 %s";
    ls->activityRefused      = "已拒絕 (%s)";
    ls->activityTimedOut     = "等待逾時";
    ls->activityInstructions = "%u 個指令";
    ls->activityCandidates   = "%u 個候選";
    ls->activityLeft         = "剩餘 %u 個";
    ls->activityDropped      = "已捨棄的舊列: %u";
    ls->activityVerbRead       = "讀取";
    ls->activityVerbWrite      = "寫入";
    ls->activityVerbRun        = "繼續執行";
    ls->activityVerbPause      = "暫停";
    ls->activityVerbStep       = "單步執行";
    ls->activityVerbReset      = "硬體重置";
    ls->activityVerbBreakSet   = "設定中斷點";
    ls->activityVerbBreakClear = "清除中斷點";
    ls->activityVerbWatchSet   = "設定監看";
    ls->activityVerbWatchClear = "清除監看";
    ls->activityVerbHuntStart  = "開始搜尋";
    ls->activityVerbHuntRefine = "縮小搜尋";
    ls->activityVerbHuntList   = "列出符合項目";
    ls->activityVerbHuntEnd    = "結束搜尋";
    ls->activityVerbConnect    = "已連線";
    ls->activityVerbDisconnect = "已中斷連線";
    ls->activityVerbRevoked    = "已切斷";
    ls->activityVerbKeyTap     = "按下並放開按鍵";
    ls->activityVerbLoadSymbols = "載入符號";
    ls->activityVerbUndo       = "復原寫入";
    ls->activityVerbSnapshot   = "建立快照";
    ls->activityVerbRegWrite   = "設定暫存器";
    ls->activityVerbBankSwitch = "切換記憶庫";
    ls->activityVerbScreenSave = "儲存螢幕抓圖";
    ls->activityVerbType       = "輸入文字";
    ls->activityVerbResetSoft  = "軟體重置";
    ls->activityVerbKeyPress   = "按下按鍵";
    ls->activityVerbKeyRelease = "放開按鍵";
    ls->activityVerbSnapshotRestore = "還原快照";
    ls->activityVerbStepOver   = "逐步跳過";
    ls->activityVerbStepOut    = "跳出";
    ls->activityVerbRunUntilStop = "執行至停止";
    ls->activityVerbBreakClearAll = "清除所有中斷點";
    ls->activityVerbScreenText = "讀取螢幕文字";
    ls->activityVerbSnapshotDelete = "刪除快照";
    ls->activityVerbMemorySave = "儲存記憶體";
    ls->menuToolsDebugger       = "偵錯工具";               
    ls->menuToolsTrainer        = "訓練器";                
    ls->menuToolsTraceLogger    = "追蹤記錄器";           

    ls->menuFile                = "檔案";
    ls->menuRun                 = "執行";
    ls->menuWindow              = "視窗";
    ls->menuOptions             = "選項";
    ls->menuTools               = "工具";
    ls->menuHelp                = "說明";


    //----------------------
    // Dialog related lines
    //----------------------

    ls->dlgOK                   = "確定";
    ls->dlgOpen                 = "開啟";
    ls->dlgCancel               = "取消";
    ls->dlgYes                  = "是";
    ls->dlgNo                   = "否";
    ls->dlgSave                 = "儲存";
    ls->dlgSaveAs               = "另存新檔...";
    ls->dlgRun                  = "執行";
    ls->dlgClose                = "關閉";
    
    ls->dlgLoadRom              = "blueMSX+ - 選擇卡匣映像檔載入";
    ls->dlgLoadDsk              = "blueMSX+ - 選擇磁碟映像檔載入";
    ls->dlgLoadCas              = "blueMSX+ - 選擇磁帶映像檔載入";
    ls->dlgLoadRomDskCas        = "blueMSX+ - 選擇卡匣、磁碟或磁帶映像檔載入";
    ls->dlgLoadRomDesc          = "請選擇要載入的卡匣映像檔:";
    ls->dlgLoadDskDesc          = "請選擇要載入的磁碟映像檔:";
    ls->dlgLoadCasDesc          = "請選擇要載入的磁帶映像檔:";
    ls->dlgLoadRomDskCasDesc    = "請選擇要載入的卡匣、磁碟或磁帶映像檔:";
    ls->dlgLoadState            = "載入 CPU 狀態";
    ls->dlgLoadVideoCapture     = "載入擷取視訊";      
    ls->dlgSaveState            = "儲存 CPU 狀態";
    ls->dlgSaveCassette          = "blueMSX+ - 儲存磁帶映像檔";
    ls->dlgSaveVideoClipAs      = "儲存視訊裁剪為...";      
    ls->dlgSaveCaptureAudio     = "音訊錄製另存為";
    ls->dlgSaveCaptureVideo     = "視訊錄製另存為";
    ls->dlgSaveCaptureReplay    = "回放另存為";
    ls->dlgSaveCaptureScreenshot = "螢幕擷取另存為";
    ls->dlgAmountCompleted      = "產生完成:";          
    ls->dlgInsertRom1           = "請在插槽 1 插入 ROM 卡匣";
    ls->dlgInsertRom2           = "請在插槽 2 插入 ROM 卡匣";
    ls->dlgInsertDiskA          = "請在磁碟機 A 插入磁碟映像檔";
    ls->dlgInsertDiskB          = "請在磁碟機 B 插入磁碟映像檔";
    ls->dlgInsertHarddisk       = "插入硬碟機";                   
    ls->dlgInsertCas            = "請插入磁帶機磁帶";
    ls->dlgCreateCas            = "建立新的磁帶映像檔";
    ls->dlgRomType              = "ROM 類型:";
    ls->dlgDiskSize             = "磁碟大小:";             

    ls->dlgTapeTitle            = "blueMSX+ - 磁帶位置";
    ls->dlgTapeFrameText        = "磁帶位置";
    ls->dlgTapeCurrentPos       = "目前的位置";
    ls->dlgTapeTotalTime        = "總時間";
    ls->dlgTapeSetPosText        = "磁帶位置:";
    ls->dlgTapeCustom            = "顯示自訂檔案";
    ls->dlgTabPosition           = "位置";
    ls->dlgTabType               = "類型";
    ls->dlgTabFilename           = "檔案名稱";
    ls->dlgZipReset             = "插入之後重置";

    ls->dlgPhysDriveTitle       = "blueMSX+ - 實體磁碟機";
    ls->dlgPhysDriveChoose      = "請選擇要插入的卸除式磁碟機:";
    ls->dlgPhysDriveNone        = "找不到卸除式磁碟機。";
    ls->dlgPhysDriveWarning     = "直接存取實體磁碟機需要系統管理員權限。\n\n"
                                  "磁碟機插入 blueMSX+ 期間，Windows 無法存取該磁碟機。MSX 端的操作、模擬器的錯誤或寫入過程中的異常結束，都可能損毀或清除磁碟機上的檔案系統與資料。請事先備份重要資料。\n\n"
                                  "退出之前請勿拔除磁碟機。";
    ls->dlgPhysDriveNoWarning   = "不再顯示此警告";
    ls->dlgPhysDriveContinue    = "繼續";
    ls->dlgPhysDriveInUse       = "該磁碟機正由 Windows 或其他程式使用。請關閉正在使用它的檔案與視窗，然後再試一次。";
    ls->dlgPhysDriveFailed      = "無法開啟該磁碟機。";
    ls->infoRewindNoMedium      = "已插入實體磁碟機時，或 MSX 對目錄的變更尚未寫入時，無法回退模擬。";
    ls->infoRewindNoNetwork     = "正在使用網路時或剛使用網路後，無法回退模擬。";

    ls->dlgAboutTitle           = "blueMSX+ - 關於";

    ls->dlgLangLangText         = "請選擇 blueMSX+ 要使用的語言";
    ls->dlgLangLangTitle        = "blueMSX+ - 語言";

    ls->dlgAboutAbout           = "關於\r\n====";
    ls->dlgAboutVersion         = "版本:";
    ls->dlgAboutBuildNumber     = "組建:";
    ls->dlgAboutBuildDate       = "日期:";
    ls->dlgAboutCreat           = "由 Daniel Vik 創作";
    ls->dlgAboutDevel           = "開發成員\r\n========";
    ls->dlgAboutThanks          = "特別感謝\r\n============";       // New in 2.7 (retranslate, see english)
    ls->dlgAboutLisence         = "授權協議\r\n"
                                  "======\r\n\r\n"
                                  "這個軟體依據目前的狀態來提供，沒有任何明確的或暗示的擔保。 "
                                  "在任何情況下，使用這個軟體所造成的損害需要使用者自己承擔， "
                                  "作者不承擔任何的責任。\r\n\r\n"
                                  "請訪問 www.bluemsx.com 取得更多細節。";

    ls->dlgSavePreview          = "顯示預覽";
    ls->dlgSaveDate             = "儲存時間:";

    ls->dlgRenderVideoCapture   = "blueMSX+ - 正在渲染擷取視訊...";  


    //----------------------
    // Properties related lines
    //----------------------

    ls->propTitle               = "blueMSX+ - 內容";
    ls->propEmulation           = "模擬";
    ls->propD3D                 = "Direct3D";
    ls->propVideo               = "視訊";
    ls->propSound               = "音效";
    ls->propMidi                = "MIDI";
    ls->propControls            = "控制器";
    ls->propPerformance         = "效能";
    ls->propEffects             = "特效";             // New in 2.9
    ls->propSettings             = "設定";
    ls->propFile                = "檔案";
    ls->propDisk                = "Disks";              // New in 2.7
    ls->propPorts               = "連接埠";
    
    ls->propEmuGeneralGB        = "一般 ";
    ls->propEmuFamilyText       = "MSX 機種:";
    ls->propEmuMemoryGB         = "記憶體 ";
    ls->propEmuRamSizeText      = "RAM 大小:";
    ls->propEmuVramSizeText     = "VRAM 大小:";
    ls->propEmuSpeedGB          = "模擬速度 ";
    ls->propEmuSpeedText        = "模擬器核心:";
    ls->propEmuVdpCmdSpeedText  = "VDP命令等待時間:";
    ls->propEmuFrontSwitchGB     = "Panasonic 開關 ";
    ls->propEmuFrontSwitch       = " 前端開關";
    ls->propEmuNoSpriteLimits   = " 停用精靈數量限制";  // New in 2.9
    ls->propEnableMsxKeyboardQuirk = " 模擬 MSX 鍵盤特殊行為";  // New in 2.9
    ls->propEmuBoostText        = "裝置存取時加速:";
    ls->propEmuFdcTiming        = " 軟碟";
    ls->propEmuCasBoost         = " 磁帶";
    ls->propEmuHddSdBoost       = " HDD/SD 卡";
    ls->propEmuReversePlay      = " 啟用倒放"; // New in 2.8.3
    ls->propEmuPauseSwitch      = " 暫停開關";
    ls->propEmuAudioSwitch       = " MSX 音效卡開關";
    ls->propVideoFreqText       = "視訊頻率:";
    ls->propVideoFreqAuto       = "自動";
    ls->propSndOversampleText   = "超取樣:";
    ls->propSndYkInGB           = "YK-01/YK-10/YK-20 輸入 ";                
    ls->propSndMidiInGB         = "MIDI 輸入 ";
    ls->propSndMidiOutGB        = "MIDI 輸出 ";
    ls->propSndMidiChannel      = "MIDI 聲道:";                      
    ls->propSndMidiAll          = "全部";                                

    ls->propMonMonGB            = "監視器 ";
    ls->propMonTypeText         = "監視器類型:";
    ls->propMonEmuText          = "監視器模擬:";
    ls->propVideoTypeText       = "視訊類型:";
    ls->propMonHorizStretch      = " 水平拉伸";
    ls->propMonVertStretch       = " 垂直拉伸";
    ls->propMonDeInterlace      = " 去雜紋高畫質功能";
    ls->propBlendFrames         = " 混合連續的畫格";           
    ls->propMonBrightness       = "亮度:";
    ls->propMonContrast         = "對比度:";
    ls->propMonSaturation       = "飽合度:";
    ls->propMonGamma            = "珈瑪值:";
    ls->propMonScanlines        = " 掃瞄線:";
    ls->propMonScanlinesBright  = "亮度補償:";
    ls->propMonScanlinesBrightAuto = " 自動";
    ls->propMonScanlinesShape   = "預設:";
    ls->propMonScanlinesDepth   = "深度:";
    ls->propMonScanlinesSharpness = "銳度:";
    ls->enumScanShapeGentle     = "柔和";
    ls->enumScanShapeStandard   = "標準";
    ls->enumScanShapeSharp      = "銳利";
    ls->enumScanShapeTrinitron  = "特麗霓虹";
    ls->enumScanShapeCustom     = "自訂";
    ls->propMonHdrEnable        = "HDR";
    ls->propMonHdrPaperWhite    = "白色亮度:";
    ls->propMonHdrSystemMode    = "系統 HDR 模式:";
    ls->propMonHdrRestartHint   = "請重新啟動 blueMSX 以套用 HDR 模式變更。";
    ls->propMonHdrRecord        = " 以 HDR 錄製";
    ls->propMonColorGhosting    = " RF 調變器:";
    ls->propMonEffectsGB        = "效果 ";

    ls->propPerfVideoDrvGB      = "視訊驅動程式 ";
    ls->propPerfVideoDispDrvText= "顯示驅動程式:";
    ls->propPerfFrameSkipText   = "畫格略過:";
    ls->propPerfAudioDrvGB      = "音訊驅動程式 ";
    ls->propPerfAudioDrvText    = "音效驅動程式:";
    ls->propPerfAudioBufSzText  = "音效緩衝區大小:";
    ls->propPerfAudioBufSzActualFmt = "(實際緩衝: %u ms)";
    ls->propPerfEmuGB           = "模擬 ";
    ls->propPerfSyncModeText    = "同步模式:";
    ls->propFullscreenResText   = "全螢幕解析度:";

    ls->propSndChipEmuGB        = "音效晶片模擬 ";
    ls->propSoundChipsActive    = "活動後端:";
    ls->propSoundChipsHint      = "啟用多個後端時,可在執行時進行 A/B 比較。";
    ls->propSoundChipsYm2413GB  = " MSX-MUSIC 後端 ";
    ls->propSoundChipsY8950GB   = " MSX-AUDIO 後端 ";
    ls->propSndOpllAnalogText   = "類比濾波:";
    ls->propSndOpllAnalogLpfText = "LPF 截止:";
    ls->enumOpllFilterOff       = "關閉";
    ls->enumOpllFilterBright    = "明亮 (LPF 12 kHz)";
    ls->enumOpllFilterClear     = "清晰 (LPF 8 kHz)";
    ls->enumOpllFilterStandard  = "標準 (LPF 5 kHz)";
    ls->enumOpllFilterSoft      = "柔和 (LPF 3.5 kHz)";
    ls->enumOpllFilterMellow    = "溫和 (LPF 2.3 kHz)";
    ls->enumOpllFilterCustom    = "自訂";
    ls->propSndMsxMusic         = " MSX 音樂";
    ls->propSndMsxAudio         = " MSX 音效";
    ls->propSndMoonsound        = " MoonSound";
    ls->propSndMt32ToGm         = " 對應 MT-32 樂器到一般 MIDI 裝置";

    ls->propPortsLptGB          = "並列連接埠 ";
    ls->propPortsComGB          = "序列連接埠 ";
    ls->propPortsLptText        = "連接埠:";
    ls->propPortsCom1Text       = "連接埠 1:";
    ls->propPortsNone           = "無";
    ls->propPortsSimplCovox     = "SiMPL / Covox 數位類比轉換器";
    ls->propPortsFile           = "列印到檔案";
    ls->propPortsComFile        = "傳送到檔案";
    ls->propPortsOpenLogFile    = "開啟記錄檔";
    ls->propPortsEmulateMsxPrn  = "模擬:";

    ls->propSetFileHistoryGB     = "檔案記錄 ";
    ls->propSetFileHistorySize   = "檔案記錄的項目數:";
    ls->propSetFileHistoryClear  = "清除記錄";
    ls->propFileTypes            = " 在「開啟檔案」選單中註冊 .rom/.dsk/.cas/.sta";
    ls->propOpenDefaultApps      = "開啟 Windows 預設應用程式設定";
    ls->propWindowsEnvGB         = "Windows 環境 "; 
    ls->propSetScreenSaver       = " blueMSX+ 執行時保持顯示 (阻止關螢幕/睡眠/螢幕保護)";
    ls->propPriorityBoost        = " 使用 Windows 遊戲排程器 (MMCSS) 進行模擬";
    ls->propScreenshotPng        = " 使用可攜式網路圖形 (.png) 螢幕抓圖";  
    ls->propEjectMediaOnExit    = " Eject media when blueMSX+ exits";        // New in 2.8
    ls->propClearHistory         = "您是否確定要清除檔案記錄？";
    ls->propOpenRomGB            = "開啟 ROM 對話方塊 ";
    ls->propDefaultRomType       = "預設 ROM 類型:";
    ls->propGuessRomType         = "推測 ROM 類型";

    ls->propSettDefSlotGB       = "拖曳 ";
    ls->propSettDefSlots        = "插入 ROM 到:";
    ls->propSettDefSlot         = " 插槽";
    ls->propSettDefDrives       = "插入磁片到:";
    ls->propSettDefDrive        = " 磁碟機";

    ls->propThemeGB             = "佈景主題 ";
    ls->propTheme               = "佈景主題:";
    ls->propThemeNone           = "無 (僅顯示視窗)";
    ls->propMenuBar             = "選單列:";
    ls->propMenuBarAlways       = "一律顯示";
    ls->propMenuBarHover        = "滑鼠指標位於頂端邊緣時顯示";
    ls->propMenuBarHidden       = "隱藏";
    ls->sysMenuShowMenuBar      = "顯示選單列";

    ls->propCdromGB             = "CD-ROM ";         // New in 2.7
    ls->propCdromMethod         = "Access Method:";  // New in 2.7
    ls->propCdromMethodNone     = "None";            // New in 2.7
    ls->propCdromMethodIoctl    = "IOCTL";           // New in 2.7
    ls->propCdromMethodAspi     = "ASPI";            // New in 2.7
    ls->propCdromDrive          = "Drive:";          // New in 2.7

    ls->propD3DParametersGB         = "參數 ";                // New in 2.9
    ls->propD3DAspectRatioText      = "寬高比";               // New in 2.9
    ls->propD3DScalingFilterText     = "縮放濾鏡";
    ls->propD3DExtendBorderColorText    = " 擴展邊框顏色";   // New in 2.9

    ls->propD3DCroppingGB               = "裁剪 ";              // New in 2.9
    ls->propD3DCroppingTypeText         = "裁剪類型:";         // New in 2.9
    ls->propD3DCroppingLeftText         = "左:";                  // New in 2.9
    ls->propD3DCroppingRightText        = "右:";                 // New in 2.9
    ls->propD3DCroppingTopText          = "上:";                   // New in 2.9
    ls->propD3DCroppingBottomText       = "下:";                // New in 2.9


    //----------------------
    // Dropdown related lines
    //----------------------

    ls->enumVideoMonColor       = "彩色";
    ls->enumVideoMonGrey        = "黑白";
    ls->enumVideoMonGreen       = "綠色";
    ls->enumVideoMonAmber       = "黃色";

    ls->enumVideoTypePAL        = "PAL";
    ls->enumVideoTypeNTSC       = "NTSC";

    ls->enumVideoEmuNone        = "無";
    ls->enumVideoEmuYc          = "Y/C 分離回路 (銳利)";
    ls->enumVideoEmuMonitor     = "監視器";
    ls->enumVideoEmuYcBlur      = "雜訊 Y/C 分離回路 (銳利)";
    ls->enumVideoEmuComp        = "複合 (模糊)";
    ls->enumVideoEmuCompBlur    = "雜訊複合 (模糊)";
    ls->enumVideoEmuScale2x     = "兩倍縮放";
    ls->enumVideoEmuHq2x        = "兩倍高品質";


    ls->enumVideoDrvDirectDrawHW = "DirectDraw 硬體加速"; 
    ls->enumVideoDrvDirectDraw  = "DirectDraw";
    ls->enumVideoDrvGDI         = "GDI";
    ls->enumVideoDrvD3D         = "Direct3D";

    ls->enumVideoFrameskip0     = "無";
    ls->enumVideoFrameskip1     = "1 畫格";
    ls->enumVideoFrameskip2     = "2 個畫格";
    ls->enumVideoFrameskip3     = "3 個畫格";
    ls->enumVideoFrameskip4     = "4 個畫格";
    ls->enumVideoFrameskip5     = "5 個畫格";

    ls->enumD3DARAuto           = "自動";           // New in 2.9
    ls->enumD3DARStretch        = "拉伸";        // New in 2.9
    ls->enumD3DARPAL            = "PAL";            // New in 2.9
    ls->enumD3DARNTSC           = "NTSC";           // New in 2.9
    ls->enumD3DAR11             = "1:1";            // New in 2.9
    ls->enumD3DScaleNearest          = "最近鄰";
    ls->enumD3DScaleBilinear         = "雙線性";
    ls->enumD3DScaleSharp            = "銳利雙線性";
    ls->enumD3DScalePrescaled     = "雙線性(2x預縮放)";

    ls->enumD3DCropNone         = "無";           // New in 2.9
    ls->enumD3DCropMSX1         = "MSX1";           // New in 2.9
    ls->enumD3DCropMSX1Plus8    = "MSX1+8";         // New in 2.9
    ls->enumD3DCropMSX2         = "MSX2";           // New in 2.9
    ls->enumD3DCropMSX2Plus8    = "MSX2+8";         // New in 2.9
    ls->enumD3DCropCustom       = "自訂";         // New in 2.9

    ls->enumSoundDrvNone        = "沒有音效";
    ls->enumSoundDrvWMM         = "WMM 驅動程式";
    ls->enumSoundDrvDirectX     = "DirectX 驅動程式";
    ls->enumSoundDrvWasapi      = "WASAPI 驅動程式";

    ls->enumEmuSync1ms          = "同步於 MSX 重新整理";
    ls->enumEmuSyncAuto         = "自動 (快速)";
    ls->enumEmuSyncNone         = "無";
    ls->enumEmuSyncVblank       = "同步到 PC 垂直空白";
    ls->enumEmuAsyncVblank      = "非同步 PC 空白";             

    ls->enumControlsJoyNone     = "無";
    ls->enumControlsJoyMouse    = "滑鼠";
    ls->enumControlsJoyTetris2Dongle = "俄羅斯方塊 2 介面模組";
    ls->enumControlsJoyTMagicKeyDongle = "MagicKey Dongle";             
    ls->enumControlsJoy2Button = "2 按鈕搖桿";                   
    ls->enumControlsJoyGunstick  = "Gun Stick 光線槍";                         
    ls->enumControlsJoyAsciiLaser="ASCII Plus-X 終結者雷射光線槍";      
    ls->enumControlsArkanoidPad  ="Arkanoid Pad";                   // New in 2.7.1
    ls->enumControlsJoyColeco = "ColecoVision 搖桿";                

    ls->enumDiskMsx35Dbl9Sect    = "MSX 3.5\" 雙面, 9 個磁區";     
    ls->enumDiskMsx35Dbl8Sect    = "MSX 3.5\" 雙面, 8 個磁區";     
    ls->enumDiskMsx35Sgl9Sect    = "MSX 3.5\" 單面, 9 個磁區";     
    ls->enumDiskMsx35Sgl8Sect    = "MSX 3.5\" 單面, 8 個磁區";     
    ls->enumDiskSvi525Dbl        = "SVI-328 5.25\" 雙面";           
    ls->enumDiskSvi525Sgl        = "SVI-328 5.25\" 單面"; 
    ls->enumDiskSf3Sgl           = "Sega SF-7000 3\"  單面";               
    ls->enumDiskSize             = "磁碟大小";
    ls->enumDiskFormat           = "格式:";
    ls->enumDiskFormatUnformatted= "未格式化";


    //----------------------
    // Configuration related lines
    //----------------------

    ls->confTitle                = "blueMSX+ - 機種組態編輯器";
    ls->confConfigText           = "設定";
    ls->confSlotLayout           = "插槽配置";
    ls->confMemory               = "記憶體";
    ls->confChipEmulation        = "晶片模擬";
    ls->confChipExtras          = "額外";

    ls->confOpenRom             = "開啟 ROM 映像檔";
    ls->confSaveTitle            = "blueMSX+ - 儲存設定";
    ls->confSaveText             = "您確定要覆寫機種設定嗎:";
    ls->confSaveAsTitle         = "另存設定為...";
    ls->confSaveAsMachineName    = "機種名稱:";
    ls->confDiscardTitle         = "blueMSX+ - 設定";
    ls->confExitSaveTitle        = "blueMSX+ - 離開設定編輯器";
    ls->confExitSaveText         = "您確定要放棄目前的設定及變更嗎？";

    ls->confSlotLayoutGB         = "插槽布局 ";
    ls->confSlotExtSlotGB        = "外部插槽 ";
    ls->confBoardGB             = "主機板 ";
    ls->confBoardText           = "主機板類型:";
    ls->confSlotPrimary          = "主要";
    ls->confSlotExpanded         = "已擴展 (四個子插槽)";

    ls->confSlotCart             = "卡匣";
    ls->confSlot                = "插槽";
    ls->confSubslot             = "子插槽";

    ls->confMemAdd               = "加入...";
    ls->confMemEdit              = "編輯...";
    ls->confMemRemove            = "移除";
    ls->confMemSlot              = "插槽";
    ls->confMemAddresss          = "位址";
    ls->confMemType              = "類型";
    ls->confMemRomImage          = "ROM 映像檔";
    
    ls->confChipVideoGB          = "視訊 ";
    ls->confChipVideoChip        = "視訊晶片:";
    ls->confChipVideoRam         = "視訊 RAM:";
    ls->confChipSoundGB          = "音效 ";
    ls->confChipPsgStereoText    = " PSG 立體聲";

    ls->confCmosGB                = "CMOS ";
    ls->confCmosEnable            = " 啟用 CMOS";
    ls->confCmosBattery           = " 使用充電電池";

    ls->confCpuFreqGB            = "CPU 頻率 ";
    ls->confZ80FreqText          = "Z80 頻率:";
    ls->confR800FreqText         = "R800 頻率:";
    ls->confFdcGB                = "軟式磁碟控制器 ";
    ls->confCFdcNumDrivesText    = "磁碟機代號:";

    ls->confEditMemTitle         = "blueMSX+ - 編輯對應器";
    ls->confEditMemGB            = "對應器細節 ";
    ls->confEditMemType          = "類型:";
    ls->confEditMemFile          = "檔案:";
    ls->confEditMemAddress       = "位址";
    ls->confEditMemSize          = "大小";
    ls->confEditMemSlot          = "插槽";


    //----------------------
    // Shortcut lines
    //----------------------

    ls->shortcutKey             = "快速鍵";
    ls->shortcutDescription     = "捷徑";

    ls->shortcutSaveConfig      = "blueMSX+ - 儲存設定";
    ls->shortcutOverwriteConfig = "您確定要覆寫快速鍵設定嗎:";
    ls->shortcutCreateConfig    = "您確定要儲存新的快速鍵設定嗎:";
    ls->shortcutExitConfig      = "blueMSX+ - 離開快速鍵編輯器";
    ls->shortcutDiscardConfig   = "您確定要放棄目前的設定及變更嗎？";
    ls->shortcutSaveConfigAs    = "blueMSX+ - 另存快速鍵設定為...";
    ls->shortcutConfigName      = "設定名稱:";
    ls->shortcutNewProfile      = "< 新的設定檔 >";
    ls->shortcutConfigTitle     = "blueMSX+ - 快速鍵對應編輯器";
    ls->shortcutAssign          = "指派";
    ls->shortcutPressText       = "請按下快速鍵按鍵:";
    ls->shortcutHotkeyHint      = "(最多 3 個按鍵)";
    ls->keyboardMappedHint      = "(最多 3 個按鍵)";
    ls->shortcutTooltipAlsoBound = "同時綁定到: ";
    ls->keyboardKeyFormat       = "%s 鍵";
    ls->keyconfigResetTab       = "將此頁的按鍵配置重設為預設";
    ls->shortcutScheme          = "對應配置:";
    ls->shortcutCartInsert1     = "插入卡匣 1";
    ls->shortcutCartRemove1     = "移除卡匣 1";
    ls->shortcutCartInsert2     = "插入卡匣 2";
    ls->shortcutCartRemove2     = "移除卡匣 2";
    ls->shortcutSpecialMenu1    = "顯示卡匣 1 的額外 ROM 選單";
    ls->shortcutSpecialMenu2    = "顯示卡匣 2 的額外 ROM 選單";
    ls->shortcutCartAutoReset   = "當卡匣插入後重置模擬器";
    ls->shortcutDiskInsertA     = "插入磁片 A";
    ls->shortcutDiskDirInsertA  = "插入目錄作為磁片 A";
    ls->shortcutDiskRemoveA     = "退出磁片 A";
    ls->shortcutDiskChangeA     = "快速變更磁片 A";
    ls->shortcutDiskAutoResetA  = "當磁片 A 插入後重置模擬器";
    ls->shortcutDiskInsertB     = "插入磁片 B";
    ls->shortcutDiskDirInsertB  = "插入目錄作為磁片 B";
    ls->shortcutDiskRemoveB     = "退出磁片 B";
    ls->shortcutCasInsert       = "插入磁帶";
    ls->shortcutCasEject        = "退出磁帶";
    ls->shortcutCasAutorewind   = "將磁帶切換為自動迴帶狀態";
    ls->shortcutCasReadOnly     = "將磁帶切換為唯讀狀態";
    ls->shortcutCasSetPosition  = "設定磁帶位置";
    ls->shortcutCasRewind       = "磁帶迴帶";
    ls->shortcutCasSave         = "儲存磁帶映像檔";
    ls->shortcutPrnFormFeed     = "印表機換頁";
    ls->shortcutCpuStateLoad    = "載入 CPU 狀態";
    ls->shortcutCpuStateSave    = "儲存 CPU 狀態";
    ls->shortcutCpuStateQload   = "快速載入 CPU 狀態";
    ls->shortcutCpuStateQsave   = "快速儲存 CPU 狀態";
    ls->shortcutAudioCapture    = "開始/停止音訊擷取";
    ls->shortcutScreenshotOrig  = "螢幕抓圖 (原始)";
    ls->shortcutScreenshotSmall = "未過濾的螢幕抓圖 (較小)";
    ls->shortcutScreenshotLarge = "未過濾的螢幕抓圖 (較大)";
    ls->shortcutQuit            = "結束 blueMSX+";
    ls->shortcutRunPause        = "執行/暫停模擬";
    ls->shortcutStop            = "停止模擬";
    ls->shortcutResetHard       = "硬體重置";
    ls->shortcutResetSoft       = "軟體重置";
    ls->shortcutResetClean      = "一般重置";
    ls->shortcutSize1x          = "設定 1x 視窗大小";
    ls->shortcutSize2x          = "設定 2x 視窗大小";
    ls->shortcutSize3x          = "設定 3x 視窗大小";
    ls->shortcutSize4x          = "設定 4x 視窗大小";
    ls->shortcutSize5x          = "設定 5x 視窗大小";
    ls->shortcutSize6x          = "設定 6x 視窗大小";
    ls->shortcutSize7x          = "設定 7x 視窗大小";
    ls->shortcutSize8x          = "設定 8x 視窗大小";
    ls->shortcutSizeFullscreen  = "設定全螢幕";
    ls->shortcutYm2413BackendCycle = "切換 MSX-MUSIC 音訊後端";
    ls->shortcutY8950BackendCycle  = "切換 MSX-AUDIO 音訊後端";
    ls->shortcutSizeMinimized   = "最小化視窗";
    ls->shortcutToggleFullscren = "切換全螢幕";
    ls->shortcutMenuBarToggle   = "顯示/隱藏選單列";
    ls->shortcutVolumeIncrease  = "增大音量";
    ls->shortcutVolumeDecrease  = "減小音量";
    ls->shortcutVolumeMute      = "靜音音量";
    ls->shortcutVolumeStereo    = "切換單音/立體聲";
    ls->shortcutSwitchMsxAudio  = "切換 MSX 音效開關";
    ls->shortcutSwitchFront     = "切換 Panasonic 前端開關";
    ls->shortcutSwitchPause     = "切換暫停開關";
    ls->shortcutToggleMouseLock = "連接/中斷 PC 滑鼠與 MSX";
    ls->shortcutEmuSpeedMax     = "最高模擬速度";
    ls->shortcutEmuPlayReverse  = "回退模擬";                     // New in 2.8.3
    ls->shortcutEmuFrameAdvance = "前進一幀";
    ls->shortcutEmuAdvanceToChange = "前進到下一次畫面更新";
    ls->shortcutEmuBackFrame    = "後退一幀";
    ls->shortcutEmuBackToChange = "後退到上一次畫面更新";
    ls->shortcutEmuSpeedToggle  = "切換最高模擬速度";
    ls->shortcutEmuSpeedNormal  = "標準模擬速度";
    ls->shortcutEmuSpeedInc     = "增加模擬速度";
    ls->shortcutEmuSpeedDec     = "減低模擬速度";
    ls->shortcutThemeSwitch     = "切換佈景主題";
    ls->shortcutShowEmuProp     = "顯示模擬內容";
    ls->shortcutShowVideoProp   = "顯示視訊內容";
    ls->shortcutShowAudioProp   = "顯示音訊內容";
    ls->shortcutShowCtrlProp    = "顯示控制內容";
    ls->shortcutShowEffectsProp = "顯示特效屬性";     // New in 2.9
    ls->shortcutShowSettProp    = "顯示設定內容";
    ls->shortcutShowPorts       = "顯示連接埠內容";
    ls->shortcutShowLanguage    = "顯示語言對話方塊";
    ls->shortcutShowMachines    = "顯示機種編輯器";
    ls->shortcutShowShortcuts   = "顯示快速鍵編輯器";
    ls->shortcutShowKeyboard    = "顯示鍵盤編輯器";
    ls->shortcutShowMixer       = "顯示混合器";
    ls->shortcutShowDebugger    = "顯示偵錯工具";
    ls->shortcutShowTrainer     = "顯示修改器";
    ls->shortcutShowHelp        = "顯示說明對話方塊";
    ls->shortcutShowAbout       = "顯示關於對話方塊";
    ls->shortcutShowFiles       = "顯示檔案內容";
    ls->shortcutToggleSpriteEnable = "顯示/隱藏前景圖層";
    ls->shortcutToggleFdcTiming = "切換軟碟存取加速";
    ls->shortcutToggleHddSdBoost = "切換硬碟/SD存取加速";
    ls->shortcutToggleNoSpriteLimits = "切換精靈數量限制";                 // New in 2.9
    ls->shortcutEnableMsxKeyboardQuirk = "模擬 MSX 鍵盤特殊行為";              // New in 2.9
    ls->shortcutToggleCpuTrace  = "啟用/停用 CPU 追蹤";
    ls->shortcutVideoLoad       = "回放：從檔案載入";             
    ls->shortcutVideoPlay       = "回放：播放最後錄製";   
    ls->shortcutVideoRecord     = "回放：錄製";              
    ls->shortcutVideoStop       = "回放：停止";                
    ls->shortcutVideoRender     = "回放：匯出為視訊";   


    //----------------------
    // Keyboard config lines
    //----------------------

    ls->keyconfigSelectedKey    = "選取的按鍵:";
    ls->keyconfigMappedTo       = "對應到:";
    ls->keyconfigMappingScheme  = "對應配置:";

    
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
    ls->romTypeSvi328RsIde      = "SVI-328 RS IDE";
    ls->romTypeSvi328Prn        = "SVI-328 Printer";
    ls->romTypeSvi328Uart       = "SVI-328 Serial Port";
    ls->romTypeSvi328col80      = "SVI-328 80 Column Card";
    ls->romTypeSvi727col80      = "SVI-727 80 Column Card";
    ls->romTypeColecoCart       = "Coleco Cartridge";
    ls->romTypeSg1000Cart       = "SG-1000 Cartridge";
    ls->romTypeSc3000Cart       = "SC-3000 Cartridge";
    ls->romTypeMsxPrinter       = "MSX Printer";
    ls->romTypeTurborPcm        = "Turbo-R PCM Chip";
    ls->romTypeNms8280Digitiz   = "Philips NMS-8280 Digitizer";
    ls->romTypeHbiV1Digitiz     = "Sony HBI-V1 Digitizer";
    
    
    //----------------------
    // Debug type lines
    // Note: Only needs translation if debugger is translated
    //----------------------

    ls->dbgMemVisible           = "可見記憶體";
    ls->dbgMemRamNormal         = "標準";
    ls->dbgMemRamMapped         = "對應";
    ls->dbgMemYmf278            = "YMF278 取樣 RAM";
    ls->dbgMemAy8950            = "AY8950 取樣 RAM";
    ls->dbgMemScc               = "記憶體";

    ls->dbgCallstack            = "呼叫堆疊";

    ls->dbgRegs                 = "暫存器";
    ls->dbgRegsCpu              = "CPU 暫存器";
    ls->dbgRegsYmf262           = "YMF262 暫存器";
    ls->dbgRegsYmf278           = "YMF278 暫存器";
    ls->dbgRegsAy8950           = "AY8950 暫存器";
    ls->dbgRegsYm2413           = "YM2413 暫存器";

    ls->dbgDevRamMapper         = "RAM 對應器";
    ls->dbgDevRam               = "RAM";
    ls->dbgDevF4Device          = "F4 裝置";
    ls->dbgDevKorean80          = "Korean 80";
    ls->dbgDevKorean90          = "Korean 90";
    ls->dbgDevKorean128         = "Korean 128";
    ls->dbgDevFdcMicrosol       = "Microsol FDC";
    ls->dbgDevPrinter           = "印表機";
    ls->dbgDevSviFdc            = "SVI FDC";
    ls->dbgDevSviPrn            = "SVI 印表機";
    ls->dbgDevSvi80Col          = "SVI 80 資料欄";
    ls->dbgDevRtc               = "RTC";
    ls->dbgDevTrPause           = "TR 暫停";


    //----------------------
    // Debug type lines
    // Note: Can only be translated to european languages
    //----------------------

    ls->aboutScrollThanksTo     = "Special thanks to: ";
    ls->aboutScrollAndYou       = "and YOU !!!!";
};

#endif
