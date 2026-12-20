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
#include "director/lingo/xlibs/x/xprint.h"

/**************************************************
 *
 * USED IN:
 * myworld
 *
 **************************************************/

/*
I      mNew                                --Creates a new instance of the XObject
I      mPrint                              --Print the page
ISII   mText,text,xpos,ypos                --Put text in specified position and font
ISIII  mTextAttr,text,xpos,ypos,format     --Select font features
ISIII  mPicRes,picsFileName,picNum,line,column    --Prints a PICT from a PICS file
X      mClose                              --Disposes of XObject instance.
X      mDispose                            --Disposes of XObject instance.
 */

namespace Director {

const char *const XPrintXObj::xlibName = "xPrint";
const XlibFileDesc XPrintXObj::fileNames[] = {
	{ "XPRINT",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				XPrintXObj::m_new,	0, 0,	400 },
	{ "print",				XPrintXObj::m_print,	0, 0,	400 },
	{ "text",				XPrintXObj::m_text,	3, 3,	400 },
	{ "textAttr",			XPrintXObj::m_textAttr,	4, 4,	400 },
	{ "picRes",				XPrintXObj::m_picRes,	4, 4,	400 },
	{ "close",				XPrintXObj::m_close,	0, 0,	400 },
	{ "dispose",			XPrintXObj::m_dispose,	0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

XPrintXObject::XPrintXObject(ObjectType ObjectType) :Object<XPrintXObject>("xPrint") {
	_objType = ObjectType;
}

void XPrintXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		XPrintXObject::initMethods(xlibMethods);
		XPrintXObject *xobj = new XPrintXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void XPrintXObj::close(ObjectType type) {
	if (type == kXObj) {
		XPrintXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

void XPrintXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

XOBJSTUB(XPrintXObj::m_print, 0)
XOBJSTUB(XPrintXObj::m_text, 0)
XOBJSTUB(XPrintXObj::m_textAttr, 0)
XOBJSTUB(XPrintXObj::m_picRes, 0)
XOBJSTUBNR(XPrintXObj::m_close)
XOBJSTUBNR(XPrintXObj::m_dispose)

} // End of namespace Director
