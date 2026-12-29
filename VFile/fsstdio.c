/****************************************************************************************/
/*  fsstdio.c                                                                           */
/*                                                                                      */
/*  Author: Eli Boling                                                                  */
/*  Description: DOS file system interface                                              */
/*                                                                                      */
/*  The contents of this file are subject to the Genesis3D Public License               */
/*  Version 1.01 (the "License"); you may not use this file except in                   */
/*  compliance with the License. You may obtain a copy of the License at                */
/*  http://www.genesis3d.com                                                            */
/*                                                                                      */
/*  Software distributed under the License is distributed on an "AS IS"                 */
/*  basis, WITHOUT WARRANTY OF ANY KIND, either express or implied.  See                */
/*  the License for the specific language governing rights and limitations              */
/*  under the License.                                                                  */
/*                                                                                      */
/*  The Original Code is Genesis3D, released March 25, 1999.                            */
/*  Genesis3D Version 1.1 released November 15, 1999                                 */
/*  Copyright (C) 1999 WildTangent, Inc. All Rights Reserved           */
/*                                                                                      */
/****************************************************************************************/
//	The files of the computer, by way of the C library. It does what fsdos.c does with Windows
#include	<stdio.h>
#include	<string.h>
#include	<assert.h>
#include	<SDL3/SDL_filesystem.h>

#include	"basetype.h"
#include	"ram.h"

#include	"vfile.h"
#include	"vfile._h"

#include	"fsdos.h"

typedef struct	DosFile
{
	FILE *	Stream;				// NULL for a directory
	char	FullPath[1024];
	int		NamePlace;			// of the file's own name in the path
}	DosFile;

static	geBoolean	BuildFileName(const DosFile *File, const char *Name, char *Buff, int *NamePlace, int MaxLen)
{
	int		DirLength = 0;

	if	(!Name)
		return GE_FALSE;
	if	(File)
	{
		if	(File->Stream)
			return GE_FALSE;
		DirLength = strlen(File->FullPath);
	}
	if	(DirLength + (int)strlen(Name) + 2 > MaxLen)
		return GE_FALSE;

	if	(DirLength != 0)
	{
		memcpy(Buff, File->FullPath, DirLength);
		Buff[DirLength++] = '/';
	}
	strcpy(Buff + DirLength, Name);
	if	(!*Buff)
		strcpy(Buff, ".");
	*NamePlace = DirLength;
	return GE_TRUE;
}

//	Nothing looks for files with the engine

static	void *	GENESISCC FSDos_FinderCreate(geVFile *FS, void *Handle, const char *FileSpec)
{
	return NULL;
}

static	geBoolean	GENESISCC FSDos_FinderGetNextFile(void *Handle)
{
	return GE_FALSE;
}

static	geBoolean	GENESISCC FSDos_FinderGetProperties(void *Handle, geVFile_Properties *Props)
{
	return GE_FALSE;
}

static	void GENESISCC FSDos_FinderDestroy(void *Handle)
{
}

static	void *	GENESISCC FSDos_Open(geVFile *FS, void *Handle, const char *Name, void *Context, unsigned int OpenModeFlags)
{
	DosFile *		NewFile;
	SDL_PathInfo	Info;
	geBoolean		Exists;

	NewFile = geRam_Allocate(sizeof(*NewFile));
	if	(!NewFile)
		return NULL;
	memset(NewFile, 0, sizeof(*NewFile));

	if	(!BuildFileName(Handle, Name, NewFile->FullPath, &NewFile->NamePlace, sizeof(NewFile->FullPath)))
		goto fail;
	Exists = SDL_GetPathInfo(NewFile->FullPath, &Info);

	if	(OpenModeFlags & GE_VFILE_OPEN_DIRECTORY)
	{
		if	(OpenModeFlags & GE_VFILE_OPEN_CREATE)
		{
			if	(Exists || !SDL_CreateDirectory(NewFile->FullPath))
				goto fail;
		}
		else if	(!Exists || Info.type != SDL_PATHTYPE_DIRECTORY)
			goto fail;
	}
	else
	{
		const char *	Mode = "rb";

		if	(OpenModeFlags & GE_VFILE_OPEN_CREATE)
			Mode = "w+b";
		else if	(OpenModeFlags & GE_VFILE_OPEN_UPDATE)
			Mode = "r+b";
		NewFile->Stream = fopen(NewFile->FullPath, Mode);
		if	(!NewFile->Stream)
			goto fail;
	}
	return NewFile;

fail:
	geRam_Free(NewFile);
	return NULL;
}

static	void *	GENESISCC FSDos_OpenNewSystem(geVFile *FS, const char *Name, void *Context, unsigned int OpenModeFlags)
{
	return FSDos_Open(FS, NULL, Name, Context, OpenModeFlags);
}

static	geBoolean	GENESISCC FSDos_UpdateContext(geVFile *FS, void *Handle, void *Context, int ContextSize)
{
	return GE_FALSE;
}

static	void	GENESISCC FSDos_Close(void *Handle)
{
	DosFile *	File = Handle;

	if	(File->Stream)
		fclose(File->Stream);
	geRam_Free(File);
}

