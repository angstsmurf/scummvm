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

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/s/systemtools.h"

/**************************************************
 *
 * USED IN:
 * Paula y los Mayas
 *
 **************************************************/

/*
-- xtra SystemTools -- this extra provides Windows API interfacing
new object me
-- String --
*tMsWriteIniString string filename, string Section, string item, string value
*tMsReadIniString  string filename, string Section, string item, string default
*tMsReadIniInteger  string filename, string Section, string item, integer value
*tMsReadRegString  string RootKeyName, string KeyName, string Section, string item, string default
*tMsWriteRegString  string RootKeyName, string KeyName, string Section, string item, string value
*tMsReadRegInteger  string RootKeyName, string KeyName, string Section, string item, integer default
*tMsWriteRegInteger  string RootKeyName, string KeyName, string Section, string item, integer value
*tMsCreateDirectory  string Directory
*tMsRemoveDirectory  string Directory
*tMsCopyFile  integer windowHandle, string Source, string Destination, integer Visible, integer Confirmation
*tMsMoveFile  integer windowHandle, string Source, string Destination, integer Visible, integer Confirmation
*tMsRenameFile  integer windowHandle, string OldName, string NewName, integer Visible, integer Confirmation
*tMsDeleteFile  integer windowHandle, string Source, integer Visible, integer Confirmation
*tMsDoesFileExist  string Filename
*tMsGetDriveType   string DriveName
*tMsGetDriveList
*tMsIsDriveCD   string driveName
*tMsGetCDDrive
*tMsGetWindowsDir
*tMsGetSystemDir
*tMsGetCurrentDir
*tMsGetFreeDiskSpace   string DriveName
*tMsOpenFile   string Title, string DefaultDir, string DefaultName,string DefaultExt, string Filter
*tMsSaveFile   string Title, string DefaultDir, string DefaultName,string DefaultExt, string Filter
*tMsMessageBox   integer windowHandle, string MessageText, string CaptionText, string iButtons,string Icon, integer DefaultButton
*tMsToolVer
*tMsRegisterTOOLS  string RegCode
*tMsGetEnvironmentStrings
*tMsGetEnvironmentVariable  string VariableName
*tMsSetEnvironmentVariable  string VariableName, string value
*tMsAddFontResource  string FontFile
*tMsRemoveFontResource  string FontFile
*tMsLaunchURL  string URL
*tMsLaunchApplication  string App, string Parameters, integer ShowState
*tMsKillWindow  integer windowHandle, integer ShowWindow
*tMsGetFileAttributes  string filename
*tMsSetFileAttributes  string filename, string Attributes
*tMsBrowseFolder  integer windowHandle, string Caption, string Title, string StartFolder
-- Template handlers -- 
 */

