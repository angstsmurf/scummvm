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
#include "director/lingo/xtras/d/dmpack1.h"

/**************************************************
 *
 * USED IN:
 * tokimemotypegs-demo-win-ja
 *
 **************************************************/

/*
-- xtra DmPack1 -- registers the DM Tools Pack 1 transitions
new object me
* DmFadePackReg string SerialNumber
* DMPack1Reg string SerialNumber
* DMFadeReg string SerialNumber
 */

namespace Director {

const char *DmPack1Xtra::xlibName = "DmPack1";
const XlibFileDesc DmPack1Xtra::fileNames[] = {
	{ "dmpack1",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",	DmPack1Xtra::m_new,	0, 0,	800 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "DmFadePackReg",	DmPack1Xtra::m_register,	1, 1,	800,	HBLTIN },
	{ "DMPack1Reg",	DmPack1Xtra::m_register,	1, 1,	800,	HBLTIN },
	{ "DMFadeReg",	DmPack1Xtra::m_register,	1, 1,	800,	HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

DmPack1XtraObject::DmPack1XtraObject(ObjectType ObjectType) :Object<DmPack1XtraObject>("DmPack1") {
	_objType = ObjectType;
}

bool DmPack1XtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum DmPack1XtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(DmPack1Xtra::xlibName);
	warning("DmPack1Xtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void DmPack1Xtra::open(ObjectType type, const Common::Path &path) {
	DmPack1XtraObject::initMethods(xlibMethods);
	DmPack1XtraObject *xobj = new DmPack1XtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void DmPack1Xtra::close(ObjectType type) {
	DmPack1XtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void DmPack1Xtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Every serial number is accepted
void DmPack1Xtra::m_register(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(0));
}

} // End of namespace Director
