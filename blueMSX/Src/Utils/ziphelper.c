/*****************************************************************************
** $Source: /cvsroot/bluemsx/blueMSX/Src/Utils/ziphelper.c,v $
**
** $Revision: 1.6 $
**
** $Date: 2008/03/30 21:38:43 $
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
#include "ziphelper.h"

#include "zip.h"
#include "unzip.h"
#include "ctype.h"
#include "ZipFromMem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#ifdef WIN32
#include <direct.h>
#include "Utf8Conv.h"        /* AnyToUtf8 for the propLoad migration helper */
#endif
#include "PacketFileSystem.h"

#if defined(MINGW)
 #define MKDIR(x) mkdir(x)
#elif defined(WIN32)
 #define MKDIR(x) _mkdir(x)
#else
 #define MKDIR(x) mkdir(x,0777)
#endif

static void toLower(char* str) {
    while (*str) {
        *str = tolower(*str);
        str++;
    }
}

#if 1

/* As long as the names SaveState makes for the parts of a state. */
#define MEM_FILENAME_SIZE 64

/* Rewind snapshots taken one after another hold mostly the same bytes, so a part
** is kept in chunks and a chunk equal to the one at the same place in the
** snapshot before is shared, not copied. */
#define MEM_CHUNK_SIZE 1024

typedef struct 
{
    int           refs;
    unsigned char data[MEM_CHUNK_SIZE];
} MemChunk;

typedef struct
{
    char       filename[MEM_FILENAME_SIZE];
    int        refs;        /* zips holding this part */
    int        size;
    int        chunkCount;
    MemChunk** chunks;      /* NULL is a chunk of zeros */
} MemFile;

typedef struct 
{
    char      zipName[32];
    MemFile** memFiles;
    int       count;
    int       capacity;
} MemZipFile;

static MemZipFile** memZipFiles = NULL;
static int memZipFileCount = 0;

/* The zip saved or loaded last is the nearest to what the machine holds, so a
** save compares with the one that was last when it began. */
static MemZipFile* memLastZip;
static MemZipFile* memPrevZip;
static MemZipFile* memSaveZip;

static int memChunkLen(int size, int index)
{
    int len = size - index * MEM_CHUNK_SIZE;
    return len < MEM_CHUNK_SIZE ? len : MEM_CHUNK_SIZE;
}

static void memFileDestroy(MemFile* memFile)
{
    int i;

    if (--memFile->refs > 0)
    {
        return;
    }
    for (i = 0; i < memFile->chunkCount; i++)
    {
        MemChunk* chunk = memFile->chunks[i];
        if (chunk != NULL && --chunk->refs == 0)
        {
            free(chunk);
        }
    }
    free(memFile->chunks);
    free(memFile);
}

static int memChunkIsZero(const unsigned char* data, int len)
{
    static const unsigned char zeros[MEM_CHUNK_SIZE];

    return memcmp(data, zeros, len) == 0;
}

static int memChunkHolds(const MemChunk* chunk, const unsigned char* data, int len)
{
    return chunk != NULL ? memcmp(chunk->data, data, len) == 0 : memChunkIsZero(data, len);
}

static MemFile* memFileCreate(const char* filename, const unsigned char* data, int size, MemFile* prev)
{
    MemFile* memFile;
    int count = (size + MEM_CHUNK_SIZE - 1) / MEM_CHUNK_SIZE;
    int same  = 0;
    int i;

    /* Large parts often do not change at all; one of those shares the part
    ** before as a whole instead of a table of its chunks. */
    if (prev != NULL && prev->size == size)
    {
        while (same < count && memChunkHolds(prev->chunks[same], data + same * MEM_CHUNK_SIZE, memChunkLen(size, same)))
        {
            same++;
        }
        if (same == count)
        {
            prev->refs++;
            return prev;
        }
    }

    memFile = malloc(sizeof(MemFile));
    if (memFile == NULL)
    {
        return NULL;
    }
    strcpy(memFile->filename, filename);
    memFile->refs       = 1;
    memFile->size       = size;
    memFile->chunkCount = count;
    memFile->chunks     = calloc(memFile->chunkCount > 0 ? memFile->chunkCount : 1, sizeof(MemChunk*));
    if (memFile->chunks == NULL)
    {
        free(memFile);
        return NULL;
    }

    for (i = 0; i < memFile->chunkCount; i++)
    {
        const unsigned char* src = data + i * MEM_CHUNK_SIZE;
        int len = memChunkLen(size, i);
        MemChunk* chunk = NULL;

        if (i < same)
        {
            chunk = prev->chunks[i];
            if (chunk != NULL)
            {
                chunk->refs++;
            }
            memFile->chunks[i] = chunk;
            continue;
        }
        /* Only the first len bytes of a chunk are ever read. Past the end of the
        ** part before, its chunk holds bytes never written. */
        if (prev != NULL && i < prev->chunkCount && memChunkLen(prev->size, i) >= len)
        {
            chunk = prev->chunks[i];
        }
        if (chunk != NULL && memcmp(chunk->data, src, len) == 0)
        {
            chunk->refs++;
        }
        else if (memChunkIsZero(src, len))
        {
            chunk = NULL;
        }
        else
        {
            chunk = malloc(sizeof(MemChunk));
            if (chunk == NULL)
            {
                memFileDestroy(memFile);
                return NULL;
            }
            chunk->refs = 1;
            memcpy(chunk->data, src, len);
        }
        memFile->chunks[i] = chunk;
    }
    return memFile;
}

