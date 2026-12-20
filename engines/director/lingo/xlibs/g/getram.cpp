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
#include "director/lingo/xlibs/g/getram.h"

/**************************************************
 *
 * USED IN:
 * myworld
 *
 **************************************************/

/*
-- GetRAM External Factory.
I      mNew                    --Creates a new instance of the XObject
X      mDispose                --Disposes of XObject instance.
I      mGetRAM                 --Returns the RAM installed
 */

namespace Director {

const char *const GetRAMXObj::xlibName = "GetRAM";
const XlibFileDesc GetRAMXObj::fileNames[] = {
	{ "GETRAM",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				GetRAMXObj::m_new,	0, 0,	400 },
	{ "dispose",			GetRAMXObj::m_dispose,	0, 0,	400 },
	{ "getRAM",				GetRAMXObj::m_getRAM,	0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

GetRAMXObject::GetRAMXObject(ObjectType ObjectType) :Object<GetRAMXObject>("GetRAM") {
	_objType = ObjectType;
}

void GetRAMXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		GetRAMXObject::initMethods(xlibMethods);
		GetRAMXObject *xobj = new GetRAMXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void GetRAMXObj::close(ObjectType type) {
	if (type == kXObj) {
		GetRAMXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

void GetRAMXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

XOBJSTUBNR(GetRAMXObj::m_dispose)

// The RAM size in kilobytes, from the BIOS setup. Me & My World plays shorter
// animations below 5000.
XOBJSTUB(GetRAMXObj::m_getRAM, 16384)

} // End of namespace Director
