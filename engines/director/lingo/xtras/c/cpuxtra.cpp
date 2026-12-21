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
#include "director/lingo/xtras/c/cpuxtra.h"

/**************************************************
 *
 * USED IN:
 * Kitchenette
 *
 **************************************************/

/*
xtra Cpuxtra
-- CpuXtra --
* CpuId string str-- Global level cpuid method : returns cpu type, speed & features

The argument is a registration key. The result is a string that the
movie turns into a property list with value():
[#CPU:%lu, #FPU:%lu, #SPEED:%lu, #MMX:%d]
CPU is the x86 family (4 = 486, 5 = Pentium, 6 = Pentium Pro and later)
and SPEED the clock in MHz.
 */

namespace Director {

const char *CpuXtra::xlibName = "CpuXtra";
const XlibFileDesc CpuXtra::fileNames[] = {
	{ "cpuxtra",	nullptr },
	{ nullptr,		nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",	CpuXtra::m_new,		0, 0,	600 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "cpuid",	CpuXtra::m_cpuid,	1, 1,	600, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

CpuXtraObject::CpuXtraObject(ObjectType ObjectType) : Object<CpuXtraObject>("CpuXtra") {
	_objType = ObjectType;
}

bool CpuXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum CpuXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(CpuXtra::xlibName);
	warning("CpuXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void CpuXtra::open(ObjectType type, const Common::Path &path) {
	CpuXtraObject::initMethods(xlibMethods);
	CpuXtraObject *xobj = new CpuXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void CpuXtra::close(ObjectType type) {
	CpuXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void CpuXtra::m_new(int nargs) {
	g_lingo->printSTUBWithArglist("CpuXtra::m_new", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

void CpuXtra::m_cpuid(int nargs) {
	g_lingo->dropStack(nargs);
	// Report a fast Pentium II with an FPU and MMX, so that any
	// minimum the game asks for is met.
	g_lingo->push(Datum("[#CPU:6, #FPU:1, #SPEED:400, #MMX:1]"));
}

}