void memZipFileDestroy(MemZipFile* memZipFile)
{
    int i;

    if (memZipFile == NULL)
    {
        return;
    }

    // Remove node
    for (i = 0; i < memZipFileCount; i++)
    {
        if (memZipFiles[i] == memZipFile)
        {
            memZipFiles[i] = NULL;
        }
    }
    if (memLastZip == memZipFile) memLastZip = NULL;
    if (memPrevZip == memZipFile) memPrevZip = NULL;
    if (memSaveZip == memZipFile) memSaveZip = NULL;

    // Delete file contents
    for (i = 0; i < memZipFile->count; i++)
    {
        memFileDestroy(memZipFile->memFiles[i]);
    }
    free(memZipFile->memFiles);
    free(memZipFile);
}

void memZipFileSystemCreate(int maxFiles)
{
    memZipFileCount = maxFiles;
    memZipFiles = (MemZipFile**) calloc(memZipFileCount, sizeof(MemZipFile*));
    memLastZip = NULL;
    memPrevZip = NULL;
    memSaveZip = NULL;
}

void memZipFileSystemDestroy()
{
    int i;

    if (memZipFileCount == 0)
    {
        return;
    }

    for (i = 0; i < memZipFileCount; i++)
    {
        memZipFileDestroy(memZipFiles[i]);
    }
    free(memZipFiles);
    memZipFiles = NULL;

    memZipFileCount = 0;
}

MemZipFile* memZipFileFind(const char* zipName)
{
    int i;
    for (i = 0; i < memZipFileCount; i++)
    {
        if (memZipFiles[i] != NULL && 
            strcmp(memZipFiles[i]->zipName, zipName) == 0)
        {
            return memZipFiles[i];
        }
    }
    return NULL;
}

void memZipFileDelete(const char* zipName)
{
    memZipFileDestroy(memZipFileFind(zipName));
}

int memZipFileExists(const char* zipName)
{
    return memZipFileFind(zipName) != NULL;
}

MemZipFile* memZipFileCreate(const char* zipName)
{
    int i;

    for (i = 0; i < memZipFileCount; i++)
    {
        if (memZipFiles[i] == NULL)
        {
            memZipFiles[i] = malloc(sizeof(MemZipFile));
            if (memZipFiles[i] != NULL) {
                strcpy(memZipFiles[i]->zipName, zipName);
                memZipFiles[i]->memFiles = NULL;
                memZipFiles[i]->count    = 0;
                memZipFiles[i]->capacity = 0;
            }
            return memZipFiles[i];
        }
    }
    return NULL;
}

MemFile* memFileFindInZip(MemZipFile* memZipFile, const char* filename)
{
    if (memZipFile != NULL)
    {
        int i;
        for (i = 0; i < memZipFile->count; i++)
        {
            if (strcmp(memZipFile->memFiles[i]->filename, filename) == 0)
            {
                return memZipFile->memFiles[i];
            }
        }
    }
    return NULL;
}

/* Every save writes its parts in the same order, so the one at the same index
** is nearly always the one asked for. */
static MemFile* memFileFindPrev(int index, const char* filename)
{
    if (memPrevZip != NULL && index < memPrevZip->count &&
        strcmp(memPrevZip->memFiles[index]->filename, filename) == 0)
    {
        return memPrevZip->memFiles[index];
    }
    return memFileFindInZip(memPrevZip, filename);
}

void* memFileLoad(const char* zipName, const char* filename, int* size)
{
    MemZipFile* memZipFile = memZipFileFind(zipName);
    MemFile* memFile = memFileFindInZip(memZipFile, filename);

    if (memZipFile != NULL)
    {
        memLastZip = memZipFile;
    }
    if (memFile != NULL && memFile->size > 0)
    {
        unsigned char* buffer = malloc(memFile->size);
        if (buffer != NULL)
        {
            int i;
            for (i = 0; i < memFile->chunkCount; i++)
            {
                int len = memChunkLen(memFile->size, i);
                if (memFile->chunks[i] != NULL)
                {
                    memcpy(buffer + i * MEM_CHUNK_SIZE, memFile->chunks[i]->data, len);
                }
                else
                {
                    memset(buffer + i * MEM_CHUNK_SIZE, 0, len);
                }
            }
            *size = memFile->size;
            return buffer;
        }
    }
    *size = 0;
    return NULL;
}

