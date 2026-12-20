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
#include "director/lingo/xlibs/s/shelxobj.h"

/**************************************************
 *
 * USED IN:
 * lostfoundvol1
 *
 **************************************************/

/*
I      mNew
X      mDispose
S      mName
I      mStatus
SI     mError, code
S      mLastError
I      mShellDoIt     -- free global memory in bytes: GetFreeSpace(0)
I      mCompactMem    -- GlobalCompact(0), always returns 0
 */

namespace Director {

const char *const ShelXObj::xlibName = "ShelXobj";
const XlibFileDesc ShelXObj::fileNames[] = {
	{ "SHELXOBJ",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				ShelXObj::m_new,		 0, 0,	400 },
	{ "dispose",			ShelXObj::m_dispose,		 0, 0,	400 },
	{ "name",				ShelXObj::m_name,		 0, 0,	400 },
	{ "status",				ShelXObj::m_status,		 0, 0,	400 },
	{ "error",				ShelXObj::m_error,		 1, 1,	400 },
	{ "lastError",			ShelXObj::m_lastError,		 0, 0,	400 },
	{ "shellDoIt",			ShelXObj::m_shellDoIt,		 0, 0,	400 },
	{ "compactMem",			ShelXObj::m_compactMem,		 0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

ShelXObject::ShelXObject(ObjectType ObjectType) :Object<ShelXObject>("ShelXobj") {
	_objType = ObjectType;
}

void ShelXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		ShelXObject::initMethods(xlibMethods);
		ShelXObject *xobj = new ShelXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void ShelXObj::close(ObjectType type) {
	if (type == kXObj) {
		ShelXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

void ShelXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

XOBJSTUBNR(ShelXObj::m_dispose)
XOBJSTUB(ShelXObj::m_name, "ShelXobj")
XOBJSTUB(ShelXObj::m_status, 0)
XOBJSTUB(ShelXObj::m_error, "")
XOBJSTUB(ShelXObj::m_lastError, "")

// Lost & Found turns its magnifier off below 4730880 bytes
void ShelXObj::m_shellDoIt(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(16 * 1024 * 1024));
}

void ShelXObj::m_compactMem(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(0));
}

} // End of namespace Director
