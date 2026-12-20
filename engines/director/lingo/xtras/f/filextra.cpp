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
#include "common/savefile.h"

#include "director/director.h"
#include "director/util.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/f/filextra.h"

/**************************************************
 *
 * USED IN:
 * I Spy
 * Loewenzahn 2 / 3 / 4 / 5 / 7 / 8 / Adventskalender / Spielebox
 * TKKG 7 / 8 / 9 / 10
 * Oscar the Balloonist Discovers the Sea
 * Ich sehe was...
 *
 **************************************************/

/*
-- xtra FileXtra
-- FileXtra v2.0.4 of 18-Apr-97 by Kent Kersten
-- Copyright (c) 1996-97 Little Planet Publishing
-- For updates see http://www.littleplanet.com/kent/kent.html
-- Contact the author at kent@littleplanet.com
-- This no-charge Xtra may be freely distributed as long as it is
-- accompanied by its documentation and sample movie.
--
-- Drive Functions --
* DriveExists string driveName
* DrivesToList
* DriveFreeSpace string driveName
* DriveIsCDROM string driveName
--
-- File Functions --
* FileOpenDialog string initialDir, string filtStr, string dlogTitle, Boolean createPrompt, Boolean fileMustExist
* FileSaveAsDialog string initialDir, string filename, string dlogTitle, Boolean overwritePrompt
* FileExists string fileName
* RenameFile string oldName, string newName
* DeleteFile string fileName
* CopyFile string fromFName, string toFName
* GetFileModDate string fileName
--
-- Directory Functions --
* DirectoryExists string dirName
* CreateDirectory string dirName
* DeleteDirectory string dirName
* XDeleteDirectory string dirName
* CopyDirectory string fromDirName, string toDirName
* XCopyDirectory string fromDirName, string toDirName
* DirectoryToList string dirName

 */

