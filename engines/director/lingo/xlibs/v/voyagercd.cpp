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
#include "backends/audiocd/audiocd.h"
#include "common/file.h"
#include "common/formats/cue.h"
#include "common/system.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/v/voyagercd.h"

/**************************************************
 *
 * USED IN:
 * amandastories
 *
 **************************************************/

/*
 * The Voyager Company's HyperCard commands for playing Red Book audio
 * through the AppleCD driver. Every command is a resource of its own.
 *
 * All of them return strings: the requested values, or the error code of
 * the driver ("0" for no error). "-1" means a wrong number of arguments.
 * Times are absolute disc times, i.e. they include the two seconds before
 * the first sector of the disc.
 *
 * CDOpen [scsiID]              Open the driver. Returns the reference number
 *                              of the driver in the high word and the drive
 *                              number in the low word, or 0 on failure
 * CDPlay                       Play from the current position
 * CDPlay m, s, f               Play from this time
 * CDPlay m, s, f, m, s, f      Play from the first to the second time
 * CDPause [state]              "0" pauses, "1" resumes. Toggles without
 *                              argument
 * CDStop [m, s, f]             Stop now, or at this time
 * CDSearch play, m, s, f       Go to this time, and play if play is 1
 * CDSearchTrack play, track    Go to this track, and play if play is 1
 * CDStatus()                   0: paused, 1: playing, 3: played to the end,
 *                              5: nothing played
 * CDElapsed()                  "track,m,s,f", counted from the disc start
 * CDElapsedTrack()             "track,m,s,f", counted from the track start
 * CDReadTOC()                  "m,s,f" of every track, separated by commas
 * CDTOCLines()                 The same with one track per line
 * CDName()                     Title of the disc
 */

