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

#include "audio/audiostream.h"
#include "common/system.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/castmember/castmember.h"
#include "director/castmember/sound.h"
#include "director/movie.h"
#include "director/sound.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/m/miles.h"

/**************************************************
 *
 * USED IN:
 * Kitchenette
 *
 **************************************************/

/*
xtra Miles
--  The Miles Sound System Xtra - Version 3.6E  --
--  Copyright (C) 1991-97 RAD Game Tools, Inc.  --
new object
*MilesQuickPlay string, integer
*MilesQuickStream string, integer
*MilesStartup
*MilesReleaseHandles
*MilesReacquireHandles
*MilesShutdown
*MilesHookToSmacker
*MilesSetWaveOutput integer, integer, integer, integer
*MilesGetWaveDescription
MilesOpenWave object, string
MilesOpenWaveCastmember object, string, string
MilesOpenXMIDI object, string
MilesOpenStream object, string
MilesOpenCD object, integer
MilesOpenCopy object, string
MilesCopyFrom object
MilesPlay object
MilesPause object
MilesResume object
MilesClose object
MilesGetStatus object
MilesGetVolume object
MilesGetPosition object
MilesGetSpeed object
MilesGetLoopCount object
MilesGetPan object
MilesSetVolume object, integer
MilesSetPosition object, integer
MilesSetSpeed object, integer
MilesSetLoopCount object, integer
MilesSetPan object, integer
MilesGetCDTracks object
MilesPlayCDTrack object, integer
MilesPlayCDMS object, integer, integer
MilesGetCDStartTrackMS object, integer
MilesGetCDEndTrackMS object, integer
MilesEjectCD object
MilesRetractCD object

Each object is one sound. MilesOpenWaveCastmember takes a cast library
name and a member name. MilesGetStatus answers with the MSS sample
status: 2 done, 4 playing, 8 stopped (paused).
 */

