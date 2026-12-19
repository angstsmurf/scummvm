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

#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/g/getscreenrectsxfcn.h"

/**************************************************
 *
 * USED IN:
 * amandastories
 * the7colors
 *
 **************************************************/

namespace Director {

const char *const GetScreenRectsXFCN::xlibName = "GetScreenRects";
const XlibFileDesc GetScreenRectsXFCN::fileNames[] = {
	{ "GetScreenRects",	nullptr },
	{ nullptr,			nullptr },
};

static const BuiltinProto builtins[] = {
	{ "GetScreenRects", GetScreenRectsXFCN::m_GetScreenRects, -1, 0, 300, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

void GetScreenRectsXFCN::open(ObjectType type, const Common::Path &path) {
	g_lingo->initBuiltIns(builtins);
}

void GetScreenRectsXFCN::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
}

// The same for every screen that the rect in the arguments touches, one per
// line. There is only one screen here.
void GetScreenRectsXFCN::m_GetScreenRects(int nargs) {
	g_lingo->dropStack(nargs);
	Common::Rect r = g_director->_wm->getScreenBounds();
	g_lingo->push(Common::String::format("%d,%d,%d,%d", r.left, r.top, r.right, r.bottom));
}

}