int memZipFileRead(const char* zipName, const char* fileName, int offset, void* buffer, int size)
{
    MemFile* memFile = memFileFindInZip(memZipFileFind(zipName), fileName);
    unsigned char* dst = (unsigned char*)buffer;
    int done = 0;

    if (memFile == NULL || offset < 0 || offset >= memFile->size)
    {
        return 0;
    }
    if (size > memFile->size - offset)
    {
        size = memFile->size - offset;
    }
    while (done < size)
    {
        const MemChunk* chunk = memFile->chunks[(offset + done) / MEM_CHUNK_SIZE];
        int at  = (offset + done) % MEM_CHUNK_SIZE;
        int len = MEM_CHUNK_SIZE - at < size - done ? MEM_CHUNK_SIZE - at : size - done;

        if (chunk != NULL)
        {
            memcpy(dst + done, chunk->data + at, len);
        }
        else
        {
            memset(dst + done, 0, len);
        }
        done += len;
    }
    return done;
}

int memFileSave(const char* zipName, const char* filename, int append, void* buffer, int size)
{
    MemZipFile* memZipFile;
    MemFile* prev;
    MemFile* memFile;

    /* A name cut short could match another part's, so the save fails instead. */
    if (strlen(filename) >= MEM_FILENAME_SIZE)
    {
        return 0;
    }

    /* Destroyed first, so a zip saved over its own name compares with nothing. */
    if (!append)
    {
        memZipFileDestroy(memZipFileFind(zipName));
        memPrevZip = memLastZip;
        memSaveZip = memZipFileCreate(zipName);
        memLastZip = memSaveZip;
    }

    memZipFile = memSaveZip;
    if (memZipFile == NULL || strcmp(memZipFile->zipName, zipName) != 0)
    {
        memZipFile = memZipFileFind(zipName);
        if (memZipFile == NULL)
        {
            memZipFile = memZipFileCreate(zipName);
        }
    }

    if (memZipFile == NULL)
    {
        return 0;
    }
    
    if (memZipFile->count == memZipFile->capacity)
    {
        int capacity = memZipFile->capacity > 0 ? memZipFile->capacity * 2 : 64;
        MemFile** memFiles = realloc(memZipFile->memFiles, capacity * sizeof(MemFile*));
        if (memFiles == NULL)
        {
            return 0;
        }
        memZipFile->memFiles = memFiles;
        memZipFile->capacity = capacity;
    }

    prev = memFileFindPrev(memZipFile->count, filename);

    memFile = memFileCreate(filename, (const unsigned char*)buffer, size, prev);
    if (memFile == NULL)
    {
        return 0;
    }

    memZipFile->memFiles[memZipFile->count++] = memFile;

    return 1;
}

#else
//////////////////////////////////////////
// Memory zip files

typedef struct {
    char  filename[32];
    void* data;
    int   size;
    unsigned long compSize;
} MemFile;

typedef struct {
    char    zipName[32];
    MemFile memFile[32];
    int     count;
} MemZipFile;

MemZipFile* memZipFileCreate(const char* zipName)
{
    MemZipFile* zipFile = (MemZipFile*)malloc(sizeof(MemZipFile));
    if (zipFile == NULL) {
        return NULL;
    }
    strcpy(zipFile->zipName, zipName);
    zipFile->count = 0;

    return zipFile;
}

void memZipFileErase(MemZipFile* zipFile)
{
    int i;
    for (i = 0; i < zipFile->count; i++) {
        free(zipFile->memFile[i].data);
    }
    zipFile->count = 0;
}

void memZipFileDestroy(MemZipFile* zipFile)
{
    memZipFileErase(zipFile);
    free(zipFile);
}

void* memZipFileRead(MemZipFile* zipFile, const char* filename, int* size)
{
    int i;
    *size = 0;
    for (i = 0; i < zipFile->count; i++) {
        if (strcmp(filename, zipFile->memFile[i].filename) == 0) {
            if (zipFile->memFile[i].size) {
                unsigned long sz = zipFile->memFile[i].size;
                void* buf = zipUncompress(zipFile->memFile[i].data, zipFile->memFile[i].compSize, &sz);
                if (buf) {
                    *size = (int)sz;
                    return buf;
                }
            }
        }
    }
    return NULL;
}

