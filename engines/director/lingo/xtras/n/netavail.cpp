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
#include "director/lingo/xtras/n/netavail.h"

/**************************************************
 *
 * USED IN:
 * The Jolly Postman's Party
 *
 **************************************************/

/*
new object me
-- An Xtra to determine if networking software is available --
-- Copyright 1997 Brian Sharon / Human Code, Inc. --
-- http://www.humancode.com --
-- There is one call in this Xtra: hcNetAvail.  It returns TRUE
-- if networking software can be found, and FALSE otherwise.
* hcNetAvail
 */

namespace Director {

const char *NetAvailXtra::xlibName = "NetAvail";
const XlibFileDesc NetAvailXtra::fileNames[] = {
	{ "netavail",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				NetAvailXtra::m_new,		 0, 0,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "hcNetAvail", NetAvailXtra::m_hcNetAvail, 0, 0, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

NetAvailXtraObject::NetAvailXtraObject(ObjectType ObjectType) :Object<NetAvailXtraObject>("NetAvail") {
	_objType = ObjectType;
}

bool NetAvailXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum NetAvailXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(NetAvailXtra::xlibName);
	warning("NetAvailXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void NetAvailXtra::open(ObjectType type, const Common::Path &path) {
	NetAvailXtraObject::initMethods(xlibMethods);
	NetAvailXtraObject *xobj = new NetAvailXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void NetAvailXtra::close(ObjectType type) {
	NetAvailXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void NetAvailXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// There is no networking: FALSE
void NetAvailXtra::m_hcNetAvail(int nargs) {
	g_lingo->push(Datum(0));
}

} // End of namespace Director
