 /***************************************************************************
 * Copyright (C) 2009
 * by Dimok
 *
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any
 * damages arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any
 * purpose, including commercial applications, and to alter it and
 * redistribute it freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you
 * must not claim that you wrote the original software. If you use
 * this software in a product, an acknowledgment in the product
 * documentation would be appreciated but is not required.
 *
 * 2. Altered source versions must be plainly marked as such, and
 * must not be misrepresented as being the original software.
 *
 * 3. This notice may not be removed or altered from any source
 * distribution.
 *
 * fileops.h
 * File operations for the WiiXplorer
 * Handling all the needed file operations
 ***************************************************************************/
#ifndef _FILEOPS_H_
#define _FILEOPS_H_

#include <stdio.h>
#include <gctypes.h>

#ifdef __cplusplus
extern "C" {
#endif

bool CreateSubfolder(const char * fullpath);
bool CheckFile(const char * filepath);
u64 FileSize(const char * filepath);
u64 GetDirectorySize(const char *path);
int LoadFileToMem(const char * filepath, u8 **buffer, u32 *size);
int LoadFileToMemWithProgress(const char *progressText, const char *filePath, u8 **buffer, u32 *size);
int CopyFile(const char * src, const char * dest);
int MoveFile(const char *srcpath, char *destdir);
int CopyDirectory(const char *path, const char *dst);
bool RenameFile(const char * srcpath, const char * destpath);
bool RemoveFile(const char * filepath);
bool RemoveDirectory(const char *path);
//! Write to a temporary file, the existing file is only replaced by CloseSafeFile() if everything was written
FILE *OpenSafeFile(const char *filepath);
bool CloseSafeFile(FILE *f, const char *filepath);
//! Same as CloseSafeFile() for a complete "filepath.tmp" that's already closed
bool ReplaceWithTempFile(const char *filepath);
//! Restore the previous file if replacing it was interrupted
void RestoreSafeFile(const char *filepath);

#ifdef __cplusplus
}
#endif

#endif