int memZipFileWrite(MemZipFile* zipFile, const char* filename, void* buffer, int size)
{
    static const int MemFileCount = sizeof(zipFile->memFile) / sizeof(zipFile->memFile[0]);
    unsigned long compSize;
    void* compBuf;
    MemFile* memFile = NULL;
    int i;
    for (i = 0; i < zipFile->count; i++) {
        if (strcmp(filename, zipFile->memFile[i].filename) == 0) {
            memFile = &zipFile->memFile[i];
            free(memFile->data);
        }
    }
    if (memFile == NULL && zipFile->count < MemFileCount) {
        memFile = &zipFile->memFile[zipFile->count++];
    }
    if (memFile == NULL) {
        return 0;
    }

    compBuf = zipCompress(buffer, size, &compSize);
    memFile->data = malloc(compSize);
    memcpy(memFile->data, compBuf, compSize);
    memFile->size = memFile->data ? size : 0;
    memFile->compSize = compSize;
    strcpy(memFile->filename, filename);
    free(compBuf);
    
    return 1;
}

//////////////////////////////////////////
// Memory zip file system


typedef struct {
    MemZipFile** zipFiles;
    int count;
    int maxFiles;
} MemZipFileSystem;

MemZipFileSystem memZipFileSystem;

void memZipFileSystemCreate(int maxFiles)
{
    memZipFileSystem.zipFiles = (MemZipFile**)malloc(maxFiles * sizeof(MemZipFile*));
    memZipFileSystem.count    = 0;
    memZipFileSystem.maxFiles = maxFiles;
}

void memZipFileSystemDestroy()
{
    int i;

    if (memZipFileSystem.zipFiles == NULL) {
        return;
    }

    for (i = 0; i < memZipFileSystem.count; i++) {
        memZipFileDestroy(memZipFileSystem.zipFiles[i]);
    }

    free(memZipFileSystem.zipFiles);
    memZipFileSystem.zipFiles = NULL;
    memZipFileSystem.count = 0;
}

MemZipFile* memZipFileSystemOpen(const char* filename, int create) 
{
    int i;
    for (i = 0; i < memZipFileSystem.count; i++) {
        MemZipFile* zipFile = memZipFileSystem.zipFiles[i];
        if (strcmp(filename, zipFile->zipName) == 0) {
            return zipFile;
        }
    }
    if (create) {
        if (memZipFileSystem.count < memZipFileSystem.maxFiles) {
            MemZipFile* zipFile = memZipFileCreate(filename);
            if (zipFile != NULL) {
                memZipFileSystem.zipFiles[memZipFileSystem.count++] = zipFile;
            }
            return zipFile;
        }
    }
    return NULL;
}

////////////////////////////////////////

void* memFileLoad(const char* zipName, const char* filename, int* size)
{
    MemZipFile* zipFile;

    *size = 0;

    zipFile = memZipFileSystemOpen(zipName, 0);
    if (zipFile == NULL) {
        return NULL;
    }

    return memZipFileRead(zipFile, filename, size);
}

int memFileSave(const char* zipName, const char* filename, int append, void* buffer, int size)
{
    MemZipFile* zipFile = memZipFileSystemOpen(zipName, 1);
    if (zipFile == NULL) {
        return 0;
    }

    if (!append) {
        memZipFileErase(zipFile);
    }

    return memZipFileWrite(zipFile, filename, buffer, size);
}

#endif

/* Makes the named entry the current one; 0 when the zip has no such entry.
** A * and an extension stand for the name of the zip itself, so zipName must
** be a path then, not the data of a cached zip. */
static int zipLocateEntry(unzFile zip, const char* zipName, const char* fileName)
{
    char name[256];
    size_t zipLen = strlen(zipName);
    size_t fileLen = strlen(fileName);

    if (fileName[0] == '*') {
        if (zipLen < 3 || zipLen >= sizeof(name) || fileLen < 4) {
            return 0;
        }
        strcpy(name, zipName);
        memcpy(name + zipLen - 3, fileName + fileLen - 3, 3);
    }
    else {
        if (fileLen >= sizeof(name)) {
            return 0;
        }
        strcpy(name, fileName);
    }

#ifdef __APPLE__
    // Most OS X installs are on a case-insensitive FS
    return unzLocateFile(zip, name, 2) == UNZ_OK;
#else
    return unzLocateFile(zip, name, 1) == UNZ_OK;
#endif
}