namespace Director {

const char *SystemToolsXtra::xlibName = "SystemTools";
const XlibFileDesc SystemToolsXtra::fileNames[] = {
	{ "systemtools",   nullptr },
	{ "tmstools",	nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				SystemToolsXtra::m_new,		 0, 0,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "tMsWriteIniString", SystemToolsXtra::m_tMsWriteIniString, 4, 4, 500, HBLTIN },
	{ "tMsReadIniString", SystemToolsXtra::m_tMsReadIniString, 4, 4, 500, HBLTIN },
	{ "tMsReadIniInteger", SystemToolsXtra::m_tMsReadIniInteger, 4, 4, 500, HBLTIN },
	{ "tMsReadRegString", SystemToolsXtra::m_tMsReadRegString, 5, 5, 500, HBLTIN },
	{ "tMsWriteRegString", SystemToolsXtra::m_tMsWriteRegString, 5, 5, 500, HBLTIN },
	{ "tMsReadRegInteger", SystemToolsXtra::m_tMsReadRegInteger, 5, 5, 500, HBLTIN },
	{ "tMsWriteRegInteger", SystemToolsXtra::m_tMsWriteRegInteger, 5, 5, 500, HBLTIN },
	{ "tMsCreateDirectory", SystemToolsXtra::m_tMsCreateDirectory, 1, 1, 500, HBLTIN },
	{ "tMsRemoveDirectory", SystemToolsXtra::m_tMsRemoveDirectory, 1, 1, 500, HBLTIN },
	{ "tMsCopyFile", SystemToolsXtra::m_tMsCopyFile, 5, 5, 500, HBLTIN },
	{ "tMsMoveFile", SystemToolsXtra::m_tMsMoveFile, 5, 5, 500, HBLTIN },
	{ "tMsRenameFile", SystemToolsXtra::m_tMsRenameFile, 5, 5, 500, HBLTIN },
	{ "tMsDeleteFile", SystemToolsXtra::m_tMsDeleteFile, 4, 4, 500, HBLTIN },
	{ "tMsDoesFileExist", SystemToolsXtra::m_tMsDoesFileExist, 1, 1, 500, HBLTIN },
	{ "tMsGetDriveType", SystemToolsXtra::m_tMsGetDriveType, 1, 1, 500, HBLTIN },
	{ "tMsGetDriveList", SystemToolsXtra::m_tMsGetDriveList, 0, 0, 500, HBLTIN },
	{ "tMsIsDriveCD", SystemToolsXtra::m_tMsIsDriveCD, 1, 1, 500, HBLTIN },
	{ "tMsGetCDDrive", SystemToolsXtra::m_tMsGetCDDrive, 0, 0, 500, HBLTIN },
	{ "tMsGetWindowsDir", SystemToolsXtra::m_tMsGetWindowsDir, 0, 0, 500, HBLTIN },
	{ "tMsGetSystemDir", SystemToolsXtra::m_tMsGetSystemDir, 0, 0, 500, HBLTIN },
	{ "tMsGetCurrentDir", SystemToolsXtra::m_tMsGetCurrentDir, 0, 0, 500, HBLTIN },
	{ "tMsGetFreeDiskSpace", SystemToolsXtra::m_tMsGetFreeDiskSpace, 1, 1, 500, HBLTIN },
	{ "tMsOpenFile", SystemToolsXtra::m_tMsOpenFile, 5, 5, 500, HBLTIN },
	{ "tMsSaveFile", SystemToolsXtra::m_tMsSaveFile, 5, 5, 500, HBLTIN },
	{ "tMsMessageBox", SystemToolsXtra::m_tMsMessageBox, 6, 6, 500, HBLTIN },
	{ "tMsToolVer", SystemToolsXtra::m_tMsToolVer, 0, 0, 500, HBLTIN },
	{ "tMsRegisterTOOLS", SystemToolsXtra::m_tMsRegisterTOOLS, 1, 1, 500, HBLTIN },
	{ "tMsGetEnvironmentStrings", SystemToolsXtra::m_tMsGetEnvironmentStrings, 0, 0, 500, HBLTIN },
	{ "tMsGetEnvironmentVariable", SystemToolsXtra::m_tMsGetEnvironmentVariable, 1, 1, 500, HBLTIN },
	{ "tMsSetEnvironmentVariable", SystemToolsXtra::m_tMsSetEnvironmentVariable, 2, 2, 500, HBLTIN },
	{ "tMsAddFontResource", SystemToolsXtra::m_tMsAddFontResource, 1, 1, 500, HBLTIN },
	{ "tMsRemoveFontResource", SystemToolsXtra::m_tMsRemoveFontResource, 1, 1, 500, HBLTIN },
	{ "tMsLaunchURL", SystemToolsXtra::m_tMsLaunchURL, 1, 1, 500, HBLTIN },
	{ "tMsLaunchApplication", SystemToolsXtra::m_tMsLaunchApplication, 3, 3, 500, HBLTIN },
	{ "tMsKillWindow", SystemToolsXtra::m_tMsKillWindow, 2, 2, 500, HBLTIN },
	{ "tMsGetFileAttributes", SystemToolsXtra::m_tMsGetFileAttributes, 1, 1, 500, HBLTIN },
	{ "tMsSetFileAttributes", SystemToolsXtra::m_tMsSetFileAttributes, 2, 2, 500, HBLTIN },
	{ "tMsBrowseFolder", SystemToolsXtra::m_tMsBrowseFolder, 4, 4, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

SystemToolsXtraObject::SystemToolsXtraObject(ObjectType ObjectType) :Object<SystemToolsXtraObject>("SystemTools") {
	_objType = ObjectType;
}

bool SystemToolsXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum SystemToolsXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(SystemToolsXtra::xlibName);
	warning("SystemToolsXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void SystemToolsXtra::open(ObjectType type, const Common::Path &path) {
    SystemToolsXtraObject::initMethods(xlibMethods);
    SystemToolsXtraObject *xobj = new SystemToolsXtraObject(type);
    if (type == kXtraObj) {
        g_lingo->_openXtras.push_back(xlibName);
        g_lingo->_openXtraObjects.push_back(xobj);
    }
    g_lingo->exposeXObject(xlibName, xobj);
    g_lingo->initBuiltIns(xlibBuiltins);
}

void SystemToolsXtra::close(ObjectType type) {
    SystemToolsXtraObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();

}

void SystemToolsXtra::m_new(int nargs) {
	g_lingo->printSTUBWithArglist("SystemToolsXtra::m_new", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

XOBJSTUB(SystemToolsXtra::m_tMsWriteIniString, 0)
XOBJSTUB(SystemToolsXtra::m_tMsReadIniString, 0)
XOBJSTUB(SystemToolsXtra::m_tMsReadIniInteger, 0)
XOBJSTUB(SystemToolsXtra::m_tMsReadRegString, 0)
XOBJSTUB(SystemToolsXtra::m_tMsWriteRegString, 0)
XOBJSTUB(SystemToolsXtra::m_tMsReadRegInteger, 0)
XOBJSTUB(SystemToolsXtra::m_tMsWriteRegInteger, 0)
XOBJSTUB(SystemToolsXtra::m_tMsCreateDirectory, 0)
XOBJSTUB(SystemToolsXtra::m_tMsRemoveDirectory, 0)
XOBJSTUB(SystemToolsXtra::m_tMsCopyFile, 0)
XOBJSTUB(SystemToolsXtra::m_tMsMoveFile, 0)
XOBJSTUB(SystemToolsXtra::m_tMsRenameFile, 0)
XOBJSTUB(SystemToolsXtra::m_tMsDeleteFile, 0)
XOBJSTUB(SystemToolsXtra::m_tMsDoesFileExist, 0)
XOBJSTUB(SystemToolsXtra::m_tMsGetDriveType, 0)
XOBJSTUB(SystemToolsXtra::m_tMsGetDriveList, 0)
XOBJSTUB(SystemToolsXtra::m_tMsIsDriveCD, 0)
XOBJSTUB(SystemToolsXtra::m_tMsGetCDDrive, 0)
XOBJSTUB(SystemToolsXtra::m_tMsGetWindowsDir, 0)
XOBJSTUB(SystemToolsXtra::m_tMsGetSystemDir, 0)
XOBJSTUB(SystemToolsXtra::m_tMsGetCurrentDir, 0)
XOBJSTUB(SystemToolsXtra::m_tMsGetFreeDiskSpace, 0)
XOBJSTUB(SystemToolsXtra::m_tMsOpenFile, 0)
XOBJSTUB(SystemToolsXtra::m_tMsSaveFile, 0)
XOBJSTUB(SystemToolsXtra::m_tMsMessageBox, 0)
XOBJSTUB(SystemToolsXtra::m_tMsToolVer, 0)
XOBJSTUB(SystemToolsXtra::m_tMsRegisterTOOLS, 0)
XOBJSTUB(SystemToolsXtra::m_tMsGetEnvironmentStrings, 0)
XOBJSTUB(SystemToolsXtra::m_tMsGetEnvironmentVariable, 0)
XOBJSTUB(SystemToolsXtra::m_tMsSetEnvironmentVariable, 0)
XOBJSTUB(SystemToolsXtra::m_tMsAddFontResource, 0)
XOBJSTUB(SystemToolsXtra::m_tMsRemoveFontResource, 0)
XOBJSTUB(SystemToolsXtra::m_tMsLaunchURL, 0)
XOBJSTUB(SystemToolsXtra::m_tMsLaunchApplication, 0)
XOBJSTUB(SystemToolsXtra::m_tMsKillWindow, 0)
XOBJSTUB(SystemToolsXtra::m_tMsGetFileAttributes, 0)
XOBJSTUB(SystemToolsXtra::m_tMsSetFileAttributes, 0)
XOBJSTUB(SystemToolsXtra::m_tMsBrowseFolder, 0)

}
