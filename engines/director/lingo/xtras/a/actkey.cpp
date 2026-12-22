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

#include "common/keyboard.h"
#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/a/actkey.h"

/**************************************************
 *
 * USED IN:
 * tokimemotypegs-demo-win-ja
 *
 **************************************************/

/*
-- xtra ActKey
new object me
* actkey integer code -- 1 while Shift and 0 are held down
 */

namespace Director {

const char *ActKeyXtra::xlibName = "ActKey";
const XlibFileDesc ActKeyXtra::fileNames[] = {
	{ "actkey",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",	ActKeyXtra::m_new,	0, 0,	800 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "actkey",	ActKeyXtra::m_actkey,	1, 1,	800,	HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

ActKeyXtraObject::ActKeyXtraObject(ObjectType ObjectType) :Object<ActKeyXtraObject>("ActKey") {
	_objType = ObjectType;
}

bool ActKeyXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum ActKeyXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(ActKeyXtra::xlibName);
	warning("ActKeyXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void ActKeyXtra::open(ObjectType type, const Common::Path &path) {
	ActKeyXtraObject::initMethods(xlibMethods);
	ActKeyXtraObject *xobj = new ActKeyXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void ActKeyXtra::close(ObjectType type) {
	ActKeyXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void ActKeyXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

void ActKeyXtra::m_actkey(int nargs) {
	ARGNUMCHECK(1);
	// The Xtra answers only to the number it was made for
	if (g_lingo->pop().asInt() != 72965601) {
		g_lingo->push(Datum());
		return;
	}
	bool shift = g_director->isKeyHeld(Common::KEYCODE_LSHIFT) || g_director->isKeyHeld(Common::KEYCODE_RSHIFT);
	g_lingo->push(Datum((int)(shift && g_director->isKeyHeld(Common::KEYCODE_0))));
}

} // End of namespace Director
