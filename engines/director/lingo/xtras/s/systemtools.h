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

#ifndef DIRECTOR_LINGO_XTRAS_S_SYSTEMTOOLS_H
#define DIRECTOR_LINGO_XTRAS_S_SYSTEMTOOLS_H

namespace Director {

class SystemToolsXtraObject : public Object<SystemToolsXtraObject> {
public:
	SystemToolsXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
};

namespace SystemToolsXtra {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_tMsWriteIniString(int nargs);
void m_tMsReadIniString(int nargs);
void m_tMsReadIniInteger(int nargs);
void m_tMsReadRegString(int nargs);
void m_tMsWriteRegString(int nargs);
void m_tMsReadRegInteger(int nargs);
void m_tMsWriteRegInteger(int nargs);
void m_tMsCreateDirectory(int nargs);
void m_tMsRemoveDirectory(int nargs);
void m_tMsCopyFile(int nargs);
void m_tMsMoveFile(int nargs);
void m_tMsRenameFile(int nargs);
void m_tMsDeleteFile(int nargs);
void m_tMsDoesFileExist(int nargs);
void m_tMsGetDriveType(int nargs);
void m_tMsGetDriveList(int nargs);
void m_tMsIsDriveCD(int nargs);
void m_tMsGetCDDrive(int nargs);
void m_tMsGetWindowsDir(int nargs);
void m_tMsGetSystemDir(int nargs);
void m_tMsGetCurrentDir(int nargs);
void m_tMsGetFreeDiskSpace(int nargs);
void m_tMsOpenFile(int nargs);
void m_tMsSaveFile(int nargs);
void m_tMsMessageBox(int nargs);
void m_tMsToolVer(int nargs);
void m_tMsRegisterTOOLS(int nargs);
void m_tMsGetEnvironmentStrings(int nargs);
void m_tMsGetEnvironmentVariable(int nargs);
void m_tMsSetEnvironmentVariable(int nargs);
void m_tMsAddFontResource(int nargs);
void m_tMsRemoveFontResource(int nargs);
void m_tMsLaunchURL(int nargs);
void m_tMsLaunchApplication(int nargs);
void m_tMsKillWindow(int nargs);
void m_tMsGetFileAttributes(int nargs);
void m_tMsSetFileAttributes(int nargs);
void m_tMsBrowseFolder(int nargs);

} // End of namespace SystemToolsXtra

} // End of namespace Director

#endif