static	geBoolean	GENESISCC FSDos_GetS(void *Handle, void *Buff, int MaxLen)
{
	DosFile *	File = Handle;
	char *		p = Buff;
	int			BytesRead, i;

	if	(!File->Stream)
		return GE_FALSE;
	BytesRead = fread(Buff, 1, MaxLen - 1, File->Stream);

	// A line ends with \r, \n or both. Only \n is given
	for	(i = 0; i < BytesRead; i++)
	{
		if	(p[i] == '\r' || p[i] == '\n')
		{
			int	Length = i + 1;

			if	(p[i] == '\r' && Length < BytesRead && p[Length] == '\n')
				Length++;
			p[i] = '\n';
			p[i + 1] = '\0';
			fseek(File->Stream, Length - BytesRead, SEEK_CUR);
			return GE_TRUE;
		}
	}
	return GE_FALSE;
}

static	geBoolean	GENESISCC FSDos_Read(void *Handle, void *Buff, int Count)
{
	DosFile *	File = Handle;

	return File->Stream && fread(Buff, 1, Count, File->Stream) > 0;
}

static	geBoolean	GENESISCC FSDos_Write(void *Handle, const void *Buff, int Count)
{
	DosFile *	File = Handle;

	return File->Stream && (int)fwrite(Buff, 1, Count, File->Stream) == Count;
}

static	geBoolean	GENESISCC FSDos_Seek(void *Handle, int Where, geVFile_Whence Whence)
{
	DosFile *	File = Handle;
	int			From = Whence == GE_VFILE_SEEKCUR ? SEEK_CUR : Whence == GE_VFILE_SEEKEND ? SEEK_END : SEEK_SET;

	return File->Stream && fseek(File->Stream, Where, From) == 0;
}

static	geBoolean	GENESISCC FSDos_Tell(const void *Handle, long *Position)
{
	const DosFile *	File = Handle;

	if	(!File->Stream)
		return GE_FALSE;
	*Position = ftell(File->Stream);
	return *Position != -1L;
}

static	geBoolean	GENESISCC FSDos_Size(const void *Handle, long *Size)
{
	const DosFile *	File = Handle;
	long			Position;

	if	(!FSDos_Tell(Handle, &Position))
		return GE_FALSE;
	fseek(File->Stream, 0, SEEK_END);
	*Size = ftell(File->Stream);
	fseek(File->Stream, Position, SEEK_SET);
	return *Size != -1L;
}

static	geBoolean	GENESISCC FSDos_EOF(const void *Handle)
{
	long	Position, Size;

	return FSDos_Tell(Handle, &Position) && FSDos_Size(Handle, &Size) && Position == Size;
}

static	geBoolean	GENESISCC FSDos_GetProperties(const void *Handle, geVFile_Properties *Properties)
{
	const DosFile *	File = Handle;

	memset(Properties, 0, sizeof(*Properties));
	if	(!File->Stream)
		Properties->AttributeFlags = GE_VFILE_ATTRIB_DIRECTORY;
	else if	(!FSDos_Size(Handle, &Properties->Size))
		return GE_FALSE;
	strcpy(Properties->Name, File->FullPath + File->NamePlace);
	return GE_TRUE;
}

static	geBoolean	GENESISCC FSDos_SetSize(void *Handle, long size)
{
	return GE_FALSE;
}

static	geBoolean	GENESISCC FSDos_SetAttributes(void *Handle, geVFile_Attributes Attributes)
{
	return GE_FALSE;
}

static	geBoolean	GENESISCC FSDos_SetTime(void *Handle, const geVFile_Time *Time)
{
	return GE_FALSE;
}

static	geBoolean	GENESISCC FSDos_SetHints(void *Handle, const geVFile_Hints *Hints)
{
	return GE_FALSE;
}

static	geBoolean	GENESISCC FSDos_FileExists(geVFile *FS, void *Handle, const char *Name)
{
	char	Buff[1024];
	int		NamePlace;

	return BuildFileName(Handle, Name, Buff, &NamePlace, sizeof(Buff)) && SDL_GetPathInfo(Buff, NULL);
}

static	geBoolean	GENESISCC FSDos_Disperse(geVFile *FS, void *Handle, const char *Directory, geBoolean Recursive)
{
	return GE_FALSE;
}

static	geBoolean	GENESISCC FSDos_DeleteFile(geVFile *FS, void *Handle, const char *Name)
{
	char	Buff[1024];
	int		NamePlace;

	return BuildFileName(Handle, Name, Buff, &NamePlace, sizeof(Buff)) && remove(Buff) == 0;
}

static	geBoolean	GENESISCC FSDos_RenameFile(geVFile *FS, void *Handle, const char *Name, const char *NewName)
{
	char	Old[1024], New[1024];
	int		NamePlace;

	return BuildFileName(Handle, Name, Old, &NamePlace, sizeof(Old)) && BuildFileName(Handle, NewName, New, &NamePlace, sizeof(New))
		&& rename(Old, New) == 0;
}

static	geVFile_SystemAPIs	FSDos_APIs =
{
	FSDos_FinderCreate,
	FSDos_FinderGetNextFile,
	FSDos_FinderGetProperties,
	FSDos_FinderDestroy,

	FSDos_OpenNewSystem,
	FSDos_UpdateContext,
	FSDos_Open,
	FSDos_DeleteFile,
	FSDos_RenameFile,
	FSDos_FileExists,
	FSDos_Disperse,
	FSDos_Close,

	FSDos_GetS,
	FSDos_Read,
	FSDos_Write,
	FSDos_Seek,
	FSDos_EOF,
	FSDos_Tell,
	FSDos_Size,

	FSDos_GetProperties,

	FSDos_SetSize,
	FSDos_SetAttributes,
	FSDos_SetTime,
	FSDos_SetHints,
};

const geVFile_SystemAPIs *GENESISCC FSDos_GetAPIs(void)
{
	return &FSDos_APIs;
}