namespace Director {

const char *MilesXtra::xlibName = "Miles";
const XlibFileDesc MilesXtra::fileNames[] = {
	{ "mssx32",	nullptr },
	{ "miles",	nullptr },
	{ nullptr,	nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",						MilesXtra::m_new,						0, 0,	600 },
	{ "MilesOpenWave",				MilesXtra::m_MilesOpenWave,				1, 1,	600 },
	{ "MilesOpenWaveCastmember",	MilesXtra::m_MilesOpenWaveCastmember,	2, 2,	600 },
	{ "MilesOpenXMIDI",				MilesXtra::m_MilesOpenXMIDI,			1, 1,	600 },
	{ "MilesOpenStream",			MilesXtra::m_MilesOpenStream,			1, 1,	600 },
	{ "MilesOpenCD",				MilesXtra::m_MilesOpenCD,				1, 1,	600 },
	{ "MilesOpenCopy",				MilesXtra::m_MilesOpenCopy,				1, 1,	600 },
	{ "MilesCopyFrom",				MilesXtra::m_MilesCopyFrom,				0, 0,	600 },
	{ "MilesPlay",					MilesXtra::m_MilesPlay,					0, 0,	600 },
	{ "MilesPause",					MilesXtra::m_MilesPause,				0, 0,	600 },
	{ "MilesResume",				MilesXtra::m_MilesResume,				0, 0,	600 },
	{ "MilesClose",					MilesXtra::m_MilesClose,				0, 0,	600 },
	{ "MilesGetStatus",				MilesXtra::m_MilesGetStatus,			0, 0,	600 },
	{ "MilesGetVolume",				MilesXtra::m_MilesGetVolume,			0, 0,	600 },
	{ "MilesGetPosition",			MilesXtra::m_MilesGetPosition,			0, 0,	600 },
	{ "MilesGetSpeed",				MilesXtra::m_MilesGetSpeed,				0, 0,	600 },
	{ "MilesGetLoopCount",			MilesXtra::m_MilesGetLoopCount,			0, 0,	600 },
	{ "MilesGetPan",				MilesXtra::m_MilesGetPan,				0, 0,	600 },
	{ "MilesSetVolume",				MilesXtra::m_MilesSetVolume,			1, 1,	600 },
	{ "MilesSetPosition",			MilesXtra::m_MilesSetPosition,			1, 1,	600 },
	{ "MilesSetSpeed",				MilesXtra::m_MilesSetSpeed,				1, 1,	600 },
	{ "MilesSetLoopCount",			MilesXtra::m_MilesSetLoopCount,			1, 1,	600 },
	{ "MilesSetPan",				MilesXtra::m_MilesSetPan,				1, 1,	600 },
	{ "MilesGetCDTracks",			MilesXtra::m_MilesGetCDTracks,			0, 0,	600 },
	{ "MilesPlayCDTrack",			MilesXtra::m_MilesPlayCDTrack,			1, 1,	600 },
	{ "MilesPlayCDMS",				MilesXtra::m_MilesPlayCDMS,				2, 2,	600 },
	{ "MilesGetCDStartTrackMS",		MilesXtra::m_MilesGetCDStartTrackMS,	1, 1,	600 },
	{ "MilesGetCDEndTrackMS",		MilesXtra::m_MilesGetCDEndTrackMS,		1, 1,	600 },
	{ "MilesEjectCD",				MilesXtra::m_MilesEjectCD,				0, 0,	600 },
	{ "MilesRetractCD",				MilesXtra::m_MilesRetractCD,			0, 0,	600 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "MilesQuickPlay",				MilesXtra::m_MilesQuickPlay,			2, 2,	600, HBLTIN },
	{ "MilesQuickStream",			MilesXtra::m_MilesQuickStream,			2, 2,	600, HBLTIN },
	{ "MilesStartup",				MilesXtra::m_MilesStartup,				0, 0,	600, HBLTIN },
	{ "MilesReleaseHandles",		MilesXtra::m_MilesReleaseHandles,		0, 0,	600, HBLTIN },
	{ "MilesReacquireHandles",		MilesXtra::m_MilesReacquireHandles,		0, 0,	600, HBLTIN },
	{ "MilesShutdown",				MilesXtra::m_MilesShutdown,				0, 0,	600, HBLTIN },
	{ "MilesHookToSmacker",			MilesXtra::m_MilesHookToSmacker,		0, 0,	600, HBLTIN },
	{ "MilesSetWaveOutput",			MilesXtra::m_MilesSetWaveOutput,		4, 4,	600, HBLTIN },
	{ "MilesGetWaveDescription",	MilesXtra::m_MilesGetWaveDescription,	0, 0,	600, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

// MSS sample status values
enum {
	kSmpDone = 2,
	kSmpPlaying = 4,
	kSmpStopped = 8
};

// Each sound gets a channel of its own, past those of the score and the
// other Xtras
static int s_nextChannel = 2000;

static DirectorSound *milesSound() {
	return g_director->getStage()->getSoundManager();
}

MilesXtraObject::MilesXtraObject(ObjectType ObjectType) : Object<MilesXtraObject>("Miles") {
	_objType = ObjectType;
	_channel = 0;
	_volume = 127;
	_loopCount = 1;
	_paused = false;
	_started = false;
}

MilesXtraObject::MilesXtraObject(const MilesXtraObject &obj) : Object<MilesXtraObject>(obj) {
	_objType = obj.getObjType();
	_channel = 0;
	_volume = 127;
	_loopCount = 1;
	_paused = false;
	_started = false;
}

MilesXtraObject::~MilesXtraObject() {
	stop();
}

void MilesXtraObject::stop() {
	if (_channel && _started && g_director && g_director->getStage())
		milesSound()->stopSound(_channel);
	_started = false;
	_paused = false;
}

bool MilesXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum MilesXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(MilesXtra::xlibName);
	warning("MilesXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void MilesXtra::open(ObjectType type, const Common::Path &path) {
	MilesXtraObject::initMethods(xlibMethods);
	MilesXtraObject *xobj = new MilesXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void MilesXtra::close(ObjectType type) {
	MilesXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void MilesXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

static MilesXtraObject *milesMe() {
	return static_cast<MilesXtraObject *>(g_lingo->_state->me.u.obj);
}

static void openSound(MilesXtraObject *me, const Common::String &fileName, CastMemberID member) {
	me->stop();
	me->_fileName = fileName;
	me->_member = member;
	if (!me->_channel)
		me->_channel = s_nextChannel++;
}

void MilesXtra::m_MilesOpenWave(int nargs) {
	ARGNUMCHECK(1);
	Common::String fileName = g_lingo->pop().asString();
	openSound(milesMe(), fileName, CastMemberID());
	g_lingo->push(Datum(0));
}

// Streaming only saves memory: play the file like any other
void MilesXtra::m_MilesOpenStream(int nargs) {
	m_MilesOpenWave(nargs);
}

void MilesXtra::m_MilesOpenWaveCastmember(int nargs) {
	ARGNUMCHECK(2);
	Datum memberName = g_lingo->pop();
	Datum castLibName = g_lingo->pop();
	Movie *movie = g_director->getCurrentMovie();
	CastMemberID member;
	if (movie) {
		int castLib = castLibName.type == INT ? castLibName.asInt() : movie->getCastLibIDByName(castLibName.asString());
		if (castLib > 0)
			member = movie->getCastMemberIDByNameAndType(memberName.asString(), castLib, kCastSound);
	}
	if (!member.member) {
		warning("MilesXtra::m_MilesOpenWaveCastmember: no sound \"%s\" in cast \"%s\"", memberName.asString().c_str(), castLibName.asString().c_str());
		milesMe()->stop();
		milesMe()->_fileName.clear();
		milesMe()->_member = CastMemberID();
		g_lingo->push(Datum(-1));
		return;
	}
	openSound(milesMe(), Common::String(), member);
	g_lingo->push(Datum(0));
}

void MilesXtra::m_MilesPlay(int nargs) {
	ARGNUMCHECK(0);
	MilesXtraObject *me = milesMe();
	if (!me->_channel || (me->_fileName.empty() && !me->_member.member)) {
		g_lingo->push(Datum(-1));
		return;
	}

	Audio::AudioStream *stream = nullptr;
	if (!me->_fileName.empty()) {
		AudioFileDecoder af(me->_fileName);
		stream = af.getAudioStream(false, false, DisposeAfterUse::YES);
	} else {
		Movie *movie = g_director->getCurrentMovie();
		CastMember *cast = movie ? movie->getCastMember(me->_member) : nullptr;
		if (cast && cast->_type == kCastSound) {
			cast->load();
			AudioDecoder *ad = static_cast<SoundCastMember *>(cast)->_audio;
			if (ad)
				stream = ad->getAudioStream(false, false);
		}
	}
	if (!stream) {
		warning("MilesXtra::m_MilesPlay: cannot play %s", me->_fileName.empty() ? me->_member.asString().c_str() : me->_fileName.c_str());
		g_lingo->push(Datum(-1));
		return;
	}

	if (me->_loopCount != 1) {
		Audio::SeekableAudioStream *seekable = dynamic_cast<Audio::SeekableAudioStream *>(stream);
		if (seekable)
			stream = Audio::makeLoopingAudioStream(seekable, me->_loopCount);
	}

	DirectorSound *sound = milesSound();
	sound->playStream(*stream, me->_channel);
	sound->setChannelVolume(me->_channel, me->_volume * 255 / 127);
	me->_started = true;
	me->_paused = false;
	g_lingo->push(Datum(0));
}

void MilesXtra::m_MilesPause(int nargs) {
	ARGNUMCHECK(0);
	MilesXtraObject *me = milesMe();
	if (me->_started && !me->_paused) {
		milesSound()->pauseChannel(me->_channel, true);
		me->_paused = true;
	}
	g_lingo->push(Datum(0));
}

void MilesXtra::m_MilesResume(int nargs) {
	ARGNUMCHECK(0);
	MilesXtraObject *me = milesMe();
	if (me->_started && me->_paused) {
		milesSound()->pauseChannel(me->_channel, false);
		me->_paused = false;
	}
	g_lingo->push(Datum(0));
}

void MilesXtra::m_MilesClose(int nargs) {
	ARGNUMCHECK(0);
	MilesXtraObject *me = milesMe();
	me->stop();
	me->_fileName.clear();
	me->_member = CastMemberID();
	g_lingo->push(Datum(0));
}

void MilesXtra::m_MilesGetStatus(int nargs) {
	ARGNUMCHECK(0);
	MilesXtraObject *me = milesMe();
	int status = kSmpDone;
	if (me->_started && me->_paused)
		status = kSmpStopped;
	else if (me->_started && milesSound()->isChannelActive(me->_channel))
		status = kSmpPlaying;
	g_lingo->push(Datum(status));
}

void MilesXtra::m_MilesGetVolume(int nargs) {
	ARGNUMCHECK(0);
	g_lingo->push(Datum(milesMe()->_volume));
}

void MilesXtra::m_MilesSetVolume(int nargs) {
	ARGNUMCHECK(1);
	MilesXtraObject *me = milesMe();
	me->_volume = CLIP(g_lingo->pop().asInt(), 0, 127);
	if (me->_started)
		milesSound()->setChannelVolume(me->_channel, me->_volume * 255 / 127);
	g_lingo->push(Datum(0));
}

void MilesXtra::m_MilesGetLoopCount(int nargs) {
	ARGNUMCHECK(0);
	g_lingo->push(Datum(milesMe()->_loopCount));
}

// Takes effect at the next MilesPlay
void MilesXtra::m_MilesSetLoopCount(int nargs) {
	ARGNUMCHECK(1);
	milesMe()->_loopCount = MAX(0, g_lingo->pop().asInt());
	g_lingo->push(Datum(0));
}

void MilesXtra::m_MilesStartup(int nargs) {
	ARGNUMCHECK(0);
	g_lingo->push(Datum(0));
}

void MilesXtra::m_MilesShutdown(int nargs) {
	ARGNUMCHECK(0);
	g_lingo->push(Datum(0));
}

void MilesXtra::m_MilesReleaseHandles(int nargs) {
	ARGNUMCHECK(0);
	g_lingo->push(Datum(0));
}

void MilesXtra::m_MilesReacquireHandles(int nargs) {
	ARGNUMCHECK(0);
	g_lingo->push(Datum(0));
}

XOBJSTUB(MilesXtra::m_MilesQuickPlay, 0)
XOBJSTUB(MilesXtra::m_MilesQuickStream, 0)
XOBJSTUB(MilesXtra::m_MilesHookToSmacker, 0)
XOBJSTUB(MilesXtra::m_MilesSetWaveOutput, 0)
XOBJSTUB(MilesXtra::m_MilesGetWaveDescription, "")
XOBJSTUB(MilesXtra::m_MilesOpenXMIDI, -1)
XOBJSTUB(MilesXtra::m_MilesOpenCD, -1)
XOBJSTUB(MilesXtra::m_MilesOpenCopy, -1)
XOBJSTUB(MilesXtra::m_MilesCopyFrom, -1)
XOBJSTUB(MilesXtra::m_MilesGetPosition, 0)
XOBJSTUB(MilesXtra::m_MilesGetSpeed, 0)
XOBJSTUB(MilesXtra::m_MilesGetPan, 64)
XOBJSTUB(MilesXtra::m_MilesSetPosition, 0)
XOBJSTUB(MilesXtra::m_MilesSetSpeed, 0)
XOBJSTUB(MilesXtra::m_MilesSetPan, 0)
XOBJSTUB(MilesXtra::m_MilesGetCDTracks, 0)
XOBJSTUB(MilesXtra::m_MilesPlayCDTrack, 0)
XOBJSTUB(MilesXtra::m_MilesPlayCDMS, 0)
XOBJSTUB(MilesXtra::m_MilesGetCDStartTrackMS, 0)
XOBJSTUB(MilesXtra::m_MilesGetCDEndTrackMS, 0)
XOBJSTUB(MilesXtra::m_MilesEjectCD, 0)
XOBJSTUB(MilesXtra::m_MilesRetractCD, 0)

}