/******************************************************************************
*** Description
***     Load a file in a zip file into memory.
***
*** Arguments
***     zipName     - Name of zip file
***     fileName    - Name of file insize zipfile to load
***     size        - Output of size of file
***
*** Return
***     Pointer to allocate memory buffer with file content or NULL on
***     failure.
***
*******************************************************************************
*/
void* _zipLoadFile(const char* zipName, const char* fileName, int* size, zlib_filefunc_def* filefunc)
{
    void* buf;
    unzFile zip;
    unz_file_info info;

    *size = 0;

    zip = unzOpen2(zipName, filefunc);
    if (!zip) {
        return NULL;
    }

    if (!zipLocateEntry(zip, zipName, fileName) || unzOpenCurrentFile(zip) != UNZ_OK) {
        unzClose(zip);
        return NULL;
    }

    unzGetCurrentFileInfo(zip,&info,NULL,0,NULL,0,NULL,0);

    buf = malloc(info.uncompressed_size);
    *size = info.uncompressed_size;

    if (!buf) {
        unzCloseCurrentFile(zip);
        unzClose(zip);
        return NULL;
    }

    unzReadCurrentFile(zip, buf, info.uncompressed_size);
    unzCloseCurrentFile(zip);
    unzClose(zip);

    return buf;
}


const char* zipEntryLeaf(const char* entry)
{
    const char* leaf = entry;

    for (; *entry != 0; entry++) {
        if (*entry == '/' || *entry == '\\') {
            leaf = entry + 1;
        }
    }
    return leaf;
}

void* zipLoadFileByLeaf(const char* zipName, const char* leaf, int* size)
{
    char name[512];
    unz_file_info info;
    unzFile zip;
    void* buf = NULL;
    int found;

    *size = 0;
    zip = unzOpen(zipName);
    if (zip == NULL) {
        return NULL;
    }
    for (found = unzGoToFirstFile(zip); found == UNZ_OK; found = unzGoToNextFile(zip)) {
        if (unzGetCurrentFileInfo(zip, &info, name, sizeof(name) - 1, NULL, 0, NULL, 0) != UNZ_OK) {
            break;
        }
        name[sizeof(name) - 1] = 0;
        if (unzStringFileNameCompare(zipEntryLeaf(name), leaf, 2) != 0) {
            continue;
        }
        if (info.uncompressed_size > 0 && info.uncompressed_size <= 0x7fffffff && unzOpenCurrentFile(zip) == UNZ_OK) {
            buf = malloc(info.uncompressed_size);
            if (buf != NULL && unzReadCurrentFile(zip, buf, info.uncompressed_size) != (int)info.uncompressed_size) {
                free(buf);
                buf = NULL;
            }
            /* The checksum of the entry is checked here. */
            if (unzCloseCurrentFile(zip) != UNZ_OK) {
                free(buf);
                buf = NULL;
            }
            *size = buf != NULL ? (int)info.uncompressed_size : 0;
        }
        break;
    }
    unzClose(zip);
    return buf;
}

/******************************************************************************
*** Description
***     Read cache to speed-up reading multiple files from one zip.
***
******************************************************************************/

static char *cacheData = NULL, cacheFile[512];
static zlib_filefunc_def cacheFilefunc;

void* zipLoadFile(const char* zipName, const char* fileName, int* size)
{
    if (strncmp(zipName, "mem", 3) == 0) {
        return memFileLoad(zipName, fileName, size);
    }
    if( cacheData != NULL && *cacheFile != '\0' && 0==strcmp(cacheFile, zipName) ) {
        return _zipLoadFile(cacheData, fileName, size, &cacheFilefunc);
    }else{
        return _zipLoadFile(zipName, fileName, size, NULL);
    }
}

void zipCacheReadOnlyZip(const char* zipName)
{
    if (zipName != NULL && strncmp(zipName, "mem", 3) == 0) {
        return;
    }

    *cacheFile = '\0';
    if( cacheData != NULL ) {
        free(cacheData);
        cacheData = NULL;
        free_fopen_memfunc(&cacheFilefunc);
    }
    if( zipName != NULL ) {
        FILE *file;
        file = fopen(zipName, "rb");
        if( file != NULL ) {
            unsigned int filesize;
            fseek(file, 0, SEEK_END);
            filesize = ftell(file);
            fill_fopen_memfunc(&cacheFilefunc, filesize);
            fseek(file, 0, SEEK_SET);
            cacheData = malloc(filesize);
            if( cacheData != NULL ) {
                size_t size = fread(cacheData, 1, filesize, file);
                if( size == filesize ) {
                    strcpy(cacheFile, zipName);
                }
            }
            fclose(file);
        }
    }
}


/******************************************************************************
*** Description
***     Load a file in a zip file into memory.
***
*** Arguments
***     zipName     - Name of zip file
***     fileName    - Name of file insize zipfile to save
***     buffer      - Buffer to save
***     size        - Size of buffer to save
***
*******************************************************************************
*/
int zipSaveFile(const char* zipName, const char* fileName, int append, void* buffer, int size)
{
    zipFile zip;
    zip_fileinfo zi;
    int err;

    if (strncmp(zipName, "mem", 3) == 0) {
        return memFileSave(zipName, fileName, append, buffer, size);
    }

    zip = zipOpen(zipName, append ? 2 : 0);
    if (zip == NULL) {
        return 0;
    }

    memset(&zi, 0, sizeof(zi));

    err = zipOpenNewFileInZip(zip, fileName, &zi,
                              NULL, 0, NULL, 0, NULL,
                              Z_DEFLATED, Z_DEFAULT_COMPRESSION);
    if (err == ZIP_OK) {
        err = zipWriteInFileInZip(zip, buffer, size);
    }

    zipClose(zip, NULL);

    return err >= 0;
}

