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

#include "common/events.h"
#include "common/system.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/m/mutils.h"

/**************************************************
 *
 * USED IN:
 * martian
 *
 **************************************************/

/*
I      mNew
X      mDispose
IS     mMakeDir, path
IS     mSndDuration, file
I      mFlush
I      mFakeKeyPress
 */

namespace Director {

const char *const MUtilsXObj::xlibName = "Mutils";
const XlibFileDesc MUtilsXObj::fileNames[] = {
	{ "MUTILS",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",	MUtilsXObj::m_new,	0, 0,	400 },
	{ "dispose",	MUtilsXObj::m_dispose,	0, 0,	400 },
	{ "makeDir",	MUtilsXObj::m_makeDir,	1, 1,	400 },
	{ "sndDuration",	MUtilsXObj::m_sndDuration,	1, 1,	400 },
	{ "flush",	MUtilsXObj::m_flush,	0, 0,	400 },
	{ "fakeKeyPress",	MUtilsXObj::m_fakeKeyPress,	0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

MUtilsXObject::MUtilsXObject(ObjectType ObjectType) :Object<MUtilsXObject>("Mutils") {
	_objType = ObjectType;
}

void MUtilsXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		MUtilsXObject::initMethods(xlibMethods);
		MUtilsXObject *xobj = new MUtilsXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void MUtilsXObj::close(ObjectType type) {
	if (type == kXObj) {
		MUtilsXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

XOBJSTUBNR(MUtilsXObj::m_dispose)
// The game uses the AIFF XObject instead
XOBJSTUB(MUtilsXObj::m_sndDuration, 0)

void MUtilsXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Returns 1 for a new folder, 0 for one that exists and -1 for an error.
// Saved games don't go into real folders here, so there is nothing to make.
void MUtilsXObj::m_makeDir(int nargs) {
	Common::String path = g_lingo->pop().asString();
	debugC(1, kDebugXObj, "MUtilsXObj::m_makeDir: '%s'", path.c_str());
	g_lingo->push(Datum(0));
}

// Drops the mouse and key events that are waiting
void MUtilsXObj::m_flush(int nargs) {
	g_system->getEventManager()->purgeMouseEvents();
	g_system->getEventManager()->purgeKeyboardEvents();
	g_lingo->push(Datum(1));
}

void MUtilsXObj::m_fakeKeyPress(int nargs) {
	Common::Event event;
	event.type = Common::EVENT_KEYDOWN;
	event.kbd = Common::KeyState(Common::KEYCODE_RETURN, Common::ASCII_RETURN);
	g_system->getEventManager()->pushEvent(event);
	event.type = Common::EVENT_KEYUP;
	g_system->getEventManager()->pushEvent(event);
	g_lingo->push(Datum(1));
}

} // End of namespace Director
