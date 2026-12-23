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
#include "director/lingo/xtras/t/taskxtra.h"

/**************************************************
 *
 * USED IN:
 * Winnie the Pooh Preschool
 *
 **************************************************/

/*
-- xtra TaskXtra
-- v1.0 of 6-May-97 by Kent Kersten, Little Planet Publishing
new object me
* SystemTaskList * -- returns a list of the running tasks
 */

namespace Director {

const char *const TaskXtra::xlibName = "TaskXtra";
const XlibFileDesc TaskXtra::fileNames[] = {
	{ "TaskXtra",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				TaskXtra::m_new,		 0, 0,	500 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "SystemTaskList", TaskXtra::m_SystemTaskList, -1, 0, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

TaskXtraObject::TaskXtraObject(ObjectType objType) : Object<TaskXtraObject>("TaskXtra") {
	_objType = objType;
}

bool TaskXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum TaskXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(TaskXtra::xlibName);
	warning("TaskXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void TaskXtra::open(ObjectType type, const Common::Path &path) {
	TaskXtraObject::initMethods(xlibMethods);
	TaskXtraObject *xobj = new TaskXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void TaskXtra::close(ObjectType type) {
	TaskXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void TaskXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Games use this to check that they are not already running, so list only
// the projector and, on the Mac, the Finder, which is always there.
void TaskXtra::m_SystemTaskList(int nargs) {
	g_lingo->dropStack(nargs);

	Datum tasks;
	tasks.type = ARRAY;
	tasks.u.farr = new FArray;
	if (g_director->getPlatform() == Common::kPlatformMacintosh)
		tasks.u.farr->arr.push_back(Datum("Finder"));
	Common::Path projector(g_director->getRawEXEName(), g_director->_dirSeparator);
	tasks.u.farr->arr.push_back(Datum(projector.baseName()));
	g_lingo->push(tasks);
}

} // End of namespace Director
