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
#include "common/tokenizer.h"

#include "backends/audiocd/audiocd.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/e/ecdctrl.h"

/**************************************************
 *
 * USED IN:
 * The Legend of Lotus Spring
 * Loranga, Masarin & Dartanjang: Det kommer tigrar (Ljudsaga, CD audio tracks 1-7)
 *
 **************************************************/

/*
-- ECDCTRL External Factory v0.94 20oct95 rcj
--ECDCTRL
II     mNew, deviceNum                   -- Creates a new instance of the XObject for deviceNum
X      mDispose                          -- Disposes of an XObject instance
S      mName                             -- Returns the XObject name
SS     mCapability, capsStr              -- Returns true if caps in capsStr available
SS     mInfo, infoStr                    -- Returns device information
IS     mPlay, positionStr                -- Plays from/to positionStr
IS     mSeek, positionStr                -- Repositions playback to positionStr
IS     mSet, setStr                      -- Sets attributes in setStr
SS     mStatus, statusStr                -- Returns status requested by statusStr
I      mStop                             -- Stops the device
SI     mError, errorNum                  -- Returns an error string corresponding to errorNum
SS     mInterpretMCI, sendStr            -- Sends the string sendStr directly to MCI
III    mSetVolume, leftNum, rightNum     -- Sets the cdaudio volume
I      mGetVolume                        -- Returns the cdaudio volume,
                                         -- upper word is left, lower word is right
I      mTotalDevices                     -- Returns the number of cdaudio devices
II     mSetMixer, channelNum             -- Sets the mixer channel to channelNum,
                                         -- returns the current channel
II     mTest, testNum                    -- Tests MCI commands
II     mIdle, delayNum                   -- Restarts stalled CD playback after a minimum delay
                                         -- where delayNum is the delay in milliseconds
 */

