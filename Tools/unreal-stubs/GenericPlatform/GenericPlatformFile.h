// A stand-in for Unreal's GenericPlatform/GenericPlatformFile.h. See CoreMinimal.h in this folder.
// Module: Core

#pragma once

#include "CoreMinimal.h"

class IFileHandle
{
public:
	virtual ~IFileHandle();
	virtual int64 Tell() = 0;
	virtual bool Seek(int64 NewPosition) = 0;
	virtual bool Read(uint8* Destination, int64 BytesToRead) = 0;
	virtual bool Write(const uint8* Source, int64 BytesToWrite) = 0;
	virtual bool Flush(const bool bFullFlush = false) = 0;
	virtual bool Truncate(int64 NewSize) = 0;
	virtual int64 Size();
};

class IPlatformFile
{
public:
	virtual ~IPlatformFile();
	virtual bool FileExists(const TCHAR* Filename) = 0;
	virtual int64 FileSize(const TCHAR* Filename) = 0;
	virtual bool DeleteFile(const TCHAR* Filename) = 0;
	// The new name comes first, the old name second.
	virtual bool MoveFile(const TCHAR* To, const TCHAR* From) = 0;
	virtual IFileHandle* OpenRead(const TCHAR* Filename, bool bAllowWrite = false) = 0;
	virtual IFileHandle* OpenWrite(const TCHAR* Filename, bool bAppend = false, bool bAllowRead = false) = 0;
	virtual bool DirectoryExists(const TCHAR* Directory) = 0;
	virtual bool CreateDirectory(const TCHAR* Directory) = 0;
	virtual bool DeleteDirectory(const TCHAR* Directory) = 0;
	virtual bool CopyFile(const TCHAR* To, const TCHAR* From);
	virtual bool CreateDirectoryTree(const TCHAR* Directory);
	virtual void FindFilesRecursively(TArray<FString>& FoundFiles, const TCHAR* Directory, const TCHAR* FileExtension);
};
