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
#include "director/lingo/xlibs/x/redeyexsound.h"

/**************************************************
 *
 * USED IN:
 * Loranga, Masarin & Dartanjang: Det kommer tigrar (karaoke)
 *
 **************************************************/

/*
-- XSound XObject. Written by Scott Kildall. Copyright (c) Red Eye Software, 1995. VERSION 2.1
XSound
II    mNew
I     mDispose
V     mRegister
I     mGetError
V     mGetInfo
V     mSetInfo
I     mStatus
V     mCheckInputDevice
V     mSetSoundFile
I     mClearSoundFile
I     mPlay
I     mRecord
I     mStop
I     mPause
I     mResume
I     mGetCurrentTime
IS    mIsASound
IS    mDeleteSound
V     mSetStartTime
V     mSetEndTime
X     mClearStartEnd
V     mSetSampleRate
II    mSetSampleDepth
II    mSetCompression
I     mGetInputLevel
I     mFreeRecordingTime
 */

/*
 * A sound recorder. ScummVM has no sound input, so mGetInfo reports no
 * record/play device (-1): Loranga's karaoke then plays the backing track
 * without recording the player's singing.
 */

namespace Director {

const char *const RedEyeXSoundXObj::xlibName = "XSound";
const XlibFileDesc RedEyeXSoundXObj::fileNames[] = {
	{ "XSOUND",	"loranga" },
	{ nullptr,	nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				RedEyeXSoundXObj::m_new,				1, 1,	400 },
	{ "dispose",			RedEyeXSoundXObj::m_dispose,			0, 0,	400 },
	{ "register",			RedEyeXSoundXObj::m_register,			0, -1,	400 },
	{ "getError",			RedEyeXSoundXObj::m_getError,			0, 0,	400 },
	{ "getInfo",			RedEyeXSoundXObj::m_getInfo,			0, -1,	400 },
	{ "setInfo",			RedEyeXSoundXObj::m_setInfo,			0, -1,	400 },
	{ "status",				RedEyeXSoundXObj::m_status,				0, 0,	400 },
	{ "checkInputDevice",	RedEyeXSoundXObj::m_checkInputDevice,	0, -1,	400 },
	{ "setSoundFile",		RedEyeXSoundXObj::m_setSoundFile,		0, -1,	400 },
	{ "clearSoundFile",		RedEyeXSoundXObj::m_clearSoundFile,		0, 0,	400 },
	{ "play",				RedEyeXSoundXObj::m_play,				0, 0,	400 },
	{ "record",				RedEyeXSoundXObj::m_record,				0, 0,	400 },
	{ "stop",				RedEyeXSoundXObj::m_stop,				0, 0,	400 },
	{ "pause",				RedEyeXSoundXObj::m_pause,				0, 0,	400 },
	{ "resume",				RedEyeXSoundXObj::m_resume,				0, 0,	400 },
	{ "getCurrentTime",		RedEyeXSoundXObj::m_getCurrentTime,		0, 0,	400 },
	{ "isASound",			RedEyeXSoundXObj::m_isASound,			1, 1,	400 },
	{ "deleteSound",		RedEyeXSoundXObj::m_deleteSound,		1, 1,	400 },
	{ "setStartTime",		RedEyeXSoundXObj::m_setStartTime,		0, -1,	400 },
	{ "setEndTime",			RedEyeXSoundXObj::m_setEndTime,			0, -1,	400 },
	{ "clearStartEnd",		RedEyeXSoundXObj::m_clearStartEnd,		0, 0,	400 },
	{ "setSampleRate",		RedEyeXSoundXObj::m_setSampleRate,		0, -1,	400 },
	{ "setSampleDepth",		RedEyeXSoundXObj::m_setSampleDepth,		1, 1,	400 },
	{ "setCompression",		RedEyeXSoundXObj::m_setCompression,		1, 1,	400 },
	{ "getInputLevel",		RedEyeXSoundXObj::m_getInputLevel,		0, 0,	400 },
	{ "freeRecordingTime",	RedEyeXSoundXObj::m_freeRecordingTime,	0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

RedEyeXSoundXObject::RedEyeXSoundXObject(ObjectType ObjectType) : Object<RedEyeXSoundXObject>("XSound") {
	_objType = ObjectType;
}

void RedEyeXSoundXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		RedEyeXSoundXObject::initMethods(xlibMethods);
		RedEyeXSoundXObject *xobj = new RedEyeXSoundXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void RedEyeXSoundXObj::close(ObjectType type) {
	if (type == kXObj) {
		RedEyeXSoundXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

void RedEyeXSoundXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

void RedEyeXSoundXObj::m_getInfo(int nargs) {
	// No sound input or output device to record with
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(-1));
}

void RedEyeXSoundXObj::m_checkInputDevice(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(-1));
}

XOBJSTUBNR(RedEyeXSoundXObj::m_dispose)
XOBJSTUB(RedEyeXSoundXObj::m_register, 0)
XOBJSTUB(RedEyeXSoundXObj::m_getError, 0)
XOBJSTUB(RedEyeXSoundXObj::m_setInfo, 0)
XOBJSTUB(RedEyeXSoundXObj::m_status, 0)
XOBJSTUB(RedEyeXSoundXObj::m_setSoundFile, 0)
XOBJSTUB(RedEyeXSoundXObj::m_clearSoundFile, 0)
XOBJSTUB(RedEyeXSoundXObj::m_play, 0)
XOBJSTUB(RedEyeXSoundXObj::m_record, 0)
XOBJSTUB(RedEyeXSoundXObj::m_stop, 0)
XOBJSTUB(RedEyeXSoundXObj::m_pause, 0)
XOBJSTUB(RedEyeXSoundXObj::m_resume, 0)
XOBJSTUB(RedEyeXSoundXObj::m_getCurrentTime, 0)
XOBJSTUB(RedEyeXSoundXObj::m_isASound, 0)
XOBJSTUB(RedEyeXSoundXObj::m_deleteSound, 0)
XOBJSTUB(RedEyeXSoundXObj::m_setStartTime, 0)
XOBJSTUB(RedEyeXSoundXObj::m_setEndTime, 0)
XOBJSTUBNR(RedEyeXSoundXObj::m_clearStartEnd)
XOBJSTUB(RedEyeXSoundXObj::m_setSampleRate, 0)
XOBJSTUB(RedEyeXSoundXObj::m_setSampleDepth, 0)
XOBJSTUB(RedEyeXSoundXObj::m_setCompression, 0)
XOBJSTUB(RedEyeXSoundXObj::m_getInputLevel, 0)
XOBJSTUB(RedEyeXSoundXObj::m_freeRecordingTime, 0)

} // End of namespace Director
