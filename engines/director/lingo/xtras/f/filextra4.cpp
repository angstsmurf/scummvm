/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/system.h"
#include "common/fs.h"
#include "common/ptr.h"
#include "common/stream.h"

#include "director/director.h"
#include "director/saved-archive.h"
#include "director/util.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/f/filextra4.h"

/**************************************************
 *
 * USED IN:
 * Loewenzahn 1 (D10, v2.0)
 * TKKG 11 / 13 / 14
 * Barbie as the Princess and the Pauper (demo)
 * Oscar the Balloonist Flies into the Mountains
 * Paula en Egipto (FileXtra3)
 *
 **************************************************/

/*
-- xtra FileXtra4
new object me
fx_GetVersion object me
fx_FileOpenDialog object me, string initialFolder, string filtStr, string dlogTitle, Boolean createPrompt, Boolean fileMustExist
fx_FileSaveAsDialog object me, string initialFolder, string filename, string dlogTitle, Boolean overwritePrompt
fx_FileExists object me, string fileName
fx_FileIsLink object me, string fileName
fx_FileRename object me, string oldName, string newName
fx_FileDelete object me, string fileName
fx_FileRecycle object me, string fileName
fx_FileCopy object me, string fromFName, string toFName
fx_FileMove object me, string fromFName, string toFName
fx_FileGetWriteState object me, string fileName
fx_FileSetWriteState object me, string fileName, Boolean writeable
fx_FileGetModDate object me, string fileName
fx_FileGetModNumber object me, string fileName
fx_FileGetSize object me, string fileName
fx_FileGetType object me, string fileName
fx_FileSetType object me, string fileName, string fileType
fx_FileCompare object me, string filename1, string filename2
fx_FileOpenDocument object me, string filename
fx_FilePrintDocument object me, string filename
fx_FileGetAppPath object me, string fileType
fx_FileRunApp object me, string commandLine
fx_LinkCreate object me, string filename, string destPath
fx_LinkResolve object me, string filename
fx_FolderSelectDialog object me, string infoString
fx_FolderGetSpecialPath object me, string folderType
fx_FolderExists object me, string folderName
fx_FolderCreate object me, string folderName
fx_FolderRename object me, string oldFolderName, string newFolderName
fx_FolderDelete object me, string folderName, Boolean recursive
fx_FolderRecycle object me, string folderName
fx_FolderCopy object me, string fromFolderName, string toFolderName, Boolean recursive
fx_FolderMove object me, string fromFolderName, string toFolderName
fx_FolderGetWriteState object me, string folderName
fx_FolderSetWriteState object me, string folderName, Boolean writeable, Boolean recursive
fx_FolderSyncOneWay object me, string fromFolderName, string toFolderName, Boolean recursive, Boolean deleteStrays
fx_FolderSyncBothWays object me, string fromFolderName, string toFolderName, Boolean recursive
fx_FolderToList object me, string folderName
fx_VolumeSelectDialog object me, string infoString
fx_VolumeExists object me, string volumeName
fx_VolumeGetFreeBytes object me, string volumeName
fx_VolumeGetTotalBytes object me, string volumeName
fx_VolumeIsCDROM object me, string volumeName
fx_VolumeIsRemovable object me, string volumeName
fx_VolumeEject object me, string volumeName
fx_VolumesToList object me
fx_ErrorNumber object me
fx_ErrorString object me

FileXtra3 (v3.0 of 30-Oct-2000) has the same methods, without
fx_FileGetModNumber, fx_FolderRename, fx_FolderGetWriteState,
fx_FolderSetWriteState and fx_VolumeSelectDialog.

 */

