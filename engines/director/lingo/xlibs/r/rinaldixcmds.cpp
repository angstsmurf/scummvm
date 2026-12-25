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

/*************************************
 *
 * USED IN:
 * Total Distortion (Mac), in the file 11TDRES
 *
 *************************************/

/*
 * Some of Frederic Rinaldi's XCMDs and XFCNs, with their own help texts:
 *
 * FileCopy 3.1		FileCopy <prov file> [,<dest pathname>] [,"DontResolveAlias"...]
 * GetBootVol 1.1	GetBootVol()
 * MacType 1.3		MacType(), returns
 *			<CPU>,<System>,<Processor>,<HasFPU>,<HasColorQD>,<keyboard>
 * SelectDir 1.1	SelectDir([<prompt>]), returns [folder pathname]
 * SelectFile 1.2	SelectFile([<type1[,type4]>][,<prompt>][,<default dir>]),
 *			returns [file pathname]
 *
 * Total Distortion starts with MacType() to learn the system version. The
 * others belong to the Speed Options screen, which copies the game's
 * databases to the hard disk, or looks for such a copy. There is no Mac
 * disk to choose from here, so the two dialogs answer as if they were
 * cancelled, and the game goes on reading from the CD.
 *
 * 11TDRES also has CreateFolder, GetDir (see getdirxfcn.cpp), FullSFPack and
 * Switch, which the game never calls.
 */

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/xlibs/r/rinaldixcmds.h"

namespace Director {

const char *const RinaldiXCMDs::xlibName = "RinaldiXCMDs";
// Each code resource is opened by its own name
const XlibFileDesc RinaldiXCMDs::fileNames[] = {
	{ "FileCopy",	nullptr },
	{ "GetBootVol",	nullptr },
	{ "MacType",	nullptr },
	{ "SelectDir",	nullptr },
	{ "SelectFile",	nullptr },
	{ nullptr,		nullptr },
};

static const BuiltinProto builtins[] = {
	{ "FileCopy",	RinaldiXCMDs::m_FileCopy,	-1, 0, 400, CBLTIN },	// XCMD
	{ "GetBootVol",	RinaldiXCMDs::m_GetBootVol,	-1, 0, 400, FBLTIN },	// XFCN
	{ "MacType",	RinaldiXCMDs::m_MacType,	-1, 0, 400, FBLTIN },	// XFCN
	{ "SelectDir",	RinaldiXCMDs::m_SelectDir,	-1, 0, 400, FBLTIN },	// XFCN
	{ "SelectFile",	RinaldiXCMDs::m_SelectFile,	-1, 0, 400, FBLTIN },	// XFCN
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

void RinaldiXCMDs::open(ObjectType type, const Common::Path &path) {
	g_lingo->initBuiltIns(builtins);
}

void RinaldiXCMDs::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
}

void RinaldiXCMDs::m_FileCopy(int nargs) {
	g_lingo->printSTUBWithArglist("RinaldiXCMDs::m_FileCopy", nargs);
	g_lingo->dropStack(nargs);
	// Nothing was copied; an error text would start with "Error : "
	g_lingo->_theResult = Datum("");
}

void RinaldiXCMDs::m_GetBootVol(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum("Macintosh HD"));
}

void RinaldiXCMDs::m_MacType(int nargs) {
	g_lingo->dropStack(nargs);
	// The same machine as "the machineType" 9
	g_lingo->push(Datum("Macintosh SE/30,7.5.3,MC68030,true,true,Apple Standard keyboard"));
}

void RinaldiXCMDs::m_SelectDir(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(""));
}

void RinaldiXCMDs::m_SelectFile(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(""));
}

} // End of namespace Director
