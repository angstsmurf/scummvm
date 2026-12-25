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
 * The Rosetta Stone (Mac)
 *
 *************************************/

/*
 * Record22kResource	records speech at 22 kHz into the resource 'snd ' 26166,
 *			"Recorded Sound". Beeps twice if there is no microphone.
 * Play22kResource	plays that resource and waits until it ends. Beeps if there
 *			is none.
 *
 * Recording is not supported here, so both act as on a Mac without a
 * microphone.
 */

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/xlibs/r/record22k.h"

namespace Director {

const char *const Record22k::xlibName = "Record22k";
// Each code resource is opened by its own name
const XlibFileDesc Record22k::fileNames[] = {
	{ "Play22kResource",	nullptr },
	{ "Record22kResource",	nullptr },
	{ nullptr,				nullptr },
};

static const BuiltinProto builtins[] = {
	{ "Play22kResource",	Record22k::m_Play22kResource,	0, 0, 300, CBLTIN },
	{ "Record22kResource",	Record22k::m_Record22kResource,	0, 0, 300, CBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

void Record22k::open(ObjectType type, const Common::Path &path) {
	g_lingo->initBuiltIns(builtins);
}

void Record22k::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
}

void Record22k::m_Play22kResource(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->func_beep(1);
}

void Record22k::m_Record22kResource(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->func_beep(2);
}

} // End of namespace Director
