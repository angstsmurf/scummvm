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
 * Meet MediaBand
 *
 *************************************/

/*
 * -- SoundJam Copyright © Canter Technology 1995
 * SoundJam
 * II   mNew, numberOfChannels
 * ISI  mDefineFileSound, fullPathName, numberOfBeats
 * III  mDefineCastSound, castMemberNumber, numberOfBeats
 * II   mUndefineSound, soundID
 * III  mReadSome, soundID, byteCount
 * II   mStartSound, soundID
 * II   mSwitchNew, soundID
 * II   mSwitchParallel, soundID
 * I    mHasSwitchHappened
 * X    mToggleMute
 * X    mStop
 * X    mDispose
 */

/*
 * Behaviour reversed from the Windows SOUNDJAM.DLL that ships with
 * Meet MediaBand (VIDEOS/HOUSEJAM):
 *
 * - There are 10 sound slots (IDs 0-9). mDefineCastSound loads a sound
 *   cast member into the first free slot and remembers its number of beats.
 * - One sequencer plays the current sound in a loop. A switch requested
 *   with mSwitchNew/mSwitchParallel is only queued, and takes effect at the
 *   next beat boundary; beat k of a sound ends at frame numFrames * k / beats.
 *   mSwitchNew starts the new sound from its beginning, mSwitchParallel
 *   carries on at the same frame (both sounds must then have the same length
 *   and beat count). When nothing plays, a switch starts the sound at once.
 * - mHasSwitchHappened answers 1 when no switch is pending.
 * - Undefining the current sound moves to the pending one at once, or
 *   stops when there is none.
 * - mToggleMute silences the output; mDefineFileSound and mReadSome were
 *   never implemented (they answer 0 and -20006).
 */

#include "audio/audiostream.h"
#include "audio/mixer.h"
#include "common/mutex.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/sound.h"
#include "director/castmember/sound.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/s/soundjam.h"

namespace Director {

const char *const SoundJam::xlibName = "SoundJam";
const XlibFileDesc SoundJam::fileNames[] = {
	{ "SoundJam",	nullptr },
	{ nullptr,		nullptr },
};

// Error codes returned by SOUNDJAM.DLL
enum {
	kJamErrBadChannels    = -20001,	// mNew: numberOfChannels is not 1 or 2
	kJamErrPlaying        = -20002,	// mStartSound while playing
	kJamErrBadSoundID     = -20006,
	kJamErrNoFreeSlot     = -20007,
	kJamErrNotLoaded      = -20011,
	kJamErrSampleSize     = -20012,
	kJamErrChannelCount   = -20013,
	kJamErrFormatMismatch = -20014,	// switch to a sound of another format
	kJamErrNoMember       = -20016,
	kJamErrNotSound       = -20017,
	kJamErrNoData         = -20018,
	kJamErrBadHeader      = -20020
};

const int kJamSlots = 10;

struct JamSound {
	CastMemberID member;
	int beats;
	int channels;
	int rate;
	int bits;
	uint32 frames;
	Common::SharedPtr<Common::Array<int16> > pcm;

	JamSound() : beats(1), channels(1), rate(22050), bits(8), frames(0) {}
};

// The sequencer: plays the current sound in a loop and applies a queued
// switch at the next beat boundary. Runs on the mixer thread.
class SoundJamStream : public Audio::AudioStream {
public:
	SoundJamStream(int channels) : _channels(channels), _playing(false), _muted(false),
		_hasCur(false), _hasPending(false), _pendingNew(false), _pos(0), _beat(0), _rate(22050) {
		for (int i = 0; i < kJamSlots; i++)
			_defined[i] = false;
	}

	~SoundJamStream() override {
		stop();
	}

