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

#include "common/events.h"
#include "common/file.h"
#include "common/hash-str.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/system.h"
#include "director/director.h"
#include "director/saved-archive.h"
#include "director/util.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/d/directos.h"

/**************************************************
 *
 * USED IN:
 * tokimemotypegs-demo-win-ja
 *
 **************************************************/

/*
-- xtra DirectOS
-- DirectOS Xtra(TM) version 3.50
-- Developed by Tomer Berda, Omri Kalinsky and Arnon Ziklik, DirectXtras Inc.
-- Copyright 1997-2003.
new object me
-- General Functions
* dosRegister string serialNumber
* dosGetLastError
-- System Functions
* dosGetVersion
* dosSetSystemDate string NewDate
* dosSetSystemTime string NewTime
* dosGetSystemTimeZone
* dosSetSystemTimeZone integer NewTimeZone, integer ChangeTime
* dosIsSoundCardInstalled
* dosGetDisplay
* dosGetDisplayMode integer DisplayModeNumber
* dosSetDisplay integer Width, integer Height, integer Depth, integer RefreshRate, string Mode
* dosGetPrinter string Info
* dosExitSystem string Action
* dosGetProcessorSpeed
* dosGetVolume string SoundChannel
* dosSetVolume string SoundChannel, integer Volume
* dosRefreshDesktop
* dosEncryptText string Text, string Key
* dosDecryptText string Text, string Key
* dosLaunchApp string App, string State, integer Wait
* dosFindApp string FileType
* dosGetDrives
* dosGetDriveInfo string Drive, string Info
* dosEject string Drive
-- User Interface Functions
* dosSetCursorPos integer XPos, integer YPos
* dosMouseClick string Type
* dosKeyPress integer KeyCode, integer KeyState
* dosBlockInput integer State
* dosGetKeyState integer KeyCode
* dosGetDoubleClickTime
* dosMessageBox string Text, string Caption, string Buttons, string Icon, string DefaultButton
* dosGetWallpaper
* dosSetWallpaper string FileName, string DisplayMode
-- File and Folder Functions
* dosSelectFile string Op, string StartFolder, string FileName, any FileTypes, string Msg
* dosSelectFolder
* dosGetCurrentFolder
* dosSetCurrentFolder string PathName
* dosIsFileExist string FileName
* dosIsFolderExist string FolderName
* dosGetFileDate string FileName, string Info
* dosSetFileDate string FileName, string Info, string Date
* dosGetFileTime string FileName, string Info
* dosSetFileTime string FileName, string Info, string Time
* dosGetFileAttribute string FileName, string Attribute
* dosSetFileAttribute string FileName, string Attribute, integer State
* dosGetFileSize string FileName
* dosGetFileVersion string FileName
* dosMoveFile string SourceFile, string DestFile
* dosCopyFile string SourceFile, string DestFile
* dosDeleteFile string FileName
* dosTrashFile string FileName
* dosCreateFolder string PathName
* dosDeleteFolder string PathName
* dosMoveFolder string SourceFolder, string DestFolder
* dosCopyFolder string SourceFolder, string DestFolder
* dosGetSpecialFolder string Folder
* dosOpenFile string FileName, string State
* dosPrintFile string FileName
* dosEncryptFile string FileName, string EncryptedFileName, string Key
* dosDecryptFile string FileName, string DecryptedFileName, string Key
* dosGetTempFileName
* dosGetFilesInFolder string PathName
* dosGetFoldersInFolder string PathName
* dosSearchFiles string PathName
* dosCreateLink string LinkAt, string LinkTo, string Args, string Folder, string IconLocation, integer HotKey, string State
* dosResolveLink string FileName
* dosReadINI string FileName, string SectionName, string KeyName
* dosWriteINI string FileName, string SectionName, string KeyName, string DataString
* dosDeleteINI string FileName, string SectionName, string KeyName
* dosListSectionsINI string FileName
* dosListKeysINI string FileName, string SectionName
-- Windowing Functions
* dosGetTopWindowIDs
* dosGetAppWindowID
* dosGetWindowName integer WindowID
* dosGetFrontWindowID
* dosSetFrontWindow integer WindowID
* dosIsWindowExist integer WindowID
* dosCloseWindow integer WindowID
* dosGetWindowState integer WindowID, string State
* dosSetWindowState integer WindowID, string State
* dosGetWindowClassName integer WindowID
-- Windowing Functions for Windows Only
* dosGetChildWindowIDs integer WindowID
* dosGetParentWindowID integer WindowID
* dosSetWindowName integer WindowID, string NewName
* dosGetWindowRect integer WindowID
* dosSetWindowRect integer WindowID, integer Left, integer Top, integer Right, integer Bottom
* dosSetWindowZOrderPos integer WindowID, integer InsertAfterWindowID
* dosDisableWindowInput integer WindowID, integer State
* dosIsWindowInputDisabled integer WindowID
-- Windows Only Functions
* dosReadReg string key, string SubKey, string ValueName
* dosWriteReg string key, string SubKey, string ValueName, any Value
* dosDeleteReg string key, string SubKey, string ValueName
* dosKeyListReg string key, string SubKey
* dosValueListReg string key, string SubKey
* dosSetPattern any Pattern
* dosGetScreenSaver
* dosSetScreenSaver string FileName
* dosGetScreenSaverTimeOut
* dosSetScreenSaverTimeOut integer Seconds
* dosGetScreenSaverActive
* dosSetScreenSaverActive integer Active
* dosClipCursor integer Left, integer Top, integer Right, integer Bottom
* dosReleaseCursor
* dosDisableSystemKeys integer State
* dosSetPrinter string Info, any Setting
* dosGetCommandLine
* dosGetShortFileName string FileName
* dosGetLongFileName string FileName
* dosWinHelp string FileName, string Command, string Info
* dosGetEnvironmentVariable string EnvVarName, string Scope
* dosSetEnvironmentVariable string EnvVarName, string Scope, any Values
-- MacOS Only Functions
* dosGetFileType string FileName
* dosSetFileType string FileName, string FileType
* dosGetFileCreator string FileName
* dosSetFileCreator string FileName, string FileCreator
* dosGetGestaltValue string Selector, integer SubInfo
 */