int zipHasFileType(char* zipName, char* ext) {
    char tempName[256];
    char extension[8];
    unzFile zip;
    unz_file_info info;
    int found = 0;
    int status;

    zip = unzOpen(zipName);
    if (!zip) {
        return 0;
    }

    strcpy(extension, ext);
    toLower(extension);

    status = unzGoToFirstFile(zip);
    unzGetCurrentFileInfo(zip,&info,tempName,256,NULL,0,NULL,0);

    while (status == UNZ_OK) {
        unzGetCurrentFileInfo(zip, &info, tempName, 256, NULL, 0, NULL, 0);

        toLower(tempName);
        if (strstr(tempName, extension) != NULL) {
            found = 1;
            break;
        }

        status = unzGoToNextFile(zip);
    }

    unzClose(zip);

    return found;
}

/******************************************************************************
*** Description
***     Checks if a file exists in a zip file.
***
*** Arguments
***     zipName     - Name of zip file
***     fileName    - Name of file insize zipfile to load
***
*** Return
***     1 = file exists, 0 = non existing zip or file in zip does not exists
***     failure.
***
*******************************************************************************
*/
int zipFileExists(const char* zipName, const char* fileName)
{
    unzFile zip;
    int found;

    zip = unzOpen(zipName);
    if (!zip) {
        return 0;
    }

    found = zipLocateEntry(zip, zipName, fileName);
    unzClose(zip);

    return found;
}

/* Whether name is <x>_voice.rom of up to 16 kB in a zip that also has the ROM <x>: the voices
** of that cartridge, not a cartridge. Moves the current entry. */
static int zipEntryIsVoiceRom(unzFile zip, const char* name)
{
    static const char tail[] = "_voice.rom";
    static const char* const exts[] = { ".rom", ".ri", ".mx1", ".mx2" };
    const char* leaf = zipEntryLeaf(name);
    int stem = (int)strlen(leaf) - (int)strlen(tail);
    unz_file_info info;
    int status;

    if (stem <= 0 || unzStringFileNameCompare(leaf + stem, tail, 2) != 0) {
        return 0;
    }
    if (unzLocateFile(zip, name, 1) != UNZ_OK ||
        unzGetCurrentFileInfo(zip, &info, NULL, 0, NULL, 0, NULL, 0) != UNZ_OK || info.uncompressed_size > 0x4000) {
        return 0;
    }
    for (status = unzGoToFirstFile(zip); status == UNZ_OK; status = unzGoToNextFile(zip)) {
        char entry[256];
        char rom[256];
        int e;

        if (unzGetCurrentFileInfo(zip, &info, entry, sizeof(entry), NULL, 0, NULL, 0) != UNZ_OK ||
            info.size_filename >= sizeof(entry)) {
            continue;
        }
        for (e = 0; e < (int)(sizeof(exts) / sizeof(exts[0])); e++) {
            snprintf(rom, sizeof(rom), "%.*s%s", stem, leaf, exts[e]);
            if (unzStringFileNameCompare(zipEntryLeaf(entry), rom, 2) == 0) {
                return 1;
            }
        }
    }
    return 0;
}

/******************************************************************************
*** Description
***     Creates a list of file names inside a zip that matches a given
***     extension. The voice ROM of another ROM in the zip is left out.
***
*** Arguments
***     zipName     - Name of zip file
***     ext         - Extension to check
***     count       - Output for number of matching files in zip file.
***
*** Return
***     1 if files with the given extension exists in the zip file,
***     0 otherwise.
***
*******************************************************************************
*/
char* zipGetFileList(const char* zipName, const char* ext, int* count) {
    char tempName[256];
    char extension[8];
    unzFile zip;
    unz_file_info info;
    char* fileArray = NULL;
    int totalLen = 0;
    int status;

    *count = 0;

    zip = unzOpen(zipName);
    if (!zip) {
        return 0;
    }

    strcpy(extension, ext);
    toLower(extension);

    status = unzGoToFirstFile(zip);

    while (status == UNZ_OK) {
        char tmp[256];

        /* A name that does not fit is left without a terminator, and no entry
        ** with such a name can be loaded. */
        if (unzGetCurrentFileInfo(zip, &info, tempName, sizeof(tempName), NULL, 0, NULL, 0) == UNZ_OK &&
            info.size_filename < sizeof(tempName)) {
            strcpy(tmp, tempName);
            toLower(tmp);
        }
        else {
            tmp[0] = 0;
        }

        if (strstr(tmp, extension) != NULL) {
            int entryLen = (int)strlen(tempName) + 1;
            fileArray = realloc(fileArray, totalLen +  entryLen + 1);
            strcpy(fileArray + totalLen, tempName);
            totalLen += entryLen;
            fileArray[totalLen] = '\0'; // double null termination at end

            *count = *count + 1;
        }

        status = unzGoToNextFile(zip);
    }

    if (strcmp(extension, ".rom") == 0) {
        char* from = fileArray;
        char* to = fileArray;
        int left;

        for (left = *count; left > 0; left--) {
            int len = (int)strlen(from) + 1;

            if (zipEntryIsVoiceRom(zip, from)) {
                *count = *count - 1;
            }
            else {
                memmove(to, from, len);
                to += len;
            }
            from += len;
        }
        if (*count == 0) {
            free(fileArray);
            fileArray = NULL;
        }
        else {
            *to = 0;
        }
    }

    unzClose(zip);

    return fileArray;
}

