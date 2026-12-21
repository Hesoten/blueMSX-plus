/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Language/LanguageSpannish.h,v $
**
** $Revision: 1.61 $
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
#ifndef LANGUAGE_SPANISH_H
#define LANGUAGE_SPANISH_H

#include "LanguageStrings.h"

void langInitSpanish(LanguageStrings* ls)
{
    //----------------------
    // Language lines
    //----------------------

    ls->langCatalan             = "Catalan";
    ls->langChineseSimplified   = "Chino simplificado";
    ls->langChineseTraditional  = "Chino tradicional";
    ls->langDutch               = "Holandés";
    ls->langEnglish             = "Inglés";
    ls->langFinnish             = "Finlandés";
    ls->langFrench              = "Francés";
    ls->langGerman              = "Alemán";
    ls->langItalian             = "Italiano";
    ls->langJapanese            = "Japonés";
    ls->langKorean              = "Coreano";
    ls->langPolish              = "Polaco";
    ls->langPortuguese          = "Portugués";
    ls->langRussian             = "Russian";            // v2.8
    ls->langSpanish             = "Español";
    ls->langSwedish             = "Sueco";


    //----------------------
    // Generic lines
    //----------------------

    ls->textDevice              = "Tipo:"; 
    ls->textFilename            = "Nombre:"; 
    ls->textFile                = "Archivo"; 
    ls->textNone                = "Ninguno"; 
    ls->textUnknown             = "Desconocido";                            


    //----------------------
    // Warning and Error lines
    //----------------------

    ls->warningTitle             = "blueMSX+ - Advertencia";
    ls->warningDiscardChanges   = "Quieres descartar cambios de la configuración actual?"; 
    ls->warningOverwriteFile    = "Usted desea sobreescribir este archivo?:"; 
    ls->warningStateOldFormat   = "Estado guardado en formato antiguo. Podría no reanudarse correctamente. ¿Cargar de todos modos?";
    ls->errorTitle              = "blueMSX+ - Error";
    ls->errorEnterFullscreen    = "Error al intentar Modo Pantalla Completa             \n";
    ls->errorDirectXFailed      = "Error al crear objetos DirectX.           \n.\nComprueba configuración de Vídeo.";
    ls->errorNoRomInZip         = "No hay archivo .rom en el archivo zip.";
    ls->errorNoDskInZip         = "No hay archivo .dsk en el archivo zip.";
    ls->errorCreateDiskImage    = "No se pudo crear el archivo de imagen de disco.";
    ls->errorCreateTapeImage    = "No se pudo crear el archivo de imagen de cinta.";
    ls->errorNoCasInZip         = "No hay archivo .cas en el archivo zip.";
    ls->errorUnknownFileType    = "No se puede abrir el archivo: tipo de archivo desconocido.";
    ls->errorCartV9968WithV9990 = "El cartucho V9968 no se puede insertar junto con un GFX9000 o un Video9000, ya que ambos toman el control de la pantalla. Retire primero el otro cartucho.";
    ls->errorCartTwice          = "El cartucho %s no se puede insertar en ambas ranuras a la vez, ya que ambos usarían los mismos puertos de E/S. Retire primero el otro cartucho.";
    ls->errorCartTwiceEthernet  = "El cartucho %s no se puede insertar en ambas ranuras a la vez, ya que ambos usarían la misma interfaz Ethernet. Retire primero el otro cartucho.";
    ls->errorCartTwiceSaveFile  = "El cartucho %s no se puede insertar en ambas ranuras a la vez, ya que ambos usarían el mismo archivo de datos guardados. Retire primero el otro cartucho.";
    ls->errorCartBuiltIn        = "Esta máquina tiene %s integrado; no se puede insertar como cartucho.";
    ls->errorCartBuiltInRemoved = "Esta máquina tiene %s integrado; se ha retirado el cartucho.";
    ls->errorDirDiskTooLarge    = "%d archivo(s) no cabían en el disco y se han omitido.";
    ls->errorDirDiskOnline      = "Se han omitido %d archivo(s) disponibles solo en línea. Haga que estén disponibles en este dispositivo para incluirlos.";
    ls->errorDirDiskSubdirs     = "Se han omitido %d directorio(s) porque el formato elegido no los admite.";
    ls->errorDirDiskUnreadable  = "No se ha podido insertar el directorio porque no se ha podido leer:\n%s";
    ls->dlgDirWriteSummary      = "El MSX ha modificado el contenido de este directorio:\n%s\n\nArchivos nuevos: %d\nArchivos modificados: %d\nArchivos borrados (movidos a .blueMSX-trash): %d\nOmitidos: %d\n\n¿Escribir los cambios en el directorio?";
    ls->dlgDirWriteMass         = "Se ha borrado la mayoría de los archivos. Puede que el MSX haya formateado el volumen.";
    ls->dlgDirWriteApply        = "Escribir";
    ls->dlgDirWriteDiscard      = "Descartar";
    ls->dlgDirWriteDiscardSure  = "¿Descartar de verdad los cambios que ha hecho el MSX? No se podrán recuperar.";
    ls->errorDirWriteInvalid    = "Los cambios que el MSX ha hecho en este directorio no se pueden escribir, porque el sistema de archivos del disco (la FAT y los directorios) está escrito a medias o dañado:\n%s\n\nSi es posible que el MSX todavía estuviera escribiendo en el disco, elija No, espere a que termine (el símbolo de MSX-DOS o el Ok de BASIC) e inténtelo de nuevo. Si el MSX ha formateado o reparticionado el disco, los cambios no se pueden escribir.\n\n¿Descartar los cambios?";
    ls->errorDirWriteFailed     = "%d elemento(s) no se pudieron escribir. El archivo log.txt de este directorio los enumera:\n%s";
    ls->errorDirWriteHost       = "Los cambios hechos por el MSX no se han podido escribir en este directorio:\n%s\n\nPuede que el directorio sea de solo lectura o que el disco esté lleno.\n\n¿Descartar los cambios?";
    ls->infoDirWriteState       = "El MSX funciona a partir de un estado guardado. Los cambios en este directorio no se escribirán hasta que el MSX se haya apagado y vuelto a encender.";
    ls->infoDirMemory           = "La memoria necesaria para guardar los cambios en el directorio ya supera los %d MB.";
    ls->errorNoHelp             = "No se pudo abrir el manual de blueMSX+.";
    ls->errorStartEmu           = "Error al iniciar MSX emulator.";
    ls->errorStartEmuNoMachine           = "No hay ninguna máquina MSX configurada para la emulación. Elija una en Opciones -> Emulación -> Familia MSX.";
    ls->errorStartEmuMachinesDirMissing  = "No se encontró la carpeta Machines.";
    ls->errorStartEmuUseOwnMachinesDir   = "¿Desea usar a partir de ahora la siguiente carpeta Machines?";
    ls->errorStartEmuMachineNotFound     = "No se encontró la configuración de máquina seleccionada '%s'.";
    ls->errorStartEmuConfigInvalid       = "No se pudo leer config.ini de la configuración de máquina '%s'. El archivo puede estar dañado o pertenecer a una versión incompatible.";
    ls->errorMissingFiles       = "No se pudieron cargar los siguientes archivos:";
    ls->errorSharedRomsFailed   = "No se pudo cargar desde Shared Roms:";
    ls->errorFileUnusable       = " (contenido no coincidente)";
    ls->errorFlashInvalid       = "Los datos guardados de %s están dañados y no se han podido cargar.";
    ls->errorFlashSramSize      = "Los datos guardados de %s tienen un tamaño incorrecto y no se han podido cargar.";
    ls->errorFlashUnreadable    = "No se han podido abrir los datos guardados de %s. Puede que otro programa los esté usando.";
    ls->errorFlashNotKept       = "Se puede iniciar igualmente, pero lo que guarde no se conservará.";
    ls->errorFlashFixFile       = "Para solucionarlo, elimine o mueva el archivo siguiente y vuelva a iniciar.";
    ls->errorFlashFixInUse      = "Para solucionarlo, cierre el programa que usa el archivo siguiente y vuelva a iniciar.";
    ls->errorFlashUnwritable    = "No se han podido escribir los datos guardados de %s.";
    ls->errorFlashFixWritable   = "Para solucionarlo, asegúrese de que se puede escribir en el archivo siguiente y vuelva a iniciar.";
    ls->errorPortableReadonly   = "El dispositivo portable es sólo lectura";        
    ls->errorMidiOpenFailed     = "No se pudo abrir el dispositivo MIDI '%s'. Puede estar en uso por otra aplicación.";
    ls->infoTitle               = "Info de blueMSX+";
    ls->infoGameReaderNoDll     = "Se necesita MSXGr.dll para usar MSX Game Reader.\nEl DLL original de ASCII no funciona en Windows actual, así que instale MSXGr-WinUSB (por Sebbeug) o use MSX Game Reader - Web Dumper (por Kunihiko Ohnaka).";
    ls->infoGameReaderNoDevice  = "No se encontró ningún MSX Game Reader para la ranura de cartucho %d. Compruebe que esté bien conectado.";
    ls->dlgGameReaderGetDll     = "Abrir la descarga de MSXGr-WinUSB";
    ls->dlgGameReaderWebDumper  = "Abrir el Web Dumper";
    ls->infoColorDepth          = "blueMSX+ funciona mejor con profundidad de color de 16 o 32 bits.";
    ls->errorKeyboardThemeMissing = "No se pudo encontrar el tema del editor de teclado.";
    ls->errorMixerThemeMissing    = "No se pudo encontrar el tema del mezclador.";
    ls->errorRecorderTitle      = "blueMSX+ - Grabador";
    ls->errorRecorderSaveReplay = "No se pudo guardar el archivo de replay:\n  %s\n\nCompruebe que la carpeta de destino existe y tiene permisos de escritura.";
    ls->errorRecorderReplayMissing = "Archivo de replay no encontrado:\n  %s\n\nGrabe un replay primero o use Cargar para seleccionar un archivo .cap existente.";
    ls->errorRecorderRequiresDX12   = "¿Cambiar el controlador de vídeo a Direct3D 12 e iniciar la grabación?";
    ls->errorRecorderRequiresDX12Title = "blueMSX+ - Cambio de controlador de vídeo";
    ls->infoRecorderComplete    = "Archivo de vídeo guardado:\n  %s";
    ls->infoToastSaved          = "Guardado: %s";
    ls->infoToastAlreadyRecording   = "Ya en grabación";
    ls->errorRecorderStopped        = "Grabación de vídeo detenida por un error";
    ls->infoRecorderNothingSaved    = "No se grabó nada, así que no se guardó ningún archivo.";
    ls->errorRecorderStillSaving    = "La grabación de vídeo aún se está guardando, así que no se pudo renderizar el replay a vídeo.";
    ls->infoToastMouseConnected    = "Ratón PC conectado al MSX";
    ls->infoToastMouseDisconnected = "Ratón PC desconectado del MSX";
    ls->propControlsMouseSens      = "Sensibilidad:";
    ls->dlgRecorderPickTitle        = "blueMSX+ - Renderizar replay a vídeo";
    ls->dlgRecorderPickSourceCap    = "Archivo de replay a renderizar (.cap):";
    ls->dlgRecorderPickOutputMp4    = "Archivo de vídeo de salida (.mp4):";
    ls->menuFileRecordVideo         = "Grabar vídeo";
    ls->menuFileStopRecordVideo     = "Detener grabación de vídeo";
    ls->shortcutRecordVideoStart    = "Grabación de vídeo: Iniciar";
    ls->shortcutRecordVideoStartAs  = "Grabación de vídeo: Iniciar como";
    ls->shortcutRecordVideoStop     = "Grabación de vídeo: Detener";
    ls->shortcutRecordVideoToggle   = "Grabación de vídeo: Alternar";
    ls->shortcutAudioCaptureAs      = "Grabación de audio: Iniciar como";
    ls->shortcutVideoRecordAs       = "Replay: Grabar como";
    ls->shortcutScreenshotAs        = "Captura: Guardar como";

    ls->propCapture                 = "Captura";
    ls->propCaptureAudioGB          = " Grabación de audio ";
    ls->propCaptureVideoGB          = " Grabación de vídeo ";
    ls->propCaptureScreenshotGB     = " Captura ";
    ls->propCaptureReplayGB         = " Grabación de replay ";
    ls->propCaptureSaveDir          = "Carpeta:";
    ls->propCaptureFormat           = "Formato:";
    ls->propCaptureCodec            = "Códec:";
    ls->propCaptureAutoName         = "Nombre de archivo auto.";
    ls->propCapturePromptName       = "Pedir nombre de archivo";
    ls->propCaptureShowToast        = "Mostrar aviso al terminar";
    ls->propCaptureSpeed            = "Con la velocidad cambiada:";
    ls->propCaptureSpeedShown       = "Grabar a la velocidad vista";
    ls->propCaptureSpeedNormal      = "Grabar a velocidad normal";


    //----------------------
    // File related lines
    //----------------------

    ls->fileRom                 = "ROM image"; 
    ls->fileAll                 = "Todos los archivos"; 
    ls->fileCpuState            = "Carga CPU"; 
    ls->fileVideoCapture        = "Captura video"; 
    ls->fileDisk                = "Disk Image"; 
    ls->fileCas                 = "Tape Image"; 
    ls->fileAvi                 = "Video Clip";    


    //----------------------
    // Menu related lines
    //----------------------

    ls->menuNoRecentFiles       = "- No hay archivos recientes -";
    ls->menuInsert              = "Insertar";
    ls->menuEject               = "Sacar";

    ls->menuCartGameReader      = "Game Reader";                        
    ls->menuCartIde             = "IDE";                                
    ls->menuCartBeerIde         = "Beer";                               
    ls->menuCartGIde            = "GIDE";                               
    ls->menuCartSunriseIde      = "Sunrise";                              
    ls->menuCartScsi            = "SCSI";                // New in 2.7
    ls->menuCartMegaSCSI        = "MEGA-SCSI";           // New in 2.7
    ls->menuCartWaveSCSI        = "WAVE-SCSI";           // New in 2.7
    ls->menuCartGoudaSCSI       = "Gouda SCSI";          // New in 2.7
    ls->menuJoyrexPsg           = "Cartucho Joyrex PSG"; // New in 2.9
    ls->menuCartSCCPlus         = "Cartucho SCC-I";
    ls->menuCartSCC             = "Cartucho SCC";
    ls->menuCartFMPac           = "Cartucho FM-PAC";
    ls->menuCartPac             = "Cartucho PAC";
    ls->menuCartHBI55           = "Cartucho Sony HBI-55"; 
    ls->menuCartInsertSpecial   = "Insertar Especial";                     
    ls->menuCartMegaRam         = "MegaRAM";                            
    ls->menuCartExternalRam     = "RAM externo"; 
    ls->menuCartEseRam          = "Ese-RAM";             // New in 2.7
    ls->menuCartEseSCC          = "Ese-SCC";             // New in 2.7
    ls->menuCartMegaFlashRom    = "MegaFlashROM";      // New in 2.7
    ls->menuCartFlashCart       = "Cartuchos Flash";
    ls->menuCartSound           = "Cartuchos de sonido";
    ls->menuCartVdp             = "Cartuchos VDP";

    ls->menuDiskInsertNew       = "Insertar nueva imagen de Disco";              
    ls->menuDiskInsertPhysical  = "Insertar unidad física";
    ls->menuDiskInsertCdrom     = "Insertar CD-Rom";       // New in 2.7
    ls->menuDiskDirInsert       = "Insertar directorio"; 
    ls->menuDiskAutoStart       = "Reinicio Tras Insertar";
    ls->menuCartAutoReset       = "Reinicio Tras Insertar/Sacar";

    ls->menuCasInsertNew         = "Insertar nueva imagen de Cinta";
    ls->menuCasRewindAfterInsert = "Rebobinar tras Insertar";
    ls->menuCasSaveMonitor       = "Escuchar al guardar";
    ls->menuCasUseReadOnly       = "Usar Imagen de Cassette Sólo Lectura";
    ls->lmenuCasSaveAs           = "Salvar Imagen de Cassette Como...";
    ls->menuCasSetPosition      = "Posicionar";
    ls->menuCasRewind           = "Rebobinar";

    ls->menuVideoLoad           = "Cargar...";             
    ls->menuVideoPlay           = "Ver la más reciente captura";   
    ls->menuVideoRecord         = "Grabar";              
    ls->menuVideoRecording      = "Grabar en curso";           
    ls->menuVideoRecAppend      = "Grabar (añadir)";     
    ls->menuVideoStop           = "Parada";                
    ls->menuVideoRender         = "Crear video clip";   

    ls->menuPrnFormfeed         = "Página siguiente"; 

    ls->menuZoom1x              = "Ventana 1x";
    ls->menuZoom2x              = "Ventana 2x";
    ls->menuZoom3x              = "Ventana 3x";
    ls->menuZoom4x              = "Ventana 4x";
    ls->menuZoom5x              = "Ventana 5x";
    ls->menuZoom6x              = "Ventana 6x";
    ls->menuZoom7x              = "Ventana 7x";
    ls->menuZoom8x              = "Ventana 8x";
    ls->menuZoomFullscreen      = "Pantalla Completa";

    ls->menuPropsEmulation      = "Emulación";
    ls->menuPropsVideo          = "Vídeo";
    ls->menuPropsSound          = "Sonido";
    ls->menuPropsMidi           = "MIDI";
    ls->menuPropsControls       = "Controles";
    ls->menuPropsEffects        = "Efectos";               // New in 2.9
    ls->menuPropsSettings        = "Configuraciones";
    ls->menuPropsFile           = "Archivo";
    ls->menuPropsDisk           = "Discos";               // New in 2.7
    ls->menuPropsLanguage       = "Idioma";
    ls->menuPropsPorts          = "Puertos"; 
    ls->menuPropsCapture        = "Captura";

    ls->menuVideoSource         = "Salida Vídeo";                   
    ls->menuVideoSourceDefault  = "Salida Vídeo no conectada";      
    ls->menuVideoChipAutodetect = "Detección automática";     
    ls->menuVideoInSource       = "Entrada vídeo";                    
    ls->menuVideoInBitmap       = "Archivo Bitmap";                        
    
    ls->menuEthInterface        = "Interfaz De Ethernet"; 
    ls->menuEthAcceptOthers     = "Aceptar conexiones de otros dispositivos";

    ls->menuHelpHelp            = "Manual en línea";
    ls->menuHelpAbout           = "Acerca De blueMSX+";

    ls->menuFileCart            = "Cartucho Slot";
    ls->menuFileDisk            = "Unidad Disco";
    ls->menuFileCas             = "Cassette";
    ls->menuFilePrn             = "Impresora"; 
    ls->menuFileLoadState       = "Estado Carga CPU";
    ls->menuFileSaveState       = "Grabar Estado CPU";
    ls->menuFileQLoadState      = "Carga rápida Estado";
    ls->menuFileQSaveState      = "Grabación Rápida Estado";
    ls->menuFileCaptureAudio    = "Captura Audio";
    ls->menuFileStopAudio       = "Detener audio";
    ls->menuFileCaptureVideo    = "Captura Video"; 
    ls->menuFileScreenShot      = "Grabar Pantalla";
    ls->menuFileExit            = "Salir";

    ls->menuFileHarddisk        = "Disco duro / Tarjeta SD";                          
    ls->menuFileHarddiskNoPesent= "No hay controladores";             
    ls->menuFileHarddiskRemoveAll= "Sacar todos los discos duros";    // New in 2.7

    ls->menuRunRun              = "Ejecutar";
    ls->menuRunPause            = "Pausar";
    ls->menuRunStop             = "Parada";
    ls->menuRunSoftReset        = "Reinicio Software";
    ls->menuRunHardReset        = "Reinicio Hardware";
    ls->menuRunCleanReset       = "Reinicio Completo";

    ls->menuToolsMachine        = "Editor de Máquina";
    ls->menuToolsShortcuts      = "Editor de Atajos";
    ls->menuToolsCtrlEditor     = "Editor de controladores/teclado";  
    ls->menuToolsMixer          = "Mezclador de Audio"; 
    ls->menuToolsMixerDetailed  = "Mezclador detallado";
    ls->menuToolsAudioViewer    = "Visor de audio";
    ls->menuToolsVdpViewer      = "Visor VDP";
    ls->menuToolsControlDeck    = "Controles de emulación";
    ls->menuToolsLoadMemory     = "Carga de Memoria";
    ls->menuToolsAgentControl   = "Control por Agente";
    ls->menuToolsAgentActivity  = "Actividad de Agentes...";
    ls->menuAgentOff            = "Desactivado";
    ls->menuAgentReadOnly       = "Sólo Lectura";
    ls->menuAgentFull           = "Completo";
    ls->activityTitle        = "blueMSX+ - Actividad de agentes";
    ls->activityListening    = "Escuchando en 127.0.0.1:%d     acceso: %s";
    ls->activityNotListening = "No está escuchando. Herramientas, Control por Agente, Sólo Lectura o Completo.";
    ls->activityStillClosing = "Aún no está escuchando: una petición anterior a desactivar el Control por Agente todavía no ha terminado. Elija de nuevo Sólo Lectura o Completo en un momento.";
    ls->activityNoTool       = "No hay ninguna herramienta conectada.";
    ls->activityRevokedTag   = "cortado";
    ls->activityConnected    = "Conectado: %s";
    ls->activityColTime      = "Hora";
    ls->activityColClient    = "Cliente";
    ls->activityColOperation = "Operación";
    ls->activityColTarget    = "Objetivo";
    ls->activityColResult    = "Resultado";
    ls->activityFailed       = "falló";
    ls->activityFailedWhy    = "falló (%s)";
    ls->activityWhyNoMachine = "emulador detenido";
    ls->activityWhyNotPaused = "no está en pausa";
    ls->activityWhyBusy      = "emulador ocupado";
    ls->activityWhyBadAddress = "dirección no válida";
    ls->activityWhyOutOfRange = "fuera de rango";
    ls->activityNotKeptSame  = "no se mantuvo (sigue %s)";
    ls->activityNotKeptRom   = "no se mantuvo: ROM (sigue %s)";
    ls->activityNotKeptChange = "no se mantuvo (%s)";
    ls->activityWhyReadOnly  = "acceso de sólo lectura";
    ls->activityWhyCutOff    = "conexión cortada";
    ls->activityWasNow       = "antes %s ahora %s";
    ls->activityNow          = "ahora %s";
    ls->activityWas          = "antes %s";
    ls->activityRefused      = "rechazado (%s)";
    ls->activityTimedOut     = "tiempo de espera agotado";
    ls->activityInstructions = "%u instrucciones";
    ls->activityCandidates   = "%u candidatos";
    ls->activityLeft         = "quedan %u";
    ls->activityDropped      = "Filas antiguas descartadas: %u";
    ls->activityVerbRead       = "leer";
    ls->activityVerbWrite      = "escribir";
    ls->activityVerbRun        = "reanudar";
    ls->activityVerbPause      = "pausar";
    ls->activityVerbStep       = "paso a paso";
    ls->activityVerbReset      = "reinicio hardware";
    ls->activityVerbBreakSet   = "poner breakpoint";
    ls->activityVerbBreakClear = "quitar breakpoint";
    ls->activityVerbWatchSet   = "poner watch";
    ls->activityVerbWatchClear = "quitar watch";
    ls->activityVerbHuntStart  = "iniciar búsqueda";
    ls->activityVerbHuntRefine = "refinar búsqueda";
    ls->activityVerbHuntList   = "listar coincidencias";
    ls->activityVerbHuntEnd    = "terminar búsqueda";
    ls->activityVerbConnect    = "conectado";
    ls->activityVerbDisconnect = "desconectado";
    ls->activityVerbRevoked    = "cortado";
    ls->activityVerbKeyTap     = "pulsar y soltar tecla";
    ls->activityVerbLoadSymbols = "cargar símbolos";
    ls->activityVerbUndo       = "deshacer escritura";
    ls->activityVerbSnapshot   = "tomar instantánea";
    ls->activityVerbRegWrite   = "cambiar registro";
    ls->activityVerbBankSwitch = "cambiar banco";
    ls->activityVerbScreenSave = "guardar captura";
    ls->activityVerbType       = "escribir texto";
    ls->activityVerbResetSoft  = "reinicio software";
    ls->activityVerbKeyPress   = "pulsar tecla";
    ls->activityVerbKeyRelease = "soltar tecla";
    ls->activityVerbSnapshotRestore = "restaurar instantánea";
    ls->activityVerbStepOver   = "paso por encima";
    ls->activityVerbStepOut    = "paso para salir";
    ls->activityVerbRunUntilStop = "ejecutar hasta parar";
    ls->activityVerbBreakClearAll = "quitar todos los breakpoints";
    ls->activityVerbScreenText = "leer texto de pantalla";
    ls->activityVerbSnapshotDelete = "eliminar instantánea";
    ls->activityVerbMemorySave = "guardar memoria";
    ls->menuToolsDebugger       = "Debugger";               
    ls->menuToolsTrainer        = "Trainer";                
    ls->menuToolsTraceLogger    = "Trace Logger";           

    ls->menuFile                = "Archivo";
    ls->menuRun                 = "Emulación";
    ls->menuWindow              = "Ventana";
    ls->menuOptions             = "Opciones";
    ls->menuTools                = "Herramientas";
    ls->menuHelp                = "Ayuda";


    //----------------------
    // Dialog related lines
    //----------------------

    ls->dlgOK                   = "OK";
    ls->dlgOpen                 = "Open";
    ls->dlgCancel               = "Cancelar";
    ls->dlgYes                  = "Sí";
    ls->dlgNo                   = "No";
    ls->dlgSave                 = "Guardar";
    ls->dlgSaveAs               = "Guardar Como...";
    ls->dlgRun                  = "Ejecutar";
    ls->dlgClose                = "Cerrar";

    ls->dlgLoadRom              = "blueMSX+ - Seleccionar imagen Rom a cargar";
    ls->dlgLoadDsk              = "blueMSX+ - Seleccionar imagen Dsk a cargar";
    ls->dlgLoadCas              = "blueMSX+ - Seleccionar imagen Cas a cargar";
    ls->dlgLoadRomDskCas        = "blueMSX+ - Seleccionar un archivo Rom, Dsk, or Cas a cargar";
    ls->dlgLoadRomDesc          = "Seleccionar imagen Rom a cargar:";
    ls->dlgLoadDskDesc          = "Seleccionar imagen de disco a cargar:";
    ls->dlgLoadCasDesc          = "Seleccionar imagen de cinta a cargar:";
    ls->dlgLoadRomDskCasDesc    = "Seleccionar imagen Rom, Disco, o Cinta a cargar:";
    ls->dlgLoadState            = "Cargar Estado CPU";
    ls->dlgLoadVideoCapture     = "Cargar captura video";      
    ls->dlgSaveState            = "Salvar Estado CPU";
    ls->dlgSaveCassette          = "blueMSX+ - Salvar Imagen de Cinta";
    ls->dlgSaveVideoClipAs      = "Guardar video clip como...";      
    ls->dlgSaveCaptureAudio     = "Guardar grabación de audio como";
    ls->dlgSaveCaptureVideo     = "Guardar grabación de vídeo como";
    ls->dlgSaveCaptureReplay    = "Guardar replay como";
    ls->dlgSaveCaptureScreenshot = "Guardar captura como";
    ls->dlgAmountCompleted      = "Guardar en curso:";          
    ls->dlgInsertRom1           = "Insertar Cartucho ROM en slot 1";
    ls->dlgInsertRom2           = "Insertar Cartucho ROM en slot 2";
    ls->dlgInsertDiskA          = "Insertar imagen de Disco en Unidad A";
    ls->dlgInsertDiskB          = "Insertar imagen de Disco en Unidad B";
    ls->dlgInsertHarddisk       = "Insertar disco duro";                   
    ls->dlgInsertCas            = "Insertar Cinta de cassette";
    ls->dlgCreateCas            = "Crear nueva imagen de Cinta";
    ls->dlgRomType              = "Tipo rom:"; 
    ls->dlgDiskSize             = "Tamaño del disco:";             

    ls->dlgTapeTitle            = "blueMSX+ - Posición de la Cinta";
    ls->dlgTapeFrameText        = "Posición de la Cinta";
    ls->dlgTapeCurrentPos       = "Posición Actual";
    ls->dlgTapeTotalTime        = "Tiempo Total";
    ls->dlgTapeSetPosText        = "Posición de la Cinta:";
    ls->dlgTapeCustom            = "Mostrar Archivos Personalizados";
    ls->dlgTabPosition           = "Posición";
    ls->dlgTabType               = "Tipo";
    ls->dlgTabFilename           = "Nombre Archivo";
    ls->dlgZipReset             = "Reiniciar Tras Insertar";

    ls->dlgPhysDriveTitle       = "blueMSX+ - Unidad física";
    ls->dlgPhysDriveChoose      = "Elija la unidad extraíble que desea insertar:";
    ls->dlgPhysDriveNone        = "No se ha encontrado ninguna unidad extraíble.";
    ls->dlgPhysDriveWarning     = "Se necesitan derechos de administrador para acceder directamente a una unidad física.\n\n"
                                  "Windows no puede acceder a la unidad mientras está insertada en blueMSX+. Las operaciones realizadas desde el MSX, así como un error del emulador o un cierre inesperado durante la escritura, pueden dañar o borrar el sistema de archivos y los datos de la unidad. Haga antes una copia de seguridad de los datos importantes.\n\n"
                                  "No desconecte la unidad del equipo antes de sacarla del emulador.";
    ls->dlgPhysDriveNoWarning   = "No volver a mostrar esta advertencia";
    ls->dlgPhysDriveContinue    = "Continuar";
    ls->dlgPhysDriveInUse       = "Windows u otro programa está usando la unidad. Cierre los archivos y las ventanas que la usan e inténtelo de nuevo.";
    ls->dlgPhysDriveFailed      = "No se pudo abrir la unidad.";
    ls->infoRewindNoMedium      = "El rebobinado no está disponible mientras hay insertada una unidad física o mientras los cambios que el MSX ha hecho en un directorio aún no se han escrito en él.";
    ls->infoRewindNoNetwork     = "El rebobinado no está disponible mientras se usa la red o justo después de usarla.";

    ls->dlgAboutTitle           = "blueMSX+ - Acerca de";

    ls->dlgLangLangText         = "Seleccionar Idioma";
    ls->dlgLangLangTitle        = "blueMSX+ - Idioma";

    ls->dlgAboutAbout           = "Acerca de\r\n====";
    ls->dlgAboutVersion         = "Versión:";
    ls->dlgAboutBuildNumber     = "Compilación:";
    ls->dlgAboutBuildDate       = "Fecha:";
    ls->dlgAboutCreat           = "Desarrollado por Daniel Vik";
    ls->dlgAboutDevel           = "PROGRAMADORES\r\n========";
    ls->dlgAboutThanks          = "CONTRIBUIDORES\r\n============";       // New in 2.7 (retranslate, see english)
    ls->dlgAboutLisence         = "LICENCIA\r\n"
                                  "======\r\n\r\n"
                                  "Este software se proporciona tal y como es, sin ninguna garantía."
                                  "En ningún caso el/los autores serán responsablesny de posibles daños "
                                  "producidos por el uso de este software.\r\n\r\n"
                                  "Para más detalles, visita la web www.bluemsx.com.";

    ls->dlgSavePreview          = "Imaginar"; 
    ls->dlgSaveDate             = "Fecha:"; 

    ls->dlgRenderVideoCapture   = "blueMSX+ - Crear video clip...";  


    //----------------------
    // Properties related lines
    //----------------------

    ls->propTitle               = "blueMSX+ - Propiedades";
    ls->propEmulation           = "Emulación";
    ls->propD3D                 = "Direct3D";
    ls->propVideo               = "Video";
    ls->propSound               = "Sonido";
    ls->propMidi                = "MIDI";
    ls->propControls            = "Controles";
    ls->propPerformance         = "Rendimiento";
    ls->propEffects             = "Efectos";             // New in 2.9
    ls->propSettings             = "Configuraciones";
    ls->propFile                = "Archivo"; 
    ls->propDisk                = "Discos";              // New in 2.7
    ls->propPorts               = "Puertos";

    ls->propEmuGeneralGB        = "General ";
    ls->propEmuFamilyText       = "Familia MSX:";
    ls->propEmuMemoryGB         = "Memoria ";
    ls->propEmuRamSizeText      = "Tamaño RAM:";
    ls->propEmuVramSizeText     = "Tamaño VRAM:";
    ls->propEmuSpeedGB          = "Velocidad de la Emulación ";
    ls->propEmuSpeedText        = "Núcleo del emulador:";
    ls->propEmuVdpCmdSpeedText  = "Espera comando VDP:";
    ls->propEmuFrontSwitchGB     = "Botones Panasonic "; 
    ls->propEmuFrontSwitch       = " Botón Frontal"; 
    ls->propEmuNoSpriteLimits   = " Desactivar limitación de sprites";  // New in 2.9
    ls->propEnableMsxKeyboardQuirk = " Emular peculiaridad del teclado MSX";  // New in 2.9
    ls->propEmuBoostText        = "Acelerar acceso a dispositivos:";
    ls->propEmuFdcTiming        = " FDD";
    ls->propEmuCasBoost         = " Cinta";
    ls->propEmuHddSdBoost       = " Tarjeta HDD/SD";
    ls->propEmuReversePlay      = " Activar reproducción inversa"; // New in 2.8.3
    ls->propEmuPauseSwitch      = " Botón Pause"; 
    ls->propEmuAudioSwitch       = " Botón cartucho MSX-AUDIO"; 
    ls->propVideoFreqText       = "Frecuencia video:"; 
    ls->propVideoFreqAuto       = "Auto"; 
    ls->propSndOversampleText   = "Oversample:"; 
    ls->propSndYkInGB           = "YK-01/YK-10/YK-20 In ";                
    ls->propSndMidiInGB         = "MIDI In "; 
    ls->propSndMidiOutGB        = "MIDI Out "; 
    ls->propSndMidiChannel      = "Canal MIDI:";                      
    ls->propSndMidiAll          = "Todos";                                

    ls->propMonMonGB            = "Monitor ";
    ls->propMonTypeText         = "Tipo de Monitor:";
    ls->propMonEmuText          = "Emulación del Monitor:";
    ls->propVideoTypeText       = "Tipo de Video:";
    ls->propMonHorizStretch      = " Estiramiento Horizontal";
    ls->propMonVertStretch       = " Estiramiento Vertical";
    ls->propMonDeInterlace      = " De-entrelace";
    ls->propBlendFrames         = " Mezclar frames sucesivas";
    ls->propMonBrightness       = "Brillo:";
    ls->propMonContrast         = "Contraste:";
    ls->propMonSaturation       = "Saturación:";
    ls->propMonGamma            = "Gamma:";
    ls->propMonScanlines        = " Scanlines:";
    ls->propMonScanlinesBright  = "Comp. brillo:";
    ls->propMonScanlinesBrightAuto = " Auto";
    ls->propMonScanlinesShape   = "Predef.:";
    ls->propMonScanlinesDepth   = "Profundidad:";
    ls->propMonScanlinesSharpness = "Nitidez:";
    ls->enumScanShapeGentle     = "Suave";
    ls->enumScanShapeStandard   = "Estándar";
    ls->enumScanShapeSharp      = "Nítido";
    ls->enumScanShapeTrinitron  = "Trinitron";
    ls->enumScanShapeCustom     = "Person.";
    ls->propMonHdrEnable        = "HDR";
    ls->propMonHdrPaperWhite    = "Brillo del blanco:";
    ls->propMonHdrSystemMode    = "Modo HDR sistema:";
    ls->propMonHdrRestartHint   = "Reinicia blueMSX para aplicar el cambio del modo HDR.";
    ls->propMonHdrRecord        = " Grabar en HDR";
    ls->propMonColorGhosting    = " Modulador RF:"; 
    ls->propMonEffectsGB        = "Efectos  "; 

    ls->propPerfVideoDrvGB      = "Controlador de Video ";
    ls->propPerfVideoDispDrvText= "Controlador de Pantalla:";
    ls->propPerfFrameSkipText   = "Omisión de Frames:";
    ls->propPerfAudioDrvGB      = "Controlador de Audio ";
    ls->propPerfAudioDrvText    = "Controlador de Sonido:";
    ls->propPerfAudioBufSzText  = "Tamaño del Buffer de sonido:";
    ls->propPerfAudioBufSzActualFmt = "(buffer real: %u ms)";
    ls->propPerfEmuGB           = "Emulación ";
    ls->propPerfSyncModeText    = "Modo SYNC:";
    ls->propFullscreenResText   = "Resolución pantalla completa:"; 

    ls->propSndChipEmuGB        = "Emulación Chip de Sonido ";
    ls->propSoundChipsActive    = "Backend activo:";
    ls->propSoundChipsHint      = "Varios backends activos permiten comparación A/B en tiempo real.";
    ls->propSoundChipsYm2413GB  = " Backend MSX-MUSIC ";
    ls->propSoundChipsY8950GB   = " Backend MSX-AUDIO ";
    ls->propSndOpllAnalogText   = "Filtro analógico:";
    ls->propSndOpllAnalogLpfText = "Corte LPF:";
    ls->enumOpllFilterOff       = "Sin filtro";
    ls->enumOpllFilterBright    = "Brillante (LPF 12 kHz)";
    ls->enumOpllFilterClear     = "Claro (LPF 8 kHz)";
    ls->enumOpllFilterStandard  = "Estándar (LPF 5 kHz)";
    ls->enumOpllFilterSoft      = "Suave (LPF 3.5 kHz)";
    ls->enumOpllFilterMellow    = "Aterciopelado (LPF 2.3 kHz)";
    ls->enumOpllFilterCustom    = "Person.";
    ls->propSndMsxMusic         = " MSX-MUSIC";
    ls->propSndMsxAudio         = " MSX-AUDIO";
    ls->propSndMoonsound         = " MoonSound";
    ls->propSndMt32ToGm         = " Mapa instrumentos MT-32 a General MIDI"; 

    ls->propPortsLptGB          = "Puerto paralelo "; 
    ls->propPortsComGB          = "Puertos seriales "; 
    ls->propPortsLptText        = "Puerto:"; 
    ls->propPortsCom1Text       = "Puerto 1:"; 
    ls->propPortsNone           = "Ninguno";
    ls->propPortsSimplCovox     = "SiMPL / Covox DAC"; 
    ls->propPortsFile           = "Imprimir en archivo"; 
    ls->propPortsComFile        = "Enviar hacia archivo";
    ls->propPortsOpenLogFile    = "Abrir un archivo de datos"; 
    ls->propPortsEmulateMsxPrn  = "Emulación:"; 

    ls->propSetFileHistoryGB     = "Histórico de Archivos ";
    ls->propSetFileHistorySize   = "Número de items en Histórico de Archivos:";
    ls->propSetFileHistoryClear  = "Borrar Hostórico";
    ls->propFileTypes            = " Registrar .rom/.dsk/.cas/.sta en el menú \"Abrir con\"";
    ls->propOpenDefaultApps      = "Abrir config. de apps predet. de Windows";
    ls->propWindowsEnvGB         = "Ambiente Windows ";
    ls->propSetScreenSaver       = " Impedir apagado/suspensión/salvapantallas al emular";
    ls->propPriorityBoost       = " Usar planificador MMCSS de Windows para la emulación";
    ls->propScreenshotPng       = " Utilizar el formato PNG para las capturas de pantalla";  
    ls->propEjectMediaOnExit    = " Eject media when blueMSX+ exits";        // New in 2.8
    ls->propClearHistory         = "¿Desean realmente borrar hostórico?";
    ls->propOpenRomGB           = "Abrir archivo rom "; 
    ls->propDefaultRomType      = "Tipo por defecto:"; 
    ls->propGuessRomType        = "Conjeturar tipo"; 

    ls->propSettDefSlotGB       = "Deslizar e depositar "; 
    ls->propSettDefSlots        = "Insertar cartucho en:"; 
    ls->propSettDefSlot         = " Slot"; 
    ls->propSettDefDrives       = "Insertar disco en:"; 
    ls->propSettDefDrive        = " Unidad"; 

    ls->propThemeGB             = "Tema ";
    ls->propTheme               = "Tema";
    ls->propThemeNone           = "Ninguno (solo ventana)";
    ls->propMenuBar             = "Barra de menús";
    ls->propMenuBarAlways       = "Siempre visible";
    ls->propMenuBarHover        = "Visible si el puntero está arriba";
    ls->propMenuBarHidden       = "Oculta";
    ls->sysMenuShowMenuBar      = "Mostrar la barra de menús";

    ls->propCdromGB             = "CD-ROM ";         // New in 2.7
    ls->propCdromMethod         = "Método de acceso:";  // New in 2.7
    ls->propCdromMethodNone     = "Ninguno";            // New in 2.7
    ls->propCdromMethodIoctl    = "IOCTL";           // New in 2.7
    ls->propCdromMethodAspi     = "ASPI";            // New in 2.7
    ls->propCdromDrive          = "Unidad:";          // New in 2.7

    ls->propD3DParametersGB         = "Parámetros ";                // New in 2.9
    ls->propD3DAspectRatioText      = "Relación de aspecto";               // New in 2.9
    ls->propD3DScalingFilterText     = "Filtro de escala";
    ls->propD3DExtendBorderColorText    = " Extender color del borde";   // New in 2.9

    ls->propD3DCroppingGB               = "Recorte ";              // New in 2.9
    ls->propD3DCroppingTypeText         = "Tipo de recorte:";         // New in 2.9
    ls->propD3DCroppingLeftText         = "Izquierda:";                  // New in 2.9
    ls->propD3DCroppingRightText        = "Derecha:";                 // New in 2.9
    ls->propD3DCroppingTopText          = "Arriba:";                   // New in 2.9
    ls->propD3DCroppingBottomText       = "Abajo:";                // New in 2.9


    //----------------------
    // Dropdown related lines
    //----------------------

    ls->enumVideoMonColor       = "Color";
    ls->enumVideoMonGrey        = "Blanco y Negro";
    ls->enumVideoMonGreen       = "Verde";
    ls->enumVideoMonAmber       = "Ambar"; 

    ls->enumVideoTypePAL        = "PAL";
    ls->enumVideoTypeNTSC       = "NTSC";

    ls->enumVideoEmuNone        = "Ninguno";
    ls->enumVideoEmuYc          = "Cable Y/C";
    ls->enumVideoEmuMonitor     = "Monitor"; 
    ls->enumVideoEmuYcBlur      = "Cable Y/C ruidoso";
    ls->enumVideoEmuComp        = "Compuesto";
    ls->enumVideoEmuCompBlur    = "Compuesto Ruidoso";
    ls->enumVideoEmuScale2x     = "Escala 2x";
    ls->enumVideoEmuHq2x        = "Hq2x"; 


    ls->enumVideoDrvDirectDrawHW = "DirectDraw HW acel.";
    ls->enumVideoDrvDirectDraw  = "DirectDraw";
    ls->enumVideoDrvGDI         = "GDI";
    ls->enumVideoDrvD3D         = "Direct3D";

    ls->enumVideoFrameskip0     = "Ninguno";
    ls->enumVideoFrameskip1     = "1 frame";
    ls->enumVideoFrameskip2     = "2 frames";
    ls->enumVideoFrameskip3     = "3 frames";
    ls->enumVideoFrameskip4     = "4 frames";
    ls->enumVideoFrameskip5     = "5 frames";

    ls->enumD3DARAuto           = "Auto";           // New in 2.9
    ls->enumD3DARStretch        = "Estirar";        // New in 2.9
    ls->enumD3DARPAL            = "PAL";            // New in 2.9
    ls->enumD3DARNTSC           = "NTSC";           // New in 2.9
    ls->enumD3DAR11             = "1:1";            // New in 2.9
    ls->enumD3DScaleNearest          = "Más cercano";
    ls->enumD3DScaleBilinear         = "Bilineal";
    ls->enumD3DScaleSharp            = "Bilineal nítido";
    ls->enumD3DScalePrescaled     = "Bilineal (2x prescale)";

    ls->enumD3DCropNone         = "Ninguno";           // New in 2.9
    ls->enumD3DCropMSX1         = "MSX1";           // New in 2.9
    ls->enumD3DCropMSX1Plus8    = "MSX1+8";         // New in 2.9
    ls->enumD3DCropMSX2         = "MSX2";           // New in 2.9
    ls->enumD3DCropMSX2Plus8    = "MSX2+8";         // New in 2.9
    ls->enumD3DCropCustom       = "Personalizado";         // New in 2.9

    ls->enumSoundDrvNone        = "Sin Sonido";
    ls->enumSoundDrvWMM         = "Controlador WMM";
    ls->enumSoundDrvDirectX     = "Controlador DirectX";
    ls->enumSoundDrvWasapi      = "Controlador WASAPI";

    ls->enumEmuSync1ms          = "Sinc sobre MSX refresh"; 
    ls->enumEmuSyncAuto         = "Auto (rápido)"; 
    ls->enumEmuSyncNone         = "Ninguno"; 
    ls->enumEmuSyncVblank       = "Sinc sobre PC Vertical Blank"; 
    ls->enumEmuAsyncVblank      = "Asincrónico PC Vblank";             

    ls->enumControlsJoyNone     = "Ninguno";
    ls->enumControlsJoyMouse    = "Ratón";
    ls->enumControlsJoyTetris2Dongle = "Tetris 2 Dongle"; 
    ls->enumControlsJoyTMagicKeyDongle = "MagicKey Dongle";             
    ls->enumControlsJoy2Button = "2-button Joystick";                   
    ls->enumControlsJoyGunstick  = "Gun Stick";                         
    ls->enumControlsJoyAsciiLaser="ASCII Plus-X Terminator Laser";      
    ls->enumControlsArkanoidPad  ="Arkanoid Pad";                   // New in 2.7.1
    ls->enumControlsJoyColeco = "ColecoVision Joystick";                

    ls->enumDiskMsx35Dbl9Sect    = "MSX 3.5\" doble cara, 9 sectores";     
    ls->enumDiskMsx35Dbl8Sect    = "MSX 3.5\" doble cara, 8 sectores";     
    ls->enumDiskMsx35Sgl9Sect    = "MSX 3.5\" simple cara, 9 sectores";     
    ls->enumDiskMsx35Sgl8Sect    = "MSX 3.5\" simple cara, 8 sectores";     
    ls->enumDiskSvi525Dbl        = "SVI-328 5.25\" doble cara";           
    ls->enumDiskSvi525Sgl        = "SVI-328 5.25\" simple cara";  
    ls->enumDiskSf3Sgl           = "Sega SF-7000 3\" simple cara";           
    ls->enumDiskSize             = "Tamaño del disco";
    ls->enumDiskFormat           = "Formato:";
    ls->enumDiskFormatUnformatted= "Sin formato";


    //----------------------
    // Configuration related lines
    //----------------------

    ls->confTitle                = "blueMSX+ - Editor de Configuración de Máquina";
    ls->confConfigText           = "Configuración";
    ls->confSlotLayout           = "Esquema del Slot";
    ls->confMemory               = "Memoria";
    ls->confChipEmulation        = "Emulación de Chip";
    ls->confChipExtras          = "Extras"; 

    ls->confOpenRom             = "Abrirse ROM image"; 
    ls->confSaveTitle            = "blueMSX+ - Guardar Configuración";
    ls->confSaveText             = "Usted desea sobreescribir la configuración de máquina?:";
    ls->confSaveAsTitle         = "Guardar Como..."; 
    ls->confSaveAsMachineName    = "Nombre de Máquina:";
    ls->confDiscardTitle         = "blueMSX+ - Configuración";
    ls->confExitSaveTitle        = "blueMSX+ - Salir del Editor de Configuración";
    ls->confExitSaveText         = "Quieres descartar cambios de la configuración actual?";

    ls->confSlotLayoutGB         = "Esquema del Slot ";
    ls->confSlotExtSlotGB        = "Slots Externos ";
    ls->confBoardGB             = "Sistema "; 
    ls->confBoardText           = "Sistema tipo:"; 
    ls->confSlotPrimary          = "Primario";
    ls->confSlotExpanded         = "Expandido (cuator subslots)";

    ls->confSlotCart             = "Cartucho";
    ls->confSlot                = "Slot"; 
    ls->confSubslot             = "Subslot"; 

    ls->confMemAdd               = "Añadir...";
    ls->confMemEdit              = "Editar...";
    ls->confMemRemove            = "Borrar";
    ls->confMemSlot              = "Slot";
    ls->confMemAddresss          = "Dirección";
    ls->confMemType              = "Tipo";
    ls->confMemRomImage          = "Imagen Rom";
    
    ls->confChipVideoGB          = "Video ";
    ls->confChipVideoChip        = "Chip Video:";
    ls->confChipVideoRam         = "RAM Video:";
    ls->confChipSoundGB          = "Sonido ";
    ls->confChipPsgStereoText    = " PSG Stereo";

    ls->confCmosGB               = "CMOS "; 
    ls->confCmosEnable           = " Activar el CMOS"; 
    ls->confCmosBattery          = " Utilizar una Batería Cargada";

    ls->confCpuFreqGB            = "Frecuencia CPU "; 
    ls->confZ80FreqText          = "Frecuencia Z80:"; 
    ls->confR800FreqText         = "Frecuencia R800:"; 
    ls->confFdcGB                = "Regulador De Diskette "; 
    ls->confCFdcNumDrivesText    = "Número de unidades:"; 

    ls->confEditMemTitle         = "blueMSX+ - Editar Mapa";
    ls->confEditMemGB            = "Detalles Mapa ";
    ls->confEditMemType          = "Tipo:";
    ls->confEditMemFile          = "Archivo:";
    ls->confEditMemAddress       = "Dirección";
    ls->confEditMemSize          = "Tamaño";
    ls->confEditMemSlot          = "Slot";


    //----------------------
    // Shortcut lines
    //----------------------

    ls->shortcutKey             = "Tecla rápida"; 
    ls->shortcutDescription     = "Atajo"; 

    ls->shortcutSaveConfig      = "blueMSX+ -  - Guardar Configuración";
    ls->shortcutOverwriteConfig = "Usted desea sobreescribir la configuración del atajo?:";
    ls->shortcutCreateConfig    = "Usted desea guardar la nueva configuración del atajo?:";
    ls->shortcutExitConfig      = "blueMSX+ - Salir del Editor de Atajos";
    ls->shortcutDiscardConfig   = "Quieres descartar cambios de la configuración actual?";
    ls->shortcutSaveConfigAs    = "blueMSX+ - Guardar Configuración de Atajos como...";
    ls->shortcutConfigName      = "Nombre de config.:";
    ls->shortcutNewProfile      = "< Nuevo Perfil >";
    ls->shortcutConfigTitle     = "blueMSX+ - Editor de la tarjeta de los atajos";
    ls->shortcutAssign          = "Asigne";
    ls->shortcutPressText       = "Pulse tecla(s) del atajo";
    ls->shortcutHotkeyHint      = "(hasta 3 teclas)";
    ls->keyboardMappedHint      = "(hasta 3 teclas)";
    ls->shortcutTooltipAlsoBound = "También asignado a: ";
    ls->keyboardKeyFormat       = "tecla %s";
    ls->keyconfigResetTab       = "Restablecer las teclas de esta pestaña";
    ls->shortcutScheme          = "Disposición:";
    ls->shortcutCartInsert1     = "Insertar Cartucho ROM en slot 1";
    ls->shortcutCartRemove1     = "Sacar Cartucho ROM en slot 1";
    ls->shortcutCartInsert2     = "Insertar Cartucho ROM en slot 2";
    ls->shortcutCartRemove2     = "Sacar Cartucho ROM en slot 2";
    ls->shortcutSpecialMenu1    = "Mostrar el menú especial para cartucho 1 ROM en slot 1";
    ls->shortcutSpecialMenu2    = "Mostrar el menú especial para cartucho 1 ROM en slot 2";
    ls->shortcutCartAutoReset   = "Reiniciar Tras Insertar Cartucho ROM";
    ls->shortcutDiskInsertA     = "Insertar imagen de Disco en Unidad A";
    ls->shortcutDiskDirInsertA  = "Insertar un directorio como disco A"; 
    ls->shortcutDiskRemoveA     = "Sacar imagen de Disco en Unidad A";
    ls->shortcutDiskChangeA     = "Cambiar rápidamente de Disco en Unidad A";
    ls->shortcutDiskAutoResetA  = "Reiniciar Tras Insertar Disco en Unidad A";
    ls->shortcutDiskInsertB     = "Insertar imagen de Disco en Unidad B";
    ls->shortcutDiskDirInsertB  = "Insertar un directorio como disco B";
    ls->shortcutDiskRemoveB     = "Sacar imagen de Disco en Unidad B";
    ls->shortcutCasInsert       = "Insertar Cinsta de cassette";
    ls->shortcutCasEject        = "Sacar Cinsta de cassette";
    ls->shortcutCasAutorewind   = "Rebobinado Automático o no de Cassette";
    ls->shortcutCasReadOnly     = "Cassette en método sólo Lectura o no";
    ls->shortcutCasSetPosition  = "Posicionar Cassette";
    ls->shortcutCasRewind       = "Rebobinar Cassette";
    ls->shortcutCasSave         = "Salvar Imagen de Cassette";
    ls->shortcutPrnFormFeed     = "Paso a la página siguiente"; 
    ls->shortcutCpuStateLoad    = "Cargar Estado CPU";
    ls->shortcutCpuStateSave    = "Grabar Estado CPU";
    ls->shortcutCpuStateQload   = "Cargar rápida Estado CPU";
    ls->shortcutCpuStateQsave   = "Grabar rápida Estado CPU";
    ls->shortcutAudioCapture    = "Iniciar/Pausar captura audio";
    ls->shortcutScreenshotOrig  = "Grabar Pantalla";
    ls->shortcutScreenshotSmall = "Pequeña captura de la pantalla sin filtro";
    ls->shortcutScreenshotLarge = "Gran captura de la pantalla sin filtro";
    ls->shortcutQuit            = "Salir blueMSX+";
    ls->shortcutRunPause        = "Ejecutar/Pausar emulación";
    ls->shortcutStop            = "Parada emulación";
    ls->shortcutResetHard       = "Reinicio Hardware";
    ls->shortcutResetSoft       = "Reinicio Software";
    ls->shortcutResetClean      = "Reinicio Completo";
    ls->shortcutSize1x          = "Establecer ventana 1x";
    ls->shortcutSize2x          = "Establecer ventana 2x";
    ls->shortcutSize3x          = "Establecer ventana 3x";
    ls->shortcutSize4x          = "Establecer ventana 4x";
    ls->shortcutSize5x          = "Establecer ventana 5x";
    ls->shortcutSize6x          = "Establecer ventana 6x";
    ls->shortcutSize7x          = "Establecer ventana 7x";
    ls->shortcutSize8x          = "Establecer ventana 8x";
    ls->shortcutSizeFullscreen  = "Pasar en método pantalla completa";
    ls->shortcutYm2413BackendCycle = "Cambiar backend de audio MSX-MUSIC";
    ls->shortcutY8950BackendCycle  = "Cambiar backend de audio MSX-AUDIO";
    ls->shortcutSizeMinimized   = "Reducir la ventana"; 
    ls->shortcutToggleFullscren = "Balanza método ventana/método pantalla completa";
    ls->shortcutMenuBarToggle   = "Mostrar/ocultar la barra de menús";
    ls->shortcutVolumeIncrease  = "Aumentar el volumen sonoro";
    ls->shortcutVolumeDecrease  = "Disminuir el volumen sonoro";
    ls->shortcutVolumeMute      = "Parada el sonido";
    ls->shortcutVolumeStereo    = "Balanza mono/stereo";
    ls->shortcutSwitchMsxAudio  = "Impulsar el botón cartucho MSX-AUDIO";
    ls->shortcutSwitchFront     = "Impulsar el botón frontal Panasonic";
    ls->shortcutSwitchPause     = "Impulsar el botón Pause"; 
    ls->shortcutToggleMouseLock = "Conectar/desconectar el ratón PC al MSX";
    ls->shortcutEmuSpeedMax     = "Velocidad máxima de la emulación";
    ls->shortcutEmuPlayReverse  = "Rebobinar emulación";                     // New in 2.8.3
    ls->shortcutEmuFrameAdvance = "Avanzar un fotograma";
    ls->shortcutEmuAdvanceToChange = "Avanzar hasta la siguiente actualización de pantalla";
    ls->shortcutEmuBackFrame    = "Retroceder un fotograma";
    ls->shortcutEmuBackToChange = "Retroceder hasta la anterior actualización de pantalla";
    ls->shortcutEmuSpeedToggle  = "Balanza velocitad máxima de la emulación"; 
    ls->shortcutEmuSpeedNormal  = "Velocidad normal de la emulación";
    ls->shortcutEmuSpeedInc     = "Aumentar la velocidad de la emulación";
    ls->shortcutEmuSpeedDec     = "Disminuir la velocidad de la emulación";
    ls->shortcutThemeSwitch     = "Cambiar de tema";
    ls->shortcutShowEmuProp     = "Mostrar las propiedades de la emulación";
    ls->shortcutShowVideoProp   = "Mostraz las propiedades video";
    ls->shortcutShowAudioProp   = "Mostrar las propiedades de sonido";
    ls->shortcutShowCtrlProp    = "Mostrar las propiedades de los controles";
    ls->shortcutShowEffectsProp = "Mostrar propiedades de efectos";     // New in 2.9
    ls->shortcutShowSettProp    = "Mostrar las propiedades de los ajustes";
    ls->shortcutShowPorts       = "Mostrar las propriedades de los puertos";
    ls->shortcutShowLanguage    = "Mostrar diálogo de la idioma";
    ls->shortcutShowMachines    = "Mostrar editor de la máquina";
    ls->shortcutShowShortcuts   = "Mostrar editor de atajos";
    ls->shortcutShowKeyboard    = "Mostrar editor de controladores/teclado"; 
    ls->shortcutShowMixer       = "Mostrar Mezclador de Audio"; 
    ls->shortcutShowDebugger    = "Mostrar Debugger"; 
    ls->shortcutShowTrainer     = "Mostrar Trainer"; 
    ls->shortcutShowHelp        = "Ver la ayuda";
    ls->shortcutShowAbout       = "Ver la rúbrica acerca de blueMSX+";
    ls->shortcutShowFiles       = "Mostrar las propiedades de los archivos";
    ls->shortcutToggleSpriteEnable = "Mostrar/ocultar los sprites";
    ls->shortcutToggleFdcTiming = "Alternar aceleración FDD"; 
    ls->shortcutToggleHddSdBoost = "Alternar aceleración HDD/SD";
    ls->shortcutToggleNoSpriteLimits = "Alternar limitación de sprites";                 // New in 2.9
    ls->shortcutEnableMsxKeyboardQuirk = "Emular peculiaridad del teclado MSX";              // New in 2.9
    ls->shortcutToggleCpuTrace  = "Activar/Desactivar Rastro de la CPU"; 
    ls->shortcutVideoLoad       = "Replay: Cargar desde archivo";             
    ls->shortcutVideoPlay       = "Replay: Reproducir última";   
    ls->shortcutVideoRecord     = "Replay: Grabar";              
    ls->shortcutVideoStop       = "Replay: Parar";                
    ls->shortcutVideoRender     = "Replay: Exportar a vídeo";   


    //----------------------
    // Keyboard config lines
    //----------------------

    ls->keyconfigSelectedKey    = "Tecla MSX:"; 
    ls->keyconfigMappedTo       = "Tecla PC :"; 
    ls->keyconfigMappingScheme  = "Configuración del teclado:"; 

    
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
    // Debug type lines
    // Note: Can only be translated to european languages
    //----------------------

    ls->aboutScrollThanksTo     = "Gracias especiales a: ";
    ls->aboutScrollAndYou       = "y USTED !!!!";
};

#endif