namespace Director {

const char *DirectOSXtra::xlibName = "DirectOS";
const XlibFileDesc DirectOSXtra::fileNames[] = {
	{ "directos",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",	DirectOSXtra::m_new,	0, 0,	800 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "dosRegister",	DirectOSXtra::m_dosRegister,	1, 1,	800,	HBLTIN },
	{ "dosGetLastError",	DirectOSXtra::m_dosGetLastError,	0, 0,	800,	HBLTIN },
	{ "dosGetVersion",	DirectOSXtra::m_dosGetVersion,	0, 0,	800,	HBLTIN },
	{ "dosSetSystemDate",	DirectOSXtra::m_dosSetSystemDate,	1, 1,	800,	HBLTIN },
	{ "dosSetSystemTime",	DirectOSXtra::m_dosSetSystemTime,	1, 1,	800,	HBLTIN },
	{ "dosGetSystemTimeZone",	DirectOSXtra::m_dosGetSystemTimeZone,	0, 0,	800,	HBLTIN },
	{ "dosSetSystemTimeZone",	DirectOSXtra::m_dosSetSystemTimeZone,	2, 2,	800,	HBLTIN },
	{ "dosIsSoundCardInstalled",	DirectOSXtra::m_dosIsSoundCardInstalled,	0, 0,	800,	HBLTIN },
	{ "dosGetDisplay",	DirectOSXtra::m_dosGetDisplay,	0, 0,	800,	HBLTIN },
	{ "dosGetDisplayMode",	DirectOSXtra::m_dosGetDisplayMode,	1, 1,	800,	HBLTIN },
	{ "dosSetDisplay",	DirectOSXtra::m_dosSetDisplay,	4, 5,	800,	HBLTIN },
	{ "dosGetPrinter",	DirectOSXtra::m_dosGetPrinter,	1, 1,	800,	HBLTIN },
	{ "dosExitSystem",	DirectOSXtra::m_dosExitSystem,	1, 1,	800,	HBLTIN },
	{ "dosGetProcessorSpeed",	DirectOSXtra::m_dosGetProcessorSpeed,	0, 0,	800,	HBLTIN },
	{ "dosGetVolume",	DirectOSXtra::m_dosGetVolume,	1, 1,	800,	HBLTIN },
	{ "dosSetVolume",	DirectOSXtra::m_dosSetVolume,	2, 2,	800,	HBLTIN },
	{ "dosRefreshDesktop",	DirectOSXtra::m_dosRefreshDesktop,	0, 0,	800,	HBLTIN },
	{ "dosEncryptText",	DirectOSXtra::m_dosEncryptText,	2, 2,	800,	HBLTIN },
	{ "dosDecryptText",	DirectOSXtra::m_dosDecryptText,	2, 2,	800,	HBLTIN },
	{ "dosLaunchApp",	DirectOSXtra::m_dosLaunchApp,	3, 3,	800,	HBLTIN },
	{ "dosFindApp",	DirectOSXtra::m_dosFindApp,	1, 1,	800,	HBLTIN },
	{ "dosGetDrives",	DirectOSXtra::m_dosGetDrives,	0, 0,	800,	HBLTIN },
	{ "dosGetDriveInfo",	DirectOSXtra::m_dosGetDriveInfo,	2, 2,	800,	HBLTIN },
	{ "dosEject",	DirectOSXtra::m_dosEject,	1, 1,	800,	HBLTIN },
	{ "dosSetCursorPos",	DirectOSXtra::m_dosSetCursorPos,	2, 2,	800,	HBLTIN },
	{ "dosMouseClick",	DirectOSXtra::m_dosMouseClick,	1, 1,	800,	HBLTIN },
	{ "dosKeyPress",	DirectOSXtra::m_dosKeyPress,	2, 2,	800,	HBLTIN },
	{ "dosBlockInput",	DirectOSXtra::m_dosBlockInput,	1, 1,	800,	HBLTIN },
	{ "dosGetKeyState",	DirectOSXtra::m_dosGetKeyState,	1, 1,	800,	HBLTIN },
	{ "dosGetDoubleClickTime",	DirectOSXtra::m_dosGetDoubleClickTime,	0, 0,	800,	HBLTIN },
	{ "dosMessageBox",	DirectOSXtra::m_dosMessageBox,	5, 5,	800,	HBLTIN },
	{ "dosGetWallpaper",	DirectOSXtra::m_dosGetWallpaper,	0, 0,	800,	HBLTIN },
	{ "dosSetWallpaper",	DirectOSXtra::m_dosSetWallpaper,	2, 2,	800,	HBLTIN },
	{ "dosSelectFile",	DirectOSXtra::m_dosSelectFile,	5, 5,	800,	HBLTIN },
	{ "dosSelectFolder",	DirectOSXtra::m_dosSelectFolder,	0, 0,	800,	HBLTIN },
	{ "dosGetCurrentFolder",	DirectOSXtra::m_dosGetCurrentFolder,	0, 0,	800,	HBLTIN },
	{ "dosSetCurrentFolder",	DirectOSXtra::m_dosSetCurrentFolder,	1, 1,	800,	HBLTIN },
	{ "dosIsFileExist",	DirectOSXtra::m_dosIsFileExist,	1, 1,	800,	HBLTIN },
	{ "dosIsFolderExist",	DirectOSXtra::m_dosIsFolderExist,	1, 1,	800,	HBLTIN },
	{ "dosGetFileDate",	DirectOSXtra::m_dosGetFileDate,	2, 2,	800,	HBLTIN },
	{ "dosSetFileDate",	DirectOSXtra::m_dosSetFileDate,	3, 3,	800,	HBLTIN },
	{ "dosGetFileTime",	DirectOSXtra::m_dosGetFileTime,	2, 2,	800,	HBLTIN },
	{ "dosSetFileTime",	DirectOSXtra::m_dosSetFileTime,	3, 3,	800,	HBLTIN },
	{ "dosGetFileAttribute",	DirectOSXtra::m_dosGetFileAttribute,	2, 2,	800,	HBLTIN },
	{ "dosSetFileAttribute",	DirectOSXtra::m_dosSetFileAttribute,	3, 3,	800,	HBLTIN },
	{ "dosGetFileSize",	DirectOSXtra::m_dosGetFileSize,	1, 1,	800,	HBLTIN },
	{ "dosGetFileVersion",	DirectOSXtra::m_dosGetFileVersion,	1, 1,	800,	HBLTIN },
	{ "dosMoveFile",	DirectOSXtra::m_dosMoveFile,	2, 2,	800,	HBLTIN },
	{ "dosCopyFile",	DirectOSXtra::m_dosCopyFile,	2, 2,	800,	HBLTIN },
	{ "dosDeleteFile",	DirectOSXtra::m_dosDeleteFile,	1, 1,	800,	HBLTIN },
	{ "dosTrashFile",	DirectOSXtra::m_dosTrashFile,	1, 1,	800,	HBLTIN },
	{ "dosCreateFolder",	DirectOSXtra::m_dosCreateFolder,	1, 1,	800,	HBLTIN },
	{ "dosDeleteFolder",	DirectOSXtra::m_dosDeleteFolder,	1, 1,	800,	HBLTIN },
	{ "dosMoveFolder",	DirectOSXtra::m_dosMoveFolder,	2, 2,	800,	HBLTIN },
	{ "dosCopyFolder",	DirectOSXtra::m_dosCopyFolder,	2, 2,	800,	HBLTIN },
	{ "dosGetSpecialFolder",	DirectOSXtra::m_dosGetSpecialFolder,	1, 1,	800,	HBLTIN },
	{ "dosOpenFile",	DirectOSXtra::m_dosOpenFile,	2, 2,	800,	HBLTIN },
	{ "dosPrintFile",	DirectOSXtra::m_dosPrintFile,	1, 1,	800,	HBLTIN },
	{ "dosEncryptFile",	DirectOSXtra::m_dosEncryptFile,	3, 3,	800,	HBLTIN },
	{ "dosDecryptFile",	DirectOSXtra::m_dosDecryptFile,	3, 3,	800,	HBLTIN },
	{ "dosGetTempFileName",	DirectOSXtra::m_dosGetTempFileName,	0, 0,	800,	HBLTIN },
	{ "dosGetFilesInFolder",	DirectOSXtra::m_dosGetFilesInFolder,	1, 1,	800,	HBLTIN },
	{ "dosGetFoldersInFolder",	DirectOSXtra::m_dosGetFoldersInFolder,	1, 1,	800,	HBLTIN },
	{ "dosSearchFiles",	DirectOSXtra::m_dosSearchFiles,	1, 1,	800,	HBLTIN },
	{ "dosCreateLink",	DirectOSXtra::m_dosCreateLink,	7, 7,	800,	HBLTIN },
	{ "dosResolveLink",	DirectOSXtra::m_dosResolveLink,	1, 1,	800,	HBLTIN },
	{ "dosReadINI",	DirectOSXtra::m_dosReadINI,	3, 3,	800,	HBLTIN },
	{ "dosWriteINI",	DirectOSXtra::m_dosWriteINI,	4, 4,	800,	HBLTIN },
	{ "dosDeleteINI",	DirectOSXtra::m_dosDeleteINI,	3, 3,	800,	HBLTIN },
	{ "dosListSectionsINI",	DirectOSXtra::m_dosListSectionsINI,	1, 1,	800,	HBLTIN },
	{ "dosListKeysINI",	DirectOSXtra::m_dosListKeysINI,	2, 2,	800,	HBLTIN },
	{ "dosGetTopWindowIDs",	DirectOSXtra::m_dosGetTopWindowIDs,	0, 0,	800,	HBLTIN },
	{ "dosGetAppWindowID",	DirectOSXtra::m_dosGetAppWindowID,	0, 0,	800,	HBLTIN },
	{ "dosGetWindowName",	DirectOSXtra::m_dosGetWindowName,	1, 1,	800,	HBLTIN },
	{ "dosGetFrontWindowID",	DirectOSXtra::m_dosGetFrontWindowID,	0, 0,	800,	HBLTIN },
	{ "dosSetFrontWindow",	DirectOSXtra::m_dosSetFrontWindow,	1, 1,	800,	HBLTIN },
	{ "dosIsWindowExist",	DirectOSXtra::m_dosIsWindowExist,	1, 1,	800,	HBLTIN },
	{ "dosCloseWindow",	DirectOSXtra::m_dosCloseWindow,	1, 1,	800,	HBLTIN },
	{ "dosGetWindowState",	DirectOSXtra::m_dosGetWindowState,	2, 2,	800,	HBLTIN },
	{ "dosSetWindowState",	DirectOSXtra::m_dosSetWindowState,	2, 2,	800,	HBLTIN },
	{ "dosGetWindowClassName",	DirectOSXtra::m_dosGetWindowClassName,	1, 1,	800,	HBLTIN },
	{ "dosGetChildWindowIDs",	DirectOSXtra::m_dosGetChildWindowIDs,	1, 1,	800,	HBLTIN },
	{ "dosGetParentWindowID",	DirectOSXtra::m_dosGetParentWindowID,	1, 1,	800,	HBLTIN },
	{ "dosSetWindowName",	DirectOSXtra::m_dosSetWindowName,	2, 2,	800,	HBLTIN },
	{ "dosGetWindowRect",	DirectOSXtra::m_dosGetWindowRect,	1, 1,	800,	HBLTIN },
	{ "dosSetWindowRect",	DirectOSXtra::m_dosSetWindowRect,	5, 5,	800,	HBLTIN },
	{ "dosSetWindowZOrderPos",	DirectOSXtra::m_dosSetWindowZOrderPos,	2, 2,	800,	HBLTIN },
	{ "dosDisableWindowInput",	DirectOSXtra::m_dosDisableWindowInput,	2, 2,	800,	HBLTIN },
	{ "dosIsWindowInputDisabled",	DirectOSXtra::m_dosIsWindowInputDisabled,	1, 1,	800,	HBLTIN },
	{ "dosReadReg",	DirectOSXtra::m_dosReadReg,	3, 3,	800,	HBLTIN },
	{ "dosWriteReg",	DirectOSXtra::m_dosWriteReg,	4, 4,	800,	HBLTIN },
	{ "dosDeleteReg",	DirectOSXtra::m_dosDeleteReg,	3, 3,	800,	HBLTIN },
	{ "dosKeyListReg",	DirectOSXtra::m_dosKeyListReg,	2, 2,	800,	HBLTIN },
	{ "dosValueListReg",	DirectOSXtra::m_dosValueListReg,	2, 2,	800,	HBLTIN },
	{ "dosSetPattern",	DirectOSXtra::m_dosSetPattern,	1, 1,	800,	HBLTIN },
	{ "dosGetScreenSaver",	DirectOSXtra::m_dosGetScreenSaver,	0, 0,	800,	HBLTIN },
	{ "dosSetScreenSaver",	DirectOSXtra::m_dosSetScreenSaver,	1, 1,	800,	HBLTIN },
	{ "dosGetScreenSaverTimeOut",	DirectOSXtra::m_dosGetScreenSaverTimeOut,	0, 0,	800,	HBLTIN },
	{ "dosSetScreenSaverTimeOut",	DirectOSXtra::m_dosSetScreenSaverTimeOut,	1, 1,	800,	HBLTIN },
	{ "dosGetScreenSaverActive",	DirectOSXtra::m_dosGetScreenSaverActive,	0, 0,	800,	HBLTIN },
	{ "dosSetScreenSaverActive",	DirectOSXtra::m_dosSetScreenSaverActive,	1, 1,	800,	HBLTIN },
	{ "dosClipCursor",	DirectOSXtra::m_dosClipCursor,	4, 4,	800,	HBLTIN },
	{ "dosReleaseCursor",	DirectOSXtra::m_dosReleaseCursor,	0, 0,	800,	HBLTIN },
	{ "dosDisableSystemKeys",	DirectOSXtra::m_dosDisableSystemKeys,	1, 1,	800,	HBLTIN },
	{ "dosSetPrinter",	DirectOSXtra::m_dosSetPrinter,	2, 2,	800,	HBLTIN },
	{ "dosGetCommandLine",	DirectOSXtra::m_dosGetCommandLine,	0, 0,	800,	HBLTIN },
	{ "dosGetShortFileName",	DirectOSXtra::m_dosGetShortFileName,	1, 1,	800,	HBLTIN },
	{ "dosGetLongFileName",	DirectOSXtra::m_dosGetLongFileName,	1, 1,	800,	HBLTIN },
	{ "dosWinHelp",	DirectOSXtra::m_dosWinHelp,	3, 3,	800,	HBLTIN },
	{ "dosGetEnvironmentVariable",	DirectOSXtra::m_dosGetEnvironmentVariable,	2, 2,	800,	HBLTIN },
	{ "dosSetEnvironmentVariable",	DirectOSXtra::m_dosSetEnvironmentVariable,	3, 3,	800,	HBLTIN },
	{ "dosGetFileType",	DirectOSXtra::m_dosGetFileType,	1, 1,	800,	HBLTIN },
	{ "dosSetFileType",	DirectOSXtra::m_dosSetFileType,	2, 2,	800,	HBLTIN },
	{ "dosGetFileCreator",	DirectOSXtra::m_dosGetFileCreator,	1, 1,	800,	HBLTIN },
	{ "dosSetFileCreator",	DirectOSXtra::m_dosSetFileCreator,	2, 2,	800,	HBLTIN },
	{ "dosGetGestaltValue",	DirectOSXtra::m_dosGetGestaltValue,	2, 2,	800,	HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

// What dosGetLastError returns
enum DirectOSError {
	kDosErrorNone			= 0,
	kDosErrorBadSection		= 0x2712,
	kDosErrorBadKey			= 0x2713,
	kDosErrorBadValue		= 0x2714,
	kDosErrorNotFound		= 0x2720,
	kDosErrorOpen			= 0x2724,
	kDosErrorBadIni			= 0x2728,
	kDosErrorNoSection		= 0x2729,
	kDosErrorNoKey			= 0x272a
};

static int g_dosLastError = kDosErrorNone;

// Game files that dosDeleteFile deleted, by save name, until they are written again
typedef Common::HashMap<Common::String, bool, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> DeletedFiles;
static DeletedFiles *g_dosDeletedFiles = nullptr;

// The save that holds what the game wrote to a file. It has the name FileIO
// gives its saves, which end in .txt, as games use both on the same file.
static Common::String dosSaveName(const Common::String &path) {
	Common::String name = saveNameForPath(path, g_director->_dirSeparator);
	return name.hasSuffixIgnoreCase(".txt") ? name : name + ".txt";
}

static Common::SeekableReadStream *dosOpenFile(const Common::String &path) {
	Common::String saveName = dosSaveName(path);
	Common::SaveFileManager *saves = g_system->getSavefileManager();
	if (saves->exists(saveName))
		return saves->openForLoading(saveName);
	if (g_dosDeletedFiles->contains(saveName))
		return nullptr;

	Common::Path resolved = findPath(path);
	if (resolved.empty())
		return nullptr;
	Common::ScopedPtr<Common::File> file(new Common::File());
	if (!file->open(resolved))
		return nullptr;
	return file.release();
}

static bool dosReadFile(const Common::String &path, Common::Array<byte> &data) {
	data.clear();
	Common::ScopedPtr<Common::SeekableReadStream> stream(dosOpenFile(path));
	if (!stream)
		return false;
	data.resize(stream->size());
	return data.empty() || stream->read(data.data(), data.size()) == data.size();
}

static bool dosWriteFile(const Common::String &path, const byte *data, uint32 size) {
	Common::String saveName = dosSaveName(path);
	Common::ScopedPtr<Common::OutSaveFile> file(g_system->getSavefileManager()->openForSaving(saveName, false));
	if (!file)
		return false;
	file->write(data, size);
	file->finalize();
	if (file->err())
		return false;
	g_dosDeletedFiles->erase(saveName);
	// Let FileIO find the file too
	SavedArchive::get()->addFile(saveName);
	return true;
}

// Each byte is rotated by a count taken from the key, which is used backwards
static int dosCryptFile(const Common::String &source, const Common::String &dest, const Common::String &key, bool encrypt) {
	Common::Array<byte> data;
	if (!dosReadFile(source, data))
		return kDosErrorNotFound;

	for (uint i = 0; !key.empty() && i < data.size(); i++) {
		int bits = (key[key.size() - 1 - i % key.size()] & 7) + 1;
		byte b = data[i];
		if (bits == 8)
			b ^= 0xff;
		else if (encrypt)
			b = (b >> bits) | (b << (8 - bits));
		else
			b = (b << bits) | (b >> (8 - bits));
		data[i] = b;
	}
	return dosWriteFile(dest, data.data(), data.size()) ? kDosErrorNone : kDosErrorOpen;
}

// DirectOS reads INI files with code of its own, which is stricter than
// Windows and keeps the order of the sections and keys, but no comments
struct DosIni {
	struct Key {
		Common::String name, value;
	};
	struct Section {
		Common::String name;
		Common::Array<Key> keys;
	};
	Common::Array<Section> sections;

	static void trim(Common::String &s) {
		while (!s.empty() && (s.lastChar() == ' ' || s.lastChar() == '\t'))
			s.deleteLastChar();
		while (!s.empty() && (s.firstChar() == ' ' || s.firstChar() == '\t'))
			s.deleteChar(0);
	}

	bool parse(const Common::Array<byte> &data) {
		uint pos = 0;
		while (pos < data.size()) {
			Common::String line;
			while (pos < data.size() && data[pos] != '\n' && data[pos] != '\r')
				line += (char)data[pos++];
			pos++;
			trim(line);
			if (line.empty() || line[0] == ';')
				continue;
			if (line[0] == '[') {
				size_t end = line.findFirstOf(']');
				if (end == Common::String::npos)
					return false;
				Section section;
				section.name = line.substr(1, end - 1);
				trim(section.name);
				sections.push_back(section);
				continue;
			}
			size_t equals = line.findFirstOf('=');
			if (equals == Common::String::npos || equals == 0 || sections.empty())
				return false;
			Key key;
			key.name = line.substr(0, equals);
			key.value = line.substr(equals + 1);
			trim(key.name);
			trim(key.value);
			sections.back().keys.push_back(key);
		}
		return true;
	}

	Section *findSection(const Common::String &name) {
		for (auto &it : sections) {
			if (it.name.equalsIgnoreCase(name))
				return &it;
		}
		return nullptr;
	}

	static Key *findKey(Section &section, const Common::String &name) {
		for (auto &it : section.keys) {
			if (it.name.equalsIgnoreCase(name))
				return &it;
		}
		return nullptr;
	}

	Common::String write() const {
		Common::String result;
		for (auto &section : sections) {
			result += "[" + section.name + "]\r\n";
			for (auto &key : section.keys)
				result += key.name + "=" + key.value + "\r\n";
		}
		return result;
	}
};

// Files hold text in the platform encoding; Lingo strings are UTF-8
static Common::String toPlatform(const Common::String &s) {
	return Common::U32String(s, Common::kUtf8).encode(g_director->getPlatformEncoding());
}

static bool hasNewline(const Common::String &s) {
	return s.contains('\r') || s.contains('\n');
}

static int dosReadIni(const Common::String &path, const Common::String &section, const Common::String &key, Common::String &value) {
	Common::Array<byte> data;
	if (!dosReadFile(path, data))
		return kDosErrorNotFound;
	DosIni ini;
	if (!ini.parse(data))
		return kDosErrorBadIni;
	DosIni::Section *s = ini.findSection(section);
	if (!s)
		return kDosErrorNoSection;
	DosIni::Key *k = DosIni::findKey(*s, key);
	if (!k)
		return kDosErrorNoKey;
	value = k->value;
	return kDosErrorNone;
}

static int dosWriteIni(const Common::String &path, const Common::String &section, const Common::String &key, const Common::String &value) {
	if (section.empty() || section.contains(']') || hasNewline(section))
		return kDosErrorBadSection;
	if (key.empty() || key[0] == '[' || key.contains('=') || hasNewline(key))
		return kDosErrorBadKey;
	if (hasNewline(value))
		return kDosErrorBadValue;

	// A missing file is created
	Common::Array<byte> data;
	dosReadFile(path, data);
	DosIni ini;
	if (!ini.parse(data))
		return kDosErrorBadIni;
	DosIni::Section *s = ini.findSection(section);
	if (!s) {
		DosIni::Section added;
		added.name = section;
		ini.sections.push_back(added);
		s = &ini.sections.back();
	}
	DosIni::Key *k = DosIni::findKey(*s, key);
	if (k) {
		k->value = value;
	} else {
		DosIni::Key added;
		added.name = key;
		added.value = value;
		s->keys.push_back(added);
	}
	Common::String text = ini.write();
	return dosWriteFile(path, (const byte *)text.c_str(), text.size()) ? kDosErrorNone : kDosErrorOpen;
}

// Most methods return whether they succeeded, and keep the error for dosGetLastError
static void pushResult(int error) {
	g_dosLastError = error;
	g_lingo->push(Datum((int)(error == kDosErrorNone)));
}

DirectOSXtraObject::DirectOSXtraObject(ObjectType ObjectType) :Object<DirectOSXtraObject>("DirectOS") {
	_objType = ObjectType;
}

bool DirectOSXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum DirectOSXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(DirectOSXtra::xlibName);
	warning("DirectOSXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void DirectOSXtra::open(ObjectType type, const Common::Path &path) {
	delete g_dosDeletedFiles;
	g_dosDeletedFiles = new DeletedFiles();
	DirectOSXtraObject::initMethods(xlibMethods);
	DirectOSXtraObject *xobj = new DirectOSXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void DirectOSXtra::close(ObjectType type) {
	DirectOSXtraObject::cleanupMethods();
	delete g_dosDeletedFiles;
	g_dosDeletedFiles = nullptr;
	g_lingo->_globalvars[xlibName] = Datum();
}

void DirectOSXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Every serial number is accepted
void DirectOSXtra::m_dosRegister(int nargs) {
	g_lingo->dropStack(nargs);
	pushResult(kDosErrorNone);
}

void DirectOSXtra::m_dosGetLastError(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(g_dosLastError));
}

void DirectOSXtra::m_dosEncryptFile(int nargs) {
	ARGNUMCHECK(3);
	Common::String key = toPlatform(g_lingo->pop().asString());
	Common::String dest = g_lingo->pop().asString();
	Common::String source = g_lingo->pop().asString();
	pushResult(dosCryptFile(source, dest, key, true));
}

void DirectOSXtra::m_dosDecryptFile(int nargs) {
	ARGNUMCHECK(3);
	Common::String key = toPlatform(g_lingo->pop().asString());
	Common::String dest = g_lingo->pop().asString();
	Common::String source = g_lingo->pop().asString();
	pushResult(dosCryptFile(source, dest, key, false));
}

void DirectOSXtra::m_dosIsFileExist(int nargs) {
	ARGNUMCHECK(1);
	Common::ScopedPtr<Common::SeekableReadStream> stream(dosOpenFile(g_lingo->pop().asString()));
	g_dosLastError = kDosErrorNone;
	g_lingo->push(Datum((int)(stream.get() != nullptr)));
}

void DirectOSXtra::m_dosDeleteFile(int nargs) {
	ARGNUMCHECK(1);
	Common::String path = g_lingo->pop().asString();
	Common::ScopedPtr<Common::SeekableReadStream> stream(dosOpenFile(path));
	if (!stream) {
		pushResult(kDosErrorNotFound);
		return;
	}
	stream.reset();

	// Only what the game wrote is deleted for real. A file of the game
	// itself is hidden from the other methods for the session.
	Common::String saveName = dosSaveName(path);
	if (g_system->getSavefileManager()->exists(saveName))
		g_system->getSavefileManager()->removeSavefile(saveName);
	(*g_dosDeletedFiles)[saveName] = true;
	pushResult(kDosErrorNone);
}

void DirectOSXtra::m_dosReadINI(int nargs) {
	ARGNUMCHECK(3);
	Common::String key = toPlatform(g_lingo->pop().asString());
	Common::String section = toPlatform(g_lingo->pop().asString());
	Common::String path = g_lingo->pop().asString();
	Common::String value;
	g_dosLastError = dosReadIni(path, section, key, value);
	g_lingo->push(Datum(Common::U32String(value, g_director->getPlatformEncoding()).encode(Common::kUtf8)));
}

void DirectOSXtra::m_dosWriteINI(int nargs) {
	ARGNUMCHECK(4);
	Common::String value = toPlatform(g_lingo->pop().asString());
	Common::String key = toPlatform(g_lingo->pop().asString());
	Common::String section = toPlatform(g_lingo->pop().asString());
	Common::String path = g_lingo->pop().asString();
	pushResult(dosWriteIni(path, section, key, value));
}

// A list of the width, height and colour depth of the screen
void DirectOSXtra::m_dosGetDisplay(int nargs) {
	g_lingo->dropStack(nargs);
	Datum display;
	display.type = ARRAY;
	display.u.farr = new FArray;
	display.u.farr->arr.push_back(Datum(g_system->getWidth()));
	display.u.farr->arr.push_back(Datum(g_system->getHeight()));
	display.u.farr->arr.push_back(Datum((int)g_director->_colorDepth));
	g_dosLastError = kDosErrorNone;
	g_lingo->push(display);
}

// The screen is always as large as the movie needs, so every mode is accepted.
// The refresh rate came after version 2.01.
void DirectOSXtra::m_dosSetDisplay(int nargs) {
	g_lingo->dropStack(nargs);
	pushResult(kDosErrorNone);
}

void DirectOSXtra::m_dosGetDriveInfo(int nargs) {
	ARGNUMCHECK(2);
	Common::String info = g_lingo->pop().asString();
	Common::String drive = g_lingo->pop().asString();
	g_dosLastError = kDosErrorNone;
	if (info.equalsIgnoreCase("type")) {
		// The game runs as if installed on the hard disk
		g_lingo->push(Datum("Fixed"));
		return;
	}
	warning("STUB: DirectOSXtra::m_dosGetDriveInfo: '%s' of drive '%s'", info.c_str(), drive.c_str());
	g_lingo->push(Datum(""));
}

void DirectOSXtra::m_dosSetCursorPos(int nargs) {
	ARGNUMCHECK(2);
	int y = g_lingo->pop().asInt();
	int x = g_lingo->pop().asInt();
	g_system->warpMouse(x, y);

	Common::Event event;
	event.type = Common::EVENT_MOUSEMOVE;
	event.mouse = Common::Point(x, y);
	g_system->getEventManager()->pushEvent(event);
	pushResult(kDosErrorNone);
}

// The click is queued, like Windows does: Lingo gets it after this handler
void DirectOSXtra::m_dosMouseClick(int nargs) {
	ARGNUMCHECK(1);
	static const struct {
		const char *name;
		Common::EventType type;
	} clicks[] = {
		{ "left down",		Common::EVENT_LBUTTONDOWN },
		{ "left up",		Common::EVENT_LBUTTONUP },
		{ "right down",		Common::EVENT_RBUTTONDOWN },
		{ "right up",		Common::EVENT_RBUTTONUP },
		{ "middle down",	Common::EVENT_MBUTTONDOWN },
		{ "middle up",		Common::EVENT_MBUTTONUP }
	};
	Common::String type = g_lingo->pop().asString();
	for (auto &it : clicks) {
		if (!type.equalsIgnoreCase(it.name))
			continue;
		Common::Event event;
		event.type = it.type;
		event.mouse = g_system->getEventManager()->getMousePos();
		g_system->getEventManager()->pushEvent(event);
		break;
	}
	pushResult(kDosErrorNone);
}

XOBJSTUB(DirectOSXtra::m_dosGetVersion, 0)
XOBJSTUB(DirectOSXtra::m_dosSetSystemDate, 0)
XOBJSTUB(DirectOSXtra::m_dosSetSystemTime, 0)
XOBJSTUB(DirectOSXtra::m_dosGetSystemTimeZone, 0)
XOBJSTUB(DirectOSXtra::m_dosSetSystemTimeZone, 0)
XOBJSTUB(DirectOSXtra::m_dosIsSoundCardInstalled, 0)
XOBJSTUB(DirectOSXtra::m_dosGetDisplayMode, 0)
XOBJSTUB(DirectOSXtra::m_dosGetPrinter, 0)
XOBJSTUB(DirectOSXtra::m_dosExitSystem, 0)
XOBJSTUB(DirectOSXtra::m_dosGetProcessorSpeed, 0)
XOBJSTUB(DirectOSXtra::m_dosGetVolume, 0)
XOBJSTUB(DirectOSXtra::m_dosSetVolume, 0)
XOBJSTUB(DirectOSXtra::m_dosRefreshDesktop, 0)
XOBJSTUB(DirectOSXtra::m_dosEncryptText, 0)
XOBJSTUB(DirectOSXtra::m_dosDecryptText, 0)
XOBJSTUB(DirectOSXtra::m_dosLaunchApp, 0)
XOBJSTUB(DirectOSXtra::m_dosFindApp, 0)
XOBJSTUB(DirectOSXtra::m_dosGetDrives, 0)
XOBJSTUB(DirectOSXtra::m_dosEject, 0)
XOBJSTUB(DirectOSXtra::m_dosKeyPress, 0)
XOBJSTUB(DirectOSXtra::m_dosBlockInput, 0)
XOBJSTUB(DirectOSXtra::m_dosGetKeyState, 0)
XOBJSTUB(DirectOSXtra::m_dosGetDoubleClickTime, 0)
XOBJSTUB(DirectOSXtra::m_dosMessageBox, 0)
XOBJSTUB(DirectOSXtra::m_dosGetWallpaper, 0)
XOBJSTUB(DirectOSXtra::m_dosSetWallpaper, 0)
XOBJSTUB(DirectOSXtra::m_dosSelectFile, 0)
XOBJSTUB(DirectOSXtra::m_dosSelectFolder, 0)
XOBJSTUB(DirectOSXtra::m_dosGetCurrentFolder, 0)
XOBJSTUB(DirectOSXtra::m_dosSetCurrentFolder, 0)
XOBJSTUB(DirectOSXtra::m_dosIsFolderExist, 0)
XOBJSTUB(DirectOSXtra::m_dosGetFileDate, 0)
XOBJSTUB(DirectOSXtra::m_dosSetFileDate, 0)
XOBJSTUB(DirectOSXtra::m_dosGetFileTime, 0)
XOBJSTUB(DirectOSXtra::m_dosSetFileTime, 0)
XOBJSTUB(DirectOSXtra::m_dosGetFileAttribute, 0)
XOBJSTUB(DirectOSXtra::m_dosSetFileAttribute, 0)
XOBJSTUB(DirectOSXtra::m_dosGetFileSize, 0)
XOBJSTUB(DirectOSXtra::m_dosGetFileVersion, 0)
XOBJSTUB(DirectOSXtra::m_dosMoveFile, 0)
XOBJSTUB(DirectOSXtra::m_dosCopyFile, 0)
XOBJSTUB(DirectOSXtra::m_dosTrashFile, 0)
XOBJSTUB(DirectOSXtra::m_dosCreateFolder, 0)
XOBJSTUB(DirectOSXtra::m_dosDeleteFolder, 0)
XOBJSTUB(DirectOSXtra::m_dosMoveFolder, 0)
XOBJSTUB(DirectOSXtra::m_dosCopyFolder, 0)
XOBJSTUB(DirectOSXtra::m_dosGetSpecialFolder, 0)
XOBJSTUB(DirectOSXtra::m_dosOpenFile, 0)
XOBJSTUB(DirectOSXtra::m_dosPrintFile, 0)
XOBJSTUB(DirectOSXtra::m_dosGetTempFileName, 0)
XOBJSTUB(DirectOSXtra::m_dosGetFilesInFolder, 0)
XOBJSTUB(DirectOSXtra::m_dosGetFoldersInFolder, 0)
XOBJSTUB(DirectOSXtra::m_dosSearchFiles, 0)
XOBJSTUB(DirectOSXtra::m_dosCreateLink, 0)
XOBJSTUB(DirectOSXtra::m_dosResolveLink, 0)
XOBJSTUB(DirectOSXtra::m_dosDeleteINI, 0)
XOBJSTUB(DirectOSXtra::m_dosListSectionsINI, 0)
XOBJSTUB(DirectOSXtra::m_dosListKeysINI, 0)
XOBJSTUB(DirectOSXtra::m_dosGetTopWindowIDs, 0)
XOBJSTUB(DirectOSXtra::m_dosGetAppWindowID, 0)
XOBJSTUB(DirectOSXtra::m_dosGetWindowName, 0)
XOBJSTUB(DirectOSXtra::m_dosGetFrontWindowID, 0)
XOBJSTUB(DirectOSXtra::m_dosSetFrontWindow, 0)
XOBJSTUB(DirectOSXtra::m_dosIsWindowExist, 0)
XOBJSTUB(DirectOSXtra::m_dosCloseWindow, 0)
XOBJSTUB(DirectOSXtra::m_dosGetWindowState, 0)
XOBJSTUB(DirectOSXtra::m_dosSetWindowState, 0)
XOBJSTUB(DirectOSXtra::m_dosGetWindowClassName, 0)
XOBJSTUB(DirectOSXtra::m_dosGetChildWindowIDs, 0)
XOBJSTUB(DirectOSXtra::m_dosGetParentWindowID, 0)
XOBJSTUB(DirectOSXtra::m_dosSetWindowName, 0)
XOBJSTUB(DirectOSXtra::m_dosGetWindowRect, 0)
XOBJSTUB(DirectOSXtra::m_dosSetWindowRect, 0)
XOBJSTUB(DirectOSXtra::m_dosSetWindowZOrderPos, 0)
XOBJSTUB(DirectOSXtra::m_dosDisableWindowInput, 0)
XOBJSTUB(DirectOSXtra::m_dosIsWindowInputDisabled, 0)
XOBJSTUB(DirectOSXtra::m_dosReadReg, 0)
XOBJSTUB(DirectOSXtra::m_dosWriteReg, 0)
XOBJSTUB(DirectOSXtra::m_dosDeleteReg, 0)
XOBJSTUB(DirectOSXtra::m_dosKeyListReg, 0)
XOBJSTUB(DirectOSXtra::m_dosValueListReg, 0)
XOBJSTUB(DirectOSXtra::m_dosSetPattern, 0)
XOBJSTUB(DirectOSXtra::m_dosGetScreenSaver, 0)
XOBJSTUB(DirectOSXtra::m_dosSetScreenSaver, 0)
XOBJSTUB(DirectOSXtra::m_dosGetScreenSaverTimeOut, 0)
XOBJSTUB(DirectOSXtra::m_dosSetScreenSaverTimeOut, 0)
XOBJSTUB(DirectOSXtra::m_dosGetScreenSaverActive, 0)
XOBJSTUB(DirectOSXtra::m_dosSetScreenSaverActive, 0)
XOBJSTUB(DirectOSXtra::m_dosClipCursor, 0)
XOBJSTUB(DirectOSXtra::m_dosReleaseCursor, 0)
XOBJSTUB(DirectOSXtra::m_dosDisableSystemKeys, 0)
XOBJSTUB(DirectOSXtra::m_dosSetPrinter, 0)
XOBJSTUB(DirectOSXtra::m_dosGetCommandLine, 0)
XOBJSTUB(DirectOSXtra::m_dosGetShortFileName, 0)
XOBJSTUB(DirectOSXtra::m_dosGetLongFileName, 0)
XOBJSTUB(DirectOSXtra::m_dosWinHelp, 0)
XOBJSTUB(DirectOSXtra::m_dosGetEnvironmentVariable, 0)
XOBJSTUB(DirectOSXtra::m_dosSetEnvironmentVariable, 0)
XOBJSTUB(DirectOSXtra::m_dosGetFileType, 0)
XOBJSTUB(DirectOSXtra::m_dosSetFileType, 0)
XOBJSTUB(DirectOSXtra::m_dosGetFileCreator, 0)
XOBJSTUB(DirectOSXtra::m_dosSetFileCreator, 0)
XOBJSTUB(DirectOSXtra::m_dosGetGestaltValue, 0)

} // End of namespace Director