namespace Director {

const char *ECDCtrlXObj::xlibName = "ECDCtrl";
const XlibFileDesc ECDCtrlXObj::fileNames[] = {
	{ "ECDCTRL",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				ECDCtrlXObj::m_new,		 1, 1,	400 },
	{ "dispose",				ECDCtrlXObj::m_dispose,		 0, 0,	400 },
	{ "name",				ECDCtrlXObj::m_name,		 0, 0,	400 },
	{ "capability",				ECDCtrlXObj::m_capability,		 1, 1,	400 },
	{ "info",				ECDCtrlXObj::m_info,		 1, 1,	400 },
	{ "play",				ECDCtrlXObj::m_play,		 1, 1,	400 },
	{ "seek",				ECDCtrlXObj::m_seek,		 1, 1,	400 },
	{ "set",				ECDCtrlXObj::m_set,		 1, 1,	400 },
	{ "status",				ECDCtrlXObj::m_status,		 1, 1,	400 },
	{ "stop",				ECDCtrlXObj::m_stop,		 0, 0,	400 },
	{ "error",				ECDCtrlXObj::m_error,		 1, 1,	400 },
	{ "interpretMCI",				ECDCtrlXObj::m_interpretMCI,		 1, 1,	400 },
	{ "setVolume",				ECDCtrlXObj::m_setVolume,		 2, 2,	400 },
	{ "getVolume",				ECDCtrlXObj::m_getVolume,		 0, 0,	400 },
	{ "totalDevices",				ECDCtrlXObj::m_totalDevices,		 0, 0,	400 },
	{ "setMixer",				ECDCtrlXObj::m_setMixer,		 1, 1,	400 },
	{ "test",				ECDCtrlXObj::m_test,		 1, 1,	400 },
	{ "idle",				ECDCtrlXObj::m_idle,		 1, 1,	400 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {

	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

ECDCtrlXObject::ECDCtrlXObject(ObjectType ObjectType) :Object<ECDCtrlXObject>("ECDCtrl") {
	_objType = ObjectType;
}

void ECDCtrlXObj::open(ObjectType type, const Common::Path &path) {
    ECDCtrlXObject::initMethods(xlibMethods);
    ECDCtrlXObject *xobj = new ECDCtrlXObject(type);
    if (type == kXtraObj) {
        g_lingo->_openXtras.push_back(xlibName);
        g_lingo->_openXtraObjects.push_back(xobj);
    }
    g_lingo->exposeXObject(xlibName, xobj);
    g_lingo->initBuiltIns(xlibBuiltins);
}

void ECDCtrlXObj::close(ObjectType type) {
    ECDCtrlXObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();

}

// An MCI cdaudio device. Positions are tracks, minutes, seconds and frames
// ("tmsf") or milliseconds; the milliseconds count from the start of the
// current track here, as we know nothing about the lengths of the others.

void ECDCtrlXObject::playFrom(int track, int frame) {
	track = MAX(1, track);
	frame = MAX(0, frame);
	if (!g_system->getAudioCDManager()->play(track, 1, frame, 0)) {
		// MCI refuses a track that isn't there and stays where it was
		warning("ECDCtrlXObj: cannot play CD track %d (no track%02d audio file?)", track, track);
		return;
	}
	_track = track;
	_startFrame = frame;
	_playing = true;
	_playStartTime = g_system->getMillis();
}

void ECDCtrlXObject::stop() {
	_stoppedPosition = position();
	_playing = false;
	g_system->getAudioCDManager()->stop();
}

bool ECDCtrlXObject::isPlaying() const {
	return _playing && g_system->getAudioCDManager()->isPlaying();
}

int ECDCtrlXObject::position() const {
	if (!isPlaying())
		return _stoppedPosition;
	return _startFrame + (int)((uint64)(g_system->getMillis() - _playStartTime) * 75 / 1000);
}

static ECDCtrlXObject *ecdMe() {
	return static_cast<ECDCtrlXObject *>(g_lingo->_state->me.u.obj);
}

// Parses an MCI position: "t", "t:m", "t:m:s", "t:m:s:f" in tmsf format,
// a number of milliseconds in ms format
static void parsePosition(ECDCtrlXObject *me, const Common::String &pos, int &track, int &frame) {
	if (me->_msFormat) {
		track = me->_track;
		frame = (int)((int64)atoi(pos.c_str()) * 75 / 1000);
		return;
	}
	int parts[4] = { 0, 0, 0, 0 };
	Common::StringTokenizer tok(pos, ":");
	for (int i = 0; i < 4 && !tok.empty(); i++)
		parts[i] = atoi(tok.nextToken().c_str());
	track = parts[0];
	frame = (parts[1] * 60 + parts[2]) * 75 + parts[3];
}

// Finds the position after the word "from" or "to" in an MCI command string
static bool findPosition(const Common::String &cmd, const char *word, Common::String &result) {
	Common::StringTokenizer tok(cmd, " ");
	while (!tok.empty()) {
		Common::String t = tok.nextToken();
		if (t.equalsIgnoreCase(word) && !tok.empty()) {
			result = tok.nextToken();
			return true;
		}
	}
	return false;
}

void ECDCtrlXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_system->getAudioCDManager()->open();
	g_lingo->push(g_lingo->_state->me);
}

void ECDCtrlXObj::m_dispose(int nargs) {
	g_lingo->dropStack(nargs);
	ecdMe()->stop();
}

XOBJSTUB(ECDCtrlXObj::m_name, "")
XOBJSTUB(ECDCtrlXObj::m_capability, "")
XOBJSTUB(ECDCtrlXObj::m_info, "")

void ECDCtrlXObj::m_play(int nargs) {
	Common::String cmd = g_lingo->pop().asString();
	ECDCtrlXObject *me = ecdMe();
	Common::String pos;
	int track = me->_track, frame = me->_stoppedPosition;
	if (findPosition(cmd, "from", pos))
		parsePosition(me, pos, track, frame);
	me->playFrom(track, frame);
	g_lingo->push(Datum(0));
}

void ECDCtrlXObj::m_seek(int nargs) {
	Common::String cmd = g_lingo->pop().asString();
	ECDCtrlXObject *me = ecdMe();
	Common::String pos;
	if (findPosition(cmd, "to", pos)) {
		int track, frame;
		parsePosition(me, pos, track, frame);
		me->stop();
		me->_track = MAX(1, track);
		me->_stoppedPosition = frame;
	}
	g_lingo->push(Datum(0));
}

void ECDCtrlXObj::m_set(int nargs) {
	Common::String cmd = g_lingo->pop().asString();
	cmd.toLowercase();
	ECDCtrlXObject *me = ecdMe();
	if (cmd.contains("time format"))
		me->_msFormat = !cmd.contains("tmsf") && (cmd.contains(" ms") || cmd.contains("milliseconds"));
	g_lingo->push(Datum(0));
}

void ECDCtrlXObj::m_status(int nargs) {
	Common::String what = g_lingo->pop().asString();
	what.toLowercase();
	what.trim();
	ECDCtrlXObject *me = ecdMe();
	Common::String result;
	if (what == "mode") {
		result = me->isPlaying() ? "playing" : "stopped";
	} else if (what == "current track") {
		result = Common::String::format("%d", me->_track);
	} else if (what == "position") {
		int pos = me->position();
		if (me->_msFormat)
			result = Common::String::format("%d", (int)((int64)pos * 1000 / 75));
		else
			result = Common::String::format("%02d:%02d:%02d:%02d", me->_track, pos / (75 * 60), (pos / 75) % 60, pos % 75);
	} else if (what == "media present" || what == "ready") {
		result = "true";
	} else if (what == "time format") {
		result = me->_msFormat ? "milliseconds" : "tmsf";
	} else {
		warning("ECDCtrlXObj::m_status: unhandled \"%s\"", what.c_str());
	}
	g_lingo->push(Datum(result));
}

void ECDCtrlXObj::m_stop(int nargs) {
	ecdMe()->stop();
	g_lingo->push(Datum(0));
}

XOBJSTUB(ECDCtrlXObj::m_error, "")
XOBJSTUB(ECDCtrlXObj::m_interpretMCI, "")

void ECDCtrlXObj::m_setVolume(int nargs) {
	int right = g_lingo->pop().asInt();
	int left = g_lingo->pop().asInt();
	ECDCtrlXObject *me = ecdMe();
	me->_volume = CLIP((left + right) / 2, 0, 255);
	g_system->getAudioCDManager()->setVolume(me->_volume);
	g_lingo->push(Datum(0));
}

void ECDCtrlXObj::m_getVolume(int nargs) {
	int vol = ecdMe()->_volume;
	g_lingo->push(Datum((vol << 16) | vol));
}

void ECDCtrlXObj::m_totalDevices(int nargs) {
	g_lingo->push(Datum(1));
}

XOBJSTUB(ECDCtrlXObj::m_setMixer, 0)
XOBJSTUB(ECDCtrlXObj::m_test, 0)
XOBJSTUB(ECDCtrlXObj::m_idle, 0)

}
