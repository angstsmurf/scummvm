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
#include "director/lingo/xlibs/p/prefsfolder.h"

/**************************************************
 *
 * USED IN:
 * amber
 *
 **************************************************/

/*
-- PrefsFolder XObject, version 1.01, 7/24/96
-- Copyright 1996, Glenn M. Picher, Dirigo Multimedia
-- Distribute freely. No license fees.
--
I mNew           -- Standard creation method
X mDispose       -- Standard dispose method
S mName          -- Name of XObject from which object was created
S mPrefsFolder   -- Returns full pathname to Preferences folder on startup disk.
--Useful for storing configuration or user information. Use FileIO to create
--your own preferences files in the returned folder. In the rather unlikely event
--of failure, this method will return ":Error:" in char 1 to 7 of the result,
--followed by a description and a MacOS error number.
 */

/*
 * FileIO keeps only the file name of a path and stores the file among the
 * target's saves, so any folder works here; give the usual one.
 */

namespace Director {

const char *PrefsFolderXObj::xlibName = "PrefsFolder";
const XlibFileDesc PrefsFolderXObj::fileNames[] = {
	{ "PrefsFolder",			nullptr },
	{ "PrefsFolder XObject",	nullptr },
	{ nullptr,					nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",			PrefsFolderXObj::m_new,			0, 0,	400 },
	{ "dispose",		PrefsFolderXObj::m_dispose,		0, 0,	400 },
	{ "name",			PrefsFolderXObj::m_name,		0, 0,	400 },
	{ "prefsFolder",	PrefsFolderXObj::m_prefsFolder,	0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

PrefsFolderXObject::PrefsFolderXObject(ObjectType ObjectType) : Object<PrefsFolderXObject>("PrefsFolder") {
	_objType = ObjectType;
}

void PrefsFolderXObj::open(ObjectType type, const Common::Path &path) {
	PrefsFolderXObject::initMethods(xlibMethods);
	PrefsFolderXObject *xobj = new PrefsFolderXObject(type);
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void PrefsFolderXObj::close(ObjectType type) {
	PrefsFolderXObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void PrefsFolderXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

void PrefsFolderXObj::m_dispose(int nargs) {
	g_lingo->dropStack(nargs);
}

void PrefsFolderXObj::m_name(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(Common::String(xlibName)));
}

void PrefsFolderXObj::m_prefsFolder(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(Common::String("Macintosh HD:System Folder:Preferences:")));
}

} // End of namespace Director