int zipResolveUtf8EntryName(const char* zipName, const char* utf8Name,
                            char* outRaw, int outSize)
{
#ifdef _WIN32
    /* Sized to match the runtime fileNameInZip slot (PROP_MAXPATH = 512
    ** in Emulator/Properties.h).  Local constant so this file does not
    ** depend on the Emulator headers. */
    enum { ZIPENTRY_MAX = 512 };
    /* One byte of a stored name becomes at most 3 bytes of UTF-8
    ** (half-width katakana, for example), so 4x always holds the name. */
    enum { ZIPENTRY_UTF8_MAX = ZIPENTRY_MAX * 4 };

    unzFile zip;
    unz_file_info info;
    char tempName[ZIPENTRY_MAX];
    int found = 0;

    if (!zipName || !utf8Name || !outRaw || outSize <= 0) {
        return 0;
    }
    if (utf8Name[0] == '\0' || zipName[0] == '\0') {
        return 0;
    }

    zip = unzOpen(zipName);
    if (!zip) {
        return 0;
    }

    if (unzGoToFirstFile(zip) == UNZ_OK) {
        do {
            char entryUtf8[ZIPENTRY_UTF8_MAX];
            int rawLen;

            if (unzGetCurrentFileInfo(zip, &info, tempName, sizeof(tempName),
                                      NULL, 0, NULL, 0) != UNZ_OK) {
                continue;
            }
            /* size_filename is the full on-disk length; skip overflowing
            ** entries (truncated bytes won't match our UTF-8 stored name). */
            if (info.size_filename >= sizeof(tempName)) {
                continue;
            }
            tempName[info.size_filename] = 0;

            AnyToUtf8(tempName, entryUtf8, sizeof(entryUtf8));
            if (strcmp(entryUtf8, utf8Name) != 0) {
                continue;
            }
            /* Found.  Refuse to write past caller's outSize -- caller's
            ** buffer is typically PROP_MAXPATH (= ZIPENTRY_MAX), which
            ** matches the size_filename ceiling we already enforced. */
            rawLen = (int)info.size_filename;
            if (rawLen >= outSize) {
                /* Should not happen in practice given the matched check
                ** above, but never overrun the caller's buffer. */
                break;
            }
            memcpy(outRaw, tempName, (size_t)rawLen);
            outRaw[rawLen] = 0;
            found = 1;
            break;
        } while (unzGoToNextFile(zip) == UNZ_OK);
    }

    unzClose(zip);
    return found;
#else
    /* Non-Windows builds don't have the ACP-vs-UTF-8 mismatch class --
    ** the stored UTF-8 name is what unzLocateFile expects directly. */
    (void)zipName; (void)utf8Name; (void)outRaw; (void)outSize;
    return 0;
#endif
}

/******************************************************************************
*** Description
***     zipExtractCurrentfile - Extracts the current file from the zip
***     zipExtract - Extracts the whole zip file
***
*** Arguments
***     uf        - The zip file
***     overwrite - 1 = overwrite files, 0 = do not overwrite files
***     password  - Optional password for the zip
***
*** Return
***     1 okay,
***     0 failed.
***
*******************************************************************************
*/
#define WRITEBUFFERSIZE 8192

static int makedir(const char *newdir)
{
    char *buffer;
    char *p;
    int len = (int)strlen(newdir);

    if (len <= 0) return 0;

    buffer = (char*)malloc(len+1);
    strcpy(buffer,newdir);

    if (buffer[len-1] == '/') {
        buffer[len-1] = '\0';
    }
    if (MKDIR(buffer) == 0) {
        free(buffer);
        return 1;
    }

    p = buffer+1;
    while (1) {
        char hold;

        while(*p && *p != '\\' && *p != '/') p++;
        hold = *p;
        *p = 0;
        if ((MKDIR(buffer) == -1) && (errno == ENOENT))
        {
            printf("couldn't create directory %s\n",buffer);
            free(buffer);
            return 0;
        }
        if (hold == 0) break;
        *p++ = hold;
    }
    free(buffer);
    return 1;
}

