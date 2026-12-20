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
#include "director/lingo/xlibs/x/xmodule.h"

/**************************************************
 *
 * USED IN:
 * myworld
 *
 **************************************************/

/*
I       mNew                  --Creates a new instance of the XObject
X       mDispose              --Disposes of XObject instance.
S       mGetModuleName
S       mFindCD               --Returns CD drive letter
 */

namespace Director {

const char *const XModuleXObj::xlibName = "XModule";
const XlibFileDesc XModuleXObj::fileNames[] = {
	{ "XMODULE",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				XModuleXObj::m_new,	0, 0,	400 },
	{ "dispose",			XModuleXObj::m_dispose,	0, 0,	400 },
	{ "getModuleName",		XModuleXObj::m_getModuleName,	0, 0,	400 },
	{ "findCD",				XModuleXObj::m_findCD,	0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

XModuleXObject::XModuleXObject(ObjectType ObjectType) :Object<XModuleXObject>("XModule") {
	_objType = ObjectType;
}

void XModuleXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		XModuleXObject::initMethods(xlibMethods);
		XModuleXObject *xobj = new XModuleXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void XModuleXObj::close(ObjectType type) {
	if (type == kXObj) {
		XModuleXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

void XModuleXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

XOBJSTUBNR(XModuleXObj::m_dispose)
XOBJSTUB(XModuleXObj::m_getModuleName, "")

// The letter of the first CD-ROM drive
void XModuleXObj::m_findCD(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum("D"));
}

} // End of namespace Director
