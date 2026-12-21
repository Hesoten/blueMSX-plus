/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Language/LanguagePortuguese.h,v $
**
** $Revision: 1.63 $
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
#ifndef LANGUAGE_PORTUGUESE_H
#define LANGUAGE_PORTUGUESE_H

#include "LanguageStrings.h"

void langInitPortuguese(LanguageStrings* ls) 
{
    //----------------------
    // Language lines
    //----------------------

    ls->langCatalan             = "Catalan";
    ls->langChineseSimplified   = "Chinês simplificado";
    ls->langChineseTraditional  = "Chinês tradicional";
    ls->langDutch               = "Holandês";
    ls->langEnglish             = "Inglês";
    ls->langFinnish             = "Finlandês";
    ls->langFrench              = "Francês";
    ls->langGerman              = "Alemão";
    ls->langItalian             = "Italiano";
    ls->langJapanese            = "Japonês";
    ls->langKorean              = "Coreano";
    ls->langPolish              = "Polaco";
    ls->langPortuguese          = "Português";
    ls->langRussian             = "Russian";            // v2.8
    ls->langSpanish             = "Espanhol";
    ls->langSwedish             = "Sueco";


    //----------------------
    // Generic lines
    //----------------------

    ls->textDevice              = "Tipo:"; 
    ls->textFilename            = "Nome:"; 
    ls->textFile                = "Arquivo"; 
    ls->textNone                = "Nenhum"; 
    ls->textUnknown             = "Desconhecido";                            


    //----------------------
    // Warning and Error lines
    //----------------------

    ls->warningTitle             = "blueMSX+ - Advertência";
    ls->warningDiscardChanges   = "Você quer desfazer as alterações da configuração atual?"; 
    ls->warningOverwriteFile    = "Você quer substituir esto arquivo? "; 
    ls->warningStateOldFormat   = "Este é um estado salvo em formato antigo. Pode não retomar corretamente. Carregar mesmo assim?";
    ls->errorTitle              = "blueMSX+ - Erro";
    ls->errorEnterFullscreen    = "Falha ao entrar em Tela Cheia.             \n";
    ls->errorDirectXFailed      = "Falha ao Criar Objetos DirectX.             \nUsando GDI ao invés.\nCheque as propriedades Video.";
    ls->errorNoRomInZip         = "Nao foi localizado arquivo .ROM dentro do arquivo zip.";
    ls->errorNoDskInZip         = "Nao foi localizado arquivo .DSK dentro do arquivo zip.";
    ls->errorCreateDiskImage    = "Não foi possível criar o arquivo de imagem de disco.";
    ls->errorCreateTapeImage    = "Não foi possível criar o arquivo de imagem de fita.";
    ls->errorNoCasInZip         = "Nao foi localizado arquivo .CAS dentro do arquivo zip.";
    ls->errorUnknownFileType    = "Não foi possível abrir o arquivo: tipo de arquivo desconhecido.";
    ls->errorCartV9968WithV9990 = "O cartucho V9968 não pode ser inserido junto com um GFX9000 ou Video9000, pois ambos assumem a tela. Remova primeiro o outro cartucho.";
    ls->errorCartTwice          = "O cartucho %s não pode ser inserido nos dois slots ao mesmo tempo, pois ambos usariam as mesmas portas de E/S. Remova primeiro o outro cartucho.";
    ls->errorCartTwiceEthernet  = "O cartucho %s não pode ser inserido nos dois slots ao mesmo tempo, pois ambos usariam a mesma interface Ethernet. Remova primeiro o outro cartucho.";
    ls->errorCartTwiceSaveFile  = "O cartucho %s não pode ser inserido nos dois slots ao mesmo tempo, pois ambos usariam o mesmo arquivo de dados salvos. Remova primeiro o outro cartucho.";
    ls->errorCartBuiltIn        = "Esta máquina tem %s embutido; não pode ser inserido como cartucho.";
    ls->errorCartBuiltInRemoved = "Esta máquina tem %s embutido; o cartucho foi removido.";
    ls->errorDirDiskTooLarge    = "%d arquivo(s) não couberam no disco e foram omitidos.";
    ls->errorDirDiskOnline      = "%d arquivo(s) disponíveis somente online foram omitidos. Torne-os disponíveis neste dispositivo para incluí-los.";
    ls->errorDirDiskSubdirs     = "%d diretório(s) foram omitidos porque o formato escolhido não os comporta.";
    ls->errorDirDiskUnreadable  = "Falha ao inserir o diretório porque não foi possível lê-lo:\n%s";
    ls->dlgDirWriteSummary      = "O MSX alterou o conteúdo deste diretório:\n%s\n\nArquivos novos: %d\nArquivos alterados: %d\nArquivos apagados (movidos para .blueMSX-trash): %d\nIgnorados: %d\n\nGravar as alterações no diretório?";
    ls->dlgDirWriteMass         = "A maioria dos arquivos foi apagada. O MSX pode ter formatado o volume.";
    ls->dlgDirWriteApply        = "Gravar";
    ls->dlgDirWriteDiscard      = "Descartar";
    ls->dlgDirWriteDiscardSure  = "Deseja realmente descartar as alterações feitas pelo MSX? Elas não poderão ser restauradas.";
    ls->errorDirWriteInvalid    = "As alterações feitas pelo MSX neste diretório não podem ser gravadas, porque o sistema de arquivos do disco (a FAT e os diretórios) está gravado pela metade ou danificado:\n%s\n\nSe for possível que o MSX ainda estivesse gravando no disco, escolha Não, aguarde até que ele termine (o prompt do MSX-DOS ou o Ok do BASIC) e tente novamente. Se o MSX formatou ou reparticionou o disco, as alterações não podem ser gravadas.\n\nDescartar as alterações?";
    ls->errorDirWriteFailed     = "%d item(ns) não puderam ser gravados no diretório. O arquivo log.txt no diretório a seguir lista esses itens:\n%s";
    ls->errorDirWriteHost       = "As alterações feitas pelo MSX não puderam ser gravadas neste diretório:\n%s\n\nO diretório pode ser somente leitura ou o disco pode estar cheio.\n\nDescartar as alterações?";
    ls->infoDirWriteState       = "O MSX está em execução a partir de um estado salvo. As alterações neste diretório não serão gravadas até que o MSX seja desligado e ligado novamente.";
    ls->infoDirMemory           = "A memória necessária para guardar as alterações ao diretório já ultrapassa %d MB.";
    ls->errorNoHelp             = "Não foi possível abrir o manual do blueMSX+.";
    ls->errorStartEmu           = "Falha ao Iniciar o emulador MSX.";
    ls->errorStartEmuNoMachine           = "Nenhuma máquina MSX configurada para emulação. Escolha uma em Opções -> Emulação -> MSX.";
    ls->errorStartEmuMachinesDirMissing  = "A pasta Machines não foi encontrada.";
    ls->errorStartEmuUseOwnMachinesDir   = "Deseja usar a seguinte pasta Machines a partir de agora?";
    ls->errorStartEmuMachineNotFound     = "Não foi possível encontrar a configuração de máquina selecionada '%s'.";
    ls->errorStartEmuConfigInvalid       = "Não foi possível ler config.ini da configuração de máquina '%s'. O arquivo pode estar corrompido ou pertencer a uma versão incompatível.";
    ls->errorMissingFiles       = "Não foi possível carregar os seguintes arquivos:";
    ls->errorSharedRomsFailed   = "Não foi possível carregar de Shared Roms:";
    ls->errorFileUnusable       = " (conteúdo divergente)";
    ls->errorFlashInvalid       = "Os dados salvos de %s estão danificados e não puderam ser carregados.";
    ls->errorFlashSramSize      = "Os dados salvos de %s têm o tamanho errado e não puderam ser carregados.";
    ls->errorFlashUnreadable    = "Não foi possível abrir os dados salvos de %s. Talvez outro programa os esteja usando.";
    ls->errorFlashNotKept       = "Ainda é possível iniciar, mas o que salvar não será mantido.";
    ls->errorFlashFixFile       = "Para resolver, apague ou mova o arquivo abaixo e inicie novamente.";
    ls->errorFlashFixInUse      = "Para resolver, feche o programa que está usando o arquivo abaixo e inicie novamente.";
    ls->errorFlashUnwritable    = "Não foi possível gravar os dados salvos de %s.";
    ls->errorFlashFixWritable   = "Para resolver, verifique se o arquivo abaixo pode ser gravado e inicie novamente.";
    ls->errorPortableReadonly   = "O dispositivo portátil é somente leitura";        
    ls->errorMidiOpenFailed     = "Não foi possível abrir o dispositivo MIDI '%s'. Pode estar em uso por outra aplicação.";
    ls->infoTitle               = "Info blueMSX+";
    ls->infoGameReaderNoDll     = "O MSXGr.dll é necessário para usar o MSX Game Reader.\nO DLL original da ASCII não funciona no Windows atual, portanto instale o MSXGr-WinUSB (por Sebbeug) ou use o MSX Game Reader - Web Dumper (por Kunihiko Ohnaka).";
    ls->infoGameReaderNoDevice  = "Nenhum MSX Game Reader encontrado para o slot de cartucho %d. Verifique se está conectado corretamente.";
    ls->dlgGameReaderGetDll     = "Abrir o download do MSXGr-WinUSB";
    ls->dlgGameReaderWebDumper  = "Abrir o Web Dumper";
    ls->infoColorDepth          = "blueMSX+ funciona melhor com profundidade de cor de 16 ou 32 bits.";
    ls->errorKeyboardThemeMissing = "Não foi possível encontrar o tema do editor de teclado.";
    ls->errorMixerThemeMissing    = "Não foi possível encontrar o tema do mixer.";
    ls->errorRecorderTitle      = "blueMSX+ - Gravador";
    ls->errorRecorderSaveReplay = "Falha ao salvar arquivo de replay:\n  %s\n\nVerifique se a pasta de destino existe e tem permissão de escrita.";
    ls->errorRecorderReplayMissing = "Arquivo de replay não encontrado:\n  %s\n\nGrave um replay primeiro ou use Carregar para escolher um .cap existente.";
    ls->errorRecorderRequiresDX12   = "Mudar o driver de vídeo para Direct3D 12 e iniciar a gravação?";
    ls->errorRecorderRequiresDX12Title = "blueMSX+ - Alteração do driver de vídeo";
    ls->infoRecorderComplete    = "Arquivo de vídeo salvo:\n  %s";
    ls->infoToastSaved          = "Salvo: %s";
    ls->infoToastAlreadyRecording   = "Já em gravação";
    ls->errorRecorderStopped        = "Gravação de vídeo interrompida por um erro";
    ls->infoRecorderNothingSaved    = "Nada foi gravado, então nenhum arquivo foi salvo.";
    ls->errorRecorderStillSaving    = "A gravação de vídeo ainda está sendo salva, então não foi possível renderizar o replay para vídeo.";
    ls->infoToastMouseConnected    = "Mouse PC conectado ao MSX";
    ls->infoToastMouseDisconnected = "Mouse PC desconectado do MSX";
    ls->propControlsMouseSens      = "Sensibilidade:";
    ls->dlgRecorderPickTitle        = "blueMSX+ - Renderizar replay para vídeo";
    ls->dlgRecorderPickSourceCap    = "Arquivo de replay para renderizar (.cap):";
    ls->dlgRecorderPickOutputMp4    = "Arquivo de vídeo de saída (.mp4):";
    ls->menuFileRecordVideo         = "Gravar vídeo";
    ls->menuFileStopRecordVideo     = "Parar gravação de vídeo";
    ls->shortcutRecordVideoStart    = "Gravação de vídeo: Iniciar";
    ls->shortcutRecordVideoStartAs  = "Gravação de vídeo: Iniciar como";
    ls->shortcutRecordVideoStop     = "Gravação de vídeo: Parar";
    ls->shortcutRecordVideoToggle   = "Gravação de vídeo: Alternar";
    ls->shortcutAudioCaptureAs      = "Gravação de áudio: Iniciar como";
    ls->shortcutVideoRecordAs       = "Replay: Gravar como";
    ls->shortcutScreenshotAs        = "Captura de tela: Salvar como";

    ls->propCapture                 = "Captura";
    ls->propCaptureAudioGB          = " Gravação de áudio ";
    ls->propCaptureVideoGB          = " Gravação de vídeo ";
    ls->propCaptureScreenshotGB     = " Captura de tela ";
    ls->propCaptureReplayGB         = " Gravação de replay ";
    ls->propCaptureSaveDir          = "Pasta:";
    ls->propCaptureFormat           = "Formato:";
    ls->propCaptureCodec            = "Codec:";
    ls->propCaptureAutoName         = "Nomear automaticamente";
    ls->propCapturePromptName       = "Pedir nome do arquivo";
    ls->propCaptureShowToast        = "Mostrar aviso ao concluir";
    ls->propCaptureSpeed            = "Com a velocidade alterada:";
    ls->propCaptureSpeedShown       = "Gravar na velocidade vista";
    ls->propCaptureSpeedNormal      = "Gravar em velocidade normal";


    //----------------------
    // File related lines
    //----------------------

    ls->fileRom                 = "ROM image"; 
    ls->fileAll                 = "Todos os arquivos"; 
    ls->fileCpuState            = "Status da CPU"; 
    ls->fileVideoCapture        = "Captura vídeo"; 
    ls->fileDisk                = "Disk Image"; 
    ls->fileCas                 = "Tape Image"; 
    ls->fileAvi                 = "Video Clip";    


    //----------------------
    // Menu related lines
    //----------------------

    ls->menuNoRecentFiles       = "- Sem Arquivos Recentes -";
    ls->menuInsert              = "Inserir";
    ls->menuEject               = "Ejetar";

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
    ls->menuCartSCC             = "Cartucho SCC";
    ls->menuCartSCCPlus         = "Cartucho SCC-I";
    ls->menuCartFMPac           = "Cartucho FM-PAC";
    ls->menuCartPac             = "Cartucho PAC";
    ls->menuCartHBI55           = "Cartucho Sony HBI-55"; 
    ls->menuCartInsertSpecial   = "Inserir Especial";                     
    ls->menuCartMegaRam         = "MegaRAM";                            
    ls->menuCartExternalRam     = "RAM Externo";
    ls->menuCartEseRam          = "Ese-RAM";             // New in 2.7
    ls->menuCartEseSCC          = "Ese-SCC";             // New in 2.7
    ls->menuCartMegaFlashRom    = "MegaFlashROM";      // New in 2.7
    ls->menuCartFlashCart       = "Cartuchos Flash";
    ls->menuCartSound           = "Cartuchos de som";
    ls->menuCartVdp             = "Cartuchos VDP";

    ls->menuDiskInsertNew       = "Inserir novo disco";              
    ls->menuDiskInsertPhysical  = "Inserir unidade física";
    ls->menuDiskInsertCdrom     = "Inserir CD-Rom";       // New in 2.7
    ls->menuDiskDirInsert       = "Inserir diretório"; 
    ls->menuDiskAutoStart       = "Reset após inserir";
    ls->menuCartAutoReset       = "Reset após inserir/remover";
    
    ls->menuCasInsertNew         = "Inserir nova fita";
    ls->menuCasRewindAfterInsert = "Rebobinar após inserir";
    ls->menuCasSaveMonitor       = "Monitorizar som ao guardar";
    ls->menuCasUseReadOnly       = "Usar fita cassete somente para leitura";
    ls->lmenuCasSaveAs           = "Salvar imagem da fita cassete como...";
    ls->menuCasSetPosition      = "Ajustar Posição";
    ls->menuCasRewind           = "Rebobinar";

    ls->menuVideoLoad           = "Carregar...";             
    ls->menuVideoPlay           = "Visualizar captura mais recente";   
    ls->menuVideoRecord         = "Salvar";              
    ls->menuVideoRecording      = "Salvar em curso";           
    ls->menuVideoRecAppend      = "Salvar (adicionar)";     
    ls->menuVideoStop           = "Parar";                
    ls->menuVideoRender         = "Criar video clip";   

    ls->menuPrnFormfeed         = "Página seguinte"; 

    ls->menuZoom1x              = "Janela 1x";
    ls->menuZoom2x              = "Janela 2x";
    ls->menuZoom3x              = "Janela 3x";
    ls->menuZoom4x              = "Janela 4x";
    ls->menuZoom5x              = "Janela 5x";
    ls->menuZoom6x              = "Janela 6x";
    ls->menuZoom7x              = "Janela 7x";
    ls->menuZoom8x              = "Janela 8x";
    ls->menuZoomFullscreen      = "Tela Cheia";
    
    ls->menuPropsEmulation      = "Emulação";
    ls->menuPropsVideo          = "Vídeo";
    ls->menuPropsSound          = "Som";
    ls->menuPropsMidi           = "MIDI";
    ls->menuPropsControls       = "Controles";
    ls->menuPropsEffects        = "Efeitos";               // New in 2.9
    ls->menuPropsSettings       = "Ajustes";
    ls->menuPropsFile           = "Arquivo"; 
    ls->menuPropsDisk           = "Discos";               // New in 2.7
    ls->menuPropsLanguage       = "Linguagem";
    ls->menuPropsPorts          = "Portas"; 
    ls->menuPropsCapture        = "Captura";
    
    ls->menuVideoSource         = "Fonte de vídeo";                   
    ls->menuVideoSourceDefault  = "Fonte de vídeo não conectada";      
    ls->menuVideoInSource       = "Entrada de vídeo";                    
    ls->menuVideoInBitmap       = "Arquivo Bitmap";                        
    ls->menuVideoChipAutodetect = "Detecção automática"; 
    
    ls->menuEthInterface        = "Ethernet"; 
    ls->menuEthAcceptOthers     = "Aceitar conexões de outros dispositivos";

    ls->menuHelpHelp            = "Manual online";
    ls->menuHelpAbout           = "Sobre o blueMSX+";

    ls->menuFileCart            = "Cartucho Slot";
    ls->menuFileDisk            = "Disco drive";
    ls->menuFileCas             = "Fita Cassete";
    ls->menuFilePrn             = "Impressora"; 
    ls->menuFileLoadState       = "Carregar Status da CPU";
    ls->menuFileSaveState       = "Salvar Status da CPU";
    ls->menuFileQLoadState      = "Carregar rápido Status";
    ls->menuFileQSaveState      = "Salvar rápido Status";
    ls->menuFileCaptureAudio    = "Capturar audio";
    ls->menuFileStopAudio       = "Parar áudio";
    ls->menuFileCaptureVideo    = "Capturar vídeo"; 
    ls->menuFileScreenShot      = "Salvar Tela";
    ls->menuFileExit            = "Sair";

    ls->menuFileHarddisk        = "Disco Rígido / Cartão SD";                          
    ls->menuFileHarddiskNoPesent= "Não há controladores";             
    ls->menuFileHarddiskRemoveAll= "Ejetar todos os discos duros";    // New in 2.7

    ls->menuRunRun              = "Executar";
    ls->menuRunPause            = "Pausa";
    ls->menuRunStop             = "Parar";
    ls->menuRunSoftReset        = "Reset Software";
    ls->menuRunHardReset        = "Reset Hardware";
    ls->menuRunCleanReset       = "Reset Completo";

    ls->menuToolsMachine        = "Configuração da Máquina";
    ls->menuToolsShortcuts      = "Configuração de Atalhos";
    ls->menuToolsCtrlEditor     = "Configuração de Controladores/Teclado";  
    ls->menuToolsMixer          = "Mixer de Audio"; 
    ls->menuToolsMixerDetailed  = "Mixer detalhado";
    ls->menuToolsAudioViewer    = "Visualizador de áudio";
    ls->menuToolsVdpViewer      = "Visualizador VDP";
    ls->menuToolsControlDeck    = "Controles de emulação";
    ls->menuToolsLoadMemory     = "Memória de carga";
    ls->menuToolsAgentControl   = "Controle por agente";
    ls->menuToolsAgentActivity  = "Atividade do agente...";
    ls->menuAgentOff            = "Desativado";
    ls->menuAgentReadOnly       = "Somente leitura";
    ls->menuAgentFull           = "Completo";
    ls->activityTitle        = "blueMSX+ atividade do agente";
    ls->activityListening    = "Escutando em 127.0.0.1:%d     acesso: %s";
    ls->activityNotListening = "Não está escutando. Ferramentas, Controle por agente, Somente leitura ou Completo.";
    ls->activityStillClosing = "Ainda não está escutando: uma requisição de antes de desativar o Controle por agente ainda está terminando. Escolha Somente leitura ou Completo de novo em instantes.";
    ls->activityNoTool       = "Nenhuma ferramenta conectada.";
    ls->activityRevokedTag   = "bloqueado";
    ls->activityConnected    = "Conectado: %s";
    ls->activityColTime      = "Hora";
    ls->activityColClient    = "Cliente";
    ls->activityColOperation = "Operação";
    ls->activityColTarget    = "Alvo";
    ls->activityColResult    = "Resultado";
    ls->activityFailed       = "falhou";
    ls->activityFailedWhy    = "falhou (%s)";
    ls->activityWhyNoMachine = "emulador parado";
    ls->activityWhyNotPaused = "não pausado";
    ls->activityWhyBusy      = "emulador ocupado";
    ls->activityWhyBadAddress = "endereço inválido";
    ls->activityWhyOutOfRange = "fora do intervalo";
    ls->activityNotKeptSame  = "não aplicado (ainda %s)";
    ls->activityNotKeptRom   = "não aplicado: ROM (ainda %s)";
    ls->activityNotKeptChange = "não aplicado (%s)";
    ls->activityWhyReadOnly  = "acesso é somente leitura";
    ls->activityWhyCutOff    = "conexão bloqueada";
    ls->activityWasNow       = "antes %s agora %s";
    ls->activityNow          = "agora %s";
    ls->activityWas          = "antes %s";
    ls->activityRefused      = "recusado (%s)";
    ls->activityTimedOut     = "tempo de espera esgotado";
    ls->activityInstructions = "%u instruções";
    ls->activityCandidates   = "%u candidatos";
    ls->activityLeft         = "%u restantes";
    ls->activityDropped      = "Linhas antigas descartadas: %u";
    ls->activityVerbRead       = "leitura";
    ls->activityVerbWrite      = "escrita";
    ls->activityVerbRun        = "continuar";
    ls->activityVerbPause      = "pausa";
    ls->activityVerbStep       = "passo";
    ls->activityVerbReset      = "reset hardware";
    ls->activityVerbBreakSet   = "definir breakpoint";
    ls->activityVerbBreakClear = "remover breakpoint";
    ls->activityVerbWatchSet   = "definir watch";
    ls->activityVerbWatchClear = "remover watch";
    ls->activityVerbHuntStart  = "iniciar busca";
    ls->activityVerbHuntRefine = "refinar busca";
    ls->activityVerbHuntList   = "listar resultados";
    ls->activityVerbHuntEnd    = "encerrar busca";
    ls->activityVerbConnect    = "conectado";
    ls->activityVerbDisconnect = "desconectado";
    ls->activityVerbRevoked    = "bloqueado";
    ls->activityVerbKeyTap     = "pressionar e soltar tecla";
    ls->activityVerbLoadSymbols = "carregar símbolos";
    ls->activityVerbUndo       = "desfazer escrita";
    ls->activityVerbSnapshot   = "criar snapshot";
    ls->activityVerbRegWrite   = "alterar registrador";
    ls->activityVerbBankSwitch = "trocar banco";
    ls->activityVerbScreenSave = "salvar captura de tela";
    ls->activityVerbType       = "digitar texto";
    ls->activityVerbResetSoft  = "reset software";
    ls->activityVerbKeyPress   = "pressionar tecla";
    ls->activityVerbKeyRelease = "soltar tecla";
    ls->activityVerbSnapshotRestore = "restaurar snapshot";
    ls->activityVerbStepOver   = "step over";
    ls->activityVerbStepOut    = "step out";
    ls->activityVerbRunUntilStop = "executar até parar";
    ls->activityVerbBreakClearAll = "remover todos os breakpoints";
    ls->activityVerbScreenText = "ler texto da tela";
    ls->activityVerbSnapshotDelete = "excluir snapshot";
    ls->activityVerbMemorySave = "salvar memória";
    ls->menuToolsDebugger       = "Debugger";               
    ls->menuToolsTrainer        = "Trainer";                
    ls->menuToolsTraceLogger    = "Trace Logger";           

    ls->menuFile                = "Arquivo";
    ls->menuRun                 = "Emulação";
    ls->menuWindow              = "Janela";
    ls->menuOptions             = "Opções";
    ls->menuTools                = "Ferramentas";
    ls->menuHelp                = "Ajuda";


    //----------------------
    // Dialog related lines
    //----------------------

    ls->dlgOK                   = "OK";
    ls->dlgOpen                 = "Abrir";
    ls->dlgCancel               = "Cancelar";
    ls->dlgYes                  = "Sim";
    ls->dlgNo                   = "Não";
    ls->dlgSave                 = "Salvar";
    ls->dlgSaveAs               = "Salvar Como";
    ls->dlgRun                  = "Executar";
    ls->dlgClose                = "Fechar";

    ls->dlgLoadRom              = "blueMSX+ - Selecione uma ROM para carregar";
    ls->dlgLoadDsk              = "blueMSX+ - Selecione uma DSK para carregar";
    ls->dlgLoadCas              = "blueMSX+ - Selecione uma CAS para carregar";
    ls->dlgLoadRomDskCas        = "blueMSX+ - Selecione uma ROM, DSK, ou CAS para carregar";
    ls->dlgLoadRomDesc          = "Escolha uma ROM para carregar:";
    ls->dlgLoadDskDesc          = "Escolha um disco para carregar:";
    ls->dlgLoadCasDesc          = "Escolha um tape para carregar:";
    ls->dlgLoadRomDskCasDesc    = "Escolha uma ROM, disco, ou tape para carregar:";
    ls->dlgLoadState            = "Carregar Status da CPU";
    ls->dlgLoadVideoCapture     = "Carregar captura vídeo";      
    ls->dlgSaveState            = "Salvar Status da CPU";
    ls->dlgSaveCassette          = "blueMSX+ - Salvar Imagem Tape";
    ls->dlgSaveVideoClipAs      = "Salvar video clip como...";      
    ls->dlgSaveCaptureAudio     = "Salvar gravação de áudio como";
    ls->dlgSaveCaptureVideo     = "Salvar gravação de vídeo como";
    ls->dlgSaveCaptureReplay    = "Salvar replay como";
    ls->dlgSaveCaptureScreenshot = "Salvar captura de tela como";
    ls->dlgAmountCompleted      = "Salvar em curso:";          
    ls->dlgInsertRom1           = "Insira cartucho ROM no slot 1";
    ls->dlgInsertRom2           = "Insira cartucho ROM no slot 2";
    ls->dlgInsertDiskA          = "Insira disco no drive A";
    ls->dlgInsertDiskB          = "Insira disco no drive B";
    ls->dlgInsertCas            = "Insira cassette tape";
    ls->dlgCreateCas            = "Criar nova fita";
    ls->dlgInsertHarddisk       = "Insira disco duro";                   
    ls->dlgRomType              = "Tipo rom:"; 
    ls->dlgDiskSize             = "Tamanho do disco:";             

    ls->dlgTapeTitle            = "blueMSX+ - Posição do Tape";
    ls->dlgTapeFrameText        = "Posição do Tape";
    ls->dlgTapeCurrentPos       = "Posição Atual";
    ls->dlgTapeTotalTime        = "Tempo Total";
    ls->dlgTapeCustom            = "Mostrar Arquivos Personalizados";
    ls->dlgTapeSetPosText        = "Posição do Cassete:";
    ls->dlgTabPosition           = "Posição";
    ls->dlgTabType               = "Tipo";
    ls->dlgTabFilename           = "Nome do Arquivo";
    ls->dlgZipReset             = "Reset após inserir";

    ls->dlgPhysDriveTitle       = "blueMSX+ - Unidade física";
    ls->dlgPhysDriveChoose      = "Escolha a unidade removível a inserir:";
    ls->dlgPhysDriveNone        = "Nenhuma unidade removível foi encontrada.";
    ls->dlgPhysDriveWarning     = "O acesso direto a uma unidade física requer direitos de administrador.\n\n"
                                  "O Windows não pode acessar a unidade enquanto ela estiver inserida no blueMSX+. As operações feitas no MSX, bem como um erro do emulador ou um travamento durante a gravação, podem corromper ou apagar o sistema de arquivos e os dados da unidade. Faça antes um backup dos dados importantes.\n\n"
                                  "Não desconecte a unidade antes de ejetá-la.";
    ls->dlgPhysDriveNoWarning   = "Não mostrar este aviso novamente";
    ls->dlgPhysDriveContinue    = "Continuar";
    ls->dlgPhysDriveInUse       = "A unidade está em uso pelo Windows ou por outro programa. Feche os arquivos e as janelas que a utilizam e tente novamente.";
    ls->dlgPhysDriveFailed      = "Não foi possível abrir a unidade.";
    ls->infoRewindNoMedium      = "Não é possível rebobinar enquanto uma unidade física estiver inserida, ou enquanto as alterações feitas pelo MSX em um diretório ainda não tiverem sido gravadas nele.";
    ls->infoRewindNoNetwork     = "Não é possível rebobinar enquanto a rede estiver em uso ou logo após o seu uso.";

    ls->dlgAboutTitle           = "blueMSX+ - Sobre";

    ls->dlgLangLangText         = "Escolha uma linguagem que blueMSX+ irá usar";
    ls->dlgLangLangTitle        = "blueMSX+ - Linguagem";

    ls->dlgAboutAbout           = "Sobre\r\n====";
    ls->dlgAboutVersion         = "Versão:";
    ls->dlgAboutBuildNumber     = "Compilação:";
    ls->dlgAboutBuildDate       = "Data:";
    ls->dlgAboutCreat           = "Criado Por Daniel Vik";
    ls->dlgAboutDevel           = "DESENVOLVEDORES\r\n========";
    ls->dlgAboutThanks          = "CONTRIBUINTES\r\n============";       // New in 2.7 (retranslate, see english)
    ls->dlgAboutLisence         = "LICENÇA\r\n"
                                  "======\r\n\r\n"
                                  "Este software é provido 'como-está', sem Garantia expressa ou implicada."
                                  "Em Nenhuma circunstancia os autores serão responsaveis por qualquer "
                                  "Problema ou DANO proveniente do uso deste software.\r\n\r\n"
                                  "Visite www.bluemsx.com para mais detalhes.";

    ls->dlgSavePreview          = "Visualizar"; 
    ls->dlgSaveDate             = "Data:"; 

    ls->dlgRenderVideoCapture   = "blueMSX+ - Criar video clip...";  


    //----------------------
    // Properties related lines
    //----------------------

    ls->propTitle               = "blueMSX+ - Propriedades";
    ls->propEmulation           = "Emulação";
    ls->propD3D                 = "Direct3D";
    ls->propVideo               = "Video";
    ls->propSound               = "Som";
    ls->propMidi                = "MIDI";
    ls->propControls            = "Controles";
    ls->propPerformance         = "Performance";
    ls->propEffects             = "Efeitos";             // New in 2.9
    ls->propSettings             = "Ajustes";
    ls->propFile                = "Arquivo"; 
    ls->propDisk                = "Discos";              // New in 2.7
    ls->propPorts               = "Portas";
    
    ls->propEmuGeneralGB        = "Geral ";
    ls->propEmuFamilyText       = "MSX :";
    ls->propEmuMemoryGB         = "Memória ";
    ls->propEmuRamSizeText      = "Tamanho RAM :";
    ls->propEmuVramSizeText     = "Tamanho VRAM :";
    ls->propEmuSpeedGB          = "Velocidade da Emulação ";
    ls->propEmuSpeedText        = "Núcleo emulador:";
    ls->propEmuVdpCmdSpeedText  = "Espera comando VDP:";
    ls->propEmuFrontSwitchGB    = "Botões dos MSX Panasonic "; 
    ls->propEmuFrontSwitch      = " Botão Frontal"; 
    ls->propEmuNoSpriteLimits   = " Desativar limitação de sprites";  // New in 2.9
    ls->propEnableMsxKeyboardQuirk = " Emular peculiaridade do teclado MSX";  // New in 2.9
    ls->propEmuBoostText        = "Acelerar durante acesso a dispositivos:";
    ls->propEmuFdcTiming        = " FDD";
    ls->propEmuCasBoost         = " Cassete";
    ls->propEmuHddSdBoost       = " Cartão HDD/SD";
    ls->propEmuReversePlay      = " Ativar reprodução inversa"; // New in 2.8.3
    ls->propEmuPauseSwitch      = " Botão Pause"; 
    ls->propEmuAudioSwitch      = " Botão Cartucho MSX-AUDIO"; 
    ls->propVideoFreqText       = "Frequência de vídeo:"; 
    ls->propVideoFreqAuto       = "Auto"; 
    ls->propSndOversampleText   = "Oversample:"; 
    ls->propSndYkInGB           = "YK-01/YK-10/YK-20 In ";                
    ls->propSndMidiInGB         = "MIDI In "; 
    ls->propSndMidiOutGB        = "MIDI Out "; 
    ls->propSndMidiChannel      = "Canal MIDI:";                      
    ls->propSndMidiAll          = "Todos";                                

    ls->propMonMonGB            = "Monitor: ";
    ls->propMonTypeText         = "Tipo de Monitor:";
    ls->propMonEmuText          = "Emulação de Monitor:";
    ls->propVideoTypeText       = "Tipo de Video:";
    ls->propMonHorizStretch     = " Estiramento Horizontal"; 
    ls->propMonVertStretch      = " Estiramento Vertical"; 
    ls->propMonDeInterlace      = " De-entrelaçar";
    ls->propBlendFrames         = " Misturar frames seguidos";
    ls->propMonBrightness       = "Brilho:";
    ls->propMonContrast         = "Contraste:";
    ls->propMonSaturation       = "Saturação:";
    ls->propMonGamma            = "Gama:";
    ls->propMonScanlines        = " Scanlines:";
    ls->propMonScanlinesBright  = "Comp. brilho:";
    ls->propMonScanlinesBrightAuto = " Auto";
    ls->propMonScanlinesShape   = "Predef.:";
    ls->propMonScanlinesDepth   = "Profundidade:";
    ls->propMonScanlinesSharpness = "Nitidez:";
    ls->enumScanShapeGentle     = "Suave";
    ls->enumScanShapeStandard   = "Padrão";
    ls->enumScanShapeSharp      = "Nítido";
    ls->enumScanShapeTrinitron  = "Trinitron";
    ls->enumScanShapeCustom     = "Personalizado";
    ls->propMonHdrEnable        = "HDR";
    ls->propMonHdrPaperWhite    = "Brilho do branco:";
    ls->propMonHdrSystemMode    = "Modo HDR sistema:";
    ls->propMonHdrRestartHint   = "Reinicie o blueMSX para aplicar a alteração do modo HDR.";
    ls->propMonHdrRecord        = " Gravar em HDR";
    ls->propMonColorGhosting    = " Modulador RF:"; 
    ls->propMonEffectsGB        = "Efeitos "; 

    ls->propPerfVideoDrvGB      = "Driver de Vídeo ";
    ls->propPerfVideoDispDrvText= "Driver do Display:";
    ls->propPerfFrameSkipText   = "Frame skipping:";
    ls->propPerfAudioDrvGB      = "Driver de Audio ";
    ls->propPerfAudioDrvText    = "Driver de Som:";
    ls->propPerfAudioBufSzText  = "Tamanho do buffer de som:";
    ls->propPerfAudioBufSzActualFmt = "(buffer real: %u ms)";
    ls->propPerfEmuGB           = "Emulação ";
    ls->propPerfSyncModeText    = "Modo de sincronismo:";
    ls->propFullscreenResText   = "Resolução de Tela Cheia:"; 

    ls->propSndChipEmuGB        = "Emulação do Chip de Som ";
    ls->propSoundChipsActive    = "Backend ativo:";
    ls->propSoundChipsHint      = "Vários backends ativos permitem comparação A/B em tempo real.";
    ls->propSoundChipsYm2413GB  = " Backend MSX-MUSIC ";
    ls->propSoundChipsY8950GB   = " Backend MSX-AUDIO ";
    ls->propSndOpllAnalogText   = "Filtro analógico:";
    ls->propSndOpllAnalogLpfText = "Corte LPF:";
    ls->enumOpllFilterOff       = "Desativado";
    ls->enumOpllFilterBright    = "Brilhante (LPF 12 kHz)";
    ls->enumOpllFilterClear     = "Claro (LPF 8 kHz)";
    ls->enumOpllFilterStandard  = "Padrão (LPF 5 kHz)";
    ls->enumOpllFilterSoft      = "Suave (LPF 3.5 kHz)";
    ls->enumOpllFilterMellow    = "Aveludado (LPF 2.3 kHz)";
    ls->enumOpllFilterCustom    = "Personalizado";
    ls->propSndMsxMusic         = " MSX-MUSIC";
    ls->propSndMsxAudio         = " MSX-AUDIO";
    ls->propSndMoonsound         = " MoonSound";
    ls->propSndMt32ToGm         = " Mapa instrumentos MT-32 a General MIDI"; 

    ls->propPortsLptGB          = "Porta paralela "; 
    ls->propPortsComGB          = "Portas seriais "; 
    ls->propPortsLptText        = "Porta:"; 
    ls->propPortsCom1Text       = "Porta 1:"; 
    ls->propPortsNone           = "Nenhum";
    ls->propPortsSimplCovox     = "SiMPL / Covox DAC"; 
    ls->propPortsFile           = "Imprimir em arquivo"; 
    ls->propPortsComFile        = "Enviar para arquivo";
    ls->propPortsOpenLogFile    = "Abrir um arquivo de dados"; 
    ls->propPortsEmulateMsxPrn  = "Emulação:"; 

    ls->propSetFileHistoryGB    = "Histórico ";
    ls->propSetFileHistorySize  = "Número de itens no histórico:";
    ls->propSetFileHistoryClear = "Limpar Histórico";
    ls->propFileTypes           = " Registrar .rom/.dsk/.cas/.sta no menu \"Abrir com\"";
    ls->propOpenDefaultApps     = "Abrir configurações de aplicativos padrão do Windows";
    ls->propWindowsEnvGB        = "Ambiente Windows ";
    ls->propSetScreenSaver      = " Manter tela ativa durante uso do blueMSX+ (sem descanso)";
    ls->propPriorityBoost       = " Usar agendador de jogos do Windows (MMCSS) na emulação";
    ls->propScreenshotPng       = " Utilizar o formato PNG para as capturas da tela";  
    ls->propEjectMediaOnExit    = " Ejetar a mídia quando o blueMSX+ encerrar";        // New in 2.8
    ls->propClearHistory        = "Deseja realmente limpar histórico?";
    ls->propOpenRomGB           = "Abrir arquivo rom "; 
    ls->propDefaultRomType      = "Tipo de ROM Padrão:"; 
    ls->propGuessRomType        = "Adivinhar tipo"; 

    ls->propSettDefSlotGB       = "Deslizar e depositar "; 
    ls->propSettDefSlots        = "Inserir cartucho no:"; 
    ls->propSettDefSlot         = " Slot"; 
    ls->propSettDefDrives       = "Inserir disco no:"; 
    ls->propSettDefDrive        = " Drive"; 

    ls->propThemeGB             = "Tema ";
    ls->propTheme               = "Tema";
    ls->propThemeNone           = "Nenhum (somente janela)";
    ls->propMenuBar             = "Barra de menus";
    ls->propMenuBarAlways       = "Sempre visível";
    ls->propMenuBarHover        = "Visível com o ponteiro na borda superior";
    ls->propMenuBarHidden       = "Escondida";
    ls->sysMenuShowMenuBar      = "Mostrar a barra de menus";

    ls->propCdromGB             = "CD-ROM ";         // New in 2.7
    ls->propCdromMethod         = "Método De Acesso:";  // New in 2.7
    ls->propCdromMethodNone     = "Nenhum";            // New in 2.7
    ls->propCdromMethodIoctl    = "IOCTL";           // New in 2.7
    ls->propCdromMethodAspi     = "ASPI";            // New in 2.7
    ls->propCdromDrive          = "Drive:";          // New in 2.7

    ls->propD3DParametersGB         = "Parâmetros ";                // New in 2.9
    ls->propD3DAspectRatioText      = "Proporção";               // New in 2.9
    ls->propD3DScalingFilterText     = "Filtro de escala";
    ls->propD3DExtendBorderColorText    = " Estender cor da borda";   // New in 2.9

    ls->propD3DCroppingGB               = "Corte ";              // New in 2.9
    ls->propD3DCroppingTypeText         = "Tipo de corte:";         // New in 2.9
    ls->propD3DCroppingLeftText         = "Esquerda:";                  // New in 2.9
    ls->propD3DCroppingRightText        = "Direita:";                 // New in 2.9
    ls->propD3DCroppingTopText          = "Cima:";                   // New in 2.9
    ls->propD3DCroppingBottomText       = "Baixo:";                // New in 2.9


    //----------------------
    // Dropdown related lines
    //----------------------

    ls->enumVideoMonColor       = "Cor";
    ls->enumVideoMonGrey        = "Branco e Preto";
    ls->enumVideoMonGreen       = "Verde";
    ls->enumVideoMonAmber       = "Âmbar"; 

    ls->enumVideoTypePAL        = "PAL";
    ls->enumVideoTypeNTSC       = "NTSC e PAL-M";

    ls->enumVideoEmuNone        = "Nenhum";
    ls->enumVideoEmuYc          = "Y/C cable (sharp)";
    ls->enumVideoEmuMonitor     = "Monitor"; 
    ls->enumVideoEmuYcBlur      = "Noisy Y/C cable (sharp)";
    ls->enumVideoEmuComp        = "Composite (blurry)";
    ls->enumVideoEmuCompBlur    = "Noisy Composite (blurry)";
    ls->enumVideoEmuScale2x     = "Escala 2x";
    ls->enumVideoEmuHq2x        = "Hq2x"; 


    ls->enumVideoDrvDirectDrawHW= "DirectDraw HW acel.";
    ls->enumVideoDrvDirectDraw  = "DirectDraw";
    ls->enumVideoDrvGDI         = "GDI";
    ls->enumVideoDrvD3D         = "Direct3D";

    ls->enumVideoFrameskip0     = "Nenhum";
    ls->enumVideoFrameskip1     = "1 frame";
    ls->enumVideoFrameskip2     = "2 frames";
    ls->enumVideoFrameskip3     = "3 frames";
    ls->enumVideoFrameskip4     = "4 frames";
    ls->enumVideoFrameskip5     = "5 frames";

    ls->enumD3DARAuto           = "Auto";           // New in 2.9
    ls->enumD3DARStretch        = "Esticar";        // New in 2.9
    ls->enumD3DARPAL            = "PAL";            // New in 2.9
    ls->enumD3DARNTSC           = "NTSC";           // New in 2.9
    ls->enumD3DAR11             = "1:1";            // New in 2.9
    ls->enumD3DScaleNearest          = "Mais próximo";
    ls->enumD3DScaleBilinear         = "Bilinear";
    ls->enumD3DScaleSharp            = "Bilinear nítido";
    ls->enumD3DScalePrescaled     = "Bilinear (2x prescale)";

    ls->enumD3DCropNone         = "Nenhum";           // New in 2.9
    ls->enumD3DCropMSX1         = "MSX1";           // New in 2.9
    ls->enumD3DCropMSX1Plus8    = "MSX1+8";         // New in 2.9
    ls->enumD3DCropMSX2         = "MSX2";           // New in 2.9
    ls->enumD3DCropMSX2Plus8    = "MSX2+8";         // New in 2.9
    ls->enumD3DCropCustom       = "Personalizado";         // New in 2.9

    ls->enumSoundDrvNone        = "Sem Som";
    ls->enumSoundDrvWMM         = "Driver WMM";
    ls->enumSoundDrvDirectX     = "Driver DirectX";
    ls->enumSoundDrvWasapi      = "Driver WASAPI";

    ls->enumEmuSync1ms          = "Sinc sobre MSX refresh"; 
    ls->enumEmuSyncAuto         = "Auto (rapido)"; 
    ls->enumEmuSyncNone         = "Nenhum"; 
    ls->enumEmuSyncVblank       = "Sinc sobre PC Vertical Blank"; 
    ls->enumEmuAsyncVblank      = "AssíncronoPC Vblank";             

    ls->enumControlsJoyNone     = "Nenhum";
    ls->enumControlsJoyMouse    = "Mouse";
    ls->enumControlsJoyTetris2Dongle = "Tetris 2 Dongle"; 
    ls->enumControlsJoyTMagicKeyDongle = "MagicKey Dongle";             
    ls->enumControlsJoy2Button = "2-button Joystick";                   
    ls->enumControlsJoyGunstick  = "Gun Stick";                         
    ls->enumControlsJoyAsciiLaser="ASCII Plus-X Terminator Laser";      
    ls->enumControlsArkanoidPad  ="Arkanoid Pad";                   // New in 2.7.1
    ls->enumControlsJoyColeco = "ColecoVision Joystick";                

    ls->enumDiskMsx35Dbl9Sect    = "MSX 3.5\" duplo face, 9 sectores";     
    ls->enumDiskMsx35Dbl8Sect    = "MSX 3.5\" duplo face, 8 sectores";     
    ls->enumDiskMsx35Sgl9Sect    = "MSX 3.5\" simples face, 9 sectores";     
    ls->enumDiskMsx35Sgl8Sect    = "MSX 3.5\" simples face, 8 sectores";     
    ls->enumDiskSvi525Dbl        = "SVI-328 5.25\" duplo face";           
    ls->enumDiskSvi525Sgl        = "SVI-328 5.25\" simples face";     
    ls->enumDiskSf3Sgl           = "Sega SF-7000 3\" simples face";           
    ls->enumDiskSize             = "Tamanho do disco";
    ls->enumDiskFormat           = "Formato:";
    ls->enumDiskFormatUnformatted= "Sem formato";


    //----------------------
    // Configuration related lines
    //----------------------

    ls->confTitle               = "blueMSX+ - Editor de Configuração da Maquina";
    ls->confConfigText          = "Configuração";
    ls->confSlotLayout          = "Slot Layout";
    ls->confMemory              = "Memória";
    ls->confChipEmulation       = "Emulação do Chip";
    ls->confChipExtras          = "Extras"; 

    ls->confOpenRom             = "Abrir ROM image"; 
    ls->confSaveTitle           = "blueMSX+ - Salvar Configuração";
    ls->confSaveText            = "Você quer substituir esta configuração da máquina? :";
    ls->confSaveAsTitle         = "Salvar Como"; 
    ls->confSaveAsMachineName   = "Nome da Maquina:";
    ls->confDiscardTitle        = "blueMSX+ - Configuração";
    ls->confExitSaveTitle       = "blueMSX+ - Sair do Editor de Configuração";
    ls->confExitSaveText        = "Voce quer desfazer as alterações da Configuração atual?";

    ls->confSlotLayoutGB        = "Layout do Slot ";
    ls->confSlotExtSlotGB       = "Slots Externos ";
    ls->confBoardGB             = "Sistema "; 
    ls->confBoardText           = "Sistema tipo:"; 
    ls->confSlotPrimary         = "Primário";
    ls->confSlotExpanded        = "Expandido (Quatro sub-slots)";

    ls->confSlotCart            = "Cartucho";
    ls->confSlot                = "Slot"; 
    ls->confSubslot             = "Sub-slot"; 

    ls->confMemAdd               = "Adicionar...";
    ls->confMemEdit              = "Editar...";
    ls->confMemRemove            = "Remover";
    ls->confMemSlot              = "Slot";
    ls->confMemAddresss          = "Endereço";
    ls->confMemType              = "Tipo";
    ls->confMemRomImage          = "Imagem Rom";
    
    ls->confChipVideoGB          = "Video ";
    ls->confChipVideoChip        = "Video Chip:";
    ls->confChipVideoRam         = "Video RAM:";
    ls->confChipSoundGB          = "Som ";
    ls->confChipPsgStereoText    = " PSG Estereo";

    ls->confCmosGB                = "CMOS "; 
    ls->confCmosEnable            = " Ativar CMOS"; 
    ls->confCmosBattery           = " Utilizar uma Bateria Carregada";

    ls->confCpuFreqGB            = "Freqüência CPU "; 
    ls->confZ80FreqText          = "Freqüência Z80:"; 
    ls->confR800FreqText         = "Freqüência R800:"; 
    ls->confFdcGB                = "Controlador do Drive "; 
    ls->confCFdcNumDrivesText    = "Número das Drives:"; 

    ls->confEditMemTitle         = "blueMSX+ - Editar Mapper";
    ls->confEditMemGB            = "Detalhes do Mapper ";
    ls->confEditMemType          = "Tipo:";
    ls->confEditMemFile          = "Arquivo:";
    ls->confEditMemAddress       = "Endereço";
    ls->confEditMemSize          = "Tamanho";
    ls->confEditMemSlot          = "Slot";


    //----------------------
    // Shortcut lines
    //----------------------

    ls->shortcutKey             = "Hotkey"; 
    ls->shortcutDescription     = "Shortcut"; 

    ls->shortcutSaveConfig      = "blueMSX+ - Salvar Configuração";
    ls->shortcutOverwriteConfig = "Você quer  substituir esta configuração da máquina?:";
    ls->shortcutCreateConfig    = "Você quer salvar a nova configuração de atalhos?:";
    ls->shortcutExitConfig      = "blueMSX+ - Sair do Editor de Atalhos";
    ls->shortcutDiscardConfig   = "Voce quer desfazer as alterações da Configuração atual?";
    ls->shortcutSaveConfigAs    = "blueMSX+ - Salvar Configuração de Atalhos Como...";
    ls->shortcutConfigName      = "Nome da Configuração:";
    ls->shortcutNewProfile      = "< Novo Perfil >";
    ls->shortcutConfigTitle     = "blueMSX+ - Editor do Mapa dos Atalhos";
    ls->shortcutAssign          = "Atribuir";
    ls->shortcutPressText       = "Apoiar sobre Tecla(s) :";
    ls->shortcutHotkeyHint      = "(até 3 teclas)";
    ls->keyboardMappedHint      = "(até 3 teclas)";
    ls->shortcutTooltipAlsoBound = "Também atribuído a: ";
    ls->keyboardKeyFormat       = "tecla %s";
    ls->keyconfigResetTab       = "Repor as teclas deste separador";
    ls->shortcutScheme          = "Disposição:";
    ls->shortcutCartInsert1     = "Inserir Cartucho no Slot 1";
    ls->shortcutCartRemove1     = "Remover Cartucho no Slot 1";
    ls->shortcutCartInsert2     = "Inserir Cartucho no Slot 2";
    ls->shortcutCartRemove2     = "Remover Cartucho no Slot 2";
    ls->shortcutSpecialMenu1    = "Mostrar Menu Especial para Cartucho no Slot 1";
    ls->shortcutSpecialMenu2    = "Mostrar Menu Especial para Cartucho no Slot 2";
    ls->shortcutCartAutoReset   = "Reset após inserir cartucho";
    ls->shortcutDiskInsertA     = "Inserir Disco no Drive A";
    ls->shortcutDiskDirInsertA  = "Inserir um diretório como disco A"; 
    ls->shortcutDiskRemoveA     = "Ejetar  Disco no Drive A";
    ls->shortcutDiskChangeA     = "Alterar rapidamente Disco no Drive A";
    ls->shortcutDiskAutoResetA  = "Reset após inserir Disco no Drive A";
    ls->shortcutDiskInsertB     = "Insira Disco no Drive B";
    ls->shortcutDiskDirInsertB  = "Inserir um diretório como disco B"; 
    ls->shortcutDiskRemoveB     = "Ejetar Disco no Drive B";
    ls->shortcutCasInsert       = "Inserir Cassette";
    ls->shortcutCasEject        = "Ejetar Cassette";
    ls->shortcutCasAutorewind   = "Rebobinação automática ou não do cassete";
    ls->shortcutCasReadOnly     = "Cassete em modo leitura somente ou não";
    ls->shortcutCasSetPosition  = "Ajustar Posição";
    ls->shortcutCasRewind       = "Rebobinar Cassette";
    ls->shortcutCasSave         = "Salvar Imagem do Cassette Como...";
    ls->shortcutPrnFormFeed     = "Passagem para a página seguinte"; 
    ls->shortcutCpuStateLoad    = "Carregar Status da CPU";
    ls->shortcutCpuStateSave    = "Salvar Status da CPU";
    ls->shortcutCpuStateQload   = "Carregar rapido Status da CPU";
    ls->shortcutCpuStateQsave   = "Salvar rapido Status da CPU";
    ls->shortcutAudioCapture    = "Começar/parar a captura áudio";
    ls->shortcutScreenshotOrig  = "Salvar Tela";
    ls->shortcutScreenshotSmall = "Pequena captura da tela sem filtro";
    ls->shortcutScreenshotLarge = "Grande captura da tela sem filtro";
    ls->shortcutQuit            = "Sair blueMSX+";
    ls->shortcutRunPause        = "Executar/Pausa Emulação";
    ls->shortcutStop            = "Parar Emulação";
    ls->shortcutResetHard       = "Reset Hardware";
    ls->shortcutResetSoft       = "Reset Software";
    ls->shortcutResetClean      = "Reset Completo";
    ls->shortcutSize1x          = "Definir janela 1x";
    ls->shortcutSize2x          = "Definir janela 2x";
    ls->shortcutSize3x          = "Definir janela 3x";
    ls->shortcutSize4x          = "Definir janela 4x";
    ls->shortcutSize5x          = "Definir janela 5x";
    ls->shortcutSize6x          = "Definir janela 6x";
    ls->shortcutSize7x          = "Definir janela 7x";
    ls->shortcutSize8x          = "Definir janela 8x";
    ls->shortcutSizeFullscreen  = "Passar em modo Tela Cheia";
    ls->shortcutYm2413BackendCycle = "Alternar backend de áudio MSX-MUSIC";
    ls->shortcutY8950BackendCycle  = "Alternar backend de áudio MSX-AUDIO";
    ls->shortcutSizeMinimized   = "Reduzir a Janela"; 
    ls->shortcutToggleFullscren = "Troca de modo Janela/Tela Cheia";
    ls->shortcutMenuBarToggle   = "Mostrar/esconder a barra de menus";
    ls->shortcutVolumeIncrease  = "Aumentar Volume sonoro";
    ls->shortcutVolumeDecrease  = "Diminuir Volume sonoro";
    ls->shortcutVolumeMute      = "Parar Som";
    ls->shortcutVolumeStereo    = "Troca Mono/Estereo";
    ls->shortcutSwitchMsxAudio  = "Impulsionar Botão cartucho MSX-AUDIO";
    ls->shortcutSwitchFront     = "Impulsionar Botão frontal Panasonic";
    ls->shortcutSwitchPause     = "Impulsionar Botao Pause"; 
    ls->shortcutToggleMouseLock = "Conectar/desconectar mouse PC ao MSX";
    ls->shortcutEmuSpeedMax     = "Velocidade Máxima da Emulação";
    ls->shortcutEmuPlayReverse  = "Rebobinar emulação";                     // New in 2.8.3
    ls->shortcutEmuFrameAdvance = "Avançar um quadro";
    ls->shortcutEmuAdvanceToChange = "Avançar até a próxima atualização da tela";
    ls->shortcutEmuBackFrame    = "Recuar um quadro";
    ls->shortcutEmuBackToChange = "Recuar até a atualização anterior da tela";
    ls->shortcutEmuSpeedToggle  = "Troca de Velocidade Máxima da Emulação"; 
    ls->shortcutEmuSpeedNormal  = "Velocidade Normal da Emulação";
    ls->shortcutEmuSpeedInc     = "Aumentar Velocidade da Emulação";
    ls->shortcutEmuSpeedDec     = "Diminuir Velocidade da Emulação";
    ls->shortcutThemeSwitch     = "Troque o tema";
    ls->shortcutShowEmuProp     = "Mostrar Propriedades da Emulação";
    ls->shortcutShowVideoProp   = "Mostrar Propriedades Video";
    ls->shortcutShowAudioProp   = "Mostrar Propriedades de Som";
    ls->shortcutShowCtrlProp    = "Mostrar Propriedades dos Controles";
    ls->shortcutShowEffectsProp = "Mostrar propriedades de efeitos";     // New in 2.9
    ls->shortcutShowSettProp    = "Mostrar Propriedades dos Ajustes";
    ls->shortcutShowPorts       = "Mostrar Propriedades das Portas";
    ls->shortcutShowLanguage    = "Mostrar Diálogo da Língua";
    ls->shortcutShowMachines    = "Mostrar Configuração da Máquina";
    ls->shortcutShowShortcuts   = "Mostrar Configuração de Atalhos";
    ls->shortcutShowKeyboard    = "Mostrar Configuração de Controladores/Teclado"; 
    ls->shortcutShowMixer       = "Mostre Mixer de Audio"; 
    ls->shortcutShowDebugger    = "Mostrar Debugger"; 
    ls->shortcutShowTrainer     = "Mostrar Trainer"; 
    ls->shortcutShowHelp        = "Ver Rubricas da Ajuda";
    ls->shortcutShowAbout       = "Ver Rubrica Sobre blueMSX+";
    ls->shortcutShowFiles       = "Mostrar Propriedades de Arquivos";
    ls->shortcutToggleSpriteEnable = "Mostrar/esconder os sprites";
    ls->shortcutToggleFdcTiming = "Alternar aceleração FDD"; 
    ls->shortcutToggleHddSdBoost = "Alternar aceleração HDD/SD";
    ls->shortcutToggleNoSpriteLimits = "Alternar limitação de sprites";                 // New in 2.9
    ls->shortcutEnableMsxKeyboardQuirk = "Emular peculiaridade do teclado MSX";              // New in 2.9
    ls->shortcutToggleCpuTrace  = "Ativar/Desativar Traço da CPU"; 
    ls->shortcutVideoLoad       = "Replay: Carregar do arquivo";             
    ls->shortcutVideoPlay       = "Replay: Reproduzir última gravação";   
    ls->shortcutVideoRecord     = "Replay: Gravar";              
    ls->shortcutVideoStop       = "Replay: Parar";                
    ls->shortcutVideoRender     = "Replay: Exportar para vídeo";   


    //----------------------
    // Keyboard config lines
    //----------------------

    ls->keyconfigSelectedKey    = "Tecla MSX:"; 
    ls->keyconfigMappedTo       = "Tecla PC :"; 
    ls->keyconfigMappingScheme  = "Configuração do teclado:"; 

    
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

    ls->aboutScrollThanksTo     = "Agradecimentos especiais a: ";
    ls->aboutScrollAndYou       = "e VOCÊ !!!!";
};

#endif