int zipExtractCurrentfile(unzFile uf, int overwrite, const char* password)
{
    char filename_inzip[256];
    char* filename_withoutpath;
    char* p;
    int err=UNZ_OK;
    FILE *fout=NULL;
    void* buf;
    uInt size_buf;

    unz_file_info file_info;
    err = unzGetCurrentFileInfo(uf,&file_info,filename_inzip,sizeof(filename_inzip),NULL,0,NULL,0);

    if( err != UNZ_OK ) {
        printf("error %d with zipfile in unzGetCurrentFileInfo\n",err);
        return 0;
    }

    size_buf = WRITEBUFFERSIZE;
    buf = (void*)malloc(size_buf);

    p = filename_withoutpath = filename_inzip;
    while ((*p) != '\0') {
        if (((*p)=='/') || ((*p)=='\\'))
            filename_withoutpath = p+1;
        p++;
    }

    if ((*filename_withoutpath)=='\0') {
        MKDIR(filename_inzip);
    }else{
        const char* write_filename;
        int skip=0;

        write_filename = filename_inzip;

        err = unzOpenCurrentFilePassword(uf,password);
        if (err!=UNZ_OK) {
            printf("error %d with zipfile in unzOpenCurrentFilePassword\n",err);
        }

        if ((overwrite==0) && (err==UNZ_OK)) {
            FILE* ftestexist = fopen(write_filename,"rb");
            if (ftestexist!=NULL) {
                fclose(ftestexist);
                skip = 1;
            }
        }

        if ((skip==0) && (err==UNZ_OK)) {
            fout=fopen(write_filename,"wb");

            /* some zipfile don't contain directory alone before file */
            if( (fout==NULL) && (filename_withoutpath!=(char*)filename_inzip) ) {
                char c=*(filename_withoutpath-1);
                *(filename_withoutpath-1)='\0';
                makedir(write_filename);
                *(filename_withoutpath-1)=c;
                fout=fopen(write_filename,"wb");
            }

            if( fout == NULL ) {
                printf("error opening %s\n",write_filename);
            }
        }

        if (fout!=NULL)
        {
            printf(" extracting: %s\n",write_filename);
            do {
                err = unzReadCurrentFile(uf,buf,size_buf);
                if( err < 0 ) {
                    printf("error %d with zipfile in unzReadCurrentFile\n",err);
                    break;
                }
                if( err > 0 ) {
                    if (fwrite(buf,err,1,fout)!=1) {
                        printf("error in writing extracted file\n");
                        err=UNZ_ERRNO;
                        break;
                    }
                }
            }while( err > 0 );
            if( fout ) fclose(fout);
        }

        if(err == UNZ_OK) {
            err = unzCloseCurrentFile (uf);
            if( err != UNZ_OK ) {
                printf("error %d with zipfile in unzCloseCurrentFile\n",err);
            }
        }else{
            unzCloseCurrentFile(uf); /* don't lose the error */
        }
    }

    free(buf);
    return 1;
}

int zipExtract(unzFile uf, int overwrite, const char* password,
               ZIP_EXTRACT_CB progress_callback)
{
    uLong i;
    unz_global_info gi;
    int err;

    err = unzGetGlobalInfo(uf,&gi);
    if (err!=UNZ_OK) {
        printf("error %d with zipfile in unzGetGlobalInfo \n",err);
        return 0;
    }

    for (i = 0; i < gi.number_entry; i++)
    {
        if( progress_callback ) {
            progress_callback(gi.number_entry, i);
        }
        if( !zipExtractCurrentfile(uf, overwrite, password) ) {
            return 0;
        }
        if ((i+1) < gi.number_entry)
        {
            err = unzGoToNextFile(uf);
            if (err!=UNZ_OK)
            {
                printf("error %d with zipfile in unzGoToNextFile\n",err);
                return 0;
            }
        }
    }

    return 1;
}

void* zipCompress(void* buffer, int size, unsigned long* retSize)
{
    void* retBuf;

    *retSize = (size * 1001) / 1000 + 12;
    retBuf = malloc(*retSize);

    if (compress(retBuf, retSize, buffer, size) != Z_OK) {
        free(retBuf);
        retBuf = NULL;
    }

    return retBuf;
}

void* zipUncompress(void* buffer, int size, unsigned long* retSize)
{
    void* retBuf = malloc(*retSize);

    if (uncompress(retBuf, retSize, buffer, size) != Z_OK) {
        free(retBuf);
        retBuf = NULL;
    }

    return retBuf;
}