namespace Director {

const char *FileXtra::xlibName = "FileXtra";
const XlibFileDesc FileXtra::fileNames[] = {
	{ "filextra",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {

	{ nullptr, nullptr, 0, 0, 0 }
};

// Folders made with CreateDirectory. They only exist here, as the game folder
// is read-only: FileIO keeps every file it writes as a save file, without
// its folder.
static Common::HashMap<Common::String, bool, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> createdDirs;

static Common::String dirKey(const Common::String &dirName) {
	Common::String key = dirName;
	while (key.size() > 1 && key.lastChar() == g_director->_dirSeparator)
		key.deleteLastChar();
	return key;
}

static BuiltinProto xlibBuiltins[] = {
	{ "DriveExists", FileXtra::m_DriveExists, 1, 1, 500, HBLTIN },
	{ "DrivesToList", FileXtra::m_DrivesToList, 0, 0, 500, HBLTIN },
	{ "DriveFreeSpace", FileXtra::m_DriveFreeSpace, 1, 1, 500, HBLTIN },
	{ "DriveIsCDROM", FileXtra::m_DriveIsCDROM, 1, 1, 500, HBLTIN },
	{ "FileOpenDialog", FileXtra::m_FileOpenDialog, 5, 5, 500, HBLTIN },
	{ "FileSaveAsDialog", FileXtra::m_FileSaveAsDialog, 4, 4, 500, HBLTIN },
	{ "FileExists", FileXtra::m_FileExists, 1, 1, 500, HBLTIN },
	{ "RenameFile", FileXtra::m_RenameFile, 2, 2, 500, HBLTIN },
	{ "DeleteFile", FileXtra::m_DeleteFile, 1, 1, 500, HBLTIN },
	{ "CopyFile", FileXtra::m_CopyFile, 2, 2, 500, HBLTIN },
	{ "GetFileModDate", FileXtra::m_GetFileModDate, 1, 1, 500, HBLTIN },
	{ "DirectoryExists", FileXtra::m_DirectoryExists, 1, 1, 500, HBLTIN },
	{ "CreateDirectory", FileXtra::m_CreateDirectory, 1, 1, 500, HBLTIN },
	{ "DeleteDirectory", FileXtra::m_DeleteDirectory, 1, 1, 500, HBLTIN },
	{ "XDeleteDirectory", FileXtra::m_XDeleteDirectory, 1, 1, 500, HBLTIN },
	{ "CopyDirectory", FileXtra::m_CopyDirectory, 2, 2, 500, HBLTIN },
	{ "XCopyDirectory", FileXtra::m_XCopyDirectory, 2, 2, 500, HBLTIN },
	{ "DirectoryToList", FileXtra::m_DirectoryToList, 1, 1, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

FileXtraObject::FileXtraObject(ObjectType ObjectType) :Object<FileXtraObject>("FileXtra") {
	_objType = ObjectType;
}

bool FileXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum FileXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(FileXtra::xlibName);
	warning("FileXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void FileXtra::open(ObjectType type, const Common::Path &path) {
    createdDirs.clear();
    FileXtraObject::initMethods(xlibMethods);
    FileXtraObject *xobj = new FileXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
    g_lingo->exposeXObject(xlibName, xobj);
    g_lingo->initBuiltIns(xlibBuiltins);
}

void FileXtra::close(ObjectType type) {
    FileXtraObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();

}

void FileXtra::m_new(int nargs) {
	g_lingo->printSTUBWithArglist("FileXtra::m_new", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

XOBJSTUB(FileXtra::m_DriveExists, 0)
XOBJSTUB(FileXtra::m_DrivesToList, 0)
XOBJSTUB(FileXtra::m_DriveFreeSpace, 0)
XOBJSTUB(FileXtra::m_DriveIsCDROM, 0)
XOBJSTUB(FileXtra::m_FileOpenDialog, 0)
XOBJSTUB(FileXtra::m_FileSaveAsDialog, 0)
XOBJSTUB(FileXtra::m_RenameFile, 0)
XOBJSTUB(FileXtra::m_CopyFile, 0)
XOBJSTUB(FileXtra::m_GetFileModDate, 0)

// The name of a file written with FileIO, or an empty string if there is none
static Common::String findSavedFile(const Common::String &fileName) {
	Common::String name = saveNameForPath(fileName, g_director->_dirSeparator);
	if (!name.hasSuffixIgnoreCase(".txt"))
		name += ".txt";
	return listOwnSavefiles(name).empty() ? Common::String() : name;
}

// The return values of FileExists and DeleteFile are from the Win16 Xtra
// (T_FXTR02)
void FileXtra::m_FileExists(int nargs) {
	ARGNUMCHECK(1)
	Common::String fileName = g_lingo->pop().asString();

	int result = -7;
	if (fileName.empty())
		result = -51;
	else if (fileName.lastChar() == g_director->_dirSeparator)
		result = -7;
	else if (!findSavedFile(fileName).empty() || !findPath(fileName).empty())
		result = 0;
	else if (createdDirs.contains(dirKey(fileName)) || !findPath(fileName, true, true, true).empty())
		result = -8;
	g_lingo->push(Datum(result));
}

void FileXtra::m_DeleteFile(int nargs) {
	ARGNUMCHECK(1)
	Common::String fileName = g_lingo->pop().asString();

	// Only files written by the game can be deleted
	Common::String saved = fileName.empty() ? Common::String() : findSavedFile(fileName);
	if (saved.empty() || !g_system->getSavefileManager()->removeSavefile(saved)) {
		g_lingo->push(Datum(-5));
		return;
	}
	g_lingo->push(Datum(1));
}

void FileXtra::m_DirectoryExists(int nargs) {
	ARGNUMCHECK(1)
	Common::String dirName = g_lingo->pop().asString();

	if (createdDirs.contains(dirKey(dirName))) {
		g_lingo->push(Datum(0));
		return;
	}

	Common::Path path = findPath(dirName, true, true, true);
	// Checked with the Win16 Xtra (T_FXTR01)
	g_lingo->push(Datum(path.empty() ? -15 : 0));
}

void FileXtra::m_DirectoryToList(int nargs) {
	ARGNUMCHECK(1)
	Common::String dirName = g_lingo->pop().asString();

	// The Xtra makes the list first and ignores errors, so a missing folder
	// gives an empty list.
	Datum result;
	result.type = ARRAY;
	result.u.farr = new FArray();

	if (createdDirs.contains(dirKey(dirName))) {
		Common::String prefix = savePrefix();
		for (auto &file : listOwnSavefiles(prefix + "*")) {
			Common::String name = file.substr(prefix.size());
			// a movie saved over its own file
			if (name.contains('%'))
				continue;
			// FileIO adds .txt to the names of its files
			if (name.hasSuffixIgnoreCase(".txt") && name.findFirstOf('.') != name.size() - 4)
				name = name.substr(0, name.size() - 4);
			result.u.farr->arr.push_back(Datum(name));
		}
		g_lingo->push(result);
		return;
	}

	Common::Path path = findPath(dirName, true, true, true);
	if (path.empty()) {
		warning("FileXtra::m_DirectoryToList(): directory not found: %s", dirName.c_str());
		g_lingo->push(result);
		return;
	}

	Common::Path absPath = Common::Path(g_director->getGameDataDir()->getPath());
	absPath.appendInPlace(Common::String(g_director->_dirSeparator), g_director->_dirSeparator);
	absPath.appendInPlace(path);
	Common::FSNode dir(absPath);
	Common::FSList fslist;
	if (!dir.isDirectory() || !dir.getChildren(fslist, Common::FSNode::kListAll)) {
		g_lingo->push(result);
		return;
	}

	for (auto &node : fslist) {
		Common::String name = node.getName();
		if (node.isDirectory())
			name += g_director->_dirSeparator;
		result.u.farr->arr.push_back(Datum(name));
	}

	g_lingo->push(result);
}

void FileXtra::m_CreateDirectory(int nargs) {
	ARGNUMCHECK(1)
	Common::String dirName = g_lingo->pop().asString();

	// The Xtra gives -17 if Windows can't make the folder
	if (createdDirs.contains(dirKey(dirName)) || !findPath(dirName, true, true, true).empty()) {
		g_lingo->push(Datum(-17));
		return;
	}

	createdDirs[dirKey(dirName)] = true;
	g_lingo->push(Datum(0));
}

XOBJSTUB(FileXtra::m_DeleteDirectory, 0)
XOBJSTUB(FileXtra::m_XDeleteDirectory, 0)
XOBJSTUB(FileXtra::m_CopyDirectory, 0)
XOBJSTUB(FileXtra::m_XCopyDirectory, 0)

}
