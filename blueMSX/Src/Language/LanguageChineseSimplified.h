/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Language/LanguageChineseSimplified.h,v $
**
** $Revision: 1.53 $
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
#ifndef LANGUAGE_CHINESE_SIMPLIFIED_H
#define LANGUAGE_CHINESE_SIMPLIFIED_H

#include "LanguageStrings.h"
 
void langInitChineseSimplified(LanguageStrings* ls) 
{
    //----------------------
    // Language lines
    //----------------------

    ls->langCatalan             = "Catalan";
    ls->langChineseSimplified   = "简体中文";
    ls->langChineseTraditional  = "繁体中文";
    ls->langDutch               = "荷兰语";
    ls->langEnglish             = "英语";
    ls->langFinnish             = "芬兰语";
    ls->langFrench              = "法语";
    ls->langGerman              = "德语";
    ls->langItalian             = "意大利语";
    ls->langJapanese            = "日语";
    ls->langKorean              = "朝鲜语";
    ls->langPolish              = "波兰语";
    ls->langPortuguese          = "葡萄牙语";
    ls->langRussian             = "Russian";            // v2.8
    ls->langSpanish             = "西班牙语";
    ls->langSwedish             = "瑞典语";


    //----------------------
    // Generic lines
    //----------------------

    ls->textDevice              = "设备:";
    ls->textFilename            = "文件名:";
    ls->textFile                = "文件";
    ls->textNone                = "无";
    ls->textUnknown             = "未知";                            


    //----------------------
    // Warning and Error lines
    //----------------------

    ls->warningTitle             = "blueMSX+ - 警告";
    ls->warningDiscardChanges   = "要放弃修改吗？";
    ls->warningOverwriteFile    = "要覆盖原有文件吗:"; 
    ls->warningStateOldFormat   = "这是旧格式的即时存档，可能无法正确恢复。仍要载入吗？";
    ls->errorTitle              = "blueMSX+ - 错误";
    ls->errorEnterFullscreen    = "无法进入全屏模式。           \n";
    ls->errorDirectXFailed      = "无法创建 DirectX 对象。           \n改为使用GDI。\n请检查显卡设置。";
    ls->errorNoRomInZip         = "无法在 zip 压缩包内找到 .rom 文件。";
    ls->errorNoDskInZip         = "无法在 zip 压缩包内找到 .dsk 文件。";
    ls->errorCreateDiskImage    = "无法创建磁盘镜像文件。";
    ls->errorCreateTapeImage    = "无法创建磁带映像文件。";
    ls->errorNoCasInZip         = "无法在 zip 压缩包内找到 .cas 文件。";
    ls->errorUnknownFileType    = "无法打开文件：文件类型未知。";
    ls->errorCartV9968WithV9990 = "V9968 卡带无法与 GFX9000 或 Video9000 同时插入，因为两者都会接管画面。请先取出另一个卡带。";
    ls->errorCartTwice          = "%s 卡带无法同时插入两个插槽，因为两者会使用相同的 I/O 端口。请先取出另一个卡带。";
    ls->errorCartTwiceEthernet  = "%s 卡带无法同时插入两个插槽，因为两者会使用同一个以太网接口。请先取出另一个卡带。";
    ls->errorCartTwiceSaveFile  = "%s 卡带无法同时插入两个插槽，因为两者会使用同一个存档文件。请先取出另一个卡带。";
    ls->errorCartBuiltIn        = "此机型已内置 %s，因此无法作为卡带插入。";
    ls->errorCartBuiltInRemoved = "此机型已内置 %s，因此已移除该卡带。";
    ls->errorDirDiskTooLarge    = "%d 个文件无法放入磁盘，已被排除。";
    ls->errorDirDiskOnline      = "已排除 %d 个仅联机文件。若要包含它们，请使其在此设备上可用。";
    ls->errorDirDiskSubdirs     = "所选格式无法容纳，已排除 %d 个目录。";
    ls->errorDirDiskUnreadable  = "无法读取目录，因此插入失败：\n%s";
    ls->dlgDirWriteSummary      = "MSX 更改了此目录的内容:\n%s\n\n新文件: %d\n已更改的文件: %d\n已删除的文件 (移动到 .blueMSX-trash): %d\n已跳过: %d\n\n要将更改写入目录吗？";
    ls->dlgDirWriteMass         = "大部分文件已被删除。MSX 可能格式化了该卷。";
    ls->dlgDirWriteApply        = "写入";
    ls->dlgDirWriteDiscard      = "放弃";
    ls->dlgDirWriteDiscardSure  = "确定要放弃 MSX 所做的更改吗？放弃的更改无法恢复。";
    ls->errorDirWriteInvalid    = "磁盘上的文件系统（FAT 和目录）尚未写完或已损坏，因此无法写入 MSX 对此目录所做的更改:\n%s\n\n如果 MSX 可能仍在向磁盘写入，请选择“否”，等待写入完成（出现 MSX-DOS 提示符或 BASIC 的 Ok）后重试。如果 MSX 格式化了磁盘或重新分区，则无法写入这些更改。\n\n要放弃这些更改吗？";
    ls->errorDirWriteFailed     = "有 %d 个项目无法写回。此目录中的 log.txt 列出了这些项目:\n%s";
    ls->errorDirWriteHost       = "无法将 MSX 所做的更改写入此目录:\n%s\n\n目录可能是只读的，或者磁盘空间不足。\n\n要放弃这些更改吗？";
    ls->infoDirWriteState       = "MSX 正从已保存的状态运行。在关闭并重新打开 MSX 电源之前，对此目录的更改不会写回。";
    ls->infoDirMemory           = "保存对目录的更改所需的内存已超过 %d MB。";
    ls->errorNoHelp             = "无法打开 blueMSX+ 手册。";
    ls->errorStartEmu           = "无法启动 MSX 模拟器。";
    ls->errorStartEmuNoMachine           = "尚未设置用于模拟的 MSX 机器。请在 选项 -> 模拟 -> MSX 机型 中选择一个。";
    ls->errorStartEmuMachinesDirMissing  = "找不到 Machines 文件夹。";
    ls->errorStartEmuUseOwnMachinesDir   = "今后是否使用以下 Machines 文件夹？";
    ls->errorStartEmuMachineNotFound     = "找不到所选的机器配置 '%s'。";
    ls->errorStartEmuConfigInvalid       = "无法读取机器配置 '%s' 的 config.ini。该文件可能已损坏，或来自不兼容的版本。";
    ls->errorMissingFiles       = "无法加载以下文件：";
    ls->errorSharedRomsFailed   = "无法从 Shared Roms 加载：";
    ls->errorFileUnusable       = "（内容不符）";
    ls->errorFlashInvalid       = "“%s”的存档已损坏，无法载入。";
    ls->errorFlashSramSize      = "“%s”的存档大小不符，无法载入。";
    ls->errorFlashUnreadable    = "无法打开“%s”的存档，可能有其他程序正在使用。";
    ls->errorFlashNotKept       = "仍可以启动，但之后保存的内容不会保留。";
    ls->errorFlashFixFile       = "要解决此问题，请删除或移走下面的文件，然后重新启动。";
    ls->errorFlashFixInUse      = "要解决此问题，请关闭正在使用下面文件的程序，然后重新启动。";
    ls->errorFlashUnwritable    = "无法写入“%s”的存档。";
    ls->errorFlashFixWritable   = "要解决此问题，请确保下面的文件可以写入，然后重新启动。";
    ls->errorPortableReadonly   = "便携设备为只读";        
    ls->errorMidiOpenFailed     = "无法打开 MIDI 设备 '%s'。可能有其他应用程序正在使用它。";
    ls->infoTitle               = "blueMSX+ 信息";
    ls->infoGameReaderNoDll     = "使用 MSX Game Reader 需要 MSXGr.dll。\nASCII 公司的原版 DLL 无法在当前 Windows 上运行，请安装 MSXGr-WinUSB (Sebbeug 制作)，或使用 MSX Game Reader - Web Dumper (Kunihiko Ohnaka 制作)。";
    ls->infoGameReaderNoDevice  = "未找到用于卡带插槽 %d 的 MSX Game Reader。请检查是否已正确连接。";
    ls->dlgGameReaderGetDll     = "打开 MSXGr-WinUSB 下载页面";
    ls->dlgGameReaderWebDumper  = "打开 Web Dumper";
    ls->infoColorDepth          = "blueMSX+ 在 16 或 32 位色深下运行最佳。";
    ls->errorKeyboardThemeMissing = "无法找到键盘编辑器主题。";
    ls->errorMixerThemeMissing    = "无法找到混音器主题。";
    ls->errorRecorderTitle      = "blueMSX+ - 录制器";
    ls->errorRecorderSaveReplay = "无法保存回放文件：\n  %s\n\n请确认目标目录存在且可写入。";
    ls->errorRecorderReplayMissing = "找不到回放文件：\n  %s\n\n请先录制回放，或使用加载选择现有的 .cap 文件。";
    ls->errorRecorderRequiresDX12   = "切换视频驱动到 Direct3D 12 并开始录制？";
    ls->errorRecorderRequiresDX12Title = "blueMSX+ - 视频驱动变更";
    ls->infoRecorderComplete    = "视频文件已保存：\n  %s";
    ls->infoToastSaved          = "已保存：%s";
    ls->infoToastAlreadyRecording   = "已在录制中";
    ls->errorRecorderStopped        = "录像因错误而停止";
    ls->infoRecorderNothingSaved    = "未录制到任何内容，因此未保存文件。";
    ls->errorRecorderStillSaving    = "视频录制仍在保存中，因此无法将回放转换为视频。";
    ls->infoToastMouseConnected    = "PC 鼠标已连接到 MSX";
    ls->infoToastMouseDisconnected = "PC 鼠标已从 MSX 断开";
    ls->propControlsMouseSens      = "灵敏度:";
    ls->dlgRecorderPickTitle        = "blueMSX+ - 将回放转换为视频";
    ls->dlgRecorderPickSourceCap    = "要转换的回放文件 (.cap)：";
    ls->dlgRecorderPickOutputMp4    = "输出视频文件 (.mp4)：";
    ls->menuFileRecordVideo         = "录制视频";
    ls->menuFileStopRecordVideo     = "停止录制视频";
    ls->shortcutRecordVideoStart    = "录制视频：开始";
    ls->shortcutRecordVideoStartAs  = "录制视频：另存为开始";
    ls->shortcutRecordVideoStop     = "录制视频：停止";
    ls->shortcutRecordVideoToggle   = "录制视频：切换";
    ls->shortcutAudioCaptureAs      = "录制音频：另存为开始";
    ls->shortcutVideoRecordAs       = "回放：另存为录制";
    ls->shortcutScreenshotAs        = "屏幕截图：另存为";

    ls->propCapture                 = "录制";
    ls->propCaptureAudioGB          = " 音频录制 ";
    ls->propCaptureVideoGB          = " 视频录制 ";
    ls->propCaptureScreenshotGB     = " 屏幕截图 ";
    ls->propCaptureReplayGB         = " 回放记录 ";
    ls->propCaptureSaveDir          = "保存目录：";
    ls->propCaptureFormat           = "格式：";
    ls->propCaptureCodec            = "编解码：";
    ls->propCaptureAutoName         = "自动命名文件";
    ls->propCapturePromptName       = "提示输入文件名";
    ls->propCaptureShowToast        = "录制完成时显示通知";
    ls->propCaptureSpeed            = "更改模拟速度时：";
    ls->propCaptureSpeedShown       = "按显示的速度录制";
    ls->propCaptureSpeedNormal      = "录制为正常速度视频";


    //----------------------
    // File related lines
    //----------------------

    ls->fileRom                 = "ROM 映像";
    ls->fileAll                 = "所有文件";
    ls->fileCpuState            = "CPU 状态";
    ls->fileVideoCapture        = "截取视频"; 
    ls->fileDisk                = "软盘映像";
    ls->fileCas                 = "磁带映像";
    ls->fileAvi                 = "剪辑视频";    


    //----------------------
    // Menu related lines
    //----------------------

    ls->menuNoRecentFiles       = "- 无最近的文件 -";
    ls->menuInsert              = "插入";
    ls->menuEject               = "弹出";
    
    ls->menuCartGameReader      = "Game Reader";                        
    ls->menuCartIde             = "IDE";                                
    ls->menuCartBeerIde         = "Beer";                               
    ls->menuCartGIde            = "GIDE";                               
    ls->menuCartSunriseIde      = "Sunrise";                            
    ls->menuCartScsi            = "SCSI";                // New in 2.7
    ls->menuCartMegaSCSI        = "MEGA-SCSI";           // New in 2.7
    ls->menuCartWaveSCSI        = "WAVE-SCSI";           // New in 2.7
    ls->menuCartGoudaSCSI       = "Gouda SCSI";          // New in 2.7
    ls->menuJoyrexPsg           = "Joyrex PSG 卡带"; // New in 2.9
    ls->menuCartSCCPlus         = "SCC-I 卡带";
    ls->menuCartSCC             = "SCC 卡带";
    ls->menuCartFMPac           = "FM-PAC 卡带";
    ls->menuCartPac             = "PAC 卡带";
    ls->menuCartHBI55           = "Sony HBI-55 卡带";
    ls->menuCartInsertSpecial   = "插入特殊";                     
    ls->menuCartMegaRam         = "MegaRAM";                            
    ls->menuCartExternalRam     = "扩展内存";
    ls->menuCartEseRam          = "Ese-RAM";             // New in 2.7
    ls->menuCartEseSCC          = "Ese-SCC";             // New in 2.7
    ls->menuCartMegaFlashRom    = "MegaFlashROM";      // New in 2.7
    ls->menuCartFlashCart       = "闪存卡带";
    ls->menuCartSound           = "音源卡带";
    ls->menuCartVdp             = "VDP 卡带";

    ls->menuDiskInsertNew       = "插入新的软盘映像";              
    ls->menuDiskInsertPhysical  = "插入物理驱动器";
    ls->menuDiskInsertCdrom     = "Insert CD-Rom";       // New in 2.7
    ls->menuDiskDirInsert       = "插入目录";
    ls->menuDiskAutoStart       = "插入后重置";
    ls->menuCartAutoReset       = "插入/移除后重置";

    ls->menuCasInsertNew         = "插入新的磁带映像";
    ls->menuCasRewindAfterInsert = "插入后倒带";
    ls->menuCasSaveMonitor       = "保存时播放监听声音";
    ls->menuCasUseReadOnly       = "使用磁带时只读";
    ls->lmenuCasSaveAs           = "另存为...";
    ls->menuCasSetPosition      = "磁带位置设置";
    ls->menuCasRewind           = "倒带";

    ls->menuVideoLoad           = "读取...";             
    ls->menuVideoPlay           = "播放上一个截取视频";   
    ls->menuVideoRecord         = "录制";              
    ls->menuVideoRecording      = "正在录制";           
    ls->menuVideoRecAppend      = "录制 （附加）";     
    ls->menuVideoStop           = "停止";                
    ls->menuVideoRender         = "渲染视频文件";   

    ls->menuZoom1x              = "1x 窗口";
    ls->menuZoom2x              = "2x 窗口";
    ls->menuZoom3x              = "3x 窗口";
    ls->menuZoom4x              = "4x 窗口";
    ls->menuZoom5x              = "5x 窗口";
    ls->menuZoom6x              = "6x 窗口";
    ls->menuZoom7x              = "7x 窗口";
    ls->menuZoom8x              = "8x 窗口";
    ls->menuZoomFullscreen      = "全屏幕";
    
    ls->menuPrnFormfeed         = "换页";
    
    ls->menuPropsEmulation      = "模拟";
    ls->menuPropsVideo          = "视频";
    ls->menuPropsSound          = "声音";
    ls->menuPropsMidi           = "MIDI";
    ls->menuPropsControls       = "控制器";
    ls->menuPropsEffects        = "特效";               // New in 2.9
    ls->menuPropsSettings        = "设定";
    ls->menuPropsFile           = "文件";
    ls->menuPropsDisk           = "Disks";               // New in 2.7
    ls->menuPropsLanguage       = "语言";
    ls->menuPropsPorts          = "端口";
    ls->menuPropsCapture        = "录制";
    
    ls->menuVideoSource         = "视频输出源";                   
    ls->menuVideoSourceDefault  = "未连接视频输出源";      
    ls->menuVideoChipAutodetect = "自动检测显示芯片";
    ls->menuVideoInSource       = "视频输入源";                    
    ls->menuVideoInBitmap       = "位图文件";                        
    
    ls->menuEthInterface        = "Ethernet"; 
    ls->menuEthAcceptOthers     = "接受来自其他设备的连接";

    ls->menuHelpHelp            = "在线手册";
    ls->menuHelpAbout           = "关于 blueMSX+";

    ls->menuFileCart            = "卡带插槽";
    ls->menuFileDisk            = "软盘驱动器";
    ls->menuFileCas             = "磁带机";
    ls->menuFilePrn             = "打印机";
    ls->menuFileLoadState       = "读取 CPU 状态";
    ls->menuFileSaveState       = "保存 CPU 状态";
    ls->menuFileQLoadState      = "快速读取";
    ls->menuFileQSaveState      = "快速保存";
    ls->menuFileCaptureAudio    = "截取音频";
    ls->menuFileStopAudio       = "停止音频";
    ls->menuFileCaptureVideo    = "截取视频"; 
    ls->menuFileScreenShot      = "截图";
    ls->menuFileExit            = "退出";

    ls->menuFileHarddisk        = "硬盘 / SD 卡";                          
    ls->menuFileHarddiskNoPesent= "当前无控制器";             
    ls->menuFileHarddiskRemoveAll= "Eject All Harddisk";    // New in 2.7

    ls->menuRunRun              = "运行";
    ls->menuRunPause            = "暂停";
    ls->menuRunStop             = "停止";
    ls->menuRunSoftReset        = "软件重置";
    ls->menuRunHardReset        = "硬件重置";
    ls->menuRunCleanReset       = "常规重置";

    ls->menuToolsMachine         = "机型资料编辑";
    ls->menuToolsShortcuts      = "快捷键编辑工具";
    ls->menuToolsCtrlEditor     = "控制器 / 键盘编辑器"; 
    ls->menuToolsMixer          = "混音器";
    ls->menuToolsMixerDetailed  = "详细混音器";
    ls->menuToolsAudioViewer    = "音频查看器";
    ls->menuToolsVdpViewer      = "VDP 查看器";
    ls->menuToolsControlDeck    = "模拟控制栏";
    ls->menuToolsLoadMemory     = "加载内存";
    ls->menuToolsAgentControl   = "代理控制";
    ls->menuToolsAgentActivity  = "代理活动...";
    ls->menuAgentOff            = "关闭";
    ls->menuAgentReadOnly       = "只读";
    ls->menuAgentFull           = "完全访问";
    ls->activityTitle        = "blueMSX+ 代理活动";
    ls->activityListening    = "正在监听 127.0.0.1:%d     权限: %s";
    ls->activityNotListening = "未在监听。请在 工具 → 代理控制 中选择“只读”或“完全访问”。";
    ls->activityStillClosing = "尚未开始监听：关闭代理控制之前的请求仍在结束中。请稍后重新选择“只读”或“完全访问”。";
    ls->activityNoTool       = "没有已连接的工具。";
    ls->activityRevokedTag   = "已切断";
    ls->activityConnected    = "已连接: %s";
    ls->activityColTime      = "时间";
    ls->activityColClient    = "客户端";
    ls->activityColOperation = "操作";
    ls->activityColTarget    = "对象";
    ls->activityColResult    = "结果";
    ls->activityFailed       = "失败";
    ls->activityFailedWhy    = "失败 (%s)";
    ls->activityWhyNoMachine = "模拟器已停止";
    ls->activityWhyNotPaused = "未暂停";
    ls->activityWhyBusy      = "模拟器忙";
    ls->activityWhyBadAddress = "地址无效";
    ls->activityWhyOutOfRange = "超出范围";
    ls->activityNotKeptSame  = "未生效 (仍为 %s)";
    ls->activityNotKeptRom   = "未生效: ROM (仍为 %s)";
    ls->activityNotKeptChange = "未生效 (%s)";
    ls->activityWhyReadOnly  = "权限为“只读”";
    ls->activityWhyCutOff    = "连接已切断";
    ls->activityWasNow       = "原为 %s 现为 %s";
    ls->activityNow          = "现为 %s";
    ls->activityWas          = "原为 %s";
    ls->activityRefused      = "已拒绝 (%s)";
    ls->activityTimedOut     = "等待超时";
    ls->activityInstructions = "%u 条指令";
    ls->activityCandidates   = "%u 个候选";
    ls->activityLeft         = "剩余 %u 个";
    ls->activityDropped      = "已丢弃的旧行: %u";
    ls->activityVerbRead       = "读取";
    ls->activityVerbWrite      = "写入";
    ls->activityVerbRun        = "继续运行";
    ls->activityVerbPause      = "暂停";
    ls->activityVerbStep       = "单步执行";
    ls->activityVerbReset      = "硬件重置";
    ls->activityVerbBreakSet   = "设置断点";
    ls->activityVerbBreakClear = "清除断点";
    ls->activityVerbWatchSet   = "设置监视";
    ls->activityVerbWatchClear = "清除监视";
    ls->activityVerbHuntStart  = "开始搜索";
    ls->activityVerbHuntRefine = "缩小搜索";
    ls->activityVerbHuntList   = "列出匹配项";
    ls->activityVerbHuntEnd    = "结束搜索";
    ls->activityVerbConnect    = "已连接";
    ls->activityVerbDisconnect = "已断开";
    ls->activityVerbRevoked    = "已切断";
    ls->activityVerbKeyTap     = "按下并松开按键";
    ls->activityVerbLoadSymbols = "加载符号";
    ls->activityVerbUndo       = "撤销写入";
    ls->activityVerbSnapshot   = "创建快照";
    ls->activityVerbRegWrite   = "设置寄存器";
    ls->activityVerbBankSwitch = "切换存储体";
    ls->activityVerbScreenSave = "保存截图";
    ls->activityVerbType       = "输入文本";
    ls->activityVerbResetSoft  = "软件重置";
    ls->activityVerbKeyPress   = "按下按键";
    ls->activityVerbKeyRelease = "松开按键";
    ls->activityVerbSnapshotRestore = "恢复快照";
    ls->activityVerbStepOver   = "单步跳过";
    ls->activityVerbStepOut    = "单步跳出";
    ls->activityVerbRunUntilStop = "运行至停止";
    ls->activityVerbBreakClearAll = "清除所有断点";
    ls->activityVerbScreenText = "读取屏幕文字";
    ls->activityVerbSnapshotDelete = "删除快照";
    ls->activityVerbMemorySave = "保存内存";
    ls->menuToolsDebugger       = "调试工具";               
    ls->menuToolsTrainer        = "作弊工具";                
    ls->menuToolsTraceLogger    = "追踪记录工具";           

    ls->menuFile                = "文件";
    ls->menuRun                 = "运行";
    ls->menuWindow              = "窗口";
    ls->menuOptions             = "选项";
    ls->menuTools                = "工具";
    ls->menuHelp                = "帮助";


    //----------------------
    // Dialog related lines
    //----------------------

    ls->dlgOK                   = "确定";
    ls->dlgOpen                 = "打开";
    ls->dlgCancel               = "取消";
    ls->dlgYes                  = "是";
    ls->dlgNo                   = "否";
    ls->dlgSave                 = "保存";
    ls->dlgSaveAs               = "另存为...";
    ls->dlgRun                  = "运行";
    ls->dlgClose                = "关闭";

    ls->dlgLoadRom              = "blueMSX+ - 请选择卡带映像";
    ls->dlgLoadDsk              = "blueMSX+ - 请选择软盘映像";
    ls->dlgLoadCas              = "blueMSX+ - 请选择磁带映像";
    ls->dlgLoadRomDskCas        = "blueMSX+ - 请选择卡带、软盘或磁带映像";
    ls->dlgLoadRomDesc          = "请选择要读取的卡带映像:";
    ls->dlgLoadDskDesc          = "请选择要读取的软盘映像:";
    ls->dlgLoadCasDesc          = "请选择要读取的磁带映像:";
    ls->dlgLoadRomDskCasDesc    = "请选择要读取的卡带、软盘或磁带映像:";
    ls->dlgLoadState            = "读取 CPU 状态";
    ls->dlgLoadVideoCapture     = "读取截取视频";      
    ls->dlgSaveState            = "保存 CPU 状态";
    ls->dlgSaveCassette          = "blueMSX+ - 保存磁带映像";
    ls->dlgSaveVideoClipAs      = "另存剪裁视频为...";     
    ls->dlgSaveCaptureAudio     = "音频录制另存为";
    ls->dlgSaveCaptureVideo     = "视频录制另存为";
    ls->dlgSaveCaptureReplay    = "回放另存为";
    ls->dlgSaveCaptureScreenshot = "屏幕截图另存为";
    ls->dlgAmountCompleted      = "总计完成:";          
    ls->dlgInsertRom1           = "请在插槽 1 插入 ROM 卡带";
    ls->dlgInsertRom2           = "请在插槽 2 插入 ROM 卡带";
    ls->dlgInsertDiskA          = "请在驱动器 A 插入软盘映像";
    ls->dlgInsertDiskB          = "请在驱动器 B 插入软盘映像";
    ls->dlgInsertHarddisk       = "请插入硬盘";                   
    ls->dlgInsertCas            = "请插入磁带";
    ls->dlgCreateCas            = "创建新的磁带映像";
    ls->dlgRomType              = "Rom 类型:";
    ls->dlgDiskSize             = "软盘大小:";             

    ls->dlgTapeTitle            = "blueMSX+ - 磁带";
    ls->dlgTapeFrameText        = "磁带位置";
    ls->dlgTapeCurrentPos       = "当前位置";
    ls->dlgTapeTotalTime        = "总时间";
    ls->dlgTapeCustom            = "显示自定义文件";
    ls->dlgTapeSetPosText        = "磁带位置:";
    ls->dlgTabPosition           = "位置";
    ls->dlgTabType               = "类型";
    ls->dlgTabFilename           = "文件名";
    ls->dlgZipReset             = "插入后重置";

    ls->dlgPhysDriveTitle       = "blueMSX+ - 物理驱动器";
    ls->dlgPhysDriveChoose      = "请选择要插入的可移动驱动器:";
    ls->dlgPhysDriveNone        = "未找到可移动驱动器。";
    ls->dlgPhysDriveWarning     = "直接访问物理驱动器需要管理员权限。\n\n"
                                  "驱动器插入 blueMSX+ 期间，Windows 无法访问该驱动器。MSX 端的操作、模拟器的缺陷或写入过程中的异常退出，都可能损坏或清除驱动器上的文件系统和数据。请事先备份重要数据。\n\n"
                                  "弹出之前请勿拔出驱动器。";
    ls->dlgPhysDriveNoWarning   = "不再显示此警告";
    ls->dlgPhysDriveContinue    = "继续";
    ls->dlgPhysDriveInUse       = "该驱动器正被 Windows 或其他程序使用。请关闭正在使用它的文件和窗口，然后重试。";
    ls->dlgPhysDriveFailed      = "无法打开该驱动器。";
    ls->infoRewindNoMedium      = "已插入物理驱动器时，或 MSX 对目录的更改尚未写入时，无法回退模拟。";
    ls->infoRewindNoNetwork     = "正在使用网络时或刚使用网络后，无法回退模拟。";

    ls->dlgAboutTitle           = "blueMSX+ - 关于";

    ls->dlgLangLangText         = "请选择 blueMSX+ 所使用语言";
    ls->dlgLangLangTitle        = "blueMSX+ - 语言";

    ls->dlgAboutAbout           = "关于\r\n====";
    ls->dlgAboutVersion         = "版本:";
    ls->dlgAboutBuildNumber     = "创建:";
    ls->dlgAboutBuildDate       = "日期:";
    ls->dlgAboutCreat           = "制作:	Daniel Vik";
    ls->dlgAboutDevel           = "各位协力的开发者们\r\n========";
    ls->dlgAboutThanks          = "特别鸣谢\r\n============";       // New in 2.7 (retranslate, see english)
    ls->dlgAboutLisence         = "授权\r\n"
                                  "======\r\n\r\n"
                                  "本软件是根据目前状况而发布的，没有任何明确或默许的授权。 "
                                  "在任何情况下，使用本软件所造成的后果需由用户自己承担， "
                                  "作者将不承担任何责任。\r\n\r\n"
                                  "更多详情请登陆: www.bluemsx.com ";

    ls->dlgSavePreview          = "显示预览";
    ls->dlgSaveDate             = "保存时间:";

    ls->dlgRenderVideoCapture   = "blueMSX+ - 正在渲染截取的视频...";  


    //----------------------
    // Properties related lines
    //----------------------

    ls->propTitle               = "blueMSX+ - 属性";
    ls->propEmulation           = "模拟";
    ls->propD3D                 = "Direct3D";
    ls->propVideo               = "视频";
    ls->propSound               = "声音";
    ls->propMidi                = "MIDI";
    ls->propControls            = "控制器";
    ls->propPerformance         = "性能";
    ls->propEffects             = "特效";             // New in 2.9
    ls->propSettings             = "其他";
    ls->propFile                = "文件";
    ls->propDisk                = "Disks";              // New in 2.7
    ls->propPorts               = "端口";
    
    ls->propEmuGeneralGB        = "常规 ";
    ls->propEmuFamilyText       = "MSX 机型:";
    ls->propEmuMemoryGB         = "内存 ";
    ls->propEmuRamSizeText      = "主内存:";
    ls->propEmuVramSizeText     = "显存:";
    ls->propEmuSpeedGB          = "模拟速度 ";
    ls->propEmuSpeedText        = "模拟器内核:";
    ls->propEmuVdpCmdSpeedText  = "VDP命令等待时间:";
    ls->propEmuFrontSwitchGB     = "Panasonic 开关 ";
    ls->propEmuFrontSwitch       = " 前端开关";
    ls->propEmuNoSpriteLimits   = " 禁用精灵数量限制";  // New in 2.9
    ls->propEnableMsxKeyboardQuirk = " 模拟 MSX 键盘特殊行为";  // New in 2.9
    ls->propEmuBoostText        = "设备访问时加速:";
    ls->propEmuFdcTiming        = " 软盘";
    ls->propEmuCasBoost         = " 磁带";
    ls->propEmuHddSdBoost       = " HDD/SD 卡";
    ls->propEmuReversePlay      = " 启用倒放"; // New in 2.8.3
    ls->propEmuPauseSwitch      = " 暂停开关";
    ls->propEmuAudioSwitch       = " MSX-AUDIO 卡开关";
    ls->propVideoFreqText       = "视频频率:";
    ls->propVideoFreqAuto       = "自动";
    ls->propSndOversampleText   = "过采样:";
    ls->propSndYkInGB           = "YK-01/YK-10/YK-20 In ";                
    ls->propSndMidiInGB         = "MIDI 输入 ";
    ls->propSndMidiOutGB        = "MIDI 输出 ";
    ls->propSndMidiChannel      = "MIDI 声道:";                      
    ls->propSndMidiAll          = "全部";                                

    ls->propMonMonGB            = "显示器 ";
    ls->propMonTypeText         = "显示器类型:";
    ls->propMonEmuText          = "显示器模拟:";
    ls->propVideoTypeText       = "视频类型:";
    ls->propMonHorizStretch      = " 水平拉伸";
    ls->propMonVertStretch       = " 垂直拉伸";
    ls->propMonDeInterlace      = " 高画质除网格技术";
    ls->propBlendFrames         = " 混合连续帧";           
    ls->propMonBrightness       = "亮度:";
    ls->propMonContrast         = "对比度:";
    ls->propMonSaturation       = "饱和度:";
    ls->propMonGamma            = "伽玛值:";
    ls->propMonScanlines        = " 扫描线:";
    ls->propMonScanlinesBright  = "亮度补偿:";
    ls->propMonScanlinesBrightAuto = " 自动";
    ls->propMonScanlinesShape   = "预设:";
    ls->propMonScanlinesDepth   = "深度:";
    ls->propMonScanlinesSharpness = "锐度:";
    ls->enumScanShapeGentle     = "柔和";
    ls->enumScanShapeStandard   = "标准";
    ls->enumScanShapeSharp      = "锐利";
    ls->enumScanShapeTrinitron  = "特丽珑";
    ls->enumScanShapeCustom     = "自定义";
    ls->propMonHdrEnable        = "HDR";
    ls->propMonHdrPaperWhite    = "白色亮度:";
    ls->propMonHdrSystemMode    = "系统 HDR 模式:";
    ls->propMonHdrRestartHint   = "请重启 blueMSX 以应用 HDR 模式更改。";
    ls->propMonHdrRecord        = " 以 HDR 录制";
    ls->propMonColorGhosting    = " RF-调制器:";
    ls->propMonEffectsGB        = "特效 ";

    ls->propPerfVideoDrvGB      = "视频驱动 ";
    ls->propPerfVideoDispDrvText= "显示驱动:";
    ls->propPerfFrameSkipText   = "跳帧:";
    ls->propPerfAudioDrvGB      = "音频驱动 ";
    ls->propPerfAudioDrvText    = "声音驱动:";
    ls->propPerfAudioBufSzText  = "声音缓冲:";
    ls->propPerfAudioBufSzActualFmt = "(实际缓冲: %u ms)";
    ls->propPerfEmuGB           = "模拟 ";
    ls->propPerfSyncModeText    = "同步模式:";
    ls->propFullscreenResText   = "全屏幕分辨率:";

    ls->propSndChipEmuGB        = "声音芯片模拟 ";
    ls->propSoundChipsActive    = "活动后端:";
    ls->propSoundChipsHint      = "启用多个后端时,可以在运行时进行 A/B 比较。";
    ls->propSoundChipsYm2413GB  = " MSX-MUSIC 后端 ";
    ls->propSoundChipsY8950GB   = " MSX-AUDIO 后端 ";
    ls->propSndOpllAnalogText   = "模拟滤波:";
    ls->propSndOpllAnalogLpfText = "LPF 截止:";
    ls->enumOpllFilterOff       = "关闭";
    ls->enumOpllFilterBright    = "明亮 (LPF 12 kHz)";
    ls->enumOpllFilterClear     = "清晰 (LPF 8 kHz)";
    ls->enumOpllFilterStandard  = "标准 (LPF 5 kHz)";
    ls->enumOpllFilterSoft      = "柔和 (LPF 3.5 kHz)";
    ls->enumOpllFilterMellow    = "温和 (LPF 2.3 kHz)";
    ls->enumOpllFilterCustom    = "自定义";
    ls->propSndMsxMusic         = " MSX-MUSIC";
    ls->propSndMsxAudio         = " MSX-AUDIO";
    ls->propSndMoonsound         = " MoonSound";
    ls->propSndMt32ToGm         = " 映射 MT-32 乐器为一般 MIDI 设备";

    ls->propPortsLptGB          = "并行端口 ";
    ls->propPortsComGB          = "串行端口 ";
    ls->propPortsLptText        = "端口:";
    ls->propPortsCom1Text       = "端口 1:";
    ls->propPortsNone           = "无";
    ls->propPortsSimplCovox     = "SiMPL/Covox 数模转换器";
    ls->propPortsFile           = "打印到文件";
    ls->propPortsComFile        = "发送到文件";
    ls->propPortsOpenLogFile    = "打开纪录文件";
    ls->propPortsEmulateMsxPrn  = "模拟:";

    ls->propSetFileHistoryGB     = "历史文件 ";
    ls->propSetFileHistorySize   = "历史文件的数量:";
    ls->propSetFileHistoryClear  = "清除历史文件";
    ls->propFileTypes            = " 在\"打开方式\"菜单中注册 .rom/.dsk/.cas/.sta";
    ls->propOpenDefaultApps      = "打开 Windows 默认应用设置";
    ls->propWindowsEnvGB         = "Windows 环境设定 "; 
    ls->propSetScreenSaver       = " blueMSX+ 运行时保持显示 (阻止关屏/睡眠/屏保)";
    ls->propPriorityBoost       = " 使用 Windows 游戏调度器 (MMCSS) 进行仿真";
    ls->propScreenshotPng       = " 使用便携网络图像格式 (.png) 的屏幕截图";  
    ls->propEjectMediaOnExit    = " Eject media when blueMSX+ exits";        // New in 2.8
    ls->propClearHistory         = "确认要清除历史文件？";
    ls->propOpenRomGB           = "打开 Rom 对话框 ";
    ls->propDefaultRomType      = "默认 Rom 类型:";
    ls->propGuessRomType        = "猜测 Rom 类型";

    ls->propSettDefSlotGB       = "拖放 ";
    ls->propSettDefSlots        = "插入 Rom 到:";
    ls->propSettDefSlot         = " 插槽";
    ls->propSettDefDrives       = "插入软盘到:";
    ls->propSettDefDrive        = " 驱动器";

    ls->propThemeGB             = "布景主题 ";
    ls->propTheme               = "布景主题:";
    ls->propThemeNone           = "无 (仅显示窗口)";
    ls->propMenuBar             = "菜单栏:";
    ls->propMenuBarAlways       = "始终显示";
    ls->propMenuBarHover        = "鼠标指针位于顶部边缘时显示";
    ls->propMenuBarHidden       = "隐藏";
    ls->sysMenuShowMenuBar      = "显示菜单栏";

    ls->propCdromGB             = "CD-ROM ";         // New in 2.7
    ls->propCdromMethod         = "Access Method:";  // New in 2.7
    ls->propCdromMethodNone     = "None";            // New in 2.7
    ls->propCdromMethodIoctl    = "IOCTL";           // New in 2.7
    ls->propCdromMethodAspi     = "ASPI";            // New in 2.7
    ls->propCdromDrive          = "Drive:";          // New in 2.7

    ls->propD3DParametersGB         = "参数 ";                // New in 2.9
    ls->propD3DAspectRatioText      = "宽高比";               // New in 2.9
    ls->propD3DScalingFilterText     = "缩放滤镜";
    ls->propD3DExtendBorderColorText    = " 扩展边框颜色";   // New in 2.9

    ls->propD3DCroppingGB               = "裁剪 ";              // New in 2.9
    ls->propD3DCroppingTypeText         = "裁剪类型:";         // New in 2.9
    ls->propD3DCroppingLeftText         = "左:";                  // New in 2.9
    ls->propD3DCroppingRightText        = "右:";                 // New in 2.9
    ls->propD3DCroppingTopText          = "上:";                   // New in 2.9
    ls->propD3DCroppingBottomText       = "下:";                // New in 2.9


    //----------------------
    // Dropdown related lines
    //----------------------

    ls->enumVideoMonColor       = "彩色";
    ls->enumVideoMonGrey        = "黑白";
    ls->enumVideoMonGreen       = "绿色";
    ls->enumVideoMonAmber       = "黄色";

    ls->enumVideoTypePAL        = "PAL";
    ls->enumVideoTypeNTSC       = "NTSC";

    ls->enumVideoEmuNone        = "无";
    ls->enumVideoEmuYc          = "Y/C 分离回路 (锐利)";
    ls->enumVideoEmuMonitor     = "显示器";
    ls->enumVideoEmuYcBlur      = "降噪 Y/C 分离回路 (锐利)";
    ls->enumVideoEmuComp        = "复合 (模糊)";
    ls->enumVideoEmuCompBlur    = "降噪复合 (模糊)";
    ls->enumVideoEmuScale2x     = "2 倍柔化";
    ls->enumVideoEmuHq2x        = "Hq2x";


    ls->enumVideoDrvDirectDrawHW = "DirectDraw HW 加速"; 
    ls->enumVideoDrvDirectDraw  = "DirectDraw";
    ls->enumVideoDrvGDI         = "GDI";
    ls->enumVideoDrvD3D         = "Direct3D";

    ls->enumVideoFrameskip0     = "无";
    ls->enumVideoFrameskip1     = "1个帧";
    ls->enumVideoFrameskip2     = "2个帧";
    ls->enumVideoFrameskip3     = "3个帧";
    ls->enumVideoFrameskip4     = "4个帧";
    ls->enumVideoFrameskip5     = "5个帧";

    ls->enumD3DARAuto           = "自动";           // New in 2.9
    ls->enumD3DARStretch        = "拉伸";        // New in 2.9
    ls->enumD3DARPAL            = "PAL";            // New in 2.9
    ls->enumD3DARNTSC           = "NTSC";           // New in 2.9
    ls->enumD3DAR11             = "1:1";            // New in 2.9
    ls->enumD3DScaleNearest          = "最近邻";
    ls->enumD3DScaleBilinear         = "双线性";
    ls->enumD3DScaleSharp            = "锐利双线性";
    ls->enumD3DScalePrescaled     = "双线性(2x预缩放)";

    ls->enumD3DCropNone         = "无";           // New in 2.9
    ls->enumD3DCropMSX1         = "MSX1";           // New in 2.9
    ls->enumD3DCropMSX1Plus8    = "MSX1+8";         // New in 2.9
    ls->enumD3DCropMSX2         = "MSX2";           // New in 2.9
    ls->enumD3DCropMSX2Plus8    = "MSX2+8";         // New in 2.9
    ls->enumD3DCropCustom       = "自定义";         // New in 2.9

    ls->enumSoundDrvNone        = "无声";
    ls->enumSoundDrvWMM         = "WMM 驱动";
    ls->enumSoundDrvDirectX     = "DirectX 驱动";
    ls->enumSoundDrvWasapi      = "WASAPI 驱动";

    ls->enumEmuSync1ms          = "同步于 MSX 的刷新";
    ls->enumEmuSyncAuto         = "自动 (快速)";
    ls->enumEmuSyncNone         = "无";
    ls->enumEmuSyncVblank       = "同步于 PC 的垂直空白";
    ls->enumEmuAsyncVblank      = "异步于 PC 的垂直空白";             

    ls->enumControlsJoyNone     = "无";
    ls->enumControlsJoyMouse    = "鼠标";
    ls->enumControlsJoyTetris2Dongle = "俄罗斯方块 2 界面模组";
    ls->enumControlsJoyTMagicKeyDongle = "MagicKey 界面模组";             
    ls->enumControlsJoy2Button = "2键操纵杆";                   
    ls->enumControlsJoyGunstick  = "光枪操纵杆";                         
    ls->enumControlsJoyAsciiLaser="ASCII Plus-X 终结者镭射";      
    ls->enumControlsArkanoidPad  ="Arkanoid Pad";                   // New in 2.7.1
    ls->enumControlsJoyColeco = "ColecoVision 操纵杆";                

    ls->enumDiskMsx35Dbl9Sect    = "MSX 3.5\" 吋 双面, 9 个扇区";     
    ls->enumDiskMsx35Dbl8Sect    = "MSX 3.5\" 吋 双面, 8 个扇区";     
    ls->enumDiskMsx35Sgl9Sect    = "MSX 3.5\" 吋 单面, 9 个扇区";     
    ls->enumDiskMsx35Sgl8Sect    = "MSX 3.5\" 吋 单面, 8 个扇区";     
    ls->enumDiskSvi525Dbl        = "SVI-328 5.25\" 吋 双面";           
    ls->enumDiskSvi525Sgl        = "SVI-328 5.25\" 吋 单面";           
    ls->enumDiskSf3Sgl           = "Sega SF-7000 3\" 吋 单面";     
    ls->enumDiskSize             = "磁盘大小";
    ls->enumDiskFormat           = "格式:";
    ls->enumDiskFormatUnformatted= "未格式化";


    //----------------------
    // Configuration related lines
    //----------------------

    ls->confTitle                = "blueMSX+ - 机型资料编辑工具";
    ls->confConfigText           = "设置";
    ls->confSlotLayout           = "插槽配线";
    ls->confMemory               = "内存";
    ls->confChipEmulation        = "芯片模拟";
    ls->confChipExtras          = "附加";

    ls->confOpenRom             = "打开 ROM 映像";
    ls->confSaveTitle            = "blueMSX+ - 保存设置";
    ls->confSaveText             = "要覆盖原有的机型资料吗:";
    ls->confSaveAsTitle         = "配置另存为...";
    ls->confSaveAsMachineName    = "机型类型:";
    ls->confDiscardTitle         = "blueMSX+ - 设置";
    ls->confExitSaveTitle        = "blueMSX+ - 退出编辑工具";
    ls->confExitSaveText         = "要放弃对当前文件的修改吗？";

    ls->confSlotLayoutGB         = "插槽配线 ";
    ls->confSlotExtSlotGB        = "扩展插槽 ";
    ls->confBoardGB             = "主版 ";
    ls->confBoardText           = "主版类型:";
    ls->confSlotPrimary          = "主要";
    ls->confSlotExpanded         = "扩展 （四个子插槽）";

    ls->confSlotCart             = "卡带";
    ls->confSlot                = "插槽";
    ls->confSubslot             = "子插槽";

    ls->confMemAdd               = "添加...";
    ls->confMemEdit              = "编辑...";
    ls->confMemRemove            = "删除";
    ls->confMemSlot              = "插槽";
    ls->confMemAddresss          = "地址";
    ls->confMemType              = "类型";
    ls->confMemRomImage          = "Rom 映像";
    
    ls->confChipVideoGB          = "视频 ";
    ls->confChipVideoChip        = "显示芯片:";
    ls->confChipVideoRam         = "显示内存:";
    ls->confChipSoundGB          = "声音 ";
    ls->confChipPsgStereoText    = " PSG 立体声";

    ls->confCmosGB                = "CMOS ";
    ls->confCmosEnable            = " 启用 CMOS";
    ls->confCmosBattery           = " 启用内置电池";

    ls->confCpuFreqGB            = "CPU 频率 ";
    ls->confZ80FreqText          = "Z80 频率:";
    ls->confR800FreqText         = "R800 频率:";
    ls->confFdcGB                = "软盘控制器 ";
    ls->confCFdcNumDrivesText    = "驱动器数量:";

    ls->confEditMemTitle         = "blueMSX+ - 编辑 Mapper";
    ls->confEditMemGB            = "Mapper 详细 ";
    ls->confEditMemType          = "类型:";
    ls->confEditMemFile          = "文件:";
    ls->confEditMemAddress       = "地址";
    ls->confEditMemSize          = "大小";
    ls->confEditMemSlot          = "插槽";


    //----------------------
    // Shortcut lines
    //----------------------

    ls->shortcutKey             = "热键";
    ls->shortcutDescription     = "快捷键";

    ls->shortcutSaveConfig      = "blueMSX+ - 保存设置";
    ls->shortcutOverwriteConfig = "要覆盖原有的快捷键设置吗:";
    ls->shortcutCreateConfig    = "要保存新的快捷键设置吗:";
    ls->shortcutExitConfig      = "blueMSX+ - 退出快捷键编辑工具";
    ls->shortcutDiscardConfig   = "要放弃对当前文件的修改吗？";
    ls->shortcutSaveConfigAs    = "blueMSX+ - 快捷键另存为...";
    ls->shortcutConfigName      = "设置名称:";
    ls->shortcutNewProfile      = "< 新建档案 >";
    ls->shortcutConfigTitle     = "blueMSX+ - 快捷键方案编辑工具";
    ls->shortcutAssign          = "分配";
    ls->shortcutPressText       = "请输入快捷键:";
    ls->shortcutHotkeyHint      = "(最多 3 个按键)";
    ls->keyboardMappedHint      = "(最多 3 个按键)";
    ls->shortcutTooltipAlsoBound = "同时绑定到: ";
    ls->keyboardKeyFormat       = "%s 键";
    ls->keyconfigResetTab       = "将此页的按键分配重置为默认";
    ls->shortcutScheme          = "映射方案:";
    ls->shortcutCartInsert1     = "插入卡带 1";
    ls->shortcutCartRemove1     = "移除卡带 1";
    ls->shortcutCartInsert2     = "插入卡带 2";
    ls->shortcutCartRemove2     = "移除卡带 2";
    ls->shortcutSpecialMenu1    = "为卡带 1 显示特别 Rom 菜单";
    ls->shortcutSpecialMenu2    = "为卡带 2 显示特别 Rom 菜单";
    ls->shortcutCartAutoReset   = "卡带插入后重置模拟器";
    ls->shortcutDiskInsertA     = "插入软盘 A";
    ls->shortcutDiskDirInsertA  = "插入目录作为软盘A";
    ls->shortcutDiskRemoveA     = "弹出软盘 A";
    ls->shortcutDiskChangeA     = "快速切换软盘 A";
    ls->shortcutDiskAutoResetA  = "软盘 A 插入后重置模拟器";
    ls->shortcutDiskInsertB     = "插入软盘 B";
    ls->shortcutDiskDirInsertB  = "插入目录作为软盘B";
    ls->shortcutDiskRemoveB     = "弹出软盘 B";
    ls->shortcutCasInsert       = "插入磁带";
    ls->shortcutCasEject        = "弹出磁带";
    ls->shortcutCasAutorewind   = "锁定磁带自动倒带";
    ls->shortcutCasReadOnly     = "锁定磁带只读";
    ls->shortcutCasSetPosition  = "设定磁带位置";
    ls->shortcutCasRewind       = "倒带";
    ls->shortcutCasSave         = "保存磁带映像";
    ls->shortcutPrnFormFeed     = "打印机换页";
    ls->shortcutCpuStateLoad    = "读取 CPU 状态";
    ls->shortcutCpuStateSave    = "保存 CPU 状态";
    ls->shortcutCpuStateQload   = "快速读取 CPU 状态";
    ls->shortcutCpuStateQsave   = "快速保存 CPU 状态";
    ls->shortcutAudioCapture    = "开始/停止录音";
    ls->shortcutScreenshotOrig  = "屏幕截图 （原始）";
    ls->shortcutScreenshotSmall = "屏幕截图 （标准，未过滤）";
    ls->shortcutScreenshotLarge = "屏幕截图 （两倍，未过滤）";
    ls->shortcutQuit            = "退出 blueMSX+";
    ls->shortcutRunPause        = "运行/暂停模拟";
    ls->shortcutStop            = "停止模拟";
    ls->shortcutResetHard       = "硬件重置";
    ls->shortcutResetSoft       = "软件重置";
    ls->shortcutResetClean      = "常规重置";
    ls->shortcutSize1x          = "设置 1x 窗口大小";
    ls->shortcutSize2x          = "设置 2x 窗口大小";
    ls->shortcutSize3x          = "设置 3x 窗口大小";
    ls->shortcutSize4x          = "设置 4x 窗口大小";
    ls->shortcutSize5x          = "设置 5x 窗口大小";
    ls->shortcutSize6x          = "设置 6x 窗口大小";
    ls->shortcutSize7x          = "设置 7x 窗口大小";
    ls->shortcutSize8x          = "设置 8x 窗口大小";
    ls->shortcutSizeFullscreen  = "设为全屏幕";
    ls->shortcutYm2413BackendCycle = "切换 MSX-MUSIC 音频后端";
    ls->shortcutY8950BackendCycle  = "切换 MSX-AUDIO 音频后端";
    ls->shortcutSizeMinimized   = "最小化窗口";
    ls->shortcutToggleFullscren = "切换全屏幕";
    ls->shortcutMenuBarToggle   = "显示/隐藏菜单栏";
    ls->shortcutVolumeIncrease  = "增大音量";
    ls->shortcutVolumeDecrease  = "减小音量";
    ls->shortcutVolumeMute      = "静音";
    ls->shortcutVolumeStereo    = "切换单声道/立体声";
    ls->shortcutSwitchMsxAudio  = "切换 MSX-AUDIO 卡开关";
    ls->shortcutSwitchFront     = "切换 Panasonic 前端开关";
    ls->shortcutSwitchPause     = "切换暂停开关";
    ls->shortcutToggleMouseLock = "连接/断开 PC 鼠标与 MSX";
    ls->shortcutEmuSpeedMax     = "最高速模拟";
    ls->shortcutEmuPlayReverse  = "回退模拟";                     // New in 2.8.3
    ls->shortcutEmuFrameAdvance = "前进一帧";
    ls->shortcutEmuAdvanceToChange = "前进到下一次画面更新";
    ls->shortcutEmuBackFrame    = "后退一帧";
    ls->shortcutEmuBackToChange = "后退到上一次画面更新";
    ls->shortcutEmuSpeedToggle  = "锁定最高速模拟";
    ls->shortcutEmuSpeedNormal  = "正常模拟速度";
    ls->shortcutEmuSpeedInc     = "加快模拟速度";
    ls->shortcutEmuSpeedDec     = "降低模拟速度";
    ls->shortcutThemeSwitch     = "切换布景主题";
    ls->shortcutShowEmuProp     = "显示模拟属性";
    ls->shortcutShowVideoProp   = "显示视频属性";
    ls->shortcutShowAudioProp   = "显示音频属性";
    ls->shortcutShowCtrlProp    = "显示控制属性";
    ls->shortcutShowEffectsProp = "显示特效属性";     // New in 2.9
    ls->shortcutShowSettProp    = "显示其他属性";
    ls->shortcutShowPorts       = "显示端口设定";
    ls->shortcutShowLanguage    = "显示语言对话框";
    ls->shortcutShowMachines    = "显示机型资料编辑工具";
    ls->shortcutShowShortcuts   = "显示快捷键编辑工具";
    ls->shortcutShowKeyboard    = "显示键盘编辑工具";
    ls->shortcutShowDebugger    = "显示调试工具";
    ls->shortcutShowTrainer     = "显示修改工具";
    ls->shortcutShowMixer       = "显示混音器";
    ls->shortcutShowHelp        = "显示帮助对话框";
    ls->shortcutShowAbout       = "显示关于对话框";
    ls->shortcutShowFiles       = "显示文件设定";
    ls->shortcutToggleSpriteEnable = "显示/隐藏活动块";
    ls->shortcutToggleFdcTiming = "切换软盘访问加速";
    ls->shortcutToggleHddSdBoost = "切换硬盘/SD访问加速";
    ls->shortcutToggleNoSpriteLimits = "切换精灵数量限制";                 // New in 2.9
    ls->shortcutEnableMsxKeyboardQuirk = "模拟 MSX 键盘特殊行为";              // New in 2.9
    ls->shortcutToggleCpuTrace  = "启用/禁用 CPU 追踪";
    ls->shortcutVideoLoad       = "回放：从文件载入";        
    ls->shortcutVideoPlay       = "回放：播放最后录制";   
    ls->shortcutVideoRecord     = "回放：录制";      
    ls->shortcutVideoStop       = "回放：停止";        
    ls->shortcutVideoRender     = "回放：导出为视频";         


    //----------------------
    // Keyboard config lines
    //----------------------
    
    ls->keyconfigSelectedKey    = "选中键:";
    ls->keyconfigMappedTo       = "映射到:";
    ls->keyconfigMappingScheme  = "映射方案:";

    
    //----------------------
    // Rom type lines
    //----------------------</p>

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

    ls->dbgMemVisible           = "可见内存";
    ls->dbgMemRamNormal         = "普通";
    ls->dbgMemRamMapped         = "映射";
    ls->dbgMemYmf278            = "YMF278 取样内存";
    ls->dbgMemAy8950            = "AY8950 取样内存";
    ls->dbgMemScc               = "内存";

    ls->dbgCallstack            = "调用栈";

    ls->dbgRegs                 = "寄存器";
    ls->dbgRegsCpu              = "CPU 寄存器";
    ls->dbgRegsYmf262           = "YMF262 寄存器";
    ls->dbgRegsYmf278           = "YMF278 寄存器";
    ls->dbgRegsAy8950           = "AY8950 寄存器";
    ls->dbgRegsYm2413           = "YM2413 寄存器";

    ls->dbgDevRamMapper         = "内存映射";
    ls->dbgDevRam               = "内存";
    ls->dbgDevF4Device          = "F4 设备";
    ls->dbgDevKorean80          = "Korean 80";
    ls->dbgDevKorean90          = "Korean 90";
    ls->dbgDevKorean128         = "Korean 128";
    ls->dbgDevFdcMicrosol       = "Microsol FDC";
    ls->dbgDevPrinter           = "打印机";
    ls->dbgDevSviFdc            = "SVI FDC";
    ls->dbgDevSviPrn            = "SVI 打印机";
    ls->dbgDevSvi80Col          = "SVI 80 栏";
    ls->dbgDevRtc               = "RTC";
    ls->dbgDevTrPause           = "TR 暂停";


    //----------------------
    // Debug type lines
    // Note: Can only be translated to european languages
    //----------------------

    ls->aboutScrollThanksTo     = "Special thanks to: ";
    ls->aboutScrollAndYou       = "and YOU !!!!";
};

#endif