namespace Director {

const char *const VoyagerCDXCMD::xlibName = "VoyagerCD";
const XlibFileDesc VoyagerCDXCMD::fileNames[] = {
	{ "CDOpen",			nullptr },
	{ "CDPlay",			nullptr },
	{ "CDPause",		nullptr },
	{ "CDStop",			nullptr },
	{ "CDSearch",		nullptr },
	{ "CDSearchTrack",	nullptr },
	{ "CDStatus",		nullptr },
	{ "CDElapsed",		nullptr },
	{ "CDElapsedTrack",	nullptr },
	{ "CDReadTOC",		nullptr },
	{ "CDTOCLines",		nullptr },
	{ "CDName",			nullptr },
	{ nullptr,			nullptr },
};

static const BuiltinProto builtins[] = {
	{ "CDOpen",			VoyagerCDXCMD::m_CDOpen,		-1, 0, 300, HBLTIN },
	{ "CDPlay",			VoyagerCDXCMD::m_CDPlay,		-1, 0, 300, HBLTIN },
	{ "CDPause",		VoyagerCDXCMD::m_CDPause,		-1, 0, 300, HBLTIN },
	{ "CDStop",			VoyagerCDXCMD::m_CDStop,		-1, 0, 300, HBLTIN },
	{ "CDSearch",		VoyagerCDXCMD::m_CDSearch,		-1, 0, 300, HBLTIN },
	{ "CDSearchTrack",	VoyagerCDXCMD::m_CDSearchTrack,	-1, 0, 300, HBLTIN },
	{ "CDStatus",		VoyagerCDXCMD::m_CDStatus,		-1, 0, 300, HBLTIN },
	{ "CDElapsed",		VoyagerCDXCMD::m_CDElapsed,		-1, 0, 300, HBLTIN },
	{ "CDElapsedTrack",	VoyagerCDXCMD::m_CDElapsedTrack, -1, 0, 300, HBLTIN },
	{ "CDReadTOC",		VoyagerCDXCMD::m_CDReadTOC,		-1, 0, 300, HBLTIN },
	{ "CDTOCLines",		VoyagerCDXCMD::m_CDTOCLines,	-1, 0, 300, HBLTIN },
	{ "CDName",			VoyagerCDXCMD::m_CDName,		-1, 0, 300, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

namespace {

enum {
	kFramesPerSecond = 75,
	// Disc times count from two seconds before the first sector
	kLeadIn = 2 * kFramesPerSecond
};

enum CDState {
	kCDPaused = 0,
	kCDPlaying = 1,
	kCDCompleted = 3,
	kCDIdle = 5
};

struct CDTrack {
	int number;
	int start;		// Disc time of the track
	int fileStart;	// Disc time of the start of the ripped audio file
};

class VoyagerCDState : public Object<VoyagerCDState> {
public:
	VoyagerCDState();
	~VoyagerCDState() override;

	void play(int start, int stop);
	void pause();
	void resume();
	void stop();
	void stopAt(int stop);
	void seek(int pos, bool andPlay);

	CDState status();
	int position();
	const CDTrack *trackAt(int pos) const;

	Common::Array<CDTrack> _tracks;

private:
	void loadTracks();

	CDState _state = kCDIdle;
	int _start = kLeadIn;		// Where playback started, or where the head is
	int _stop = 0;				// 0: play to the end of the track
	uint32 _startTime = 0;
	bool _silent = false;		// No audio to play; only keep the time
};

VoyagerCDState::VoyagerCDState() : Object<VoyagerCDState>("VoyagerCD") {
	g_system->getAudioCDManager()->open();
	loadTracks();
}

VoyagerCDState::~VoyagerCDState() {
	g_system->getAudioCDManager()->close();
}

void VoyagerCDState::loadTracks() {
	Common::File cueFile;
	if (cueFile.open("disc.cue")) {
		Common::CueSheet cue(cueFile.readString(0, cueFile.size()).c_str());
		// The times are relative to the file, so the tracks can only be
		// placed on the disc if there is one file for all of them
		if (cue.files().size() == 1) {
			for (auto &track : cue.tracks()) {
				if (track.indices.size() < 2)
					continue;
				int fileStart = track.indices[0] == -1 ? track.indices[1] : track.indices[0];
				_tracks.push_back({ track.number, track.indices[1] + kLeadIn, fileStart + kLeadIn });
			}
		} else {
			warning("VoyagerCD: disc.cue describes more than one file, ignoring it");
		}
	}

	if (_tracks.empty() && !strcmp(g_director->getGameId(), "amandastories")) {
		// The 1991 disc: a data track and a single audio track. Some ripping
		// programs include the pregap of the audio track in its file.
		const int audioStart = 6 * 60 * kFramesPerSecond + kLeadIn;
		const int audioLength = 232350;
		int fileStart = audioStart;

		const char *const names[] = { "track2", "track02", "track_2", "track_02" };
		for (auto &name : names) {
			Audio::SeekableAudioStream *stream = Audio::SeekableAudioStream::openStreamFile(name);
			if (!stream)
				continue;
			if (stream->getLength().convertToFramerate(kFramesPerSecond).totalNumberOfFrames() > audioLength + kLeadIn / 2)
				fileStart -= kLeadIn;
			delete stream;
			break;
		}

		_tracks.push_back({ 1, kLeadIn, kLeadIn });
		_tracks.push_back({ 2, audioStart, fileStart });
	}

	if (_tracks.empty())
		warning("VoyagerCD: no disc.cue, the CD audio will be silent");
}

const CDTrack *VoyagerCDState::trackAt(int pos) const {
	const CDTrack *result = nullptr;
	for (auto &track : _tracks) {
		if (!result || pos >= track.start)
			result = &track;
	}
	return result;
}

int VoyagerCDState::position() {
	if (_state != kCDPlaying)
		return _start;

	int pos = _start + (int)((uint64)(g_director->getTotalPlayTime() - _startTime) * kFramesPerSecond / 1000);
	return _stop ? MIN(pos, _stop) : pos;
}

CDState VoyagerCDState::status() {
	if (_state == kCDPlaying) {
		bool playing = _silent ? (!_stop || position() < _stop) : g_system->getAudioCDManager()->isPlaying();
		if (!playing) {
			_start = _stop ? _stop : position();
			_state = kCDCompleted;
		}
	}
	return _state;
}

void VoyagerCDState::play(int start, int stop) {
	g_system->getAudioCDManager()->stop();
	_start = start;
	_stop = stop;

	if (stop && stop <= start) {
		_state = kCDCompleted;
		return;
	}

	_state = kCDPlaying;
	_startTime = g_director->getTotalPlayTime();

	const CDTrack *track = trackAt(start);
	_silent = !track || !g_system->getAudioCDManager()->play(track->number, 1, MAX(0, start - track->fileStart), stop ? stop - start : 0);
	if (_silent)
		warning("VoyagerCD: could not play the CD audio track %d", track ? track->number : 0);
}

void VoyagerCDState::pause() {
	if (status() != kCDPlaying)
		return;
	_start = position();
	_state = kCDPaused;
	g_system->getAudioCDManager()->stop();
}

void VoyagerCDState::resume() {
	if (status() == kCDPaused)
		play(_start, _stop);
}

void VoyagerCDState::stop() {
	CDState state = status();
	if (state != kCDPlaying && state != kCDPaused)
		return;
	_start = position();
	_state = kCDCompleted;
	g_system->getAudioCDManager()->stop();
}

void VoyagerCDState::stopAt(int stop) {
	if (status() == kCDPlaying)
		play(position(), stop);
	else
		_stop = stop;
}

void VoyagerCDState::seek(int pos, bool andPlay) {
	play(pos, 0);
	if (!andPlay)
		pause();
}

VoyagerCDState *getState() {
	if (!g_lingo->_openXLibsState.contains("VoyagerCD"))
		g_lingo->_openXLibsState.setVal("VoyagerCD", new VoyagerCDState());

	return static_cast<VoyagerCDState *>(g_lingo->_openXLibsState.getVal("VoyagerCD"));
}

void pushNumber(int number) {
	g_lingo->push(Common::String::format("%d", number));
}

void wrongArguments(const char *name, int nargs) {
	warning("VoyagerCD: %s: unexpected number of arguments (%d)", name, nargs);
	g_lingo->dropStack(nargs);
	pushNumber(-1);
}

// Pops minutes, seconds and frames
int popTime() {
	int frames = g_lingo->pop().asInt();
	int seconds = g_lingo->pop().asInt();
	int minutes = g_lingo->pop().asInt();
	return (minutes * 60 + seconds) * kFramesPerSecond + frames;
}

Common::String formatTime(int time) {
	return Common::String::format("%02d,%02d,%02d", time / kFramesPerSecond / 60, time / kFramesPerSecond % 60, time % kFramesPerSecond);
}

void pushTOC(char separator) {
	Common::String result;
	for (auto &track : getState()->_tracks) {
		if (!result.empty())
			result += separator;
		result += formatTime(track.start);
	}
	g_lingo->push(result);
}

} // End of anonymous namespace

void VoyagerCDXCMD::open(ObjectType type, const Common::Path &path) {
	g_lingo->initBuiltIns(builtins);
}

void VoyagerCDXCMD::close(ObjectType type) {
	// The disc keeps playing
	g_lingo->cleanupBuiltIns(builtins);
}

void VoyagerCDXCMD::m_CDOpen(int nargs) {
	if (nargs > 1) {
		wrongArguments("CDOpen", nargs);
		return;
	}
	g_lingo->dropStack(nargs);
	getState();

	// The game only checks for a negative driver reference number
	const int16 driver = -33;
	const uint16 drive = 3;
	pushNumber((int32)(((uint32)(uint16)driver << 16) | drive));
}

void VoyagerCDXCMD::m_CDPlay(int nargs) {
	VoyagerCDState *state = getState();

	switch (nargs) {
	case 0:
		state->play(state->position(), 0);
		break;
	case 3:
		state->play(popTime(), 0);
		break;
	case 6: {
		int stop = popTime();
		int start = popTime();
		state->play(start, stop);
		break;
	}
	default:
		wrongArguments("CDPlay", nargs);
		return;
	}
	pushNumber(0);
}

void VoyagerCDXCMD::m_CDPause(int nargs) {
	VoyagerCDState *state = getState();

	if (nargs > 1) {
		wrongArguments("CDPause", nargs);
		return;
	}

	bool doPause = state->status() != kCDPaused;
	if (nargs == 1) {
		Common::String arg = g_lingo->pop().asString();
		if (arg != "0" && arg != "1") {
			pushNumber(-1);
			return;
		}
		doPause = arg == "0";
	}

	if (doPause)
		state->pause();
	else
		state->resume();
	pushNumber(0);
}

void VoyagerCDXCMD::m_CDStop(int nargs) {
	if (nargs == 0) {
		getState()->stop();
	} else if (nargs == 3) {
		getState()->stopAt(popTime());
	} else {
		wrongArguments("CDStop", nargs);
		return;
	}
	pushNumber(0);
}

void VoyagerCDXCMD::m_CDSearch(int nargs) {
	if (nargs != 4) {
		wrongArguments("CDSearch", nargs);
		return;
	}
	int pos = popTime();
	bool andPlay = g_lingo->pop().asInt() != 0;
	getState()->seek(pos, andPlay);
	pushNumber(0);
}

void VoyagerCDXCMD::m_CDSearchTrack(int nargs) {
	if (nargs != 2) {
		wrongArguments("CDSearchTrack", nargs);
		return;
	}
	int number = g_lingo->pop().asInt();
	bool andPlay = g_lingo->pop().asInt() != 0;
	for (auto &track : getState()->_tracks) {
		if (track.number == number) {
			getState()->seek(track.start, andPlay);
			pushNumber(0);
			return;
		}
	}
	warning("VoyagerCD: CDSearchTrack: no track %d", number);
	pushNumber(-50);	// paramErr
}

void VoyagerCDXCMD::m_CDStatus(int nargs) {
	if (nargs != 0) {
		wrongArguments("CDStatus", nargs);
		return;
	}
	pushNumber(getState()->status());
}

void VoyagerCDXCMD::m_CDElapsed(int nargs) {
	if (nargs != 0) {
		wrongArguments("CDElapsed", nargs);
		return;
	}
	VoyagerCDState *state = getState();
	int pos = state->position();
	const CDTrack *track = state->trackAt(pos);
	g_lingo->push(Common::String::format("%02d,%s", track ? track->number : 1, formatTime(pos).c_str()));
}

void VoyagerCDXCMD::m_CDElapsedTrack(int nargs) {
	if (nargs != 0) {
		wrongArguments("CDElapsedTrack", nargs);
		return;
	}
	VoyagerCDState *state = getState();
	int pos = state->position();
	const CDTrack *track = state->trackAt(pos);
	g_lingo->push(Common::String::format("%02d,%s", track ? track->number : 1, formatTime(MAX(0, pos - (track ? track->start : 0))).c_str()));
}

void VoyagerCDXCMD::m_CDReadTOC(int nargs) {
	if (nargs != 0) {
		wrongArguments("CDReadTOC", nargs);
		return;
	}
	pushTOC(',');
}

void VoyagerCDXCMD::m_CDTOCLines(int nargs) {
	if (nargs != 0) {
		wrongArguments("CDTOCLines", nargs);
		return;
	}
	pushTOC('\r');
}

void VoyagerCDXCMD::m_CDName(int nargs) {
	// The original looks the disc up in the "CD Remote Programs" file of the
	// system. Amanda Stories ignores the result.
	g_lingo->dropStack(nargs);
	g_lingo->push(Common::String());
}

} // End of namespace Director
