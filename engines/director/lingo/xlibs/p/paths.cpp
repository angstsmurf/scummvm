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

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/p/paths.h"

/**************************************************
 *
 * USED IN:
 * martian
 *
 **************************************************/

/*
I      mNew
X      mDispose
S      mName
SI     mPaths, pathVar
 */

namespace Director {

const char *const PathsXObj::xlibName = "Paths";
const XlibFileDesc PathsXObj::fileNames[] = {
	{ "PATHS",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",	PathsXObj::m_new,	0, 0,	400 },
	{ "dispose",	PathsXObj::m_dispose,	0, 0,	400 },
	{ "name",	PathsXObj::m_name,	0, 0,	400 },
	{ "paths",	PathsXObj::m_paths,	1, 1,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

PathsXObject::PathsXObject(ObjectType ObjectType) :Object<PathsXObject>("Paths") {
	_objType = ObjectType;
}

void PathsXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		PathsXObject::initMethods(xlibMethods);
		PathsXObject *xobj = new PathsXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void PathsXObj::close(ObjectType type) {
	if (type == kXObj) {
		PathsXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

XOBJSTUBNR(PathsXObj::m_dispose)

void PathsXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

void PathsXObj::m_name(int nargs) {
	g_lingo->push(Datum("Paths"));
}

// martian asks for path 1 and uses its drive for the saved games
void PathsXObj::m_paths(int nargs) {
	int pathVar = g_lingo->pop().asInt();
	debugC(1, kDebugXObj, "PathsXObj::m_paths: %d", pathVar);
	g_lingo->push(Datum("C:\\"));
}

} // End of namespace Director
