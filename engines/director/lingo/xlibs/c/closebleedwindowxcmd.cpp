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
#include "director/lingo/xlibs/c/closebleedwindowxcmd.h"

/**************************************************
 *
 * USED IN:
 * the7colors
 * amandastories
 *
 **************************************************/

namespace Director {

const char *const CloseBleedWindowXCMD::xlibName = "CloseBleedWindow";
const XlibFileDesc CloseBleedWindowXCMD::fileNames[] = {
	{ "CloseBleedWindow",	nullptr },
	{ nullptr,				nullptr },
};

static const BuiltinProto builtins[] = {
	{ "CloseBleedWindow", CloseBleedWindowXCMD::m_CloseBleedWindow, -1, 0, 300, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

void CloseBleedWindowXCMD::open(ObjectType type, const Common::Path &path) {
	g_lingo->initBuiltIns(builtins);
}

void CloseBleedWindowXCMD::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
}

void CloseBleedWindowXCMD::m_CloseBleedWindow(int nargs) {
	g_lingo->printArgs("CloseBleedWindowXCMD::m_CloseBleedWindow", nargs);
	g_lingo->dropStack(nargs);

	// The original returns an empty string when it has closed a window with the
	// given refCon, and this message when there is none left. OpenBleedWindow
	// is a stub, so there never is one. AmandaStories calls this until it gets
	// the message.
	g_lingo->push(Datum("Could not find the window."));
}

}
