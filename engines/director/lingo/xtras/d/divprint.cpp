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
#include "director/lingo/xtras/d/divprint.h"

/**************************************************
 *
 * USED IN:
 * Winnie the Pooh Preschool
 *
 **************************************************/

/*
-- xtra DivPrint
new object me
IsPrinterInstalled object me, integer showPrintSetup -- 1 or 0
EnableBoundingBox object me, integer
PrintStart object me
SetPageRect object me, float left, float top, float right, float bottom
PrintEPSFile object me, string
PrintEnd object me
* FixDlgBoxes
 */

namespace Director {

const char *const DivPrintXtra::xlibName = "DivPrint";
const XlibFileDesc DivPrintXtra::fileNames[] = {
	{ "DivPrint",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				DivPrintXtra::m_new,		 0, 0,	500 },
	{ "IsPrinterInstalled",	DivPrintXtra::m_IsPrinterInstalled,	1, 1,	500 },
	{ "EnableBoundingBox",	DivPrintXtra::m_EnableBoundingBox,	1, 1,	500 },
	{ "PrintStart",	DivPrintXtra::m_PrintStart,	0, 0,	500 },
	{ "SetPageRect",	DivPrintXtra::m_SetPageRect,	4, 4,	500 },
	{ "PrintEPSFile",	DivPrintXtra::m_PrintEPSFile,	1, 1,	500 },
	{ "PrintEnd",	DivPrintXtra::m_PrintEnd,	0, 0,	500 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "FixDlgBoxes", DivPrintXtra::m_FixDlgBoxes, 0, 0, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

DivPrintXtraObject::DivPrintXtraObject(ObjectType objType) : Object<DivPrintXtraObject>("DivPrint") {
	_objType = objType;
}

bool DivPrintXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum DivPrintXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(DivPrintXtra::xlibName);
	warning("DivPrintXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void DivPrintXtra::open(ObjectType type, const Common::Path &path) {
	DivPrintXtraObject::initMethods(xlibMethods);
	DivPrintXtraObject *xobj = new DivPrintXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void DivPrintXtra::close(ObjectType type) {
	DivPrintXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void DivPrintXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// There is no printing, so report that no printer is installed
XOBJSTUB(DivPrintXtra::m_IsPrinterInstalled, 0)
XOBJSTUBNR(DivPrintXtra::m_EnableBoundingBox)
XOBJSTUBNR(DivPrintXtra::m_PrintStart)
XOBJSTUBNR(DivPrintXtra::m_SetPageRect)
XOBJSTUBNR(DivPrintXtra::m_PrintEPSFile)
XOBJSTUBNR(DivPrintXtra::m_PrintEnd)
XOBJSTUBNR(DivPrintXtra::m_FixDlgBoxes)

} // End of namespace Director