namespace Director {

const char *FileXtra4Xtra::xlibName = "FileXtra4";
const XlibFileDesc FileXtra4Xtra::fileNames[] = {
	{ "filextra4",   nullptr },
	{ "filextra3",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				FileXtra4Xtra::m_new,		 0, 0,	500 },
	{ "fx_GetVersion",				FileXtra4Xtra::m_fx_GetVersion,		 0, 0,	500 },
	{ "fx_FileOpenDialog",				FileXtra4Xtra::m_fx_FileOpenDialog,		 5, 5,	500 },
	{ "fx_FileSaveAsDialog",				FileXtra4Xtra::m_fx_FileSaveAsDialog,		 4, 4,	500 },
	{ "fx_FileExists",				FileXtra4Xtra::m_fx_FileExists,		 1, 1,	500 },
	{ "fx_FileIsLink",				FileXtra4Xtra::m_fx_FileIsLink,		 1, 1,	500 },
	{ "fx_FileRename",				FileXtra4Xtra::m_fx_FileRename,		 2, 2,	500 },
	{ "fx_FileDelete",				FileXtra4Xtra::m_fx_FileDelete,		 1, 1,	500 },
	{ "fx_FileRecycle",				FileXtra4Xtra::m_fx_FileRecycle,		 1, 1,	500 },
	{ "fx_FileCopy",				FileXtra4Xtra::m_fx_FileCopy,		 2, 2,	500 },
	{ "fx_FileMove",				FileXtra4Xtra::m_fx_FileMove,		 2, 2,	500 },
	{ "fx_FileGetWriteState",				FileXtra4Xtra::m_fx_FileGetWriteState,		 1, 1,	500 },
	{ "fx_FileSetWriteState",				FileXtra4Xtra::m_fx_FileSetWriteState,		 2, 2,	500 },
	{ "fx_FileGetModDate",				FileXtra4Xtra::m_fx_FileGetModDate,		 1, 1,	500 },
	{ "fx_FileGetModNumber",				FileXtra4Xtra::m_fx_FileGetModNumber,		 1, 1,	500 },
	{ "fx_FileGetSize",				FileXtra4Xtra::m_fx_FileGetSize,		 1, 1,	500 },
	{ "fx_FileGetType",				FileXtra4Xtra::m_fx_FileGetType,		 1, 1,	500 },
	{ "fx_FileSetType",				FileXtra4Xtra::m_fx_FileSetType,		 2, 2,	500 },
	{ "fx_FileCompare",				FileXtra4Xtra::m_fx_FileCompare,		 2, 2,	500 },
	{ "fx_FileOpenDocument",				FileXtra4Xtra::m_fx_FileOpenDocument,		 1, 1,	500 },
	{ "fx_FilePrintDocument",				FileXtra4Xtra::m_fx_FilePrintDocument,		 1, 1,	500 },
	{ "fx_FileGetAppPath",				FileXtra4Xtra::m_fx_FileGetAppPath,		 1, 1,	500 },
	{ "fx_FileRunApp",				FileXtra4Xtra::m_fx_FileRunApp,		 1, 1,	500 },
	{ "fx_LinkCreate",				FileXtra4Xtra::m_fx_LinkCreate,		 2, 2,	500 },
	{ "fx_LinkResolve",				FileXtra4Xtra::m_fx_LinkResolve,		 1, 1,	500 },
	{ "fx_FolderSelectDialog",				FileXtra4Xtra::m_fx_FolderSelectDialog,		 1, 1,	500 },
	{ "fx_FolderGetSpecialPath",				FileXtra4Xtra::m_fx_FolderGetSpecialPath,		 1, 1,	500 },
	{ "fx_FolderExists",				FileXtra4Xtra::m_fx_FolderExists,		 1, 1,	500 },
	{ "fx_FolderCreate",				FileXtra4Xtra::m_fx_FolderCreate,		 1, 1,	500 },
	{ "fx_FolderRename",				FileXtra4Xtra::m_fx_FolderRename,		 2, 2,	500 },
	{ "fx_FolderDelete",				FileXtra4Xtra::m_fx_FolderDelete,		 2, 2,	500 },
	{ "fx_FolderRecycle",				FileXtra4Xtra::m_fx_FolderRecycle,		 1, 1,	500 },
	{ "fx_FolderCopy",				FileXtra4Xtra::m_fx_FolderCopy,		 3, 3,	500 },
	{ "fx_FolderMove",				FileXtra4Xtra::m_fx_FolderMove,		 2, 2,	500 },
	{ "fx_FolderGetWriteState",				FileXtra4Xtra::m_fx_FolderGetWriteState,		 1, 1,	500 },
	{ "fx_FolderSetWriteState",				FileXtra4Xtra::m_fx_FolderSetWriteState,		 3, 3,	500 },
	{ "fx_FolderSyncOneWay",				FileXtra4Xtra::m_fx_FolderSyncOneWay,		 4, 4,	500 },
	{ "fx_FolderSyncBothWays",				FileXtra4Xtra::m_fx_FolderSyncBothWays,		 3, 3,	500 },
	{ "fx_FolderToList",				FileXtra4Xtra::m_fx_FolderToList,		 1, 1,	500 },
	{ "fx_VolumeSelectDialog",				FileXtra4Xtra::m_fx_VolumeSelectDialog,		 1, 1,	500 },
	{ "fx_VolumeExists",				FileXtra4Xtra::m_fx_VolumeExists,		 1, 1,	500 },
	{ "fx_VolumeGetFreeBytes",				FileXtra4Xtra::m_fx_VolumeGetFreeBytes,		 1, 1,	500 },
	{ "fx_VolumeGetTotalBytes",				FileXtra4Xtra::m_fx_VolumeGetTotalBytes,		 1, 1,	500 },
	{ "fx_VolumeIsCDROM",				FileXtra4Xtra::m_fx_VolumeIsCDROM,		 1, 1,	500 },
	{ "fx_VolumeIsRemovable",				FileXtra4Xtra::m_fx_VolumeIsRemovable,		 1, 1,	500 },
	{ "fx_VolumeEject",				FileXtra4Xtra::m_fx_VolumeEject,		 1, 1,	500 },
	{ "fx_VolumesToList",				FileXtra4Xtra::m_fx_VolumesToList,		 0, 0,	500 },
	{ "fx_ErrorNumber",				FileXtra4Xtra::m_fx_ErrorNumber,		 0, 0,	500 },
	{ "fx_ErrorString",				FileXtra4Xtra::m_fx_ErrorString,		 0, 0,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {

	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

FileXtra4XtraObject::FileXtra4XtraObject(ObjectType ObjectType) :Object<FileXtra4XtraObject>("FileXtra4") {
	_objType = ObjectType;
}

bool FileXtra4XtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum FileXtra4XtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(FileXtra4Xtra::xlibName);
	warning("FileXtra4Xtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void FileXtra4Xtra::open(ObjectType type, const Common::Path &path) {
	// The library is already in the list of open ones
	const char *name = g_lingo->_openXLibs.contains(xlibName) ? xlibName : "FileXtra3";
    FileXtra4XtraObject::initMethods(xlibMethods);
    FileXtra4XtraObject *xobj = new FileXtra4XtraObject(type);
    if (type == kXtraObj) {
        g_lingo->_openXtras.push_back(name);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
    g_lingo->exposeXObject(name, xobj);
    g_lingo->initBuiltIns(xlibBuiltins);
}

void FileXtra4Xtra::close(ObjectType type) {
    FileXtra4XtraObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();
    g_lingo->_globalvars["FileXtra3"] = Datum();
}

void FileXtra4Xtra::m_new(int nargs) {
	g_lingo->printSTUBWithArglist("FileXtra4Xtra::m_new", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// The result of the last call, for fx_ErrorNumber and fx_ErrorString. The
// numbers and messages come from a disassembly of FileXtra4.x32; the file
// methods were also checked with it in Director 8.5. The messages of the
// Mac-only alias errors -122 to -130 are left out.
enum {
	kFx4NoError = 0,
	kFx4FileNotFound = -7,
	kFx4FileIsFolder = -8,
	kFx4FileCreation = -9,
	kFx4FolderNotFound = -15,
	kFx4FolderIsFile = -16,
	kFx4CopyToSelf = -26,
	kFx4NoFileType = -71,
	kFx4DestFileExists = -91,
	kFx4FileMove = -92,
	kFx4NotALink = -150,
	kFx4NewNameExists = -210
};
static int fx4Error = kFx4NoError;

static const struct {
	int number;
	const char *message;
} fx4Messages[] = {
	{ 0, "Successful completion" },
	{ -7, "File not found" },
	{ -8, "Specified file is actually a folder" },
	{ -9, "File creation failure" },
	{ -10, "File open failure" },
	{ -11, "File write failure" },
	{ -13, "File read failure" },
	{ -14, "Destination volume full" },
	{ -15, "Folder not found" },
	{ -16, "Specified folder is actually a file" },
	{ -17, "Folder creation failure" },
	{ -18, "Could not delete specified folder" },
	{ -19, "Could not retrieve directory ID number" },
	{ -20, "I/O error" },
	{ -21, "Hardware volume lock" },
	{ -22, "Software volume lock" },
	{ -23, "Target directory is locked" },
	{ -26, "Cannot copy a file onto itself" },
	{ -30, "SHGetSpecialFolderLocation() call failed (bummer)" },
	{ -40, "Could not allocate memory for file copy" },
	{ -42, "Could not obtain Finder information for file" },
	{ -44, "Not enough memory to launch application" },
	{ -51, "Specified volume does not exist" },
	{ -52, "Specified volume exists but is not mounted" },
	{ -56, "SHBrowseForFolder failed" },
	{ -57, "SHGetPathFromIDList failed" },
	{ -61, "Specified volume is not a CD-ROM" },
	{ -62, "Specified volume is not removable" },
	{ -63, "Specified volume has open files on it" },
	{ -64, "Problems with Eject() call" },
	{ -65, "Problems with UnmountVol() call" },
	{ -71, "No file type found for specified file" },
	{ -73, "No application associated with specified file type" },
	{ -74, "No \\shell\\open\\command key found for specified file type" },
	{ -75, "No \\shell\\print\\command key found for specified file type" },
	{ -77, "Problems reading desktop database" },
	{ -78, "Unable to find match for specified file type" },
	{ -81, "Specified application was not found; process not created" },
	{ -82, "Cannot unlock media" },
	{ -83, "Cannot eject media" },
	{ -84, "Cannot eject volume" },
	{ -91, "Destination file already exists" },
	{ -92, "FileMove failed" },
	{ -93, "FileRecycle failed" },
	{ -94, "Source and Destination volumes must be the same" },
	{ -95, "Attempt to move into offspring" },
	{ -96, "Destination folder already exists" },
	{ -97, "FolderMove failed" },
	{ -98, "FolderRecycle failed" },
	{ -99, "FolderRename failed" },
	{ -101, "File sizes are different" },
	{ -103, "File two's mod date is newer than file one's" },
	{ -105, "File one's mod date is newer than file two's" },
	{ -140, "Special folder type specified is unknown" },
	{ -141, "FindFolder() system call failed" },
	{ -150, "Specified link file is actually a normal file" },
	{ -152, "Could not read the alias resource" },
	{ -154, "ResolveAlias() failed" },
	{ -155, "Could not resolve alias path" },
	{ -161, "SetPath system call failed" },
	{ -162, "SetDescription system call failed" },
	{ -163, "IPersistFile::Save system call failed" },
	{ -210, "New filename already exists or two paths are different" },
};

static const char *fx4ErrorString(int error) {
	for (auto &it : fx4Messages) {
		if (it.number == error)
			return it.message;
	}
	return "Undetermined error";
}

// Set the error and return 1 for success, 0 for failure
static void fx4Return(int error) {
	fx4Error = error;
	g_lingo->push(Datum(error == kFx4NoError ? 1 : 0));
}

// Where a file the game writes is found again: at its path in the game
// folder if its folder exists there, otherwise by its name alone
static Common::String fx4SaveKey(const Common::String &raw) {
	Common::String name = lastPathComponent(raw, g_director->_dirSeparator);
	Common::String folder = raw.substr(0, raw.size() - name.size());
	if (!folder.empty()) {
		Common::Path path = findPath(folder, true, false, true);
		if (!path.empty())
			return path.join(convertPath(name), '/').toString('/');
	}
	return convertPath(name);
}

static Common::String fx4FirstArg(int nargs) {
	Common::String first;
	for (int i = 0; i < nargs; i++) {
		Datum d = g_lingo->pop();
		if (i == nargs - 1)
			first = d.asString();
	}
	return first;
}

static Common::Path fx4ResolveAbs(const Common::String &raw, bool directory) {
	Common::Path rel = findPath(raw, true, true, directory);
	if (rel.empty())
		return Common::Path();
	Common::Path abs = Common::Path(g_director->getGameDataDir()->getPath());
	abs.appendInPlace(Common::String(g_director->_dirSeparator), g_director->_dirSeparator);
	abs.appendInPlace(rel);
	return abs;
}

// The game folder path of a file, or empty with the error a missing file
// or a folder gives
static Common::Path fx4FindFile(const Common::String &name, int &error) {
	Common::Path path = findPath(name, true, false, false);
	if (!path.empty())
		error = kFx4NoError;
	else
		error = findPath(name, true, false, true).empty() ? kFx4FileNotFound : kFx4FileIsFolder;
	return path;
}

static bool fx4ReadFile(const Common::Path &path, Common::Array<byte> &data) {
	Common::ScopedPtr<Common::SeekableReadStream> in(SearchMan.createReadStreamForMember(path));
	if (!in)
		return false;
	data.resize(in->size());
	return in->read(data.data(), data.size()) == data.size();
}

static int fx4CopyFile(const Common::String &from, const Common::String &to) {
	int error;
	Common::Path fromPath = fx4FindFile(from, error);
	if (error != kFx4NoError)
		return error;
	Common::String key = fx4SaveKey(to);
	if (key.equalsIgnoreCase(fromPath.toString('/')))
		return kFx4CopyToSelf;

	Common::Array<byte> data;
	if (!fx4ReadFile(fromPath, data)) {
		warning("fx4CopyFile(): can't read %s", from.c_str());
		return kFx4FileCreation;
	}
	// An existing file is replaced
	return SavedArchive::get()->saveCopy(key, data.data(), data.size()) ? kFx4NoError : kFx4FileCreation;
}

// Only files the game wrote can go away
static int fx4DeleteFile(const Common::String &name) {
	int error;
	Common::Path path = fx4FindFile(name, error);
	if (error == kFx4NoError && !SavedArchive::get()->removeFile(path.toString('/')))
		warning("fx4DeleteFile(): not deleting the game file %s", name.c_str());
	return error;
}

// Rename or move a file. existsError is for a file that is already there.
static int fx4MoveFile(const Common::String &from, const Common::String &to, int existsError, int moveError) {
	int error;
	fx4FindFile(from, error);
	if (error != kFx4NoError)
		return error;
	if (!findPath(to, true, false, false).empty())
		return existsError;
	if (fx4CopyFile(from, to) != kFx4NoError)
		return moveError;
	return fx4DeleteFile(from);
}

void FileXtra4Xtra::m_fx_GetVersion(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(Common::String("FileXtra 4.0.2 (ScummVM)")));
}
XOBJSTUB(FileXtra4Xtra::m_fx_FileOpenDialog, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FileSaveAsDialog, 0)
void FileXtra4Xtra::m_fx_FileExists(int nargs) {
	int error;
	fx4FindFile(fx4FirstArg(nargs), error);
	fx4Return(error);
}
void FileXtra4Xtra::m_fx_FileIsLink(int nargs) {
	Common::String name = fx4FirstArg(nargs);
	int error;
	fx4FindFile(name, error);
	name.toLowercase();
	if (error == kFx4NoError && !name.contains(".lnk"))
		error = kFx4NotALink;
	fx4Return(error);
}
void FileXtra4Xtra::m_fx_FileRename(int nargs) {
	ARGNUMCHECK(2)
	Common::String to = g_lingo->pop().asString();
	Common::String from = g_lingo->pop().asString();
	fx4Return(fx4MoveFile(from, to, kFx4NewNameExists, -1));
}
void FileXtra4Xtra::m_fx_FileDelete(int nargs) {
	fx4Return(fx4DeleteFile(fx4FirstArg(nargs)));
}
void FileXtra4Xtra::m_fx_FileRecycle(int nargs) {
	fx4Return(fx4DeleteFile(fx4FirstArg(nargs)));
}
void FileXtra4Xtra::m_fx_FileCopy(int nargs) {
	ARGNUMCHECK(2)
	Common::String to = g_lingo->pop().asString();
	Common::String from = g_lingo->pop().asString();
	int error = fx4CopyFile(from, to);
	// A copy that works leaves the last error number as it was
	if (error != kFx4NoError)
		fx4Error = error;
	g_lingo->push(Datum(error == kFx4NoError ? 1 : 0));
}
void FileXtra4Xtra::m_fx_FileMove(int nargs) {
	ARGNUMCHECK(2)
	Common::String to = g_lingo->pop().asString();
	Common::String from = g_lingo->pop().asString();
	fx4Return(fx4MoveFile(from, to, kFx4DestFileExists, kFx4FileMove));
}
void FileXtra4Xtra::m_fx_FileGetWriteState(int nargs) {
	int error;
	fx4FindFile(fx4FirstArg(nargs), error);
	fx4Return(error);
}
void FileXtra4Xtra::m_fx_FileSetWriteState(int nargs) {
	int error;
	fx4FindFile(fx4FirstArg(nargs), error);
	fx4Return(error);
}
XOBJSTUB(FileXtra4Xtra::m_fx_FileGetModDate, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FileGetModNumber, 0)
void FileXtra4Xtra::m_fx_FileGetSize(int nargs) {
	int error;
	Common::Path path = fx4FindFile(fx4FirstArg(nargs), error);
	fx4Error = error;
	double size = 0.0;
	if (error == kFx4NoError) {
		Common::ScopedPtr<Common::SeekableReadStream> in(SearchMan.createReadStreamForMember(path));
		if (in)
			size = in->size();
	}
	g_lingo->push(Datum(size));
}
void FileXtra4Xtra::m_fx_FileGetType(int nargs) {
	Common::String name = fx4FirstArg(nargs);
	Common::String ext;
	for (int i = (int)name.size() - 1; i >= 0; i--) {
		char c = name[i];
		if (c == '\\' || c == '/' || c == ':')
			break;
		if (c == '.') {
			ext = Common::String(name.c_str() + i);
			break;
		}
	}
	fx4Error = ext.empty() ? kFx4NoFileType : kFx4NoError;
	g_lingo->push(Datum(ext));
}
XOBJSTUB(FileXtra4Xtra::m_fx_FileSetType, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FileCompare, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FileOpenDocument, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FilePrintDocument, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FileGetAppPath, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FileRunApp, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_LinkCreate, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_LinkResolve, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FolderSelectDialog, 0)
void FileXtra4Xtra::m_fx_FolderGetSpecialPath(int nargs) {
	g_lingo->dropStack(nargs);
	Common::Path base = g_director->getGameDataDir()->getPath();
	Common::String path = base.toString(g_director->_dirSeparator);
	if (!path.empty() && path.lastChar() != g_director->_dirSeparator)
		path += g_director->_dirSeparator;
	g_lingo->push(Datum(path));
}
void FileXtra4Xtra::m_fx_FolderExists(int nargs) {
	Common::String name = fx4FirstArg(nargs);
	int error = kFx4NoError;
	if (findPath(name, true, true, true).empty())
		error = findPath(name, true, false, false).empty() ? kFx4FolderNotFound : kFx4FolderIsFile;
	fx4Return(error);
}
void FileXtra4Xtra::m_fx_FolderCreate(int nargs) {
	// Nothing to make: saves are found by path, whether the folder exists or not
	g_lingo->dropStack(nargs);
	fx4Return(kFx4NoError);
}
XOBJSTUB(FileXtra4Xtra::m_fx_FolderRename, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FolderDelete, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FolderRecycle, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FolderCopy, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FolderMove, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FolderGetWriteState, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FolderSetWriteState, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FolderSyncOneWay, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_FolderSyncBothWays, 0)
void FileXtra4Xtra::m_fx_FolderToList(int nargs) {
	Common::String name = fx4FirstArg(nargs);

	Datum result;
	result.type = ARRAY;
	result.u.farr = new FArray();

	Common::Path dirPath = fx4ResolveAbs(name, true);
	fx4Error = dirPath.empty() ? kFx4FolderNotFound : kFx4NoError;
	if (!dirPath.empty()) {
		Common::StringArray names;
		Common::FSNode dir(dirPath);
		Common::FSList fslist;
		if (dir.isDirectory() && dir.getChildren(fslist, Common::FSNode::kListAll)) {
			for (auto &node : fslist) {
				Common::String childName = node.getName();
				if (node.isDirectory())
					childName += g_director->_dirSeparator;
				names.push_back(childName);
			}
		}

		// The files the game copied there
		Common::ArchiveMemberList saved;
		SavedArchive::get()->listMatchingMembers(saved, findPath(name, true, true, true).append("/*", '/'), true);
		for (auto &file : saved) {
			Common::String fileName = Common::lastPathComponent(file->getName(), '/');
			bool known = false;
			for (auto &it : names)
				known |= it.equalsIgnoreCase(fileName);
			if (!known)
				names.push_back(fileName);
		}

		// Windows lists them by name
		Common::sort(names.begin(), names.end(), [](const Common::String &a, const Common::String &b) {
			return a.compareToIgnoreCase(b) < 0;
		});
		for (auto &it : names)
			result.u.farr->arr.push_back(Datum(it));
	}
	g_lingo->push(result);
}
XOBJSTUB(FileXtra4Xtra::m_fx_VolumeSelectDialog, 0)
void FileXtra4Xtra::m_fx_VolumeExists(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(1));
}
XOBJSTUB(FileXtra4Xtra::m_fx_VolumeGetFreeBytes, 0)
XOBJSTUB(FileXtra4Xtra::m_fx_VolumeGetTotalBytes, 0)
void FileXtra4Xtra::m_fx_VolumeIsCDROM(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(0));
}
void FileXtra4Xtra::m_fx_VolumeIsRemovable(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(1));
}
XOBJSTUB(FileXtra4Xtra::m_fx_VolumeEject, 0)
void FileXtra4Xtra::m_fx_VolumesToList(int nargs) {
	g_lingo->dropStack(nargs);
	Datum result;
	result.type = ARRAY;
	result.u.farr = new FArray();
	result.u.farr->arr.push_back(Datum(Common::String("c:\\")));
	g_lingo->push(result);
}
void FileXtra4Xtra::m_fx_ErrorNumber(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(fx4Error));
}

void FileXtra4Xtra::m_fx_ErrorString(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(Common::String(fx4ErrorString(fx4Error))));
}

}
