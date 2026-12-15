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
#include "director/lingo/xlibs/g/gammaxobj.h"

/**************************************************
 *
 * USED IN:
 * amber
 *
 **************************************************/

/*
-- Gamma, an XObject
-- for manipulating
-- gamma tables
-- Copyright (C) 1995 Scott Kelley
I    mNew                        -- create new instance of the XObject
I    mCountDevices               -- return number of GDevices available
I    mMainDevice                 -- return device number associated with main screen
II   mDeviceStatus d             -- return status code associated with GDevice d
II   mDeviceTop d                -- return top edge of device d
II   mDeviceBottom d             -- return bottom edge of device d
II   mDeviceLeft d               -- return left edge of device d
II   mDeviceRight d              -- return right edge of device d
II   mWhichGamma d               -- return which gamma table num for GDevice d, -1=none
I    mMainGamma                  -- return gamma table for with main screen, -1=none
I    mCountGammaTables           -- return number of gamma tables available
II   mGammaTableSize t           -- return size of gamma table t
III  mReadGammaTable t,ofs       -- read from gamma table t at offset ofs
III  mReadOrigGammaTable t,ofs   -- read from original table t at offset ofs
XIII mWriteGammaTable t,ofs,dat  -- write dat into gamma table t at offset ofs
XII  mFadeAbs t,p                -- fade table t to p% of original
XII  mFadeRel t,p                -- fade table t to p% of original
XI   mReset t                    -- reset table t to original
X    mDispose                    -- reset all tables and dispose of instance
 */

/*
 * ScummVM cannot change the monitor's gamma, so the XObject reports one
 * screen without gamma tables. Amber checks mMainGamma for -1 and then
 * disables its Brightness menu, as it would on such a Mac.
 */

namespace Director {

const char *GammaXObj::xlibName = "Gamma";
const XlibFileDesc GammaXObj::fileNames[] = {
	{ "Gamma",	nullptr },
	{ nullptr,	nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",		GammaXObj::m_new,		0, 0,	400 },
	{ "countDevices",	GammaXObj::m_countDevices,	0, 0,	400 },
	{ "mainDevice",		GammaXObj::m_mainDevice,		0, 0,	400 },
	{ "deviceStatus",	GammaXObj::m_deviceStatus,	1, 1,	400 },
	{ "deviceTop",		GammaXObj::m_deviceTop,		1, 1,	400 },
	{ "deviceBottom",	GammaXObj::m_deviceBottom,	1, 1,	400 },
	{ "deviceLeft",		GammaXObj::m_deviceLeft,		1, 1,	400 },
	{ "deviceRight",		GammaXObj::m_deviceRight,		1, 1,	400 },
	{ "whichGamma",		GammaXObj::m_whichGamma,		1, 1,	400 },
	{ "mainGamma",		GammaXObj::m_mainGamma,		0, 0,	400 },
	{ "countGammaTables",	GammaXObj::m_countGammaTables,	0, 0,	400 },
	{ "gammaTableSize",	GammaXObj::m_gammaTableSize,	1, 1,	400 },
	{ "readGammaTable",	GammaXObj::m_readGammaTable,	2, 2,	400 },
	{ "readOrigGammaTable",	GammaXObj::m_readOrigGammaTable,	2, 2,	400 },
	{ "writeGammaTable",	GammaXObj::m_writeGammaTable,	3, 3,	400 },
	{ "fadeAbs",		GammaXObj::m_fadeAbs,		2, 2,	400 },
	{ "fadeRel",		GammaXObj::m_fadeRel,		2, 2,	400 },
	{ "reset",		GammaXObj::m_reset,		1, 1,	400 },
	{ "dispose",		GammaXObj::m_dispose,		0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

GammaXObject::GammaXObject(ObjectType ObjectType) : Object<GammaXObject>("Gamma") {
	_objType = ObjectType;
}

void GammaXObj::open(ObjectType type, const Common::Path &path) {
	GammaXObject::initMethods(xlibMethods);
	GammaXObject *xobj = new GammaXObject(type);
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void GammaXObj::close(ObjectType type) {
	GammaXObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void GammaXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

static Common::Rect mainScreenRect() {
	Graphics::MacWindowManager *wm = g_director->getMacWindowManager();
	return Common::Rect(wm->getWidth(), wm->getHeight());
}

void GammaXObj::m_countDevices(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(1));
}

void GammaXObj::m_mainDevice(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(1));
}

XOBJSTUB(GammaXObj::m_deviceStatus, 0)

void GammaXObj::m_deviceTop(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(mainScreenRect().top));
}

void GammaXObj::m_deviceBottom(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(mainScreenRect().bottom));
}

void GammaXObj::m_deviceLeft(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(mainScreenRect().left));
}

void GammaXObj::m_deviceRight(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(mainScreenRect().right));
}

void GammaXObj::m_whichGamma(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(-1));
}

void GammaXObj::m_mainGamma(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(-1));
}

void GammaXObj::m_countGammaTables(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(0));
}

XOBJSTUB(GammaXObj::m_gammaTableSize, 0)
XOBJSTUB(GammaXObj::m_readGammaTable, 0)
XOBJSTUB(GammaXObj::m_readOrigGammaTable, 0)
XOBJSTUBNR(GammaXObj::m_writeGammaTable)
XOBJSTUBNR(GammaXObj::m_fadeAbs)
XOBJSTUBNR(GammaXObj::m_fadeRel)
XOBJSTUBNR(GammaXObj::m_reset)

void GammaXObj::m_dispose(int nargs) {
	g_lingo->dropStack(nargs);
}

} // End of namespace Director
