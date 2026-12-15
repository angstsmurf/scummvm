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

#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/s/screenwidthxfcn.h"

/**************************************************
 *
 * USED IN:
 * arcofdoom
 *
 **************************************************/

/*
 * ScreenWidth()
 *
 * The XFCN opens a GrafPort, whose portRect is the main screen's bounds,
 * and returns right - left as a string. Arc of Doom tests it against 384
 * to tell a 12" monitor from a larger one.
 */

namespace Director {

const char *const ScreenWidthXFCN::xlibName = "ScreenWidth";
const XlibFileDesc ScreenWidthXFCN::fileNames[] = {
	{ "ScreenWidth",	nullptr },
	{ nullptr,			nullptr },
};

static const BuiltinProto builtins[] = {
	{ "ScreenWidth", ScreenWidthXFCN::m_ScreenWidth, -1, 0, 300, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

void ScreenWidthXFCN::open(ObjectType type, const Common::Path &path) {
	g_lingo->initBuiltIns(builtins);
}

void ScreenWidthXFCN::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
}

void ScreenWidthXFCN::m_ScreenWidth(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(Common::String::format("%d", g_director->getMacWindowManager()->getWidth())));
}

} // End of namespace Director
