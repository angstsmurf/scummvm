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
#include "director/lingo/xtras/a/actimectrl.h"

/**************************************************
 *
 * USED IN:
 * tokimemotypegs-demo-win-ja
 *
 **************************************************/

/*
-- xtra ActImeCtrl
new object me
actimectrl object me, integer code, string windowTitle -- turns off the input method editor of the window
 */

namespace Director {

const char *ActImeCtrlXtra::xlibName = "ActImeCtrl";
const XlibFileDesc ActImeCtrlXtra::fileNames[] = {
	{ "actimectrl",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",	ActImeCtrlXtra::m_new,	0, 0,	800 },
	{ "actimectrl",	ActImeCtrlXtra::m_actimectrl,	2, 2,	800 },
	{ nullptr, nullptr, 0, 0, 0 }
};

ActImeCtrlXtraObject::ActImeCtrlXtraObject(ObjectType ObjectType) :Object<ActImeCtrlXtraObject>("ActImeCtrl") {
	_objType = ObjectType;
}

bool ActImeCtrlXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum ActImeCtrlXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(ActImeCtrlXtra::xlibName);
	warning("ActImeCtrlXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void ActImeCtrlXtra::open(ObjectType type, const Common::Path &path) {
	ActImeCtrlXtraObject::initMethods(xlibMethods);
	ActImeCtrlXtraObject *xobj = new ActImeCtrlXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
}

void ActImeCtrlXtra::close(ObjectType type) {
	ActImeCtrlXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void ActImeCtrlXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// ScummVM has no input method editor, so there is nothing to turn off
void ActImeCtrlXtra::m_actimectrl(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(0));
}

} // End of namespace Director