	// AudioStream
	int readBuffer(int16 *buffer, const int numSamples) override {
		Common::StackLock lock(_mutex);
		int done = 0;
		while (done < numSamples) {
			if (!_hasCur || !_cur.frames) {
				memset(buffer + done, 0, (numSamples - done) * sizeof(int16));
				return numSamples;
			}
			// Frames until the end of the current beat
			uint32 beatEnd = (uint32)((uint64)_cur.frames * (_beat + 1) / _cur.beats);
			uint32 avail = (beatEnd > _pos ? beatEnd - _pos : 0);
			uint32 want = (numSamples - done) / _channels;
			uint32 n = MIN(avail, want);
			if (n) {
				memcpy(buffer + done, &(*_cur.pcm)[_pos * _channels], n * _channels * sizeof(int16));
				done += n * _channels;
				_pos += n;
			}
			if (_pos >= beatEnd) {
				_beat++;
				if (_beat >= _cur.beats || _pos >= _cur.frames) {
					_beat = 0;
					_pos = 0;
				}
				if (_hasPending) {
					_cur = _pending;
					_curID = _pendingID;
					_hasPending = false;
					if (_pendingNew) {
						_beat = 0;
						_pos = 0;
					}
				}
			} else if (!n) {
				break;
			}
		}
		return done;
	}
	bool isStereo() const override { return _channels == 2; }
	int getRate() const override { return _rate; }
	bool endOfData() const override { return false; }

	int define(const JamSound &snd) {
		for (int i = 0; i < kJamSlots; i++) {
			if (!_defined[i]) {
				_slots[i] = snd;
				_defined[i] = true;
				return i;
			}
		}
		return kJamErrNoFreeSlot;
	}

	void undefine(int id) {
		if (id < 0 || id >= kJamSlots || !_defined[id])
			return;
		{
			Common::StackLock lock(_mutex);
			if (_hasPending && _pendingID == id)
				_hasPending = false;
			if (_hasCur && _curID == id) {
				if (_hasPending) {
					// Move to the queued sound at once
					_cur = _pending;
					_curID = _pendingID;
					_hasPending = false;
					if (_pendingNew) {
						_pos = 0;
						_beat = 0;
					}
				} else {
					_hasCur = false;
				}
			}
		}
		if (_playing && !_hasCur)
			stop();
		_defined[id] = false;
		_slots[id] = JamSound();
	}

	int start(int id) {
		if (_playing)
			return kJamErrPlaying;
		const JamSound &snd = _slots[id];
		if (snd.bits != 8)
			return kJamErrSampleSize;
		if (snd.channels != _channels)
			return kJamErrChannelCount;

		_cur = snd;
		_curID = id;
		_hasCur = true;
		_hasPending = false;
		_pos = 0;
		_beat = 0;
		_rate = snd.rate;
		_playing = true;
		Audio::Mixer *mixer = g_system->getMixer();
		mixer->playStream(Audio::Mixer::kSFXSoundType, &_handle, this, -1,
			_muted ? 0 : Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO);
		return 0;
	}

	int switchTo(int id, bool switchNew) {
		if (id < 0 || id >= kJamSlots || !_defined[id])
			return kJamErrBadSoundID;
		if (!_playing)
			return start(id);

		Common::StackLock lock(_mutex);
		const JamSound &snd = _slots[id];
		const JamSound &cur = _cur;
		if ((!switchNew && (cur.frames != snd.frames || cur.beats != snd.beats)) ||
				cur.channels != snd.channels || cur.rate != snd.rate || cur.bits != snd.bits)
			return kJamErrFormatMismatch;
		_pending = snd;
		_pendingID = id;
		_pendingNew = switchNew;
		_hasPending = true;
		return 0;
	}

	bool hasSwitchHappened() {
		Common::StackLock lock(_mutex);
		return !_hasPending;
	}

	void toggleMute() {
		_muted = !_muted;
		if (_playing)
			g_system->getMixer()->setChannelVolume(_handle, _muted ? 0 : Audio::Mixer::kMaxChannelVolume);
	}

	void stop() {
		if (_playing)
			g_system->getMixer()->stopHandle(_handle);
		Common::StackLock lock(_mutex);
		_playing = false;
		_hasCur = false;
		_hasPending = false;
	}

