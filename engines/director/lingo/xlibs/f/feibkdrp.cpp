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

/*************************************
 *
 * USED IN:
 * The Interactive Alphabet
 *
 *************************************/

/*
 * -- FEIBkDrp External Factory.
 * FEIBkDrp
 * I      mNew                --Creates a new instance of the XObject
 * X      mDispose            --Disposes of XObject instance
 * S      mName               --Returns the XObject name (FEIBkDrp)
 * I      mShow               --
 * I      mHide               --
 * I      mPaint              --
 * II     mSetColor           --
 * XI     mHideInBack         --
 *
 * Covers the desktop behind the stage with a window in one colour. There is
 * nothing behind the stage here, so the methods only report success.
 */

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/f/feibkdrp.h"

namespace Director {

const char *const FEIBkDrpXObj::xlibName = "FEIBkDrp";
const XlibFileDesc FEIBkDrpXObj::fileNames[] = {
	{ "FEIBkDrp",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",		FEIBkDrpXObj::m_new,		0,	0,	400 },	// D4
	{ "Show",		FEIBkDrpXObj::m_show,		0,	0,	400 },	// D4
	{ "Hide",		FEIBkDrpXObj::m_hide,		0,	0,	400 },	// D4
	{ "Paint",		FEIBkDrpXObj::m_paint,		0,	0,	400 },	// D4
	{ "SetColor",	FEIBkDrpXObj::m_setColor,	1,	1,	400 },	// D4
	{ "HideInBack",	FEIBkDrpXObj::m_hideInBack,	1,	1,	400 },	// D4
	{ nullptr, nullptr, 0, 0, 0 }
};

void FEIBkDrpXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		FEIBkDrpXObject::initMethods(xlibMethods);
		FEIBkDrpXObject *xobj = new FEIBkDrpXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void FEIBkDrpXObj::close(ObjectType type) {
	if (type == kXObj) {
		FEIBkDrpXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

FEIBkDrpXObject::FEIBkDrpXObject(ObjectType objType) : Object<FEIBkDrpXObject>("FEIBkDrp") {
	_objType = objType;
}

void FEIBkDrpXObj::m_new(int nargs) {
	g_lingo->push(g_lingo->_state->me);
}

static void succeed(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(1));
}

void FEIBkDrpXObj::m_show(int nargs) { succeed(nargs); }
void FEIBkDrpXObj::m_hide(int nargs) { succeed(nargs); }
void FEIBkDrpXObj::m_paint(int nargs) { succeed(nargs); }
void FEIBkDrpXObj::m_setColor(int nargs) { succeed(nargs); }

void FEIBkDrpXObj::m_hideInBack(int nargs) {
	g_lingo->dropStack(nargs);
}

} // End of namespace Director
