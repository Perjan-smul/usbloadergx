/****************************************************************************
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
 * ZipFile.cpp
 *
 * ZipFile Class
 * for Wii-FileXplorer 2009
 *
 * STILL UNCOMPLETE AND UNDER CONSTRUCTION
 ***************************************************************************/
#include <ogcsys.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <sys/param.h>
#include "prompts/ProgressWindow.h"
#include "FileOperations/fileops.h"
#include "ZipFile.h"
#include "language/gettext.h"
#include "utils/StringTools.h"

ZipFile::ZipFile(const char *filepath)
{
	File = unzOpen(filepath);
	if (File) this->LoadList();
}

ZipFile::~ZipFile()
{
	unzClose(File);
}

bool ZipFile::LoadList()
{
	return true;
}

bool ZipFile::FindFile(const char *file)
{
	if (!File) return false;

	char filename[MAXPATHLEN] = {0};

	int ret = unzGoToFirstFile(File);
	if (ret != UNZ_OK) return false;

	do
	{
		if(unzGetCurrentFileInfo(File, &cur_file_info, filename, sizeof(filename) - 1, NULL, 0, NULL, 0) != UNZ_OK)
			continue;

		const char *realfilename = strrchr(filename, '/');
		if(realfilename)
			realfilename++;
		else
			realfilename = filename;

		if(strcasecmp(realfilename, file) == 0)
			return true;
	}
	while(unzGoToNextFile(File) == UNZ_OK);

	return false;
}

bool ZipFile::FindFilePart(const char *partfilename, std::string &realname)
{
	if (!File) return false;

	char filename[256] = {0};

	int ret = unzGoToFirstFile(File);
	if (ret != UNZ_OK) return false;

	do
	{
		if(unzGetCurrentFileInfo(File, &cur_file_info, filename, sizeof(filename) - 1, NULL, 0, NULL, 0) != UNZ_OK)
			continue;

		if(strcasestr(filename, partfilename) != 0)
		{
			realname.assign(filename);
			return true;
		}
	}
	while(unzGoToNextFile(File) == UNZ_OK);

	return false;
}

bool ZipFile::ExtractAll(const char *dest)
{
	if (!File) return false;

	const u32 blocksize = 1024 * 50;
	u8 *buffer = new (std::nothrow) u8[blocksize];
	if (!buffer) return false;

	bool result = true;
	char writepath[MAXPATHLEN];
	char filename[256] = {0};

	int ret = unzGoToFirstFile(File);
	if (ret != UNZ_OK) result = false;

	ProgressCancelEnable(true);

	for (; ret == UNZ_OK; ret = unzGoToNextFile(File))
	{
		memset(filename, 0, sizeof(filename));
		if (unzGetCurrentFileInfo(File, &cur_file_info, filename, sizeof(filename) - 1, NULL, 0, NULL, 0) != UNZ_OK)
		{
			result = false;
			break;
		}

		// Never write outside of the destination directory
		if (!isSafeArchivePath(filename))
		{
			result = false;
			continue;
		}

		// Directories are created when their files are extracted
		if (filename[strlen(filename) - 1] == '/')
			continue;

		snprintf(writepath, sizeof(writepath), "%s/%s", dest, filename);

		char *pointer = strrchr(writepath, '/');
		*pointer = '\0';
		CreateSubfolder(writepath);
		*pointer = '/';

		if (unzOpenCurrentFile(File) != UNZ_OK)
		{
			result = false;
			continue;
		}

		FILE *pfile = fopen(writepath, "wb");
		if (!pfile)
		{
			unzCloseCurrentFile(File);
			result = false;
			continue;
		}

		u32 uncompressed_size = cur_file_info.uncompressed_size;
		u32 done = 0;
		bool success = false;

		while (!ProgressCanceled())
		{
			ShowProgress(tr( "Extracting files..." ), 0, pointer + 1, done, uncompressed_size, true, false);

			int read = unzReadCurrentFile(File, buffer, blocksize);
			if (read <= 0)
			{
				success = (read == 0 && done == uncompressed_size);
				break;
			}

			if (fwrite(buffer, 1, read, pfile) != (size_t) read)
				break;

			done += read;
		}

		if (fclose(pfile) != 0)
			success = false;
		if (unzCloseCurrentFile(File) != UNZ_OK)
			success = false;

		if (!success)
		{
			// Canceled, damaged zip or a full disk. Don't leave an incomplete file behind
			RemoveFile(writepath);
			result = false;
			break;
		}
	}

	delete[] buffer;

	ProgressStop();
	ProgressCancelEnable(false);

	return result;
}