	void disposeAll() {
		stop();
		for (int i = 0; i < kJamSlots; i++) {
			_defined[i] = false;
			_slots[i] = JamSound();
		}
	}

	bool isDefined(int id) const { return id >= 0 && id < kJamSlots && _defined[id]; }

private:
	Common::Mutex _mutex;
	Audio::SoundHandle _handle;
	int _channels;
	bool _playing;
	bool _muted;

	JamSound _slots[kJamSlots];
	bool _defined[kJamSlots];

	JamSound _cur;
	int _curID = -1;
	bool _hasCur;
	JamSound _pending;
	int _pendingID = -1;
	bool _hasPending;
	bool _pendingNew;
	uint32 _pos;
	int _beat;
	int _rate;
};

static const MethodProto xlibMethods[] = {
	{ "new",				SoundJam::m_new,			 1, 1,	400 },
	{ "defineFileSound",	SoundJam::m_defineFileSound, 2, 2,	400 },
	{ "defineCastSound",	SoundJam::m_defineCastSound, 2, 2,	400 },
	{ "undefineSound",		SoundJam::m_undefineSound,	 1, 1,	400 },
	{ "readSome",			SoundJam::m_readSome,		 2, 2,	400 },
	{ "startSound",			SoundJam::m_startSound,		 1, 1,	400 },
	{ "switchNew",			SoundJam::m_switchNew,		 1, 1,	400 },
	{ "switchParallel",		SoundJam::m_switchParallel,	 1, 1,	400 },
	{ "hasSwitchHappened",	SoundJam::m_hasSwitchHappened, 0, 0, 400 },
	{ "toggleMute",			SoundJam::m_toggleMute,		 0, 0,	400 },
	{ "stop",				SoundJam::m_stop,			 0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

void SoundJam::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		SoundJamObject::initMethods(xlibMethods);
		SoundJamObject *xobj = new SoundJamObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void SoundJam::close(ObjectType type) {
	if (type == kXObj) {
		SoundJamObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

SoundJamObject::SoundJamObject(ObjectType objType) : Object<SoundJamObject>("SoundJam"), _jam(nullptr), _numChannels(0) {
	_objType = objType;
}

SoundJamObject::SoundJamObject(const SoundJamObject &obj) : Object<SoundJamObject>(obj), _jam(nullptr), _numChannels(0) {
}

SoundJamObject::~SoundJamObject() {
	delete _jam;
}

void SoundJamObject::dispose() {
	// mDispose stops the sequencer and frees all sounds. Meet MediaBand's
	// House Jam keeps the disposed instance in a global and calls it again
	// when the player comes back, which the original DLL survives by reusing
	// freed memory. Keep the instance usable instead: the next call sets up
	// a fresh sequencer.
	if (_jam)
		_jam->disposeAll();
	delete _jam;
	_jam = nullptr;
	if (!_numChannels)
		Object<SoundJamObject>::dispose();
}

static SoundJamStream *getJam() {
	SoundJamObject *me = static_cast<SoundJamObject *>(g_lingo->_state->me.u.obj);
	if (!me->_jam && me->_numChannels)
		me->_jam = new SoundJamStream(me->_numChannels);
	return me->_jam;
}

void SoundJam::m_new(int nargs) {
	SoundJamObject *me = static_cast<SoundJamObject *>(g_lingo->_state->me.u.obj);
	int numberOfChannels = g_lingo->pop().asInt();

	if (numberOfChannels != 1 && numberOfChannels != 2) {
		g_lingo->push(kJamErrBadChannels);
		return;
	}

	delete me->_jam;
	me->_jam = new SoundJamStream(numberOfChannels);
	me->_numChannels = numberOfChannels;
	g_lingo->push(g_lingo->_state->me);
}

void SoundJam::m_defineFileSound(int nargs) {
	// Never implemented in SOUNDJAM.DLL: does nothing and answers 0
	g_lingo->dropStack(nargs);
	g_lingo->push(0);
}

void SoundJam::m_defineCastSound(int nargs) {
	SoundJamStream *jam = getJam();
	int numberOfBeats = g_lingo->pop().asInt();
	CastMemberID memberID = g_lingo->pop().asMemberID();
	if (!jam) {
		g_lingo->push(Datum());
		return;
	}

	CastMember *member = g_director->getCurrentMovie()->getCastMember(memberID);
	if (!member) {
		g_lingo->push(kJamErrNoMember);
		return;
	}
	if (member->_type != kCastSound) {
		g_lingo->push(kJamErrNotSound);
		return;
	}
	member->load();
	SoundCastMember *soundMember = static_cast<SoundCastMember *>(member);
	if (!soundMember->_audio) {
		g_lingo->push(kJamErrNoData);
		return;
	}
	Audio::AudioStream *stream = soundMember->_audio->getAudioStream(false, false, DisposeAfterUse::YES);
	if (!stream) {
		g_lingo->push(kJamErrBadHeader);
		return;
	}

	JamSound snd;
	snd.member = memberID;
	snd.beats = MAX(numberOfBeats, 1);
	snd.channels = stream->isStereo() ? 2 : 1;
	snd.rate = stream->getRate();
	snd.bits = soundMember->_audio->getSampleSize();
	snd.pcm.reset(new Common::Array<int16>());
	int16 buf[4096];
	int got;
	while ((got = stream->readBuffer(buf, ARRAYSIZE(buf))) > 0) {
		uint old = snd.pcm->size();
		snd.pcm->resize(old + got);
		memcpy(&(*snd.pcm)[old], buf, got * sizeof(int16));
	}
	delete stream;
	snd.frames = snd.pcm->size() / snd.channels;

	int soundID = jam->define(snd);
	debugC(5, kDebugLingoExec, "SoundJam::m_defineCastSound: %s, %d beats, %d frames at %d Hz -> %d",
		memberID.asString().c_str(), snd.beats, snd.frames, snd.rate, soundID);
	g_lingo->push(soundID);
}

void SoundJam::m_undefineSound(int nargs) {
	SoundJamStream *jam = getJam();
	int soundID = g_lingo->pop().asInt();
	if (jam)
		jam->undefine(soundID);
	g_lingo->push(0);
}

void SoundJam::m_readSome(int nargs) {
	// Never implemented in SOUNDJAM.DLL
	g_lingo->dropStack(nargs);
	g_lingo->push(kJamErrBadSoundID);
}

void SoundJam::m_startSound(int nargs) {
	SoundJamStream *jam = getJam();
	int soundID = g_lingo->pop().asInt();
	if (!jam || !jam->isDefined(soundID)) {
		g_lingo->push(kJamErrBadSoundID);
		return;
	}
	g_lingo->push(jam->start(soundID));
}

static void doSwitch(bool switchNew) {
	SoundJamStream *jam = getJam();
	int soundID = g_lingo->pop().asInt();
	if (!jam) {
		g_lingo->push(kJamErrBadSoundID);
		return;
	}
	g_lingo->push(jam->switchTo(soundID, switchNew));
}

void SoundJam::m_switchNew(int nargs) {
	doSwitch(true);
}

void SoundJam::m_switchParallel(int nargs) {
	doSwitch(false);
}

void SoundJam::m_hasSwitchHappened(int nargs) {
	SoundJamStream *jam = getJam();
	g_lingo->push(jam ? (jam->hasSwitchHappened() ? 1 : 0) : 1);
}

void SoundJam::m_toggleMute(int nargs) {
	SoundJamStream *jam = getJam();
	if (jam)
		jam->toggleMute();
}

void SoundJam::m_stop(int nargs) {
	SoundJamStream *jam = getJam();
	if (jam)
		jam->stop();
}

} // End of namespace Director
