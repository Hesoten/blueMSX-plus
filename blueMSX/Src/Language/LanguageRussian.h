/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Language/LanguageRussian.h,v $
**
** $Revision: 1.9 $
**
** $Date: 2009-04-04 20:57:19 $
**
** More info: http://www.bluemsx.com
**
** Copyright (C) 2003-2008 Daniel Vik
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
#ifndef LANGUAGE_RUSSIAN_H
#define LANGUAGE_RUSSIAN_H

#include "LanguageStrings.h"
 
void langInitRussian(LanguageStrings* ls) 
{
    //----------------------
    // Language lines
    //----------------------

    ls->langCatalan             = "Catalan";
    ls->langChineseSimplified   = "Chinese Simplified";
    ls->langChineseTraditional  = "Chinese Traditional";
    ls->langDutch               = "Dutch";
    ls->langEnglish             = "English";
    ls->langFinnish             = "Finnish";
    ls->langFrench              = "French";
    ls->langGerman              = "German";
    ls->langItalian             = "Italian";
    ls->langJapanese            = "Japanese";
    ls->langKorean              = "Korean";
    ls->langPolish              = "Polish";
    ls->langPortuguese          = "Portuguese";
    ls->langRussian             = "Russian";
    ls->langSpanish             = "Spanish";
    ls->langSwedish             = "Swedish";


    //----------------------
    // Generic lines
    //----------------------

    ls->textDevice              = "Устройство:";
    ls->textFilename            = "Название файла:";
    ls->textFile                = "Файл";
    ls->textNone                = "Нет";
    ls->textUnknown             = "Неизвестно";


    //----------------------
    // Warning and Error lines
    //----------------------

    ls->warningTitle            = "blueMSX+ - Внимание";
    ls->warningDiscardChanges   = "Вы хотите отказаться от изменений?";
    ls->warningOverwriteFile    = "Вы хотите перезаписать файл:";
    ls->warningStateOldFormat   = "Это сохранение состояния в старом формате. Может не возобновиться корректно. Всё равно загрузить?";
    ls->errorTitle              = "blueMSX+ - Ошибка";
    ls->errorEnterFullscreen    = "Не удалось перейти в полноэкранный режим.           \n";
    ls->errorDirectXFailed      = "Не удалось создать DirectX объекты.           \nUsing GDI instead.\nCheck Video properties.";
    ls->errorNoRomInZip         = "Не нашлось .rom файла в zip архиве.";
    ls->errorNoDskInZip         = "Не нашлось .dsk файла в zip архиве.";
    ls->errorCreateDiskImage    = "Не удалось создать файл образа диска.";
    ls->errorCreateTapeImage    = "Не удалось создать файл образа кассеты.";
    ls->errorNoCasInZip         = "Не нашлось .cas файла в zip архиве.";
    ls->errorUnknownFileType    = "Не удаётся открыть файл: неизвестный тип файла.";
    ls->errorCartV9968WithV9990 = "Картридж V9968 нельзя вставить вместе с GFX9000 или Video9000, так как оба берут на себя вывод изображения. Сначала извлеките другой картридж.";
    ls->errorCartTwice          = "Картридж %s нельзя вставить в оба слота одновременно, так как оба использовали бы одни и те же порты ввода-вывода. Сначала извлеките другой картридж.";
    ls->errorCartTwiceEthernet  = "Картридж %s нельзя вставить в оба слота одновременно, так как оба использовали бы один и тот же сетевой интерфейс. Сначала извлеките другой картридж.";
    ls->errorCartTwiceSaveFile  = "Картридж %s нельзя вставить в оба слота одновременно, так как оба использовали бы один и тот же файл сохранения. Сначала извлеките другой картридж.";
    ls->errorCartBuiltIn        = "В этой машине есть встроенный %s, поэтому его нельзя вставить как картридж.";
    ls->errorCartBuiltInRemoved = "В этой машине есть встроенный %s, поэтому картридж извлечён.";
    ls->errorDirDiskTooLarge    = "Файлов, которые не поместились на диск и были пропущены: %d.";
    ls->errorDirDiskOnline      = "Пропущено файлов, доступных только в сети: %d. Чтобы включить их, сделайте их доступными на этом устройстве.";
    ls->errorDirDiskSubdirs     = "Пропущено папок, которые не поддерживает выбранный формат: %d.";
    ls->errorDirDiskUnreadable  = "Не удалось вставить папку, так как её невозможно прочитать:\n%s";
    ls->dlgDirWriteSummary      = "MSX изменил содержимое этой папки:\n%s\n\nНовых файлов: %d\nИзменённых файлов: %d\nУдалённых файлов (перемещены в .blueMSX-trash): %d\nПропущено: %d\n\nЗаписать изменения в папку?";
    ls->dlgDirWriteMass         = "Большинство файлов удалено. Возможно, MSX отформатировал том.";
    ls->dlgDirWriteApply        = "Записать";
    ls->dlgDirWriteDiscard      = "Отбросить";
    ls->dlgDirWriteDiscardSure  = "Действительно отбросить изменения, сделанные MSX? Их нельзя будет восстановить.";
    ls->errorDirWriteInvalid    = "Изменения, сделанные MSX в этой папке, невозможно записать, так как файловая система на диске (FAT и папки) записана не до конца или повреждена:\n%s\n\nЕсли запись MSX на диск, возможно, ещё не завершилась, выберите «Нет», дождитесь её окончания (появления приглашения MSX-DOS или Ok в BASIC) и повторите попытку. Если на MSX диск был отформатирован или заново разбит на разделы, изменения записать невозможно.\n\nОтбросить изменения?";
    ls->errorDirWriteFailed     = "Не удалось записать элементов: %d. Они перечислены в файле log.txt в этой папке:\n%s";
    ls->errorDirWriteHost       = "Изменения, сделанные MSX, не удалось записать в эту папку:\n%s\n\nВозможно, папка доступна только для чтения или диск заполнен.\n\nОтбросить изменения?";
    ls->infoDirWriteState       = "MSX работает из сохранённого состояния. Изменения в этой папке не будут записываться, пока MSX не будет выключен и включён снова.";
    ls->infoDirMemory           = "Память для хранения изменений в папке превысила %d МБ.";
    ls->errorNoHelp             = "Не удалось открыть руководство blueMSX+.";
    ls->errorStartEmu           = "Не удалось начать эмуляцию.";
    ls->errorStartEmuNoMachine           = "Не выбрана MSX-машина для эмуляции. Выберите её в разделе Опции -> Эмуляция -> Машина MSX.";
    ls->errorStartEmuMachinesDirMissing  = "Папка Machines не найдена.";
    ls->errorStartEmuUseOwnMachinesDir   = "Использовать с этого момента следующую папку Machines?";
    ls->errorStartEmuMachineNotFound     = "Выбранная конфигурация машины '%s' не найдена.";
    ls->errorStartEmuConfigInvalid       = "Не удалось прочитать config.ini конфигурации машины '%s'. Возможно, файл повреждён или относится к несовместимой версии.";
    ls->errorMissingFiles       = "Не удалось загрузить следующие файлы:";
    ls->errorSharedRomsFailed   = "Не удалось загрузить из Shared Roms:";
    ls->errorFileUnusable       = " (несоответствие содержимого)";
    ls->errorFlashInvalid       = "Сохранение %s повреждено и не может быть загружено.";
    ls->errorFlashSramSize      = "Сохранение %s имеет неверный размер и не может быть загружено.";
    ls->errorFlashUnreadable    = "Не удалось открыть сохранение %s. Возможно, его использует другая программа.";
    ls->errorFlashNotKept       = "Запуск возможен, но сохранения не будут записаны.";
    ls->errorFlashFixFile       = "Чтобы исправить это, удалите или переместите указанный ниже файл и запустите заново.";
    ls->errorFlashFixInUse      = "Чтобы исправить это, закройте программу, использующую указанный ниже файл, и запустите заново.";
    ls->errorFlashUnwritable    = "Не удалось записать сохранение %s.";
    ls->errorFlashFixWritable   = "Чтобы исправить это, убедитесь, что в указанный ниже файл можно записывать, и запустите заново.";
    ls->errorPortableReadonly   = "Портативное устройство только для чтения";
    ls->errorMidiOpenFailed     = "Не удалось открыть MIDI-устройство '%s'. Возможно, оно используется другим приложением.";
    ls->infoTitle               = "Информация blueMSX+";
    ls->infoGameReaderNoDll     = "Для работы с MSX Game Reader нужен MSXGr.dll.\nОригинальная библиотека ASCII не работает в современном Windows, поэтому установите MSXGr-WinUSB (автор Sebbeug) или воспользуйтесь MSX Game Reader - Web Dumper (автор Kunihiko Ohnaka).";
    ls->infoGameReaderNoDevice  = "Для картриджного слота %d не найден MSX Game Reader. Проверьте, правильно ли он подключен.";
    ls->dlgGameReaderGetDll     = "Открыть загрузку MSXGr-WinUSB";
    ls->dlgGameReaderWebDumper  = "Открыть Web Dumper";
    ls->infoColorDepth          = "blueMSX+ лучше всего работает при глубине цвета 16 или 32 бита.";
    ls->errorKeyboardThemeMissing = "Не удалось найти тему редактора клавиатуры.";
    ls->errorMixerThemeMissing    = "Не удалось найти тему микшера.";
    ls->errorRecorderTitle      = "blueMSX+ - Запись";
    ls->errorRecorderSaveReplay = "Не удалось сохранить файл повтора:\n  %s\n\nПроверьте, что папка назначения существует и доступна для записи.";
    ls->errorRecorderReplayMissing = "Файл повтора не найден:\n  %s\n\nСначала запишите повтор или используйте Загрузить, чтобы выбрать существующий файл .cap.";
    ls->errorRecorderRequiresDX12   = "Переключить видеодрайвер на Direct3D 12 и начать запись?";
    ls->errorRecorderRequiresDX12Title = "blueMSX+ - Смена видеодрайвера";
    ls->infoRecorderComplete    = "Видеофайл сохранён:\n  %s";
    ls->infoToastSaved          = "Сохранено: %s";
    ls->infoToastAlreadyRecording   = "Запись уже идёт";
    ls->errorRecorderStopped        = "Запись видео остановлена из-за ошибки";
    ls->infoRecorderNothingSaved    = "Ничего не записано, поэтому файл не сохранён.";
    ls->errorRecorderStillSaving    = "Запись видео ещё сохраняется, поэтому не удалось преобразовать повтор в видео.";
    ls->infoToastMouseConnected    = "ПК мышь подключена к MSX";
    ls->infoToastMouseDisconnected = "ПК мышь отключена от MSX";
    ls->propControlsMouseSens      = "Чувствительность:";
    ls->dlgRecorderPickTitle        = "blueMSX+ - Преобразовать повтор в видео";
    ls->dlgRecorderPickSourceCap    = "Файл повтора для обработки (.cap):";
    ls->dlgRecorderPickOutputMp4    = "Выходной видеофайл (.mp4):";
    ls->menuFileRecordVideo         = "Запись видео";
    ls->menuFileStopRecordVideo     = "Остановить запись видео";
    ls->shortcutRecordVideoStart    = "Запись видео: Старт";
    ls->shortcutRecordVideoStartAs  = "Запись видео: Старт как";
    ls->shortcutRecordVideoStop     = "Запись видео: Стоп";
    ls->shortcutRecordVideoToggle   = "Запись видео: Переключить";
    ls->shortcutAudioCaptureAs      = "Запись звука: Старт как";
    ls->shortcutVideoRecordAs       = "Повтор: Запись как";
    ls->shortcutScreenshotAs        = "Скриншот: Сохранить как";

    ls->propCapture                 = "Захват";
    ls->propCaptureAudioGB          = " Запись звука ";
    ls->propCaptureVideoGB          = " Запись видео ";
    ls->propCaptureScreenshotGB     = " Скриншот ";
    ls->propCaptureReplayGB         = " Запись повтора ";
    ls->propCaptureSaveDir          = "Папка:";
    ls->propCaptureFormat           = "Формат:";
    ls->propCaptureCodec            = "Кодек:";
    ls->propCaptureAutoName         = "Авто-имя файла";
    ls->propCapturePromptName       = "Запрашивать имя файла";
    ls->propCaptureShowToast        = "Показывать уведомление по завершении";
    ls->propCaptureSpeed            = "Запись при другой скорости:";
    ls->propCaptureSpeedShown       = "С видимой скоростью";
    ls->propCaptureSpeedNormal      = "С обычной скоростью";


    //----------------------
    // File related lines
    //----------------------

    ls->fileRom                 = "ROM образ";
    ls->fileAll                 = "Все файлы";
    ls->fileCpuState            = "Состояние CPU";
    ls->fileVideoCapture        = "Захват видео"; 
    ls->fileDisk                = "Образ дискеты";
    ls->fileCas                 = "Образ кассеты";
    ls->fileAvi                 = "Видео клип";    


    //----------------------
    // Menu related lines
    //----------------------

    ls->menuNoRecentFiles       = "- нет текущих файлов -";
    ls->menuInsert              = "Вставить";
    ls->menuEject               = "Убрать";

    ls->menuCartGameReader      = "Game Reader";
    ls->menuCartIde             = "IDE";
    ls->menuCartBeerIde         = "Beer";
    ls->menuCartGIde            = "GIDE";
    ls->menuCartSunriseIde      = "Sunrise";  
    ls->menuCartScsi            = "SCSI";                // New in 2.7
    ls->menuCartMegaSCSI        = "MEGA-SCSI";           // New in 2.7
    ls->menuCartWaveSCSI        = "WAVE-SCSI";           // New in 2.7
    ls->menuCartGoudaSCSI       = "Gouda SCSI";          // New in 2.7
    ls->menuJoyrexPsg           = "Joyrex PSG картридж"; // New in 2.9
    ls->menuCartSCC             = "SCC картридж";
    ls->menuCartSCCPlus         = "SCC-I картридж";
    ls->menuCartFMPac           = "FM-PAC картридж";
    ls->menuCartPac             = "PAC Cartridge";
    ls->menuCartHBI55           = "Sony HBI-55 Cartridge";
    ls->menuCartInsertSpecial   = "Вставить другое";
    ls->menuCartMegaRam         = "MegaRAM";
    ls->menuCartExternalRam     = "Внешняя RAM";
    ls->menuCartEseRam          = "Ese-RAM";             // New in 2.7
    ls->menuCartEseSCC          = "Ese-SCC";             // New in 2.7
    ls->menuCartMegaFlashRom    = "MegaFlashROM";      // New in 2.7
    ls->menuCartFlashCart       = "Flash-картриджи";
    ls->menuCartSound           = "Звуковые картриджи";
    ls->menuCartVdp             = "VDP-картриджи";

    ls->menuDiskInsertNew       = "Вставить новый образ дискеты";
    ls->menuDiskInsertPhysical  = "Вставить физический диск";
    ls->menuDiskInsertCdrom     = "Вставить CD-Rom диск";       // New in 2.7
    ls->menuDiskDirInsert       = "Вставить папку";
    ls->menuDiskAutoStart       = "Сбросить после загрузки дискеты";
    ls->menuCartAutoReset       = "Сбросить после загрузки/удаления";

    ls->menuCasInsertNew        = "Вставить новый образ кассеты";
    ls->menuCasRewindAfterInsert= "Промотать после загрузки";
    ls->menuCasSaveMonitor      = "Звук при записи на плёнку";
    ls->menuCasUseReadOnly      = "Испольовать образ кассеты только для чтения";
    ls->lmenuCasSaveAs          = "Сохранить образ кассеты как...";
    ls->menuCasSetPosition      = "Задать позицию";
    ls->menuCasRewind           = "Промотать";

    ls->menuVideoLoad           = "Загрузить...";             
    ls->menuVideoPlay           = "Воспроизвести последнее видео";   
    ls->menuVideoRecord         = "Записать";              
    ls->menuVideoRecording      = "Запись";           
    ls->menuVideoRecAppend      = "Дописать";     
    ls->menuVideoStop           = "Остановить";                
    ls->menuVideoRender         = "Сохранить видео в файл";   

    ls->menuPrnFormfeed         = "Печать страницы";

    ls->menuZoom1x              = "Окно 1x";
    ls->menuZoom2x              = "Окно 2x";
    ls->menuZoom3x              = "Окно 3x";
    ls->menuZoom4x              = "Окно 4x";
    ls->menuZoom5x              = "Окно 5x";
    ls->menuZoom6x              = "Окно 6x";
    ls->menuZoom7x              = "Окно 7x";
    ls->menuZoom8x              = "Окно 8x";
    ls->menuZoomFullscreen      = "На весь экран";
    
    ls->menuPropsEmulation      = "Эмуляция";
    ls->menuPropsVideo          = "Видео";
    ls->menuPropsSound          = "Звук";
    ls->menuPropsMidi           = "MIDI";
    ls->menuPropsControls       = "Управление";
    ls->menuPropsEffects        = "Эффекты";               // New in 2.9
    ls->menuPropsSettings       = "Настройка";
    ls->menuPropsFile           = "Файлы";
    ls->menuPropsDisk           = "Дискеты";               // New in 2.7
    ls->menuPropsLanguage       = "Выбор языка";
    ls->menuPropsPorts          = "Порты";
    ls->menuPropsCapture        = "Захват";
    
    ls->menuVideoSource         = "Вывод видеоданных";
    ls->menuVideoSourceDefault  = "Не обнаружен видеоисточник";
    ls->menuVideoChipAutodetect = "Автоматически обнаруживать видеочип";
    ls->menuVideoInSource       = "Входной видеосигнал";
    ls->menuVideoInBitmap       = "Файл Bitmap";
    
    ls->menuEthInterface        = "Сетевой интерфейс"; 
    ls->menuEthAcceptOthers     = "Принимать подключения с других устройств";

    ls->menuHelpHelp            = "Онлайн-руководство";
    ls->menuHelpAbout           = "О blueMSX+";

    ls->menuFileCart            = "Слот для картриджа";
    ls->menuFileDisk            = "Дисковод";
    ls->menuFileCas             = "Кассета";
    ls->menuFilePrn             = "Принтер";
    ls->menuFileLoadState       = "Загрузить состояние CPU";
    ls->menuFileSaveState       = "Сохранить состояние CPU";
    ls->menuFileQLoadState      = "Быстрая загрузка";
    ls->menuFileQSaveState      = "Быстрое сохранение";
    ls->menuFileCaptureAudio    = "Захват звука";
    ls->menuFileStopAudio       = "Остановить звук";
    ls->menuFileCaptureVideo    = "Захват видео"; 
    ls->menuFileScreenShot      = "Сделать скриншот";
    ls->menuFileExit            = "Выход";

    ls->menuFileHarddisk        = "Жесткий диск / SD-карта";
    ls->menuFileHarddiskNoPesent= "Пока нет контроллера";
    ls->menuFileHarddiskRemoveAll= "Извлечь все жесткие диски";    // New in 2.7

    ls->menuRunRun              = "Пуск";
    ls->menuRunPause            = "Пауза";
    ls->menuRunStop             = "Остановить";
    ls->menuRunSoftReset        = "Программный сброс";
    ls->menuRunHardReset        = "Аппаратный сброс";
    ls->menuRunCleanReset       = "Полная перезагрузка";

    ls->menuToolsMachine        = "Настройка машин";
    ls->menuToolsShortcuts      = "Настройка быстрого вызова";
    ls->menuToolsCtrlEditor     = "Настройка контроллеров / клавиатуры"; 
    ls->menuToolsMixer          = "Эквалайзер";
    ls->menuToolsMixerDetailed  = "Подробный микшер";
    ls->menuToolsAudioViewer    = "Просмотр звука";
    ls->menuToolsVdpViewer      = "Просмотр VDP";
    ls->menuToolsControlDeck    = "Управление эмуляцией";
    ls->menuToolsLoadMemory     = "Загрузить память";
    ls->menuToolsAgentControl   = "Управление агентом";
    ls->menuToolsAgentActivity  = "Действия агента...";
    ls->menuAgentOff            = "Откл.";
    ls->menuAgentReadOnly       = "Только чтение";
    ls->menuAgentFull           = "Полный доступ";
    ls->activityTitle        = "blueMSX+: действия агента";
    ls->activityListening    = "Ожидание подключений на 127.0.0.1:%d     доступ: %s";
    ls->activityNotListening = "Подключения не принимаются. Инструменты → Управление агентом → «Только чтение» или «Полный доступ».";
    ls->activityStillClosing = "Подключения пока не принимаются: запрос, начатый до отключения управления агентом, ещё завершается. Чуть позже снова выберите «Только чтение» или «Полный доступ».";
    ls->activityNoTool       = "Нет подключённых инструментов.";
    ls->activityRevokedTag   = "отключён";
    ls->activityConnected    = "Подключено: %s";
    ls->activityColTime      = "Время";
    ls->activityColClient    = "Клиент";
    ls->activityColOperation = "Операция";
    ls->activityColTarget    = "Объект";
    ls->activityColResult    = "Результат";
    ls->activityFailed       = "ошибка";
    ls->activityFailedWhy    = "ошибка (%s)";
    ls->activityWhyNoMachine = "эмулятор остановлен";
    ls->activityWhyNotPaused = "не на паузе";
    ls->activityWhyBusy      = "эмулятор занят";
    ls->activityWhyBadAddress = "неверный адрес";
    ls->activityWhyOutOfRange = "вне диапазона";
    ls->activityNotKeptSame  = "не сохранилось (по-прежнему %s)";
    ls->activityNotKeptRom   = "не сохранилось: ПЗУ (по-прежнему %s)";
    ls->activityNotKeptChange = "не сохранилось (%s)";
    ls->activityWhyReadOnly  = "доступ только для чтения";
    ls->activityWhyCutOff    = "подключение разорвано";
    ls->activityWasNow       = "было %s, стало %s";
    ls->activityNow          = "стало %s";
    ls->activityWas          = "было %s";
    ls->activityRefused      = "отклонено (%s)";
    ls->activityTimedOut     = "время ожидания истекло";
    ls->activityInstructions = "инструкций: %u";
    ls->activityCandidates   = "кандидатов: %u";
    ls->activityLeft         = "осталось: %u";
    ls->activityDropped      = "Удалено старых строк: %u";
    ls->activityVerbRead       = "чтение";
    ls->activityVerbWrite      = "запись";
    ls->activityVerbRun        = "продолжить";
    ls->activityVerbPause      = "пауза";
    ls->activityVerbStep       = "шаг";
    ls->activityVerbReset      = "аппаратный сброс";
    ls->activityVerbBreakSet   = "установить точку останова";
    ls->activityVerbBreakClear = "снять точку останова";
    ls->activityVerbWatchSet   = "установить наблюдение";
    ls->activityVerbWatchClear = "снять наблюдение";
    ls->activityVerbHuntStart  = "начать поиск";
    ls->activityVerbHuntRefine = "сузить поиск";
    ls->activityVerbHuntList   = "список совпадений";
    ls->activityVerbHuntEnd    = "завершить поиск";
    ls->activityVerbConnect    = "подключение";
    ls->activityVerbDisconnect = "отключение";
    ls->activityVerbRevoked    = "отключён";
    ls->activityVerbKeyTap     = "нажать и отпустить клавишу";
    ls->activityVerbLoadSymbols = "загрузить символы";
    ls->activityVerbUndo       = "отменить запись";
    ls->activityVerbSnapshot   = "сделать снимок";
    ls->activityVerbRegWrite   = "изменить регистр";
    ls->activityVerbBankSwitch = "переключить банк";
    ls->activityVerbScreenSave = "сохранить скриншот";
    ls->activityVerbType       = "ввести текст";
    ls->activityVerbResetSoft  = "программный сброс";
    ls->activityVerbKeyPress   = "нажать клавишу";
    ls->activityVerbKeyRelease = "отпустить клавишу";
    ls->activityVerbSnapshotRestore = "вернуться к снимку";
    ls->activityVerbStepOver   = "шаг с обходом";
    ls->activityVerbStepOut    = "шаг с выходом";
    ls->activityVerbRunUntilStop = "выполнять до остановки";
    ls->activityVerbBreakClearAll = "снять все точки останова";
    ls->activityVerbScreenText = "прочитать текст с экрана";
    ls->activityVerbSnapshotDelete = "удалить снимок";
    ls->activityVerbMemorySave = "сохранить память";
    ls->menuToolsDebugger       = "Дебаггер";               
    ls->menuToolsTrainer        = "Коды";                
    ls->menuToolsTraceLogger    = "Логгер клавиатуры";           

    ls->menuFile                = "Файл";
    ls->menuRun                 = "Эмуляция";
    ls->menuWindow              = "Окно";
    ls->menuOptions             = "Опции";
    ls->menuTools               = "Инструменты";
    ls->menuHelp                = "Помощь";
    

    //----------------------
    // Dialog related lines
    //----------------------

    ls->dlgOK                   = "OK";
    ls->dlgOpen                 = "Открыть";
    ls->dlgCancel               = "Отмена";
    ls->dlgYes                  = "Да";
    ls->dlgNo                   = "Нет";
    ls->dlgSave                 = "Сохранить";
    ls->dlgSaveAs               = "Сохранить как...";
    ls->dlgRun                  = "Пуск";
    ls->dlgClose                = "Закрыть";

    ls->dlgLoadRom              = "blueMSX+ - Выбрать rom образ для загрузки";
    ls->dlgLoadDsk              = "blueMSX+ - Выбрать dsk образ для загрузки";
    ls->dlgLoadCas              = "blueMSX+ - Выбрать cas образ для загрузки";
    ls->dlgLoadRomDskCas        = "blueMSX+ - Выбрать rom, dsk или cas файлы для загрузки";
    ls->dlgLoadRomDesc          = "Выберите rom образ для загрузки:";
    ls->dlgLoadDskDesc          = "Выберите disk образ для загрузки:";
    ls->dlgLoadCasDesc          = "Выберите tape образ для загрузки:";
    ls->dlgLoadRomDskCasDesc    = "Выберите rom, disk или tape образы для загрузки:";
    ls->dlgLoadState            = "Загрузить";
    ls->dlgLoadVideoCapture     = "Загрузить захваченное видео";      
    ls->dlgSaveState            = "Сохранить как...";
    ls->dlgSaveCassette         = "blueMSX+ - Сохранить образ кассеты";
    ls->dlgSaveVideoClipAs      = "Сохранить видеоклип как...";      
    ls->dlgSaveCaptureAudio     = "Сохранить запись звука как";
    ls->dlgSaveCaptureVideo     = "Сохранить запись видео как";
    ls->dlgSaveCaptureReplay    = "Сохранить повтор как";
    ls->dlgSaveCaptureScreenshot = "Сохранить скриншот как";
    ls->dlgAmountCompleted      = "Amount completed:";          
    ls->dlgInsertRom1           = "Вставить ROM картридж в слот 1";
    ls->dlgInsertRom2           = "Вставить ROM картридж в слот 2";
    ls->dlgInsertDiskA          = "Вставить образ дискеты в дисковод A";
    ls->dlgInsertDiskB          = "Вставить образ дискеты в дисковод B";
    ls->dlgInsertHarddisk       = "Вставить жесткий диск";
    ls->dlgInsertCas            = "Вставить кассету";
    ls->dlgCreateCas            = "Создать новый образ кассеты";
    ls->dlgRomType              = "Rom тип:";
    ls->dlgDiskSize             = "Емкость:";             

    ls->dlgTapeTitle            = "blueMSX+ - Позиция кассеты";
    ls->dlgTapeFrameText        = "Позиция кассеты";
    ls->dlgTapeCurrentPos       = "Текущая позиция";
    ls->dlgTapeTotalTime        = "Всего времени";
    ls->dlgTapeSetPosText       = "Позиция кассеты:";
    ls->dlgTapeCustom           = "Показать файлы пользователя";
    ls->dlgTabPosition          = "Позиция";
    ls->dlgTabType              = "Тип";
    ls->dlgTabFilename          = "Название";
    ls->dlgZipReset             = "Сброс после загрузки";

    ls->dlgPhysDriveTitle       = "blueMSX+ - Физический диск";
    ls->dlgPhysDriveChoose      = "Выберите съёмный диск, который нужно вставить:";
    ls->dlgPhysDriveNone        = "Съёмные диски не найдены.";
    ls->dlgPhysDriveWarning     = "Для прямого доступа к физическому диску требуются права администратора.\n\n"
                                  "Пока диск вставлен в blueMSX+, Windows не имеет к нему доступа. Действия со стороны MSX, а также ошибка эмулятора или аварийное завершение во время записи могут повредить или стереть файловую систему и данные на диске. Заранее сделайте резервную копию важных данных.\n\n"
                                  "Не отсоединяйте диск от компьютера, пока не уберёте его в эмуляторе.";
    ls->dlgPhysDriveNoWarning   = "Больше не показывать это предупреждение";
    ls->dlgPhysDriveContinue    = "Продолжить";
    ls->dlgPhysDriveInUse       = "Диск используется Windows или другой программой. Закройте файлы и окна, которые его используют, и повторите попытку.";
    ls->dlgPhysDriveFailed      = "Не удалось открыть диск.";
    ls->infoRewindNoMedium      = "Перемотка назад недоступна, пока вставлен физический диск или пока изменения, сделанные MSX в папке, ещё не записаны в неё.";
    ls->infoRewindNoNetwork     = "Перемотка назад недоступна, пока используется сеть, и сразу после её использования.";

    ls->dlgAboutTitle           = "blueMSX+ - О blueMSX+";

    ls->dlgLangLangText         = "Выберите язык для blueMSX+";
    ls->dlgLangLangTitle        = "blueMSX+ - Язык";

    ls->dlgAboutAbout           = "О blueMSX+\r\n====";
    ls->dlgAboutVersion         = "Версия:";
    ls->dlgAboutBuildNumber     = "Сборка:";
    ls->dlgAboutBuildDate       = "Дата:";
    ls->dlgAboutCreat           = "Создан Daniel Vik";
    ls->dlgAboutDevel           = "Разработчики\r\n========";
    ls->dlgAboutThanks          = "Спонсоры\r\n==========";       // New in 2.7 (retranslate, see english)
    ls->dlgAboutLisence         = "Лицензия\r\n"
                                  "======\r\n\r\n"
                                  "Эта программа распространяется \"как есть\", без всякой гарантии. "
                                  "Автор не несет никакой ответственности за любые убытки, являющиеся "
                                  "результатом действия этой программы.\r\n\r\n"
                                  "Посетите сайт www.bluemsx.com для большей информации.";

    ls->dlgSavePreview          = "Показать превью";
    ls->dlgSaveDate             = "Время:";

    ls->dlgRenderVideoCapture   = "blueMSX+ - Сжатие захваченного видео...";  


    //----------------------
    // Properties related lines
    //----------------------

    ls->propTitle               = "blueMSX+ - Настройки";
    ls->propEmulation           = "Эмуляция";
    ls->propD3D                 = "Direct3D";
    ls->propVideo               = "Видео";
    ls->propSound               = "Звук";
    ls->propMidi                = "MIDI";
    ls->propControls            = "Управление";
    ls->propPerformance         = "Быстродействие";
    ls->propEffects             = "Эффекты";             // New in 2.9
    ls->propSettings            = "Опции";
    ls->propFile                = "Файлы";
    ls->propDisk                = "Диски";              // New in 2.7
    ls->propPorts               = "Порты";
    
    ls->propEmuGeneralGB        = "Основное ";
    ls->propEmuFamilyText       = "Машина MSX:";
    ls->propEmuMemoryGB         = "Память ";
    ls->propEmuRamSizeText      = "Объем RAM:";
    ls->propEmuVramSizeText     = "Объем VRAM:";
    ls->propEmuSpeedGB          = "Скорость эмуляции ";
    ls->propEmuSpeedText        = "Ядро эмулятора:";
    ls->propEmuVdpCmdSpeedText  = "Ожидание VDP:";
    ls->propEmuFrontSwitchGB    = "Переключатели Panasonic ";
    ls->propEmuFrontSwitch      = " Передний выключатель";
    ls->propEmuNoSpriteLimits   = " Отключить ограничение спрайтов";  // New in 2.9
    ls->propEnableMsxKeyboardQuirk = " Эмулировать особенность клавиатуры MSX";  // New in 2.9
    ls->propEmuBoostText        = "Ускорение при доступе к устройствам:";
    ls->propEmuFdcTiming        = " FDD";
    ls->propEmuCasBoost         = " Кассета";
    ls->propEmuHddSdBoost       = " Карта HDD/SD";
    ls->propEmuReversePlay      = " Включить обратное воспроизведение"; // New in 2.8.3
    ls->propEmuPauseSwitch      = " Кнопка паузы";
    ls->propEmuAudioSwitch      = " Переключатель картриджа MSX-AUDIO";
    ls->propVideoFreqText       = "Частота экрана:";
    ls->propVideoFreqAuto       = "Авто";
    ls->propSndOversampleText   = "Супердискретизация:";
    ls->propSndYkInGB           = "YK-01/YK-10/YK-20 In ";
    ls->propSndMidiInGB         = "MIDI вход ";
    ls->propSndMidiOutGB        = "MIDI выход ";
    ls->propSndMidiChannel      = "MIDI канал:";
    ls->propSndMidiAll          = "Все";

    ls->propMonMonGB            = "Монитор ";
    ls->propMonTypeText         = "Тип монитора:";
    ls->propMonEmuText          = "Эмуляция монитора:";
    ls->propVideoTypeText       = "Тип видео:";
    ls->propMonHorizStretch     = " Растянуть гориз.";
    ls->propMonVertStretch      = " Растянуть по вертикали";
    ls->propMonDeInterlace      = " Без чересстрочн.";
    ls->propBlendFrames         = " Смешение кадров";
    ls->propMonBrightness       = "Яркость:";
    ls->propMonContrast         = "Контраст:";
    ls->propMonSaturation       = "Насыщенность:";
    ls->propMonGamma            = "Гамма:";
    ls->propMonScanlines        = " Черезполосица:";
    ls->propMonScanlinesBright  = "Комп. ярк.:";
    ls->propMonScanlinesBrightAuto = " Авто";
    ls->propMonScanlinesShape   = "Пресет:";
    ls->propMonScanlinesDepth   = "Глубина:";
    ls->propMonScanlinesSharpness = "Резкость:";
    ls->enumScanShapeGentle     = "Мягкий";
    ls->enumScanShapeStandard   = "Стандарт";
    ls->enumScanShapeSharp      = "Резкий";
    ls->enumScanShapeTrinitron  = "Trinitron";
    ls->enumScanShapeCustom     = "Польз.";
    ls->propMonHdrEnable        = "HDR";
    ls->propMonHdrPaperWhite    = "Яркость белого:";
    ls->propMonHdrSystemMode    = "Режим HDR системы:";
    ls->propMonHdrRestartHint   = "Перезапустите blueMSX для применения изменений HDR.";
    ls->propMonHdrRecord        = " Запись в HDR";
    ls->propMonColorGhosting    = " RF-модулятор:";
    ls->propMonEffectsGB        = "Эффекты ";

    ls->propPerfVideoDrvGB      = "Видеодрайвер ";
    ls->propPerfVideoDispDrvText= "Драйвер монитора:";
    ls->propPerfFrameSkipText   = "Пропуск кадров:";
    ls->propPerfAudioDrvGB      = "Аудио драйвер ";
    ls->propPerfAudioDrvText    = "Аудио драйвер:";
    ls->propPerfAudioBufSzText  = "Размер буфера аудио:";
    ls->propPerfAudioBufSzActualFmt = "(реальный буфер: %u ms)";
    ls->propPerfEmuGB           = "Эмуляция ";
    ls->propPerfSyncModeText    = "Синхронизация:";
    ls->propFullscreenResText   = "Полноэкранное разрешение:";

    ls->propSndChipEmuGB        = "Эмуляция звукового чипа ";
    ls->propSoundChipsActive    = "Активный бэкенд:";
    ls->propSoundChipsHint      = "Активные бэкенды можно A/B сравнить в реальном времени.";
    ls->propSoundChipsYm2413GB  = " Бэкенд MSX-MUSIC ";
    ls->propSoundChipsY8950GB   = " Бэкенд MSX-AUDIO ";
    ls->propSndOpllAnalogText   = "Аналог. фильтр:";
    ls->propSndOpllAnalogLpfText = "Срез LPF:";
    ls->enumOpllFilterOff       = "Откл.";
    ls->enumOpllFilterBright    = "Яркий (LPF 12 kHz)";
    ls->enumOpllFilterClear     = "Чистый (LPF 8 kHz)";
    ls->enumOpllFilterStandard  = "Стандарт (LPF 5 kHz)";
    ls->enumOpllFilterSoft      = "Мягкий (LPF 3.5 kHz)";
    ls->enumOpllFilterMellow    = "Тёплый (LPF 2.3 kHz)";
    ls->enumOpllFilterCustom    = "Польз.";
    ls->propSndMsxMusic         = " MSX-MUSIC";
    ls->propSndMsxAudio         = " MSX-AUDIO";
    ls->propSndMoonsound        = " MoonSound";
    ls->propSndMt32ToGm         = " Map MT-32 инструменты для основного MIDI";

    ls->propPortsLptGB          = "Параллельный порт ";
    ls->propPortsComGB          = "Последовательные порты ";
    ls->propPortsLptText        = "Порт:";
    ls->propPortsCom1Text       = "Портt 1:";
    ls->propPortsNone           = "Нет";
    ls->propPortsSimplCovox     = "SiMPL / Covox DAC";
    ls->propPortsFile           = "Печатать в файл";
    ls->propPortsComFile        = "Отправить в файл";
    ls->propPortsOpenLogFile    = "Открыть лог-файл";
    ls->propPortsEmulateMsxPrn  = "Эмуляция:";

    ls->propSetFileHistoryGB    = "История файлов ";
    ls->propSetFileHistorySize  = "Количество файлов в истории:";
    ls->propSetFileHistoryClear = "Очистить историю";
    ls->propFileTypes           = " Регистр. .rom/.dsk/.cas/.sta в \"Открыть с помощью\"";
    ls->propOpenDefaultApps     = "Открыть параметры приложений по умолчанию";
    ls->propWindowsEnvGB        = "Настройки Windows "; 
    ls->propSetScreenSaver      = " Не давать дисплею гаснуть, пока работает blueMSX+";
    ls->propPriorityBoost       = " Планировщик игр Windows (MMCSS) для эмуляции";
    ls->propScreenshotPng       = " Использовать тип PNG файлов для скриншотов";
    ls->propEjectMediaOnExit    = " Eject media when blueMSX+ exits";        // New in 2.8
    ls->propClearHistory        = "Вы точно хотите очистить файл истории?";
    ls->propOpenRomGB           = "Диалог открытия Rom файла ";
    ls->propDefaultRomType      = "Тип Rom по умолчанию:";
    ls->propGuessRomType        = "Любой тип Rom";

    ls->propSettDefSlotGB       = "Перетаскивание ";
    ls->propSettDefSlots        = "Вставить Rom в:";
    ls->propSettDefSlot         = " слот";
    ls->propSettDefDrives       = "Вставить дискету в:";
    ls->propSettDefDrive        = " дисковод";

    ls->propThemeGB             = "Тема ";
    ls->propTheme               = "Тема:";
    ls->propThemeNone           = "Нет (только окно)";
    ls->propMenuBar             = "Строка меню:";
    ls->propMenuBarAlways       = "Всегда видна";
    ls->propMenuBarHover        = "Видна, когда указатель у верхнего края";
    ls->propMenuBarHidden       = "Скрыта";
    ls->sysMenuShowMenuBar      = "Показать строку меню";

    ls->propCdromGB             = "CD-ROM ";         // New in 2.7
    ls->propCdromMethod         = "Метод доступа:";  // New in 2.7
    ls->propCdromMethodNone     = "Нет";            // New in 2.7
    ls->propCdromMethodIoctl    = "IOCTL";           // New in 2.7
    ls->propCdromMethodAspi     = "ASPI";            // New in 2.7
    ls->propCdromDrive          = "Привод:";          // New in 2.7

    ls->propD3DParametersGB         = "Параметры ";                // New in 2.9
    ls->propD3DAspectRatioText      = "Соотношение сторон";               // New in 2.9
    ls->propD3DScalingFilterText     = "Фильтр масштаба";
    ls->propD3DExtendBorderColorText    = " Расширить цвет рамки";   // New in 2.9

    ls->propD3DCroppingGB               = "Обрезка ";              // New in 2.9
    ls->propD3DCroppingTypeText         = "Тип обрезки:";         // New in 2.9
    ls->propD3DCroppingLeftText         = "Слева:";                  // New in 2.9
    ls->propD3DCroppingRightText        = "Справа:";                 // New in 2.9
    ls->propD3DCroppingTopText          = "Сверху:";                   // New in 2.9
    ls->propD3DCroppingBottomText       = "Снизу:";                // New in 2.9


    //----------------------
    // Dropdown related lines
    //----------------------

    ls->enumVideoMonColor       = "Цветной";
    ls->enumVideoMonGrey        = "Черно-белый";
    ls->enumVideoMonGreen       = "Зеленый";
    ls->enumVideoMonAmber       = "Монохромный";

    ls->enumVideoTypePAL        = "PAL";
    ls->enumVideoTypeNTSC       = "NTSC";

    ls->enumVideoEmuNone        = "Нет";
    ls->enumVideoEmuYc          = "Y/C cable (sharp)";
    ls->enumVideoEmuMonitor     = "Монитор";
    ls->enumVideoEmuYcBlur      = "Noisy Y/C cable (sharp)";
    ls->enumVideoEmuComp        = "Composite (blurry)";
    ls->enumVideoEmuCompBlur    = "Noisy Composite (blurry)";
    ls->enumVideoEmuScale2x     = "Scale 2x";
    ls->enumVideoEmuHq2x        = "Hq2x";


    ls->enumVideoDrvDirectDrawHW= "DirectDraw аппаратно"; 
    ls->enumVideoDrvDirectDraw  = "DirectDraw";
    ls->enumVideoDrvGDI         = "GDI";
    ls->enumVideoDrvD3D         = "Direct3D";

    ls->enumVideoFrameskip0     = "Нет";
    ls->enumVideoFrameskip1     = "1 кадр";
    ls->enumVideoFrameskip2     = "2 кадра";
    ls->enumVideoFrameskip3     = "3 кадра";
    ls->enumVideoFrameskip4     = "4 кадра";
    ls->enumVideoFrameskip5     = "5 кадров";

    ls->enumD3DARAuto           = "Авто";           // New in 2.9
    ls->enumD3DARStretch        = "Растянуть";        // New in 2.9
    ls->enumD3DARPAL            = "PAL";            // New in 2.9
    ls->enumD3DARNTSC           = "NTSC";           // New in 2.9
    ls->enumD3DAR11             = "1:1";            // New in 2.9
    ls->enumD3DScaleNearest          = "Ближайший";
    ls->enumD3DScaleBilinear         = "Билинейный";
    ls->enumD3DScaleSharp            = "Резкий билинейный";
    ls->enumD3DScalePrescaled     = "Билинейный (2x prescale)";

    ls->enumD3DCropNone         = "Нет";           // New in 2.9
    ls->enumD3DCropMSX1         = "MSX1";           // New in 2.9
    ls->enumD3DCropMSX1Plus8    = "MSX1+8";         // New in 2.9
    ls->enumD3DCropMSX2         = "MSX2";           // New in 2.9
    ls->enumD3DCropMSX2Plus8    = "MSX2+8";         // New in 2.9
    ls->enumD3DCropCustom       = "Пользовательский";         // New in 2.9

    ls->enumSoundDrvNone        = "Нет звука";
    ls->enumSoundDrvWMM         = "Драйвер WMM";
    ls->enumSoundDrvDirectX     = "DirectX драйвер";
    ls->enumSoundDrvWasapi      = "Драйвер WASAPI";

    ls->enumEmuSync1ms          = "Синхрон. с MSX";
    ls->enumEmuSyncAuto         = "Авто (быстр.)";
    ls->enumEmuSyncNone         = "Нет";
    ls->enumEmuSyncVblank       = "Вертикальная синхронизация";
    ls->enumEmuAsyncVblank      = "Асинхронная верт. синхрон.";             

    ls->enumControlsJoyNone     = "Нет";
    ls->enumControlsJoyMouse    = "Мышка";
    ls->enumControlsJoyTetris2Dongle = "Tetris 2 Dongle";
    ls->enumControlsJoyTMagicKeyDongle = "MagicKey Dongle";
    ls->enumControlsJoy2Button = "2-кнопочный джойстик";                   
    ls->enumControlsJoyGunstick  = "Пистолет";                         
    ls->enumControlsJoyAsciiLaser="ASCII Plus-X Terminator Laser";      
    ls->enumControlsArkanoidPad  ="Arkanoid Pad";                   // New in 2.7.1
    ls->enumControlsJoyColeco = "Джойстик от ColecoVision";                

    ls->enumDiskMsx35Dbl9Sect    = "MSX 3.5\" двухсторонний, 9 секторов";     
    ls->enumDiskMsx35Dbl8Sect    = "MSX 3.5\" двухсторонний, 8 секторов";     
    ls->enumDiskMsx35Sgl9Sect    = "MSX 3.5\" односторонний, 9 секторов";     
    ls->enumDiskMsx35Sgl8Sect    = "MSX 3.5\" односторонний, 8 секторов";     
    ls->enumDiskSvi525Dbl        = "SVI-328 5.25\" двухсторонний";           
    ls->enumDiskSvi525Sgl        = "SVI-328 5.25\" односторонний"; 
    ls->enumDiskSf3Sgl           = "Sega SF-7000 3\" односторонний";            
    ls->enumDiskSize             = "Размер диска";
    ls->enumDiskFormat           = "Формат:";
    ls->enumDiskFormatUnformatted= "Не отформатирован";


    //----------------------
    // Configuration related lines
    //----------------------

    ls->confTitle               = "blueMSX+ - Конфигурация машин";
    ls->confConfigText          = "Имя профиля";
    ls->confSlotLayout          = "Расположение слота";
    ls->confMemory              = "Память";
    ls->confChipEmulation       = "Эмуляция чипа";
    ls->confChipExtras          = "Дополнительно";

    ls->confOpenRom             = "Открыть ROM образ";
    ls->confSaveTitle           = "blueMSX+ - Сохранить конфигурацию";
    ls->confSaveText            = "Вы хотите перезаписать конфигурацию:";
    ls->confSaveAsTitle         = "Сохранить конфигурацию как...";
    ls->confSaveAsMachineName   = "Имя машины:";
    ls->confDiscardTitle        = "blueMSX+ - Конфигурация";
    ls->confExitSaveTitle       = "blueMSX+ - Выход из редактора конфигураций";
    ls->confExitSaveText        = "Вы хотите отменить все изменения текущей конфигурации?";

    ls->confSlotLayoutGB        = "Расположение слота ";
    ls->confSlotExtSlotGB       = "Внешние слоты ";
    ls->confBoardGB             = "Плата ";
    ls->confBoardText           = "Тип платы:";
    ls->confSlotPrimary         = "Основной";
    ls->confSlotExpanded        = "Расширенный (4 субслота)";

    ls->confSlotCart            = "Картридж";
    ls->confSlot                = "Слот";
    ls->confSubslot             = "Субслот";

    ls->confMemAdd              = "Добавить...";
    ls->confMemEdit             = "Изменить...";
    ls->confMemRemove           = "Убрать";
    ls->confMemSlot             = "Слот";
    ls->confMemAddresss         = "Адрес";
    ls->confMemType             = "Тип";
    ls->confMemRomImage         = "Rom образ";

    ls->confChipVideoGB          = "Видео ";
    ls->confChipVideoChip        = "Видеочип:";
    ls->confChipVideoRam         = "Видеопамять:";
    ls->confChipSoundGB          = "Звук ";
    ls->confChipPsgStereoText    = " PSG стерео";

    ls->confCmosGB               = "CMOS ";
    ls->confCmosEnable           = " Включить CMOS";
    ls->confCmosBattery          = " Использовать заряженную батарейку";

    ls->confCpuFreqGB            = "Частота CPU ";
    ls->confZ80FreqText          = "Z80 частота:";
    ls->confR800FreqText         = "R800 частота:";
    ls->confFdcGB                = "Контроллер дисковода ";
    ls->confCFdcNumDrivesText    = "Количество дисководов:";

    ls->confEditMemTitle         = "blueMSX+ - Изменение маппера";
    ls->confEditMemGB            = "Подробности маппера ";
    ls->confEditMemType          = "Тип:";
    ls->confEditMemFile          = "Файл:";
    ls->confEditMemAddress       = "Адрес";
    ls->confEditMemSize          = "Размер";
    ls->confEditMemSlot          = "Слот";


    //----------------------
    // Shortcut lines
    //----------------------

    ls->shortcutKey             = "Действие";
    ls->shortcutDescription     = "Кнопки";

    ls->shortcutSaveConfig      = "blueMSX+ - Сохранить конфигурацию";
    ls->shortcutOverwriteConfig = "Вы хотите перезаписать конфигурацию кнопок:";
    ls->shortcutCreateConfig    = "Вы хотите сохранить новую конфигурацию кнопок:";
    ls->shortcutExitConfig      = "blueMSX+ - Выход из редактора кнопок";
    ls->shortcutDiscardConfig   = "Вы хотите отменить все текущие изменени?";
    ls->shortcutSaveConfigAs    = "blueMSX+ - Сохранить конфигурацию как...";
    ls->shortcutConfigName      = "Имя конфига:";
    ls->shortcutNewProfile      = "< Новый профайл >";
    ls->shortcutConfigTitle     = "blueMSX+ - Редактор кнопок";
    ls->shortcutAssign          = "Назначить";
    ls->shortcutPressText       = "Нажмите кнопки:";
    ls->shortcutHotkeyHint      = "(до 3 клавиш)";
    ls->keyboardMappedHint      = "(до 3 клавиш)";
    ls->shortcutTooltipAlsoBound = "Также назначено: ";
    ls->keyboardKeyFormat       = "клавиша %s";
    ls->keyconfigResetTab       = "Сбросить клавиши этой вкладки";
    ls->shortcutScheme          = "Схема:";
    ls->shortcutCartInsert1     = "Вставьте картридж 1";
    ls->shortcutCartRemove1     = "Убрать картридж 1";
    ls->shortcutCartInsert2     = "Вставьте картридж 2";
    ls->shortcutCartRemove2     = "Убрать картридж 2";
    ls->shortcutSpecialMenu1    = "Показать специальное меню картриджа 1";
    ls->shortcutSpecialMenu2    = "Показать специальное меню картриджа 2";
    ls->shortcutCartAutoReset   = "Сбросить эмулятор когда вставится картридж";
    ls->shortcutDiskInsertA     = "Вставить дискету A";
    ls->shortcutDiskDirInsertA  = "Вставить папку как дискету A";
    ls->shortcutDiskRemoveA     = "Убрать дискету A";
    ls->shortcutDiskChangeA     = "Быстро сменить дискету A";
    ls->shortcutDiskAutoResetA  = "Сбросить эмулятор когда вставится дискета A";
    ls->shortcutDiskInsertB     = "Вставить дискету B";
    ls->shortcutDiskDirInsertB  = "Вставить папку как дискету B";
    ls->shortcutDiskRemoveB     = "Убрать дискету B";
    ls->shortcutCasInsert       = "Вставить кассету";
    ls->shortcutCasEject        = "Убрать кассету";
    ls->shortcutCasAutorewind   = "Включить автопромотку кассеты";
    ls->shortcutCasReadOnly     = "Включить только чтение кассеты";
    ls->shortcutCasSetPosition  = "Установить позицию кассеты";
    ls->shortcutCasRewind       = "Перемотать кассету";
    ls->shortcutCasSave         = "Сохранить образ кассеты";
    ls->shortcutPrnFormFeed     = "Распечатать";
    ls->shortcutCpuStateLoad    = "Загрузить состояние CPU";
    ls->shortcutCpuStateSave    = "Сохранить состояние CPU";
    ls->shortcutCpuStateQload   = "Быстро загрузить";
    ls->shortcutCpuStateQsave   = "Быстро сохранить";
    ls->shortcutAudioCapture    = "Старт/стоп захват аудио";
    ls->shortcutScreenshotOrig  = "Снять скриншот";
    ls->shortcutScreenshotSmall = "Небольшой скриншот без фильтра";
    ls->shortcutScreenshotLarge = "Большой скриншот без фильтра";
    ls->shortcutQuit            = "Выйти из blueMSX+";
    ls->shortcutRunPause        = "Пуск/Пауза эмуляции";
    ls->shortcutStop            = "Остановить эмуляцию";
    ls->shortcutResetHard       = "Аппаратный сброс";
    ls->shortcutResetSoft       = "Программный сброс";
    ls->shortcutResetClean      = "Полный сброс";
    ls->shortcutSize1x          = "Установить окно 1x";
    ls->shortcutSize2x          = "Установить окно 2x";
    ls->shortcutSize3x          = "Установить окно 3x";
    ls->shortcutSize4x          = "Установить окно 4x";
    ls->shortcutSize5x          = "Установить окно 5x";
    ls->shortcutSize6x          = "Установить окно 6x";
    ls->shortcutSize7x          = "Установить окно 7x";
    ls->shortcutSize8x          = "Установить окно 8x";
    ls->shortcutSizeFullscreen  = "Установить на полный экран";
    ls->shortcutYm2413BackendCycle = "Переключить бэкенд MSX-MUSIC";
    ls->shortcutY8950BackendCycle  = "Переключить бэкенд MSX-AUDIO";
    ls->shortcutSizeMinimized   = "Свернуть";
    ls->shortcutToggleFullscren = "Во весь экран";
    ls->shortcutMenuBarToggle   = "Показать/спрятать строку меню";
    ls->shortcutVolumeIncrease  = "Увеличить громкость";
    ls->shortcutVolumeDecrease  = "Уменьшить громкость";
    ls->shortcutVolumeMute      = "Убрать звук";
    ls->shortcutVolumeStereo    = "Включить моно/стерео";
    ls->shortcutSwitchMsxAudio  = "Включить MSX-AUDIO";
    ls->shortcutSwitchFront     = "Включить переключатель Panasonic";
    ls->shortcutSwitchPause     = "Включить переключатель паузы";
    ls->shortcutToggleMouseLock = "Подключить/отключить ПК мышь к MSX";
    ls->shortcutEmuSpeedMax     = "Максимальная скорость эмуляции";
    ls->shortcutEmuPlayReverse  = "Перемотать эмуляцию";                     // New in 2.8.3
    ls->shortcutEmuFrameAdvance = "Вперёд на один кадр";
    ls->shortcutEmuAdvanceToChange = "Вперёд до следующего обновления экрана";
    ls->shortcutEmuBackFrame    = "Назад на один кадр";
    ls->shortcutEmuBackToChange = "Назад до предыдущего обновления экрана";
    ls->shortcutEmuSpeedToggle  = "Включить максимальную скорость эмуляции";
    ls->shortcutEmuSpeedNormal  = "Обыная скорость эмуляции";
    ls->shortcutEmuSpeedInc     = "Увеличить скорость эмуляции";
    ls->shortcutEmuSpeedDec     = "Уменьшить скорость эмуляции";
    ls->shortcutThemeSwitch     = "Сменить тему";
    ls->shortcutShowEmuProp     = "Показать настройки эмуляции";
    ls->shortcutShowVideoProp   = "Показать настройки видео";
    ls->shortcutShowAudioProp   = "Показать настройки аудио";
    ls->shortcutShowCtrlProp    = "Показать настройки управления";
    ls->shortcutShowEffectsProp = "Показать свойства эффектов";     // New in 2.9
    ls->shortcutShowSettProp    = "Показать настройки";
    ls->shortcutShowPorts       = "Показать настройки портов";
    ls->shortcutShowLanguage    = "Показать выбор языка";
    ls->shortcutShowMachines    = "Показать редактор машин";
    ls->shortcutShowShortcuts   = "Показать редактор быстрого вызова";
    ls->shortcutShowKeyboard    = "Показать редактор контроллеров / клавиатуры";
    ls->shortcutShowMixer       = "Показать эквалайзер";
    ls->shortcutShowDebugger    = "Показать дебаггер";
    ls->shortcutShowTrainer     = "Показать коды";
    ls->shortcutShowHelp        = "Показать помощь";
    ls->shortcutShowAbout       = "Показать об эмуляторе";    
    ls->shortcutShowFiles       = "Показать настройки файлов";
    ls->shortcutToggleSpriteEnable = "показать/спрятать спрайты";
    ls->shortcutToggleFdcTiming = "Переключить ускорение FDD";
    ls->shortcutToggleHddSdBoost = "Переключить ускорение HDD/SD";
    ls->shortcutToggleNoSpriteLimits = "Переключить ограничение спрайтов";                 // New in 2.9
    ls->shortcutEnableMsxKeyboardQuirk = "Эмулировать особенность клавиатуры MSX";              // New in 2.9
    ls->shortcutToggleCpuTrace  = "Включить/выключить CPU Trace";
    ls->shortcutVideoLoad       = "Повтор: Загрузить из файла";             
    ls->shortcutVideoPlay       = "Повтор: Воспроизвести последнюю запись";   
    ls->shortcutVideoRecord     = "Повтор: Запись";              
    ls->shortcutVideoStop       = "Повтор: Остановить";                
    ls->shortcutVideoRender     = "Повтор: Экспорт в видео";   


    //----------------------
    // Keyboard config lines
    //----------------------    
 
    ls->keyconfigSelectedKey    = "Выберите кнопку:";
    ls->keyconfigMappedTo       = "Mapped To:";
    ls->keyconfigMappingScheme  = "Схема:";

    
    //----------------------
    // Rom type lines
    //----------------------

    ls->romTypeStandard         = "Стандарт";
    ls->romTypeZenima80         = "Zemina 80 in 1";
    ls->romTypeZenima90         = "Zemina 90 in 1";
    ls->romTypeZenima126        = "Zemina 126 in 1";
    ls->romTypeSccMirrored      = "SCC mirrored";
    ls->romTypeSccExtended      = "SCC extended";
    ls->romTypeKonamiGeneric    = "Konami Generic";
    ls->romTypeMirrored         = "Mirrored ROM";
    ls->romTypeNormal           = "Обычный ROM";
    ls->romTypeDiskPatch        = "Обычный + патч дискеты";
    ls->romTypeCasPatch         = "Обычный + патч кассеты";
    ls->romTypeTc8566afFdc      = "TC8566AF контроллер дисковода";
    ls->romTypeTc8566afTrFdc    = "TC8566AF Turbo-R контроллер дисковода";
    ls->romTypeMicrosolFdc      = "Microsol контроллер дисковода";
    ls->romTypeNationalFdc      = "National контроллер дисковода";
    ls->romTypePhilipsFdc       = "Philips контроллер дисковода";
    ls->romTypeSvi707Fdc        = "SVI-707 контроллер дисковода";
    ls->romTypeSvi738Fdc        = "SVI-738 контроллер дисковода";
    ls->romTypeMappedRam        = "Mapped RAM";
    ls->romTypeMirroredRam1k    = "1kB Mirrored RAM";
    ls->romTypeMirroredRam2k    = "2kB Mirrored RAM";
    ls->romTypeNormalRam        = "Обычная RAM";
    ls->romTypeTurborPause      = "Turbo-R Pause";
    ls->romTypeF4deviceNormal   = "F4 Device Normal";
    ls->romTypeF4deviceInvert   = "F4 Device Inverted";
    ls->romTypeTurborTimer      = "Turbo-R Timer";
    ls->romTypeNormal4000       = "Normal 4000h";
    ls->romTypeNormalC000       = "Normal C000h";
    ls->romTypeExtRam           = "Внешняя RAM";
    ls->romTypeExtRam16         = "16kB внешняя RAM";
    ls->romTypeExtRam32         = "32kB внешняя RAM";
    ls->romTypeExtRam48         = "48kB внешняя RAM";
    ls->romTypeExtRam64         = "64kB внешняя RAM";
    ls->romTypeExtRam512        = "512kB внешняя RAM";
    ls->romTypeExtRam1mb        = "1MB внешняя RAM";
    ls->romTypeExtRam2mb        = "2MB внешняя RAM";
    ls->romTypeExtRam4mb        = "4MB внешняя RAM";
    ls->romTypeSvi328Cart       = "SVI-328 картридж";
    ls->romTypeSvi328Fdc        = "SVI-328 контроллер дисковода";
    ls->romTypeSvi328RsIde      = "SVI-328 RS IDE";
    ls->romTypeSvi328Prn        = "SVI-328 Принтер";
    ls->romTypeSvi328Uart       = "SVI-328 последовательный порт";
    ls->romTypeSvi328col80      = "SVI-328 80 Column Card";
    ls->romTypeSvi727col80      = "SVI-727 80 Column Card";
    ls->romTypeColecoCart       = "Картридж Coleco";
    ls->romTypeSg1000Cart       = "Картридж SG-1000";
    ls->romTypeSc3000Cart       = "Картридж SC-3000";
    ls->romTypeMsxPrinter       = "MSX принтер";
    ls->romTypeTurborPcm        = "Turbo-R PCM Chip";
    ls->romTypeNms8280Digitiz   = "Philips NMS-8280 Digitizer";
    ls->romTypeHbiV1Digitiz     = "Sony HBI-V1 Digitizer";
    
    
    //----------------------
    // Debug type lines
    // Note: Only needs translation if debugger is translated
    //----------------------

    ls->dbgMemVisible           = "Видимая память";
    ls->dbgMemRamNormal         = "Обычная";
    ls->dbgMemRamMapped         = "Отображаемая";
    ls->dbgMemYmf278            = "YMF278 Sample RAM";
    ls->dbgMemAy8950            = "AY8950 Sample RAM";
    ls->dbgMemScc               = "Память";

    ls->dbgCallstack            = "Стек вызовов";

    ls->dbgRegs                 = "Регистры";
    ls->dbgRegsCpu              = "CPU регистры";
    ls->dbgRegsYmf262           = "YMF262 регистры";
    ls->dbgRegsYmf278           = "YMF278 регистры";
    ls->dbgRegsAy8950           = "AY8950 регистры";
    ls->dbgRegsYm2413           = "YM2413 регистры";

    ls->dbgDevRamMapper         = "RAM Mapper";
    ls->dbgDevRam               = "RAM";
    ls->dbgDevF4Device          = "F4 Device";
    ls->dbgDevKorean80          = "Korean 80";
    ls->dbgDevKorean90          = "Korean 90";
    ls->dbgDevKorean128         = "Korean 128";
    ls->dbgDevFdcMicrosol       = "Microsol FDC";
    ls->dbgDevPrinter           = "Принтер";
    ls->dbgDevSviFdc            = "SVI FDC";
    ls->dbgDevSviPrn            = "SVI Принтер";
    ls->dbgDevSvi80Col          = "SVI 80 Column";
    ls->dbgDevRtc               = "RTC";
    ls->dbgDevTrPause           = "TR Pause";


    //----------------------
    // Debug type lines
    // Note: Can only be translated to european languages
    //----------------------

    ls->aboutScrollThanksTo     = "Special thanks to: ";
    ls->aboutScrollAndYou       = "and YOU !!!!";
};

#endif
