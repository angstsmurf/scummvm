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

// SNDDecoder based on snd2wav by Abraham Macias Paredes
// https://github.com/System25/drxtract/blob/master/snd2wav
// License: GNU GPL v2 (see COPYING file for details)

#include "audio/audiostream.h"
#include "common/algorithm.h"
#include "common/file.h"
#include "common/macresman.h"
#include "common/ptr.h"
#include "common/substream.h"

#include "audio/decoders/wave.h"
#include "audio/decoders/raw.h"
#include "audio/softsynth/pcspk.h"
#include "audio/decoders/adpcm.h"
#include "audio/decoders/aiff.h"
#include "audio/decoders/mac_snd_mace.h"
#include "audio/decoders/mp3.h"

#include "director/director.h"
#include "director/movie.h"
#include "director/sound.h"
#include "director/window.h"
#include "director/castmember/sound.h"

namespace Director {

// A sound that MacroMix plays: it can start with silence and end early, both
// when the mixing buffers reach that point
class MacroMixStream : public Audio::AudioStream {
public:
	MacroMixStream(Audio::AudioStream *stream, uint32 delay, int pitchShiftPercent) :
			_stream(stream), _rate(stream->getRate() * pitchShiftPercent / 100), _limit(-1) {
		_silence = toSamples(delay);
	}

	int readBuffer(int16 *buffer, const int numSamples) override {
		int wanted = _limit < 0 ? numSamples : (int)MIN<int64>(numSamples, _limit);
		int done = (int)MIN<int64>(wanted, _silence);
		memset(buffer, 0, done * sizeof(int16));
		_silence -= done;

		if (done < wanted) {
			int read = _stream->readBuffer(buffer + done, wanted - done);
			if (read > 0)
				done += read;
		}
		if (_limit >= 0)
			_limit -= done;
		return done;
	}

	bool isStereo() const override { return _stream->isStereo(); }
	int getRate() const override { return _stream->getRate(); }
	bool endOfData() const override { return !_limit || (!_silence && _stream->endOfData()); }
	bool endOfStream() const override { return !_limit || (!_silence && _stream->endOfStream()); }

	// End the sound after this many milliseconds
	void stopAfter(uint32 delay) {
		int64 limit = toSamples(delay);
		if (_limit < 0 || limit < _limit)
			_limit = limit;
	}

	// The counterpart of Audio::Mixer::loopChannel()
	void loop() {
		Audio::RewindableAudioStream *stream = dynamic_cast<Audio::RewindableAudioStream *>(_stream.get());
		if (!stream)
			return;
		_stream.release();
		_stream.reset(new Audio::LoopingAudioStream(stream, 0, DisposeAfterUse::YES, false));
	}

private:
	int64 toSamples(uint32 ms) const {
		return (int64)ms * _rate / 1000 * (_stream->isStereo() ? 2 : 1);
	}

	Common::ScopedPtr<Audio::AudioStream> _stream;
	int _rate; // the rate it plays at
	int64 _silence; // samples left before the sound starts
	int64 _limit; // samples left until the sound is cut off, or -1
};

// Fill in the times that were not given, for a sound of this length. Measured
// in real D8.5 (T_SNDT01). Returns false if there is nothing to play.
bool SoundRange::resolve(int length) {
	start = MAX(start, 0);
	end = end < 0 ? length : MIN(end, length);
	if (start >= end)
		return false;

	loopStart = loopStart < 0 ? start : loopStart;
	loopEnd = loopEnd < 0 ? end : MIN(loopEnd, length);
	if (loops != 1 && (loopStart >= loopEnd || start >= loopEnd)) {
		warning("SoundRange::resolve(): Unusable loop from %d to %d, playing it once", loopStart, loopEnd);
		loops = 1;
	}
	return true;
}

// How long the sound plays with its loops, or 0 for ever
uint32 SoundRange::totalTime() const {
	if (loops == 1)
		return end - start;
	if (!loops)
		return 0;
	return MAX(0, (loopEnd - start) + (loops - 2) * (loopEnd - loopStart) + (end - loopStart));
}

// The number of the pass through the loop that plays after this time
int64 SoundRange::loopsBegun(uint32 elapsed) const {
	int64 pos = (int64)start + elapsed;
	int64 pass = pos < loopEnd ? 1 : (pos - loopEnd) / (loopEnd - loopStart) + 2;
	return loops ? MIN<int64>(pass, loops) : pass;
}

// The place in the sound after this time
uint32 SoundRange::timeAt(uint32 elapsed) const {
	int64 pos = (int64)start + elapsed;
	if (broken) // D8.5 counts no further pass after breakLoop(), so this runs past the loop (T_SNDQ05)
		return pos - (int64)(brokenPasses - 1) * (loopEnd - loopStart);
	if (loops != 1)
		pos -= (loopsBegun(elapsed) - 1) * (loopEnd - loopStart);
	return MIN<int64>(pos, MAX(end, loopEnd));
}

// A pass is taken off when the sound gets to the start of the loop. It never
// does in the first pass when it starts later than that.
int SoundRange::loopsRemainingAt(uint32 elapsed) const {
	if (loops == 1 || !loops || broken)
		return 0;
	if ((int64)start + elapsed < loopStart)
		return loops;
	return loops - loopsBegun(elapsed) + (start > loopStart ? 1 : 0);
}

// breakLoop() in D8.5 (T_SNDQ05, Sound Control.x32 FUN_20006086 and
// FUN_2000599e). The Xtra makes the loop as it reads the sound ahead, and what
// it has read is not taken back: the loop goes on for 0.7 to 1.3 s more,
// depending on how full the buffers are, and then the tail up to the end time
// follows. A loop for ever that is shorter than 900 ms is repeated by the
// sound device instead; with a tail after it, it ended about 0.3 s after the
// call. Without a tail the channel stayed busy as long as for the other loops.
// Returns how many passes are left to play, this one included.
int SoundRange::breakLoopAt(uint32 elapsed) {
	if (loops == 1)
		return 1;
	const bool deviceLoop = !loops && loopEnd - loopStart < 900 && end > loopEnd;
	int64 now = loopsBegun(elapsed);
	loops = loopsBegun(elapsed + (deviceLoop ? 250 : 900));
	brokenPasses = now;
	broken = true;
	return loops - now + 1;
}

// Plays a SoundRange of a sound: from the start to the end of the loop, back
// to the start of the loop for every further pass, and the last time on to
// the end
class SoundRangeStream : public Audio::LoopableAudioStream {
public:
	SoundRangeStream(Audio::SeekableAudioStream *stream, const SoundRange &range) :
			_stream(stream), _loops(range.loops), _completeIterations(0) {
		_end = toFrames(range.end);
		_loopStart = toFrames(range.loopStart);
		_loopEnd = toFrames(range.loopEnd);
		if (_loopStart >= _loopEnd)
			_loops = 1;
		seekTo(toFrames(range.start));
	}

	int readBuffer(int16 *buffer, const int numSamples) override {
		const int channels = isStereo() ? 2 : 1;
		int done = 0;
		while (done < numSamples && !endOfStream()) {
			bool last = isLastPass();
			int64 left = (last ? _end : _loopEnd) - _pos;
			if (left > 0) {
				int read = _stream->readBuffer(buffer + done, (int)MIN<int64>(numSamples - done, left * channels));
				if (read > 0) {
					done += read;
					_pos += read / channels;
					continue;
				}
				if (last) {
					_pos = _end; // the sound is shorter than it said
					break;
				}
				if (_pos <= _loopStart) {
					_failed = true; // no sound in the loop
					break;
				}
			}
			_completeIterations++;
			seekTo(_loopStart);
		}
		return done;
	}

	bool isStereo() const override { return _stream->isStereo(); }
	int getRate() const override { return _stream->getRate(); }
	bool endOfData() const override { return _failed || (isLastPass() && _pos >= _end); }
	bool endOfStream() const override { return endOfData(); }

	uint getCompleteIterations() const override { return _completeIterations; }
	void setRemainingIterations(uint loops) override { _loops = loops ? _completeIterations + loops : 0; }

private:
	bool isLastPass() const { return _loops && _completeIterations + 1 >= _loops; }
	int64 toFrames(int ms) const { return (int64)ms * getRate() / 1000; }

	void seekTo(int64 frame) {
		if (!_stream->seek(Audio::Timestamp(0, (int)frame, getRate())))
			_failed = true;
		_pos = frame;
	}

	Common::ScopedPtr<Audio::SeekableAudioStream> _stream;
	uint _loops; // 0 for ever
	uint _completeIterations;
	int64 _pos, _end, _loopStart, _loopEnd; // in frames
	bool _failed = false;
};

DirectorSound::DirectorSound(Window *window) : _window(window) {
	uint numChannels = 2;
	if (g_director->getVersion() >= 300) {
		numChannels = 4;
	}

	for (uint i = 1; i <= numChannels; i++) {
		_channels[i] = new SoundChannel();
	}

	_mixer = g_system->getMixer();

	_speaker = new Audio::PCSpeaker();
	_speaker->init();

	_enable = true;
}

DirectorSound::~DirectorSound() {
	this->stopSound();
	unloadSampleSounds();
	delete _speaker;
	for (auto &it : _channels)
		delete it._value;
}

SoundChannel *DirectorSound::getChannel(int soundChannel) {
	if (!assertChannel(soundChannel))
		return nullptr;
	return _channels[soundChannel];
}

// The length of a sound in milliseconds, or 0 when it is not known (a
// looping sound, or a stream that cannot seek)
static uint32 streamLengthMs(Audio::AudioStream *stream) {
	Audio::SeekableAudioStream *seekable = dynamic_cast<Audio::SeekableAudioStream *>(stream);
	return seekable ? seekable->getLength().msecs() : 0;
}

// the duration of a sound member, D8
uint32 AudioDecoder::getLengthMs() {
	Common::ScopedPtr<Audio::AudioStream> stream(getAudioStream());
	return streamLengthMs(stream.get());
}

void DirectorSound::playFile(Common::String filename, int soundChannel) {
	if (!assertChannel(soundChannel))
		return;

	if (debugChannelSet(-1, kDebugFast))
		return;

	AudioFileDecoder af(filename);
	Audio::AudioStream *sound = af.getAudioStream(false, false, DisposeAfterUse::YES);

	setChannelDefaultVolume(soundChannel);
	stopSound(soundChannel);

	startStream(sound, soundChannel);

	// Set the last played sound so that cast member 0 in the sound channel doesn't stop this file.
	setLastPlayedSound(soundChannel, SoundID(), false);
	_channels[soundChannel]->fromLastMovie = false;

	// Its markers send cuePassed like those of a sound member
	// (Loranga KARAOKE.DXR lights the lyrics and starts the dances by them)
	if (sound)
		af.readCuePoints(_channels[soundChannel]->fileCuePoints, _channels[soundChannel]->fileCuePointNames);
}

void DirectorSound::playMCI(Audio::SeekableAudioStream *stream, uint32 from, uint32 to) {
	debugC(5, kDebugSound, "DirectorSound::playMCI(): from %d to %d, length %d ms", from, to, stream->getLength().msecs());

	// The alias keeps the stream, so it can be played again
	_mixer->stopHandle(_scriptSound);
	// Without a "to", play to the end. Never go past it: a huge end time
	// overflows the frame count and plays nothing.
	Audio::Timestamp end = stream->getLength();
	if (to < (uint32)end.msecs())
		end = Audio::Timestamp(to, stream->getRate());

	Audio::SubSeekableAudioStream *subSeekStream = new Audio::SubSeekableAudioStream(stream, Audio::Timestamp(from, stream->getRate()), end, DisposeAfterUse::NO);
	_mciStream = stream;

	// TODO: make sound enable settings work on this one
	_mixer->playStream(Audio::Mixer::kSFXSoundType, &_scriptSound, subSeekStream, -1, mixerVolume(Audio::Mixer::kMaxChannelVolume));
}

bool DirectorSound::isMCIPlaying(Audio::SeekableAudioStream *stream) const {
	return _mciStream == stream && _mixer->isSoundHandleActive(_scriptSound);
}

void DirectorSound::stopMCI(Audio::SeekableAudioStream *stream) {
	if (_mciStream != stream)
		return;

	debugC(5, kDebugSound, "DirectorSound::stopMCI()");
	_mixer->stopHandle(_scriptSound);
	_mciStream = nullptr;
}

// live is for sound(n).volume of D8.5, which reads the volume that the mixer
// plays at: 0 after a fade out. "the volume of sound n" reads the stored
// volume, which a fade that ends at 0 leaves alone (T_SNDQ04; Iml32.dll
// 0x69029840 and ordinal 1919).
uint8 DirectorSound::getChannelVolume(int soundChannel, bool live) {
	if (!assertChannel(soundChannel))
		return 0;

	if (!_enable)
		return 0;

	// After a fade out the sound stays silent, but D4 to D6 already report the
	// volume of the next sound, and so does D8. D3 and D7 report 0
	// (T_FADE01); Seven Colors waits for that 0.
	int version = g_director->getVersion();
	// In D8.5 the volume from before a fade out comes back when the sound
	// ends or is stopped (Iml32.dll 0x69029ec0)
	if (live && version >= 850 && !(_channels[soundChannel]->fadedOut && !isChannelActive(soundChannel)))
		return _channels[soundChannel]->volume;
	// D8.0 reads the same in both ways once the fade is over (T_SNDQ04)
	if (live && version >= 800 && version < 850 && _channels[soundChannel]->fade)
		return _channels[soundChannel]->volume;
	if (_channels[soundChannel]->heldVolume >= 0)
		return _channels[soundChannel]->heldVolume;
	if (_channels[soundChannel]->fadedOut && ((version >= 400 && version < 700) || version >= 800))
		return _volumes.getValOrDefault(soundChannel, Audio::Mixer::kMaxChannelVolume);

	return _channels[soundChannel]->volume;
}

// The volume of a sound about to start
void DirectorSound::setChannelDefaultVolume(int soundChannel) {
	SoundChannel *channel = _channels[soundChannel];

	// A new sound doesn't end a fade, it fades along (T_FADE01, D4 to D8.5)
	if (channel->fade) {
		if (channel->fade->keepOnSound) {
			restartFadeOut(soundChannel);
			return;
		}
		cancelFade(soundChannel);
	}

	channel->fadedOut = false;
	// After a fadeTo(0) the volume of the sound reads the old one in D10 (and
	// in MX) during the next sound as well, which is silent there too (T_SNDQ04)
	if (g_director->getVersion() < 1000)
		channel->heldVolume = -1;

	// The user's volume setting is applied by the mixer, not here: movies
	// wait for the volume to come back to 255
	int vol = _volumes.getValOrDefault(soundChannel, Audio::Mixer::kMaxChannelVolume);

	channel->volume = vol;
}

void DirectorSound::setChannelPitchShift(int soundChannel, int pitchShiftPercent) {
	_channels[soundChannel]->pitchShiftPercent = pitchShiftPercent;
	if (isChannelActive(soundChannel)) {
		_mixer->setChannelRate(_channels[soundChannel]->handle, _channels[soundChannel]->originalRate*_channels[soundChannel]->pitchShiftPercent/100);
	}
}

// Whether the sounds go through MacroMix, the software mixer of Director for
// Windows. Director 3 has none. DirectSound replaced it as the default in
// Director 7.0.1.
bool DirectorSound::usesMacroMix() const {
	if (g_director->getPlatform() != Common::kPlatformWindows)
		return false;

	// A projector can also play movies made with an earlier version
	int version = MAX(g_director->getVersion(), g_director->getDescriptionVersion());
	return version >= 400 && (version < 700 || (version < 800 && g_director->_isDirector700));
}

// MacroMix fills a queue of buffers ahead of time, so a change is heard when
// the first buffer that is not yet filled gets its turn. The times are from
// recordings of real Win D4, D5, D6 and D7 (T_SLAT01): sounds start 0.4 to
// 0.7 s late while another one plays, always a whole number of buffers after
// the device started.
// Returns the time until that buffer in milliseconds, and starts the device
// if it is idle: then there is no delay.
uint32 DirectorSound::mixDelay() {
	bool running = false;
	for (auto &it : _channels)
		running |= _mixer->isSoundHandleActive(it._value->handle);
	for (int i = (int)_mixTails.size() - 1; i >= 0; i--) {
		if (_mixer->isSoundHandleActive(_mixTails[i]))
			running = true;
		else
			_mixTails.remove_at(i);
	}

	uint32 now = g_system->getMillis();
	if (!running) {
		_mixStartTime = now;
		return 0;
	}

	// Sounds that start together all make it into the first buffer
	const uint32 kTogetherMs = 50;
	uint32 elapsed = now - _mixStartTime;
	if (elapsed < kTogetherMs)
		return 0;

	// The sound already queued, and the length of a buffer: 2048 samples
	// at 11025 Hz
	const uint32 queued = g_director->getVersion() < 600 ? 430 : 490;
	const uint64 kBufferUs = 2048 * (uint64)1000000 / 11025;
	uint64 buffer = ((uint64)(elapsed + queued) * 1000 + kBufferUs - 1) / kBufferUs;
	return (uint32)(buffer * kBufferUs / 1000) - elapsed;
}

// The channel's MacroMix stream while it plays. The mixer deletes it when it
// ends, so hold the mixer's mutex around this call and the use of the result.
MacroMixStream *DirectorSound::lockedMixStream(SoundChannel *channel) {
	return _mixer->isSoundHandleActive(channel->handle) ? channel->mixStream : nullptr;
}

// Stop the channel's stream. MacroMix resets the device when this was the
// last sound. Otherwise the part already in its buffers is still heard.
void DirectorSound::endStream(int soundChannel) {
	SoundChannel *channel = _channels[soundChannel];

	bool othersPlaying = false;
	for (auto &it : _channels) {
		if (it._value != channel && _mixer->isSoundHandleActive(it._value->handle))
			othersPlaying = true;
	}

	if (othersPlaying && usesMacroMix()) {
		uint32 delay = mixDelay();
		Common::StackLock lock(_mixer->mutex());
		MacroMixStream *stream = lockedMixStream(channel);
		if (stream && delay) {
			stream->stopAfter(delay);
			_mixTails.push_back(channel->handle);
			channel->handle = Audio::SoundHandle();
		}
	}

	_mixer->stopHandle(channel->handle);
	channel->mixStream = nullptr;

	if (!othersPlaying) {
		for (auto &tail : _mixTails)
			_mixer->stopHandle(tail);
		_mixTails.clear();
	}
}

void DirectorSound::startStream(Audio::AudioStream *stream, int soundChannel) {
	SoundChannel *channel = _channels[soundChannel];

	channel->lengthMs = streamLengthMs(stream);
	channel->hasRange = false;
	channel->mixStream = nullptr;
	channel->startDelay = 0;
	if (stream && usesMacroMix()) {
		channel->startDelay = mixDelay();
		channel->mixStream = new MacroMixStream(stream, channel->startDelay, channel->pitchShiftPercent);
		stream = channel->mixStream;
		debugC(5, kDebugSound, "DirectorSound::startStream(): channel %d starts after %d ms", soundChannel, channel->startDelay);
	}

	_mixer->playStream(Audio::Mixer::kSFXSoundType, &channel->handle, stream, -1, mixerVolume(channel->volume), channel->pan * 127 / 100);
	channel->originalRate = (int)_mixer->getChannelRate(channel->handle);
	if (channel->pitchShiftPercent != 100)
		_mixer->setChannelRate(channel->handle, channel->originalRate * channel->pitchShiftPercent / 100);
}

// How long the channel's sound has been heard, in milliseconds
uint32 DirectorSound::streamElapsedTime(SoundChannel *channel) {
	uint32 elapsed = _mixer->getSoundElapsedTime(channel->handle);
	return elapsed > channel->startDelay ? elapsed - channel->startDelay : 0;
}

void DirectorSound::playStream(Audio::AudioStream &stream, int soundChannel) {
	if (!assertChannel(soundChannel))
		return;

	setChannelDefaultVolume(soundChannel);
	endStream(soundChannel);
	startStream(&stream, soundChannel);
	_channels[soundChannel]->fromLastMovie = false;
	_channels[soundChannel]->fromFPlay = false;
}

void DirectorSound::playSound(SoundID soundID, int soundChannel, bool forPuppet, Window *source) {
	switch (soundID.type) {
	case kSoundCast:
		playCastMember(CastMemberID(soundID.u.cast.member, soundID.u.cast.castLib), soundChannel, forPuppet, source);
		break;
	case kSoundExternal:
		playExternalSound(soundID.u.external.menu, soundID.u.external.submenu, soundChannel);
		break;
	case kSoundNone:
		stopSound(soundChannel);
		break;
	}
}

// The movie whose cast a sound from this window is in. Windows share the
// stage's channels, so a puppetSound in a window (Jewels of the Oracle's
// puzzles) plays that window's member, not the stage's (#17548).
Movie *DirectorSound::sourceMovie(Window *source) const {
	if (!source)
		source = _window;
	return source ? source->getCurrentMovie() : nullptr;
}

// A window that closes leaves its sounds playing, but they now count as
// the stage's. The stage's empty sound channel does not stop them: only a
// new sound does (T_SNDW01). Their member numbers mean nothing to the
// stage, so the stage's next sound is always a change.
void DirectorSound::forgetWindow(Window *window) {
	for (auto &it : _channels) {
		if (it._value->lastPlayedWindow == window) {
			it._value->lastPlayedWindow = nullptr;
			it._value->lastPlayedSound = SoundID();
			it._value->stopOnZero = false;
		}
		if (it._value->puppetWindow == window)
			it._value->puppetWindow = nullptr;
	}
	forgetPuppets(window);
}

// The key for a window's puppet flags. D4 and D5 keep them per window
// (T_SNDW01 in real Win D4 and D5); later versions are untested, so there
// every window shares the stage's.
Window *DirectorSound::puppetHolder(Window *window) const {
	if (window == _window || g_director->getVersion() >= 600)
		return nullptr;
	return window;
}

// A window that closes or goes to another movie loses its puppet sounds.
void DirectorSound::forgetPuppets(Window *window) {
	if (!window || window == _window)
		return;
	for (auto &it : _channels) {
		if (isChannelPuppet(it._key, window))
			disablePuppetSound(it._key, window);
		Common::Array<Window *> &pending = it._value->pendingStops;
		for (uint i = 0; i < pending.size(); i++) {
			if (pending[i] == window) {
				pending.remove_at(i);
				break;
			}
		}
	}
}

// Whether this is a movie for the Macintosh player of Director 2 or older
static bool isMacD2() {
	return g_director->getVersion() < 300 && g_director->getPlatform() == Common::kPlatformMacintosh;
}

void DirectorSound::playCastMember(CastMemberID memberID, int soundChannel, bool forPuppet, Window *source, const SoundRange *range) {
	if (!assertChannel(soundChannel))
		return;
	if (source == _window)
		source = nullptr;

	if (memberID.member == 0) {
		// Normally cast member 0 stops the sound.
		// But there are some sounds where it doesn't. Those are:
		//   1. playFile
		//   2. FPlay
		//   3. non-puppet looping sounds
		//   4. maybe more?
		//   5. in D4, a sound another window started: the stage's empty
		//      channel leaves a window's puppet sound alone (Mac D4
		//      Sound_updateChannel 0x1b602 stops for an empty channel only
		//      when the movie is not playing; T_SNDW01)
		if (g_director->getVersion() >= 400 && g_director->getVersion() < 500 &&
				_channels[soundChannel]->lastPlayedWindow != source)
			return;
		// The Mac D2 player also cuts a looping sound at once (Warlock demo
		// OVWD 103, 0xab6, sends restCmd; measured in System 7 Smash)
		if (shouldStopOnZero(soundChannel) || (isMacD2() &&
				_channels[soundChannel]->lastPlayedSound.type == kSoundCast &&
				_channels[soundChannel]->lastPlayedSound.u.cast.member != 0)) {
			stopSound(soundChannel);
		} else if (g_director->getVersion() >= 300 && !_channels[soundChannel]->fromLastMovie) {
			// A looping sound ends after the current loop iteration, from D3
			// on (Mac L-Zone 0x15a4c, Win YBR waveOutBreakLoop at 1058:1ba6)
			// If there is a loopable stream specified, set the loop to expire by itself
			if (_channels[soundChannel]->loopPtr && !_channels[soundChannel]->fromFPlay) {
				debugC(5, kDebugSound, "DirectorSound::playCastMember(): telling loop in channel %d to stop", soundChannel);
				_channels[soundChannel]->loopPtr->setRemainingIterations(1);
				_channels[soundChannel]->loopPtr = nullptr;
			}

			// Don't stop the currently playing sound, just set the last played sound to 0.
			// A file from "sound playFile" keeps its cue points.
			SoundChannel *channel = _channels[soundChannel];
			if (channel->lastPlayedSound == SoundID() && !channel->fileCuePoints.empty()) {
				channel->stopOnZero = false;
				channel->movieChanged = false;
			} else {
				setLastPlayedSound(soundChannel, SoundID(), false);
			}
		}
	} else {
		Movie *movie = sourceMovie(source);
		CastMember *soundCast = movie ? movie->getCastMember(memberID) : nullptr;
		if (soundCast) {
			if (soundCast->_type != kCastSound) {
				warning("DirectorSound::playCastMember: attempted to play a non-SoundCastMember %s", memberID.asString().c_str());
			} else {
				bool looping = ((SoundCastMember *)soundCast)->_looping;
				bool stopOnZero = true;

				// For a non-puppet sound, if the sound is the same ID as the last
				// played, do nothing.
				bool sameWindow = _channels[soundChannel]->lastPlayedWindow == source;
				if (!forPuppet && sameWindow && isLastPlayedSound(soundChannel, memberID))
					return;

				// Mac D4 (Jewels FUN_0001b602) compares only the sound type and
				// member number with a global channel record that a movie switch
				// leaves alone, so a sound already playing goes on in the next
				// movie (Kyoto street music). It then belongs to this movie's
				// score again: a 0 stops it.
				if (!forPuppet && g_director->getVersion() >= 400 && g_director->getVersion() < 500 &&
						_channels[soundChannel]->movieChanged && sameWindow &&
						_channels[soundChannel]->lastPlayedSound == SoundID(kSoundCast, memberID.member, memberID.castLib)) {
					setLastPlayedSound(soundChannel, _channels[soundChannel]->lastPlayedSound, !looping);
					_channels[soundChannel]->fromLastMovie = false;
					return;
				}

				if (!forPuppet && looping) {
					// We know that this is a non-puppet, looping sound.
					// We don't want to stop it if this channel's cast member changes to 0.
					stopOnZero = false;
				}

				AudioDecoder *ad = ((SoundCastMember *)soundCast)->_audio;
				if (!ad) {
					warning("DirectorSound::playCastMember: no audio data attached to %s", memberID.asString().c_str());
					return;
				}

				Audio::AudioStream *as;
				SoundRange played;
				if (range) {
					as = ad->getAudioStream(false, forPuppet);
					Audio::SeekableAudioStream *seekable = dynamic_cast<Audio::SeekableAudioStream *>(as);
					if (seekable) {
						played = *range;
						if (!played.resolve(seekable->getLength().msecs())) {
							delete as;
							stopSound(soundChannel);
							return;
						}
						as = new SoundRangeStream(seekable, played);
						looping = played.loops != 1;
					} else if (as) {
						warning("DirectorSound::playCastMember: can't seek in %s, playing all of it", memberID.asString().c_str());
						range = nullptr;
						looping = false;
					}
				} else {
					as = ad->getAudioStream(looping, forPuppet);
				}

				if (!as) {
					warning("DirectorSound::playCastMember: audio data failed to load from cast");
					return;
				}
				// For looping sounds, keep a copy of the AudioStream so it is
				// possible to gracefully stop the playback
				if (looping)
					_channels[soundChannel]->loopPtr = dynamic_cast<Audio::LoopableAudioStream *>(as);
				else
					_channels[soundChannel]->loopPtr = nullptr;
				playStream(*as, soundChannel);
				if (range) {
					_channels[soundChannel]->hasRange = true;
					_channels[soundChannel]->range = played;
					_channels[soundChannel]->lengthMs = played.end;
				}
				debugC(5, kDebugSound, "DirectorSound::playCastMember(): playing cast ID %s, channel %d, looping %d, stopOnZero %d, forPuppet %d, volume %d", memberID.asString().c_str(), soundChannel, looping, stopOnZero, forPuppet, _channels[soundChannel]->volume);
				setLastPlayedSound(soundChannel, memberID, stopOnZero);
				_channels[soundChannel]->lastPlayedWindow = source;
			}
		} else {
			warning("DirectorSound::playCastMember: couldn't find %s", memberID.asString().c_str());
		}
	}
}

void DirectorSound::setSoundEnabled(bool enabled) {
	if (_enable == enabled)
		return;

	if (!enabled) {
		for (auto &it : _channels) {
			if (it._value)
				it._value->restartOnEnable = !it._value->puppet.isZero() && isChannelActive(it._key);
		}
		stopSound();
		_enable = false;
		return;
	}

	_enable = true;

	// A puppet sound that was cut off starts over. Checked in D4 for Windows.
	// The score's own sounds are started again with the next frame.
	if (g_director->getVersion() < 400 || g_director->getVersion() >= 500)
		return;
	for (auto &it : _channels) {
		if (!it._value || !it._value->restartOnEnable)
			continue;
		it._value->restartOnEnable = false;
		if (!it._value->puppet.isZero() && !isChannelActive(it._key)) {
			it._value->newPuppet = true;
			playPuppetSound(it._key, it._value->puppetWindow);
		}
	}
}

void SNDDecoder::loadExternalSoundStream(Common::SeekableReadStreamEndian &stream) {
	_size = stream.readUint32BE();

	uint16 sampleRateFlag = stream.readUint16();
	/*uint16 unk2 = */ stream.readUint16();

	_data = (byte *)malloc(_size);
	stream.read(_data, _size);

	switch (sampleRateFlag) {
	case 1:
		_rate = 22254;
		break;
	case 2:
		_rate = 11127;
		break;
	case 3:
		_rate = 7300;
		break;
	case 4:
		_rate = 5500;
		break;
	default:
		warning("DirectorSound::loadExternalSoundStream: Can't handle sampleRateFlag %d, using default one", sampleRateFlag);
		_rate = 5500;
		break;
	}

	// this may related to the unk2 flag
	// TODO: figure out how to read audio flags
	_flags = Audio::FLAG_UNSIGNED;
	_channels = 1;
}

void DirectorSound::registerFade(int soundChannel, bool fadeIn, int ticks, bool autoStop) {
	if (!assertChannel(soundChannel))
		return;

	// Fades start from the volume that Lingo sees. Before D6 a fade in always
	// goes up to 255, later to the volume it starts with (T_FADE01).
	int volume = getChannelVolume(soundChannel);
	int startVol = fadeIn ? 0 : volume;
	int targetVol = fadeIn ? (g_director->getVersion() < 600 ? (int)Audio::Mixer::kMaxChannelVolume : volume) : 0;
	registerFade(soundChannel, startVol, targetVol, ticks, autoStop);

	if (_channels[soundChannel]->fade) {
		FadeParams *fade = _channels[soundChannel]->fade;
		fade->scripted = true;
		fade->keepOnSound = true;
		fade->fadeIn = fadeIn;
		fade->restoreOnStop = !fadeIn && g_director->getVersion() >= 850;
		fade->hadSound = isChannelActive(soundChannel);
	}
}

void DirectorSound::registerFadeTo(int soundChannel, int targetVol, int ticks) {
	if (!assertChannel(soundChannel))
		return;

	int oldVol = getChannelVolume(soundChannel);
	registerFade(soundChannel, getChannelVolume(soundChannel, true), targetVol, ticks, false);
	if (_channels[soundChannel]->fade && g_director->getVersion() >= 800) {
		_channels[soundChannel]->fade->keepOnSound = true;
		// At the end of a fade to 0 the stored volume is not updated: Lingo
		// reads the old one until the next sound starts, silent (T_SNDQ04)
		if (targetVol == 0)
			_channels[soundChannel]->fade->heldVolume = oldVol;
	}
	// Like a volume set by Lingo, it stays for the next sound. In D8.0 a
	// fade to 0 is a fade out: the next sound has the old volume (T_SNDQ04)
	if (targetVol != 0 || g_director->getVersion() >= 850)
		_volumes[soundChannel] = targetVol;
}

void DirectorSound::registerFade(int soundChannel, int startVol, int targetVol, int ticks, bool autoStop) {
	if (!assertChannel(soundChannel))
		return;

	debugC(5, kDebugSound, "DirectorSound::registerFade(): registered fading channel %d over %d ticks, startVol: %d, targetVol: %d, autostop: %d", soundChannel, ticks, startVol, targetVol, autoStop);

	// sound enable is not working on fade sounds, so we just return directly when sounds are not enabling
	if (!_enable)
		return;

	cancelFade(soundChannel);

	_channels[soundChannel]->fadedOut = false;
	_channels[soundChannel]->heldVolume = -1;
	_channels[soundChannel]->fade = new FadeParams(startVol, targetVol, ticks, _window->getVM()->getMacTicks(), targetVol > startVol, autoStop);
	_mixer->setChannelVolume(_channels[soundChannel]->handle, mixerVolume(startVol));

	_channels[soundChannel]->volume = startVol;
}

bool DirectorSound::fadeChannels() {
	bool ongoing = false;

	for (auto &it : _channels) {
		FadeParams *fade = it._value->fade;
		if (!fade)
			continue;

		bool hasSound = isChannelActive(it._key);
		if (fade->hadSound && !hasSound)
			restartFadeOut(it._key);
		fade->hadSound = hasSound;

		fade->lapsedTicks = _window->getVM()->getMacTicks() - fade->startTicks;
		if (fade->lapsedTicks >= fade->totalTicks) {
			// The last step can come late. Always arrive at the target, since
			// movies wait for the volume to get there.
			it._value->volume = fade->targetVol;
			_mixer->setChannelVolume(it._value->handle, mixerVolume(fade->targetVol));

			it._value->heldVolume = fade->heldVolume;
			if (fade->scripted) {
				it._value->fadedOut = !fade->fadeIn;
				// The next sound starts at full volume again before D6, at
				// the volume Lingo set last in D6 and later
				if (g_director->getVersion() < 600)
					_volumes[it._key] = Audio::Mixer::kMaxChannelVolume;
			}

			bool autoStop = fade->autoStop;
			delete fade;
			it._value->fade = nullptr;
			if (autoStop)
				stopSound(it._key);
			continue;
		}

		int fadeVol = fade->startVol + (fade->targetVol - fade->startVol) * fade->lapsedTicks / fade->totalTicks;

		debugC(5, kDebugSound, "DirectorSound::fadeChannel(): fading channel %d volume to %d", it._key, fadeVol);
		_mixer->setChannelVolume(it._value->handle, mixerVolume(fadeVol));

		it._value->volume = fadeVol;
		ongoing = true;
	}
	return ongoing;
}

// In D8.5 the first time a sound stops during a fade out, the volume from before
// the fade comes back and the fade out starts over at its full length. It
// doesn't matter whether Lingo stops it, a new sound replaces it or it ends by
// itself. Fade ins, fadeTo and channels without a sound are not affected
// (Iml32.dll 0x69029ec0; the flag is set by ordinal 1920 for fadeOut only).
// In D8.0 the fade out runs on, as in D7.
void DirectorSound::restartFadeOut(int soundChannel) {
	FadeParams *fade = _channels[soundChannel]->fade;
	if (!fade || !fade->restoreOnStop)
		return;
	if (!fade->hadSound && !isChannelActive(soundChannel))
		return;

	fade->restoreOnStop = false;
	fade->startTicks = _window->getVM()->getMacTicks();
	fade->lapsedTicks = 0;
	_channels[soundChannel]->volume = fade->startVol;
	_mixer->setChannelVolume(_channels[soundChannel]->handle, mixerVolume(fade->startVol));
}

void DirectorSound::cancelFade(int soundChannel) {
	if (!assertChannel(soundChannel))
		return;
	// NOTE: It is assumed that soundChannel has already been validated, which is
	// why this method is private.

	if (_channels[soundChannel]->fade) {
		int restoreVol = _channels[soundChannel]->fade->fadeIn ? _channels[soundChannel]->fade->targetVol : _channels[soundChannel]->fade->startVol;
		debugC(5, kDebugSound, "DirectorSound::cancelFade(): resetting channel %d volume to %d", soundChannel, restoreVol);
		_mixer->setChannelVolume(_channels[soundChannel]->handle, mixerVolume(restoreVol));
		_channels[soundChannel]->volume = restoreVol;

		delete _channels[soundChannel]->fade;
		_channels[soundChannel]->fade = nullptr;
	}
}

// the elapsedTime of sound(n), D8: milliseconds played of the current sound
uint32 DirectorSound::getChannelElapsedTime(int soundChannel) {
	if (!isChannelActive(soundChannel))
		return 0;
	return streamElapsedTime(_channels[soundChannel]);
}

// How many cue points the last sound of the channel has reached, and the
// names of all its cue points
uint DirectorSound::getPassedCuePoints(int soundChannel, Common::StringArray &names) {
	if (!assertChannel(soundChannel))
		return 0;

	SoundChannel *channel = _channels[soundChannel];
	if (channel->lastPlayedSound.type != kSoundCast)
		return 0;
	CastMemberID memberID(channel->lastPlayedSound.u.cast.member, channel->lastPlayedSound.u.cast.castLib);
	Movie *movie = sourceMovie(channel->lastPlayedWindow);
	CastMember *member = movie ? movie->getCastMember(memberID) : nullptr;
	if (!member || member->_type != kCastSound)
		return 0;

	SoundCastMember *soundCast = (SoundCastMember *)member;
	names = soundCast->_cuePointNames;
	uint passed = channel->lastCuePointIndex + 1;
	int32 elapsed = getChannelElapsedTime(soundChannel);
	while (passed < soundCast->_cuePoints.size() && elapsed && soundCast->_cuePoints[passed] <= elapsed)
		passed++;
	return passed;
}

// the endTime of sound(n), D8: where the current sound ends, in
// milliseconds. Both are 0 on an idle channel, which games test for
// (Rhem 4 restarts its ambient sounds when endTime = elapsedTime)
uint32 DirectorSound::getChannelEndTime(int soundChannel) {
	if (!isChannelActive(soundChannel))
		return 0;
	return _channels[soundChannel]->lengthMs;
}

// The times Lingo gave the channel's current sound, or nullptr
const SoundRange *DirectorSound::getChannelRange(int soundChannel) {
	if (!isChannelActive(soundChannel) || !_channels[soundChannel]->hasRange)
		return nullptr;
	return &_channels[soundChannel]->range;
}

bool DirectorSound::hasLoopToRelease(int soundChannel) {
	return assertChannel(soundChannel) && _channels[soundChannel]->loopPtr && !_channels[soundChannel]->fromFPlay;
}

// How often the looping sound just started plays in total
void DirectorSound::setChannelLoops(int soundChannel, uint loops) {
	if (assertChannel(soundChannel) && _channels[soundChannel]->loopPtr)
		_channels[soundChannel]->loopPtr->setRemainingIterations(loops);
}

// sound(n).breakLoop(), D8: the sound ends after this pass, or a few later
void DirectorSound::breakLoop(int soundChannel) {
	if (!isChannelActive(soundChannel) || !_channels[soundChannel]->loopPtr)
		return;

	int passes = 1;
	if (_channels[soundChannel]->hasRange)
		passes = _channels[soundChannel]->range.breakLoopAt(streamElapsedTime(_channels[soundChannel]));
	_channels[soundChannel]->loopPtr->setRemainingIterations(passes);
	_channels[soundChannel]->loopPtr = nullptr;
}

void DirectorSound::pauseChannel(int soundChannel, bool pause) {
	if (isChannelActive(soundChannel))
		_mixer->pauseHandle(_channels[soundChannel]->handle, pause);
}

SoundID DirectorSound::getLastPlayedSound(int soundChannel) {
	if (!assertChannel(soundChannel))
		return SoundID();
	return _channels[soundChannel]->lastPlayedSound;
}

bool DirectorSound::isChannelActive(int soundChannel) {
	if (!assertChannel(soundChannel))
		return false;

	if (!_mixer->isSoundHandleActive(_channels[soundChannel]->handle))
		return false;

	// A looping sound stays busy until it is stopped (L-Zone D3 0x158fa,
	// real D7 T_SNDL01). The Seven Colors' doors, which wait for soundBusy,
	// end their sounds in a 1-frame loop the player refuses to loop.
	return true;
}

bool DirectorSound::assertChannel(int soundChannel) {
	if (soundChannel <= 0) {
		warning("DirectorSound::assertChannel(): Invalid sound channel %d", soundChannel);
		return false;
	}
	if (!_channels.contains(soundChannel)) {
		debugC(5, kDebugSound, "DirectorSound::assertChannel(): allocating sound channel %d", soundChannel);
		_channels[soundChannel] = new SoundChannel();
	}
	return true;
}

// The sampled sounds of the Sound menu are in a file of their own. A movie
// names it in STR 1024, otherwise it is called "Sounds" (STR# 1002 of the
// MacroMind Player 3.0). The player opens it with the movie, from the movie's
// folder or else its own, and closes the one of the movie before.
void DirectorSound::openSoundsFile() {
	Movie *movie = _window->getCurrentMovie();
	if (g_director->getPlatform() != Common::kPlatformMacintosh || g_director->getVersion() >= 400 || !movie || movie == _soundsFileMovie)
		return;
	_soundsFileMovie = movie;

	if (!_soundsFile.empty()) {
		g_director->_allOpenResFiles.remove(_soundsFile);
		_soundsFile.clear();
	}

	Common::String name;
	const uint32 tag = MKTAG('S', 'T', 'R', ' ');
	Common::SharedPtr<Archive> movieArchive = movie->getArchive();
	if (movieArchive && movieArchive->hasResource(tag, 1024)) {
		Common::ScopedPtr<Common::SeekableReadStreamEndian> stream(movieArchive->getResource(tag, 1024));
		if (stream && stream->size())
			name = stream->readPascalString();
	}
	if (name.empty())
		name = "Sounds";

	Common::Path path = findPath(name, true, true, false, nullptr, _window->getCurrentPath());
	if (path.empty()) {
		debugC(1, kDebugSound, "DirectorSound::openSoundsFile(): no file '%s'", name.c_str());
		return;
	}
	// Opened by somebody else, who will also close it
	for (auto &it : g_director->_allOpenResFiles) {
		if (it == path)
			return;
	}

	if (g_director->_allSeenResFiles.contains(path)) {
		g_director->addArchiveToOpenList(path);
	} else {
		Common::SharedPtr<Archive> arch(new MacArchive());
		if (!arch->openFile(path)) {
			warning("DirectorSound::openSoundsFile(): cannot open '%s'", path.toString().c_str());
			return;
		}
		g_director->registerResFile(path, arch);
	}
	debugC(1, kDebugSound, "DirectorSound::openSoundsFile(): opened '%s'", path.toString().c_str());
	_soundsFile = path;
}

void DirectorSound::loadSampleSounds(uint type) {
	if (type < kMinSampledMenu || type > kMaxSampledMenu) {
		warning("DirectorSound::loadSampleSounds: Invalid menu number %d", type);
		return;
	}

	if (!_sampleSounds[type - kMinSampledMenu].empty())
		return;

	openSoundsFile();

	// trying to load external sample sounds
	// lazy loading
	uint32 tag = MKTAG('C', 'S', 'N', 'D');
	uint id = 0xFF;
	Archive *archive = nullptr;

	for (auto &it : g_director->_allOpenResFiles) {
		if (!g_director->_allSeenResFiles.contains(it)) {
			warning("DirectorSound::loadSampleSounds(): file %s not found in allSeenResFiles, skipping", it.toString().c_str());
			break;
		}
		Common::Array<uint32> idList = g_director->_allSeenResFiles[it]->getResourceIDList(tag);
		for (uint j = 0; j < idList.size(); j++) {
			if (static_cast<uint>(idList[j] & 0xFF) == type) {
				id = idList[j];
				archive = g_director->_allSeenResFiles[it].get();
				break;
			}
		}
		if (id != 0xFF)
			break;
	}

	if (!archive) {
		warning("DirectorSound::loadSampleSounds(): could not find a valid archive");
		return;
	}

	if (id == 0xFF) {
		warning("Score::loadSampleSounds: can not find CSND resource with id %d", type);
		return;
	}

	Common::SeekableReadStreamEndian *csndData = archive->getResource(tag, id);

	/*uint32 flag = */ csndData->readUint32();

	// the flag should be 0x604E
	// i'm not sure what's that mean, but it occurs in those csnd files

	// contains how many csnd data
	uint16 num = csndData->readUint16();

	// read the offset first;
	Common::Array<uint32> offset(num);
	for (uint i = 0; i < num; i++)
		offset[i] = csndData->readUint32();

	for (uint i = 0; i < num; i++) {
		csndData->seek(offset[i]);

		SNDDecoder *ad = new SNDDecoder();
		ad->loadExternalSoundStream(*csndData);
		_sampleSounds[type - kMinSampledMenu].push_back(ad);
	}

	delete csndData;
}

void DirectorSound::unloadSampleSounds() {
	for (uint i = 0; i < kNumSampledMenus; i++) {
		for (uint j = 0; j < _sampleSounds[i].size(); j++) {
			delete _sampleSounds[i][j];
		}
		_sampleSounds[i].clear();
	}
}

void DirectorSound::playExternalSound(uint16 menu, uint16 submenu, int soundChannel) {
	if (!assertChannel(soundChannel))
		return;

	SoundID soundId(kSoundExternal, menu, submenu);
	// If the sound is the same ID ast the last played, do nothing.
	if (isLastPlayedSound(soundChannel, soundId))
		return;

	if (menu < kMinSampledMenu || menu > kMaxSampledMenu) {
		warning("DirectorSound::playExternalSound: Invalid menu number %d", menu);
		return;
	}

	Common::Array<AudioDecoder *> &menuSounds = _sampleSounds[menu - kMinSampledMenu];
	if (menuSounds.empty())
		loadSampleSounds(menu);

	if (1 <= submenu && submenu <= menuSounds.size()) {
		debugC(5, kDebugSound, "DirectorSound::playExternalSound(): playing menu ID %d, submenu ID %d, channel %d, volume %d", menu, submenu, soundChannel, _channels[soundChannel]->volume);
		playStream(*(menuSounds[submenu - 1]->getAudioStream()), soundChannel);
		setLastPlayedSound(soundChannel, soundId);
	} else {
		warning("DirectorSound::playExternalSound: Could not find sound %d %d", menu, submenu);
	}
}

void DirectorSound::changingMovie() {
	for (auto &it : _channels) {
		it._value->movieChanged = true;

		// When switching movies, the puppetSound flag is disabled. This means any sound (channel or script)
		// can take over. Any existing sound that is playing (sample or loop) will continue to play until that happens.
		if (isChannelPuppet(it._key)) {
			disablePuppetSound(it._key); // disable puppet sound
		}

		// The Mac D2 player stops the sound before it loads the next movie
		// (Warlock demo 0x1eefa; the intro music of System 7 Smash)
		if (isMacD2() && !it._value->fromFPlay) {
			if (isChannelActive(it._key))
				stopSound(it._key);
			continue;
		}

		if (isChannelActive(it._key)) {
			// Don't stop this sound until there's a new, non-zero sound in this channel.
			it._value->stopOnZero = false;

			// If this is a looping sound, make it loop automatically until that happens.
			const SoundID &lastPlayedSound = it._value->lastPlayedSound;
			if (lastPlayedSound.type == kSoundCast) {
				CastMemberID memberID(lastPlayedSound.u.cast.member, lastPlayedSound.u.cast.castLib);
				Movie *movie = sourceMovie(it._value->lastPlayedWindow);
				CastMember *soundCast = movie ? movie->getCastMember(memberID) : nullptr;
				if (soundCast && soundCast->_type == kCastSound && static_cast<SoundCastMember *>(soundCast)->_looping) {
					Common::StackLock lock(_mixer->mutex());
					MacroMixStream *stream = lockedMixStream(it._value);
					if (stream)
						stream->loop();
					else
						_mixer->loopChannel(it._value->handle);
				}
			}

			// Flag that this is from a previous movie, therefore looping should continue.
			it._value->fromLastMovie = true;
		}
	}
	unloadSampleSounds(); // TODO: we can possibly keep this between movies
	_soundsFileMovie = nullptr;
}

void DirectorSound::setLastPlayedSound(int soundChannel, SoundID soundId, bool stopOnZero) {
	_channels[soundChannel]->lastPlayedSound = soundId;
	_channels[soundChannel]->lastCuePointIndex = -1;
	_channels[soundChannel]->fileCuePoints.clear();
	_channels[soundChannel]->fileCuePointNames.clear();
	_channels[soundChannel]->stopOnZero = stopOnZero;
	_channels[soundChannel]->movieChanged = false;
}

bool DirectorSound::isLastPlayedSound(int soundChannel, const SoundID &soundId) {
	return !_channels[soundChannel]->movieChanged && _channels[soundChannel]->lastPlayedSound == soundId;
}

bool DirectorSound::shouldStopOnZero(int soundChannel) {
	return _channels[soundChannel]->stopOnZero;
}

void DirectorSound::stopSound(int soundChannel) {
	if (!assertChannel(soundChannel))
		return;

	debugC(5, kDebugSound, "DirectorSound::stopSound(): stopping channel %d", soundChannel);
	if (_channels[soundChannel]->loopPtr)
		_channels[soundChannel]->loopPtr = nullptr;
	// Lingo's fades go on without a sound
	restartFadeOut(soundChannel);
	if (_channels[soundChannel]->fade && !_channels[soundChannel]->fade->keepOnSound)
		cancelFade(soundChannel);
	endStream(soundChannel);
	setLastPlayedSound(soundChannel, SoundID());
	_channels[soundChannel]->fromLastMovie = false;
	return;
}

void DirectorSound::stopSound() {
	debugC(5, kDebugSound, "DirectorSound::stopSound(): stopping all channels");
	for (auto &it : _channels) {
		if (!it._value)
			continue;

		if (it._value->loopPtr)
			it._value->loopPtr = nullptr;
		cancelFade(it._key);

		_mixer->stopHandle(it._value->handle);
		setLastPlayedSound(it._key, SoundID());
		it._value->fromLastMovie = false;
	}
	for (auto &tail : _mixTails)
		_mixer->stopHandle(tail);
	_mixTails.clear();

	_mixer->stopHandle(_scriptSound);
	_speaker->quit();
}

void DirectorSound::systemBeep() {
	debugC(5, kDebugSound, "DirectorSound::systemBeep(): beep!");
	_speaker->play(Audio::PCSpeaker::kWaveFormSquare, 500, 150);
}

bool DirectorSound::isChannelPuppet(int soundChannel, Window *window) {
	if (!assertChannel(soundChannel))
		return false;

	const Common::Array<Window *> &holders = _channels[soundChannel]->puppetHolders;
	Window *holder = puppetHolder(window);
	for (uint i = 0; i < holders.size(); i++) {
		if (holders[i] == holder)
			return true;
	}
	return false;
}

void DirectorSound::setPuppetSound(SoundID soundId, int soundChannel, bool oneFrame) {
	if (!assertChannel(soundChannel))
		return;

	Window *source = g_director->getCurrentWindow();
	if (source == _window)
		source = nullptr;
	_channels[soundChannel]->restartOnEnable = false;
	_channels[soundChannel]->puppetOneFrame = oneFrame;
	if (soundId.isZero()) {
		// If soundId is zero, kill the current sound and clear the puppet
		// flag of this window only. Another window's score keeps the channel
		// as a puppet, now silent, until its own puppetSound 0 (T_SNDW01).
		// D5 also records the empty member in the score and clears the
		// channel's global last-played record (Mac D5 Svea Rike FUN_10024740
		// channel 0, FUN_1008db98). The score's next frame update then
		// compares its empty channel with that record (FUN_1008dc94): it
		// stops a sound some score has played since, even another window's
		// puppet, but not one that puppetSound n, m started, which leaves the
		// record alone (real Win D5 T_SNDW01 steps 7-12). D6 and D7 do the same
		// (T_SNDM04).
		stopSound(soundChannel);
		if (g_director->getVersion() >= 500) {
			Common::Array<Window *> &pending = _channels[soundChannel]->pendingStops;
			Window *holder = puppetHolder(source);
			if (Common::find(pending.begin(), pending.end(), holder) == pending.end())
				pending.push_back(holder);
			_channels[soundChannel]->lastPlayedSound = SoundID();
			_channels[soundChannel]->lastPlayedWindow = nullptr;
		}
		disablePuppetSound(soundChannel, source);
	} else {
		// A new puppet sound replaces the score's pending stop
		Common::Array<Window *> &pending = _channels[soundChannel]->pendingStops;
		for (uint i = 0; i < pending.size(); i++) {
			if (pending[i] == puppetHolder(source)) {
				pending.remove_at(i);
				break;
			}
		}
		// soundId is non-zero, set the puppet sound value to that.
		_channels[soundChannel]->newPuppet = true;
		_channels[soundChannel]->puppet = soundId;
		_channels[soundChannel]->puppetWindow = source;
		_channels[soundChannel]->stopOnZero = true;
		if (!isChannelPuppet(soundChannel, source))
			_channels[soundChannel]->puppetHolders.push_back(puppetHolder(source));
	}
}

// Clears the window's puppet flag and the channel's puppet sound, which all
// windows share.
void DirectorSound::disablePuppetSound(int soundChannel, Window *window) {
	if (!assertChannel(soundChannel))
		return;

	Common::Array<Window *> &holders = _channels[soundChannel]->puppetHolders;
	Window *holder = puppetHolder(window);
	for (uint i = 0; i < holders.size(); i++) {
		if (holders[i] == holder) {
			holders.remove_at(i);
			break;
		}
	}
	_channels[soundChannel]->puppet = SoundID();
	_channels[soundChannel]->newPuppet = false;
}

// D5-D7: the frame update after a puppetSound 0 in this window's score stops
// the channel if a score has played a sound in it since. Returns true when
// there was such a puppetSound 0: puppetSound 0 also overwrites the score's
// copy of its last sound (PPC D5 FUN_10024740, score +0x64c = ~member), so
// the frame's sound counts as changed and plays again (D6 and D7 T_SNDM04
// steps 9, 17 and 27).
bool DirectorSound::applyPendingStop(int soundChannel, Window *window) {
	if (!assertChannel(soundChannel))
		return false;

	Common::Array<Window *> &pending = _channels[soundChannel]->pendingStops;
	Window *holder = puppetHolder(window);
	for (uint i = 0; i < pending.size(); i++) {
		if (pending[i] == holder) {
			pending.remove_at(i);
			if (!_channels[soundChannel]->lastPlayedSound.isZero()) {
				stopSound(soundChannel);
				_channels[soundChannel]->lastPlayedSound = SoundID();
			}
			return true;
		}
	}
	return false;
}

void DirectorSound::playPuppetSound(int soundChannel, Window *window) {
	if (!assertChannel(soundChannel))
		return;

	// only play if the puppet was just set
	if (!_channels[soundChannel]->newPuppet)
		return;

	debugC(5, kDebugSound, "DirectorSound::playPuppetSound(): playing on channel %d", soundChannel);

	_channels[soundChannel]->newPuppet = false;
	playSound(_channels[soundChannel]->puppet, soundChannel, true, _channels[soundChannel]->puppetWindow);
	if (_channels[soundChannel]->puppetOneFrame) {
		_channels[soundChannel]->puppetOneFrame = false;
		disablePuppetSound(soundChannel, window);
	}
}

// The D4 two-argument puppetSound(channel, member): real Win D4 4.0.4 plays
// the sound at once, or stops the channel for member 0, but does not make the
// channel a puppet. The score keeps its own record of the last sound it
// played, so its next different sound replaces this one, and the same sound
// does not restart (T_PSND01). Total Distortion's guitar fights play their
// chords this way; a puppet left on channel 2 silenced the tunnel music.
void DirectorSound::playChannelSound(CastMemberID memberID, int soundChannel) {
	if (!assertChannel(soundChannel))
		return;

	SoundChannel *channel = _channels[soundChannel];
	SoundID lastPlayed = channel->lastPlayedSound;
	Window *lastWindow = channel->lastPlayedWindow;
	bool stopOnZero = channel->stopOnZero;
	bool movieChanged = channel->movieChanged;

	if (memberID.member == 0)
		stopSound(soundChannel);
	else
		playCastMember(memberID, soundChannel, true, g_director->getCurrentWindow());

	channel->lastPlayedSound = lastPlayed;
	channel->lastPlayedWindow = lastWindow;
	// An empty score channel stops the sound only when the score's own
	// last sound was not empty already (T_SNDW01)
	channel->stopOnZero = stopOnZero && !lastPlayed.isZero();
	channel->movieChanged = movieChanged;
}

void DirectorSound::playFPlaySound() {
	// Farallon's sound driver plays the queued sounds one after another,
	// starting the next one when the previous one ends
	while (!_fplayQueue.empty() && !isChannelActive(1)) {
		FPlayEntry entry = _fplayQueue.front();
		_fplayQueue.pop_front();
		debugC(5, kDebugSound, "DirectorSound::playFPlaySound(): playing '%s', looping %d", entry.name.c_str(), entry.looping);

		uint32 tag = MKTAG('s', 'n', 'd', ' ');
		uint id = 0xFFFF;
		Archive *archive = nullptr;

		// iterate opened ResFiles
		for (auto &it : g_director->_allOpenResFiles) {
			id = g_director->_allSeenResFiles[it]->findResourceID(tag, entry.name, true);
			if (id != 0xFFFF) {
				archive = g_director->_allSeenResFiles[it].get();
				break;
			}
		}

		if (id == 0xFFFF) {
			warning("DirectorSound:playFPlaySound: can not find sound %s", entry.name.c_str());
			continue;
		}

		Common::SeekableReadStreamEndian *sndData = archive->getResource(tag, id);
		if (!sndData)
			continue;

		SNDDecoder ad;
		ad.loadStream(*sndData);
		delete sndData;

		// FPlay is controlled by Lingo, not the score, like a puppet,
		// so we'll get the puppet version of the stream.
		Audio::AudioStream *as = ad.getAudioStream(entry.looping, true);
		if (!as) {
			warning("DirectorSound:playFPlaySound: failed to get audio stream");
			continue;
		}

		// update current playing sound
		_currentSoundName = entry.name;

		playStream(*as, 1);
		// Keep the loop, so that a sound queued after it can end it
		_channels[1]->loopPtr = entry.looping ? dynamic_cast<Audio::LoopableAudioStream *>(as) : nullptr;
		_channels[1]->fromFPlay = true;

		// Set the last played sound so that cast member 0 in the sound channel doesn't stop this file.
		setLastPlayedSound(1, SoundID(), false);
	}
}

void DirectorSound::playFPlaySound(const Common::Array<Common::String> &fplayList) {
	// The FPlay XCMD of Farallon's FPlay 2.0.3 (Spaceship Warlock) passes each
	// argument to its sound driver in turn (control codes 1000-1002):
	// - "stop" stops the sound and empties the queue
	// - "continuous" makes the last queued sound loop
	// - a sound name is added to the end of the queue. It does not interrupt
	//   the sound that is playing, but ends the loop of the last queued
	//   sound, so that a looping sound finishes its current pass first.
	for (uint i = 0; i < fplayList.size(); i++) {
		const Common::String &arg = fplayList[i];
		debugC(5, kDebugSound, "DirectorSound::playFPlaySound(): '%s'", arg.c_str());

		if (arg.equalsIgnoreCase("stop")) {
			_fplayQueue.clear();
			stopSound(1);
			_currentSoundName = "";
		} else if (arg.equalsIgnoreCase("continuous")) {
			if (!_fplayQueue.empty())
				_fplayQueue.back().looping = true;
		} else {
			if (!_fplayQueue.empty()) {
				_fplayQueue.back().looping = false;
			} else if (isChannelActive(1) && _channels[1]->loopPtr) {
				_channels[1]->loopPtr->setRemainingIterations(1);
				_channels[1]->loopPtr = nullptr;
			}
			_fplayQueue.push_back(FPlayEntry(arg));
		}
	}

	playFPlaySound();
}

void DirectorSound::setChannelVolumeInternal(int soundChannel, uint8 volume) {
	if (!(_channels[soundChannel]))
		return;

	// Also needed when the volume doesn't change: the next sound uses it
	_volumes[soundChannel] = volume;

	cancelFade(soundChannel);
	_channels[soundChannel]->fadedOut = false;
	_channels[soundChannel]->heldVolume = -1;

	if (volume == _channels[soundChannel]->volume)
		return;

	_channels[soundChannel]->volume = volume;

	if (_enable)
		_mixer->setChannelVolume(_channels[soundChannel]->handle, mixerVolume(_channels[soundChannel]->volume));
}

// The wave out volume of each soundLevel, as the Director 5 Windows
// projector sets it (VinceWorld: 0x516ee8, sent to waveOutSetVolume):
// 0xffff * sqrt(level / 7), so level 0 is silent
static const uint16 kSoundLevelVolumes[8] = {
	0x0000, 0x60c2, 0x88d6, 0xa797, 0xc184, 0xd85c, 0xed02, 0xffff
};

uint8 DirectorSound::mixerVolume(int volume) const {
	if (!_enable)
		return 0;

	// MacroMix, the Windows sound mixer, multiplies each channel's volume by
	// itself, so a sound at volume 128 plays at a quarter of its amplitude
	// (VWORLD.EXE 0x50b957; MACROMIX.DLL of Director 4 to 7 does the same)
	int version = g_director->getVersion();
	if (g_director->getPlatform() == Common::kPlatformWindows && version >= 400 && version < 800)
		volume = volume * volume / Audio::Mixer::kMaxChannelVolume;

	return volume * kSoundLevelVolumes[_soundLevel] / 0xffff;
}

void DirectorSound::setSoundLevel(int level) {
	level = CLIP(level, 0, 7);
	if (level == _soundLevel)
		return;

	debugC(5, kDebugSound, "DirectorSound::setSoundLevel: %d", level);
	_soundLevel = level;

	// Sounds already playing change at once; a fading one follows at its
	// next step
	for (auto &it : _channels) {
		if (!it._value->fade)
			_mixer->setChannelVolume(it._value->handle, mixerVolume(it._value->volume));
	}
	_mixer->setChannelVolume(_scriptSound, mixerVolume(Audio::Mixer::kMaxChannelVolume));
}

// -1 represent all the sound channel
void DirectorSound::setChannelVolume(int channel, uint8 volume) {
	if (channel != -1) {
		if (!assertChannel(channel))
			return;
		debugC(5, kDebugSound, "DirectorSound::setChannelVolume: setting channel %d to volume %d", channel, volume);
		setChannelVolumeInternal(channel, volume);
	} else {
		debugC(5, kDebugSound, "DirectorSound::setChannelVolume: setting all channels to volume %d", volume);
			for (auto &it : _channels)
				setChannelVolumeInternal(it._key, volume);
	}
}

void DirectorSound::setChannelBalance(int channel, int8 balance) {
	if (!assertChannel(channel))
		return;
	_mixer->setChannelBalance(_channels[channel]->handle, balance);
}

int DirectorSound::getChannelPan(int channel) {
	return assertChannel(channel) ? _channels[channel]->pan : 0;
}

void DirectorSound::setChannelPan(int channel, int pan) {
	if (!assertChannel(channel))
		return;
	_channels[channel]->pan = pan;
	setChannelBalance(channel, pan * 127 / 100);
}

int8 DirectorSound::getChannelBalance(int channel) {
	if (!assertChannel(channel))
		return 0;
	return _mixer->getChannelBalance(_channels[channel]->handle);
}

void DirectorSound::setChannelFaderL(int channel, uint8 faderL) {
	if (!assertChannel(channel))
		return;
	_mixer->setChannelFaderL(_channels[channel]->handle, faderL);
}

uint8 DirectorSound::getChannelFaderL(int channel) {
	if (!assertChannel(channel))
		return 0;
	return _mixer->getChannelFaderL(_channels[channel]->handle);
}

void DirectorSound::setChannelFaderR(int channel, uint8 faderR) {
	if (!assertChannel(channel))
		return;
	_mixer->setChannelFaderR(_channels[channel]->handle, faderR);
}

uint8 DirectorSound::getChannelFaderR(int channel) {
	if (!assertChannel(channel))
		return 0;
	return _mixer->getChannelFaderR(_channels[channel]->handle);
}

void DirectorSound::processCuePoints() {
	for (auto &it : _channels) {
		SoundChannel *channel = it._value;

		const Common::Array<int32> *cuePoints = &channel->fileCuePoints;
		const Common::StringArray *cuePointNames = &channel->fileCuePointNames;
		Movie *movie = sourceMovie(channel->lastPlayedWindow);

		const SoundID &lastPlayedSound = channel->lastPlayedSound;
		if (lastPlayedSound.type == kSoundCast && lastPlayedSound.u.cast.member != 0) {
			CastMemberID memberID(lastPlayedSound.u.cast.member, lastPlayedSound.u.cast.castLib);
			CastMember *member = movie ? movie->getCastMember(memberID) : nullptr;

			if (!member || member->_type != kCastSound)
				continue;
			SoundCastMember *soundCast = (SoundCastMember *)member;
			cuePoints = &soundCast->_cuePoints;
			cuePointNames = &soundCast->_cuePointNames;
		} else if (!movie) {
			movie = g_director->getCurrentMovie();
		}

		if (!movie || cuePoints->empty() || !isChannelActive(it._key))
			continue;

		uint32 elapsedTime = streamElapsedTime(channel);

		if (!elapsedTime)
			continue;

		for (uint i = channel->lastCuePointIndex + 1; i < cuePoints->size(); i++) {
			int32 cuePoint = (*cuePoints)[i];

			if (cuePoint > (int32)elapsedTime)
				break;

			debugC(5, kDebugSound, "DirectorSound::processCuePoints(): cue point %d reached on channel %d", cuePoint, it._key);

			channel->lastCuePointIndex = i;

			// on cuePassed channel, number, name
			Common::String name = i < cuePointNames->size() ? (*cuePointNames)[i] : Common::String();
			Datum channelId(Common::String::format("sound%d", it._key));
			channelId.type = SYMBOL;
			g_lingo->_cuePassedArgs.clear();
			g_lingo->_cuePassedArgs.push_back(channelId);
			g_lingo->_cuePassedArgs.push_back(Datum((int)i + 1));
			g_lingo->_cuePassedArgs.push_back(Datum(name));
			movie->processEvent(kEventCuePassed);
			g_lingo->_cuePassedArgs.clear();

			// The handler can play another sound in the channel
			if (channel->lastCuePointIndex != (int)i)
				break;
		}
	}
}


SNDDecoder::SNDDecoder()
		: AudioDecoder() {
	_data = nullptr;
	_channels = 0;
	_size = 0;
	_rate = 0;
	_bits = 0;
	_flags = 0;
	_loopStart = _loopEnd = 0;
}

SNDDecoder::~SNDDecoder() {
	if (_data) {
		free(_data);
	}
}

bool SNDDecoder::loadStream(Common::SeekableReadStreamEndian &stream) {
	if (_data) {
		free(_data);
		_data = nullptr;
	}

	if (debugChannelSet(5, kDebugLoading)) {
		debugC(5, kDebugLoading, "snd header:");
		stream.hexdump(0x4e);
	}

	uint16 format = stream.readUint16();
	if (format == 1) {
		uint16 dataTypeCount = stream.readUint16();
		for (uint16 i = 0; i < dataTypeCount; i++) {
			uint16 dataType = stream.readUint16();
			if (dataType == 5) {
				// Sampled sound data
				uint32 options = stream.readUint32();
				_channels = (options & 0x80) ? 1 : 2;
				if (!processCommands(stream))
					return false;
			} else {
				warning("SNDDecoder: Unsupported data type: %d", dataType);
				return false;
			}
		}
	} else if (format == 2) {
		_channels = 1;
		/*uint16 refCount =*/stream.readUint16();
		if (!processCommands(stream))
			return false;
	} else {
		warning("SNDDecoder: Bad format: %d", format);
		return false;
	}

	return true;
}

bool SNDDecoder::processCommands(Common::SeekableReadStreamEndian &stream) {
	uint16 cmdCount = stream.readUint16();
	bool nullCmd = false;
	for (uint16 i = 0; i < cmdCount; i++) {
		uint16 cmd = stream.readUint16();
		if (cmd == 0x8050 || cmd == 0x8051) {
			if (!processBufferCommand(stream))
				return false;
		} else if (cmd == 0) {
			// nullCmd
			stream.skip(6);
			nullCmd = true;
		} else {
			warning("SNDDecoder: Unsupported command: %d", cmd);
			return false;
		}
	}

	// Some resources have a nullCmd where the bufferCmd should be, with the
	// sound header right after the command list (FM Towns MACROMND.MMM,
	// 'snd ' 1339).
	if (!_data && nullCmd)
		return processSoundHeader(stream);

	return true;
}

bool SNDDecoder::processBufferCommand(Common::SeekableReadStreamEndian &stream) {
	if (_data) {
		warning("SNDDecoder: Already read data");
		return false;
	}

	/*uint16 unk1 =*/stream.readUint16();
	int32 offset = stream.readUint32();
	if (offset != stream.pos()) {
		warning("SNDDecoder: Bad sound header offset. Expected: %d, read: %d", (int)stream.pos(), offset);
		return false;
	}

	return processSoundHeader(stream);
}

// The rate a Windows player before D8 plays a sound of this rate at
static int windowsPlayRate(int rate) {
	if (g_director->getPlatform() != Common::kPlatformWindows || g_director->getVersion() >= 800 || rate <= 0)
		return rate;
	if (rate < 15592)
		return 11025;
	if (rate <= 31183)
		return 22050;
	return 44100;
}

bool SNDDecoder::processSoundHeader(Common::SeekableReadStreamEndian &stream) {
	/*uint32 dataPtr =*/stream.readUint32();
	uint32 param = stream.readUint32();
	_rate = stream.readUint16();
	/*uint16 rateExt =*/stream.readUint16();
	// The Windows players hand the samples to waveOut unconverted, with the
	// rate snapped to 11025, 22050 or 44100 Hz (D5 VWORLD.EXE 0x43eb70; the
	// same routine is in the D3 and D4 players), so a Mac sound at another
	// rate plays off pitch. VinceWorld's Illusion.dir has 7418 and 14852 Hz.
	// D6 (MVM.EXE 0x43d1f5) and D7 (Iml32.dll 0x69008399) do the same: the
	// rate of the channel's format is overwritten and nothing converts the
	// samples. D8 hands them to a rate converter first (Iml32.dll
	// 0x6902ad20), so there the sound plays at its own rate (T_SNDR01).
	_rate = windowsPlayRate(_rate);
	_loopStart = stream.readUint32();
	_loopEnd = stream.readUint32();
	byte encoding = stream.readByte();
	// The MIDI note the sample was recorded at, usually 60 (middle C). It only
	// matters for playing other notes; a bufferCmd plays the samples at the
	// header's rate. 11 of the 26 sounds in Simpsons Trivia 3.1 have 0 here.
	/*byte baseFrequency =*/stream.readByte();
	uint32 frameCount = 0;
	_bits = 8;
	if (encoding == 0x00) {
		// Standard sound header
		frameCount = param / _channels;
	} else if (encoding == 0xff) {
		// Extended sound header
		_channels = param;
		frameCount = stream.readUint32();
		for (uint32 i = 0; i < 0x0a; i++) {
			// aiff sample rate
			stream.readByte();
		}
		/*uint32 markerChunk =*/stream.readUint32();
		/*uint32 instrumentsChunk =*/stream.readUint32();
		/*uint32 aesRecording =*/stream.readUint32();
		_bits = stream.readUint16();

		// future use
		stream.readUint16();
		stream.readUint32();
		stream.readUint32();
		stream.readUint32();
	} else if (encoding == 0xfe) {
		// Compressed sound header. As in the extended header, the length
		// field holds the channel count, but numFrames counts compressed
		// packets, not decoded frames.
		_channels = param;
		uint32 numPackets = stream.readUint32();
		stream.skip(10);			// AIFF sample rate
		/*uint32 markerChunk =*/stream.readUint32();
		uint32 format = stream.readUint32();
		/*uint32 futureUse2 =*/stream.readUint32();
		/*uint32 stateVars =*/stream.readUint32();
		/*uint32 leftOverSamples =*/stream.readUint32();
		int16 compressionID = stream.readSint16();
		/*uint16 packetSize =*/stream.readUint16();
		/*uint16 snthID =*/stream.readUint16();
		/*uint16 sampleSize =*/stream.readUint16();

		uint32 compression;
		uint32 packetBytes;			// per channel
		uint32 packetSamples;
		if (compressionID == 3 || (compressionID == -1 && format == MKTAG('M', 'A', 'C', '3'))) {
			compression = MKTAG('M', 'A', 'C', '3');
			packetBytes = 2;
			packetSamples = 6;
		} else if (compressionID == 4 || (compressionID == -1 && format == MKTAG('M', 'A', 'C', '6'))) {
			compression = MKTAG('M', 'A', 'C', '6');
			packetBytes = 1;
			packetSamples = 6;
		} else if (format == MKTAG('i', 'm', 'a', '4')) {
			compression = format;
			packetBytes = 34;
			packetSamples = 64;
		} else {
			warning("SNDDecoder: Unsupported compression '%s' (id %d)", tag2str(format), compressionID);
			return false;
		}

		frameCount = numPackets * packetSamples;
		debugC(5, kDebugSound, "SNDDecoder: '%s' compressed, %d channels, %d frames at %d Hz", tag2str(compression), _channels, frameCount, _rate);
		Common::SeekableReadStream *data = stream.readStream(numPackets * _channels * packetBytes);
		Audio::SeekableAudioStream *decoder;
		if (compression == MKTAG('i', 'm', 'a', '4'))
			decoder = Audio::makeADPCMStream(data, DisposeAfterUse::YES, data->size(), Audio::kADPCMApple, _rate, _channels, 34);
		else
			decoder = Audio::makeMacSndMACEStream(data, DisposeAfterUse::YES, _rate, numPackets, _channels,
				compression == MKTAG('M', 'A', 'C', '3') ? Audio::kMacSndMACE3 : Audio::kMacSndMACE6);
		if (!decoder)
			return false;

		// Decode it all up front: the decoders can't seek, which looping
		// between the loop points needs
		int16 *samples = (int16 *)malloc(frameCount * _channels * sizeof(int16));
		assert(samples);
		int decoded = decoder->readBuffer(samples, frameCount * _channels);
		delete decoder;
		decoded = MAX(decoded, 0);

		// The data can be shorter than the header says: Safecracker's
		// FOUNT.SY7 lacks 14 bytes, putting its loop end past the last
		// sample. Mac OS loops it anyway, so end the loop at the last sample.
		if (_loopEnd > (uint32)decoded / _channels)
			_loopEnd = decoded / _channels;

		_bits = 16;
		_flags = Audio::FLAG_16BITS;
#ifdef SCUMM_LITTLE_ENDIAN
		_flags |= Audio::FLAG_LITTLE_ENDIAN;
#endif
		_flags |= (_channels == 2) ? Audio::FLAG_STEREO : 0;
		_data = (byte *)samples;
		_size = decoded * sizeof(int16);
		return true;
	} else {
		warning("SNDDecoder: Bad encoding: %d", encoding);
		return false;
	}

	// Internal sounds compressed with Shockwave Audio keep the header of the
	// original, followed by a 4-byte value and MPEG audio. F13's It's Just
	// Lightning screensaver has 16-bit ones with the extended header, the 1998
	// JumpStart Learning System demo 8-bit ones with the standard header.
	int64 dataSize = stream.size() - stream.pos();
	if (dataSize >= 8 && dataSize < (int64)frameCount * _channels * (_bits / 8)) {
		int64 dataStart = stream.pos();
		stream.skip(4);
		uint16 sync = stream.readUint16BE();
		stream.seek(dataStart);
		if ((sync & 0xffe6) == 0xffe2)	// frame sync, layer III
			return loadMPEGAudio(stream, frameCount);
	}

	_flags = 0;
	_flags |= (_channels == 2) ? Audio::FLAG_STEREO : 0;
	_flags |= (_bits == 16) ? Audio::FLAG_16BITS : 0;
	_flags |= (_bits == 8) ? Audio::FLAG_UNSIGNED : 0;
	_size = frameCount * _channels * (_bits == 16 ? 2 : 1);

	_data = (byte *)malloc(_size);
	assert(_data);
	stream.read(_data, _size);

	return true;
}

bool SNDDecoder::loadMPEGAudio(Common::SeekableReadStreamEndian &stream, uint32 frameCount) {
#ifdef USE_MAD
	// The number of frames the encoder put before the start of the sound: 1393
	// or 1500 in the JumpStart demos, where the sounds do start right there
	uint32 delay = stream.readUint32BE();
	debugC(5, kDebugSound, "SNDDecoder: Shockwave Audio sound, %d frames at %d Hz, delay %d", frameCount, _rate, delay);
	Common::SeekableReadStream *data = stream.readStream(stream.size() - stream.pos());
	Audio::SeekableAudioStream *decoder = Audio::makeMP3Stream(data, DisposeAfterUse::YES);
	if (!decoder)
		return false;

	_channels = decoder->isStereo() ? 2 : 1;
	_rate = decoder->getRate();

	// Decode it all up front, like the compressed header above. MPEG
	// frames pad the end, so stop at the length of the original.
	int16 *samples = (int16 *)malloc(frameCount * _channels * sizeof(int16));
	assert(samples);
	for (uint32 skip = MIN(delay, frameCount) * _channels; skip > 0;) {
		int skipped = decoder->readBuffer(samples, skip);
		if (skipped <= 0)
			break;
		skip -= skipped;
	}
	int decoded = decoder->readBuffer(samples, frameCount * _channels);
	delete decoder;
	decoded = MAX(decoded, 0);

	if (_loopEnd > (uint32)decoded / _channels)
		_loopEnd = decoded / _channels;

	_bits = 16;
	_flags = Audio::FLAG_16BITS;
#ifdef SCUMM_LITTLE_ENDIAN
	_flags |= Audio::FLAG_LITTLE_ENDIAN;
#endif
	_flags |= (_channels == 2) ? Audio::FLAG_STEREO : 0;
	_data = (byte *)samples;
	_size = decoded * sizeof(int16);
	return true;
#else
	warning("SNDDecoder: Shockwave Audio sound needs MP3 support");
	return false;
#endif
}

Audio::AudioStream *SNDDecoder::getAudioStream(bool looping, bool forPuppet, DisposeAfterUse::Flag disposeAfterUse) {
	if (!_data)
		return nullptr;
	byte *buffer = (byte *)malloc(_size);
	memcpy(buffer, _data, _size);

	debugC(5, kDebugSound, "SNDDecoder::getAudioStream: %d bytes at %d Hz", _size, _rate);
	Audio::SeekableAudioStream *stream = Audio::makeRawStream(buffer, _size, _rate, _flags, disposeAfterUse);

	if (looping) {
		if (hasLoopBounds()) {
			// FIXME: determine the correct behaviour for non-consecutive loop bounds
			if (_loopEnd <= _loopStart) {
				warning("SNDDecoder::getAudioStream: Looping sound has non-consecutive bounds, using entire sample");
				return new Audio::LoopingAudioStream(stream, 0);
			} else {
				// Return an automatically looping stream.
				debugC(5, kDebugSound, "DirectorSound::getAudioStream(): returning a loop at positions start: %i, end: %i", _loopStart, _loopEnd);
				return new Audio::SubLoopingAudioStream(stream, 0, Audio::Timestamp(0, _loopStart, _rate), Audio::Timestamp(0, _loopEnd, _rate));
			}
		} else {
			// From D7 on, a looping sound without loop points loops in full
			debugC(5, kDebugSound, "SNDDecoder::getAudioStream: Looping sound has no loop bounds, looping the entire sound");
			return new Audio::LoopingAudioStream(stream, 0);
		}
	}

	return stream;
}

bool SNDDecoder::hasLoopBounds() {
	return _loopStart != 0 || _loopEnd != 0;
}

bool SNDDecoder::hasValidLoopBounds() {
	if (!hasLoopBounds() || _loopStart >= _loopEnd || _loopEnd > _size)
		return false;
	// A loop too short to hear is played once, not looped: Mac Director 3-5
	// need at least 3 frames (L-Zone 0x155ae, Jewels 0x1bde8, Svea Rike),
	// Windows Director 5 more than 10 bytes (Safecracker 0x4411c0).
	// The Seven Colors has door sounds ending in a 1-frame loop.
	uint32 frames = _loopEnd - _loopStart;
	if (g_director->getPlatform() == Common::kPlatformWindows)
		return frames * _channels * (_bits / 8) > 10;
	return frames >= 3;
}

void SNDDecoder::resetLoopBounds() {
	_loopStart = _loopEnd = 0;
}

AudioFileDecoder::AudioFileDecoder(Common::String &path)
		: AudioDecoder() {
	_path = path;
}

AudioFileDecoder::~AudioFileDecoder() {
}

bool AudioFileDecoder::isValidFile() {
	if (_path.empty())
		return false;

	Common::Path newPath = findAudioPath(_path);
	Common::SeekableReadStream *stream = Common::MacResManager::openFileOrDataFork(newPath);
	if (!stream) {
		return false;
	}

	uint32 magic1 = stream->readUint32BE();
	stream->readUint32BE();
	uint32 magic2 = stream->readUint32BE();
	stream->seek(0);
	delete stream;

	if (magic1 == MKTAG('R', 'I', 'F', 'F') &&
		magic2 == MKTAG('W', 'A', 'V', 'E'))
		return true;
	if (magic1 == MKTAG('F', 'O', 'R', 'M') &&
		(magic2 == MKTAG('A', 'I', 'F', 'F') || magic2 == MKTAG('A', 'I', 'F', 'C')))
		return true;
	return false;
}

void AudioFileDecoder::readCuePoints(Common::Array<int32> &cuePoints, Common::StringArray &names) {
	cuePoints.clear();
	names.clear();

	if (_path.empty())
		return;

	Common::ScopedPtr<Common::SeekableReadStream> stream(Common::MacResManager::openFileOrDataFork(findAudioPath(_path)));
	if (!stream)
		return;

	struct Marker {
		uint32 id;
		uint32 sample;
		Common::String name;
	};
	Common::Array<Marker> markers;
	uint32 rate = 0;

	uint32 magic1 = stream->readUint32BE();
	stream->readUint32BE();
	uint32 magic2 = stream->readUint32BE();
	bool wav = magic1 == MKTAG('R', 'I', 'F', 'F') && magic2 == MKTAG('W', 'A', 'V', 'E');
	bool aiff = magic1 == MKTAG('F', 'O', 'R', 'M') && (magic2 == MKTAG('A', 'I', 'F', 'F') || magic2 == MKTAG('A', 'I', 'F', 'C'));
	if (!wav && !aiff)
		return;

	while (stream->pos() + 8 <= stream->size()) {
		uint32 tag = stream->readUint32BE();
		uint32 size = wav ? stream->readUint32LE() : stream->readUint32BE();
		int64 start = stream->pos();
		int64 end = MIN<int64>(start + size, stream->size());

		if (wav && tag == MKTAG('f', 'm', 't', ' ') && size >= 8) {
			stream->skip(4);
			rate = stream->readUint32LE();
		} else if (wav && tag == MKTAG('c', 'u', 'e', ' ')) {
			uint32 count = stream->readUint32LE();
			for (uint32 i = 0; i < count && stream->pos() + 24 <= end; i++) {
				Marker marker;
				marker.id = stream->readUint32LE();
				stream->skip(16);
				marker.sample = stream->readUint32LE();
				markers.push_back(marker);
			}
		} else if (wav && tag == MKTAG('L', 'I', 'S', 'T') && stream->readUint32BE() == MKTAG('a', 'd', 't', 'l')) {
			// The labels follow the cue chunk
			while (stream->pos() + 8 <= end) {
				uint32 subTag = stream->readUint32BE();
				uint32 subSize = stream->readUint32LE();
				int64 next = stream->pos() + (int64)subSize + (subSize & 1);
				if (subTag == MKTAG('l', 'a', 'b', 'l') && subSize > 4 && next <= end + 1) {
					uint32 id = stream->readUint32LE();
					Common::String name = stream->readString('\0', subSize - 4);
					for (auto &it : markers)
						if (it.id == id)
							it.name = name;
				}
				if (next > end)
					break;
				stream->seek(next);
			}
		} else if (aiff && tag == MKTAG('C', 'O', 'M', 'M') && size >= 18) {
			stream->skip(8);
			// 80-bit float: exponent and the top half of the mantissa
			int shift = 0x401e - stream->readUint16BE();
			uint32 mantissa = stream->readUint32BE();
			rate = shift >= 0 && shift < 32 ? mantissa >> shift : 0;
		} else if (aiff && tag == MKTAG('M', 'A', 'R', 'K')) {
			uint16 count = stream->readUint16BE();
			for (uint16 i = 0; i < count && stream->pos() + 7 <= end; i++) {
				Marker marker;
				marker.id = stream->readUint16BE();
				marker.sample = stream->readUint32BE();
				marker.name = stream->readPascalString(false);
				if (!(marker.name.size() & 1))
					stream->skip(1);
				markers.push_back(marker);
			}
		}

		int64 next = start + (int64)size + (size & 1);
		if (next >= stream->size())
			break;
		stream->seek(next);
	}

	if (!rate)
		return;

	// Editors append new markers at the end of the list
	Common::sort(markers.begin(), markers.end(), [](const Marker &a, const Marker &b) {
		return a.sample < b.sample;
	});

	for (auto &it : markers) {
		cuePoints.push_back((int32)((uint64)it.sample * 1000 / rate));
		names.push_back(it.name);
	}
	debugC(3, kDebugLoading, "AudioFileDecoder::readCuePoints(): %d cue points in %s", markers.size(), _path.c_str());
}

Audio::AudioStream *AudioFileDecoder::getAudioStream(bool looping, bool forPuppet, DisposeAfterUse::Flag disposeAfterUse) {
	if (_path.empty())
		return nullptr;

	Common::Path newPath = findAudioPath(_path);
	Common::SeekableReadStream *copiedStream = Common::MacResManager::openFileOrDataFork(newPath);
	if (!copiedStream) {
		warning("Failed to open %s", _path.c_str());
		return nullptr;
	}

	uint32 magic1 = copiedStream->readUint32BE();
	copiedStream->readUint32BE();
	uint32 magic2 = copiedStream->readUint32BE();
	copiedStream->seek(0);

	Audio::RewindableAudioStream *stream = nullptr;
	if (magic1 == MKTAG('R', 'I', 'F', 'F') &&
		magic2 == MKTAG('W', 'A', 'V', 'E')) {
		stream = Audio::makeWAVStream(copiedStream, disposeAfterUse);
	} else if (magic1 == MKTAG('F', 'O', 'R', 'M') &&
				(magic2 == MKTAG('A', 'I', 'F', 'F') || magic2 == MKTAG('A', 'I', 'F', 'C'))) {
		stream = Audio::makeAIFFStream(copiedStream, disposeAfterUse);
	} else if ((magic1 >> 8) == MKTAG(0, 'I', 'D', '3') || (magic1 & 0xffe00000) == 0xffe00000) {
		// MP3, with or without an ID3 tag (Rhem 4 sound(n).playFile)
#ifdef USE_MAD
		stream = Audio::makeMP3Stream(copiedStream, disposeAfterUse);
#else
		warning("AudioFileDecoder: MP3 support not compiled in for %s", _path.c_str());
		delete copiedStream;
#endif
	} else {
		warning("Unknown file type for %s", _path.c_str());
		delete copiedStream;
	}

	if (stream) {
		if (looping) {
			return new Audio::LoopingAudioStream(stream, 0);
		}
		return stream;
	}

	return nullptr;
}

MoaStreamDecoder::MoaStreamDecoder(Common::String &format, Common::SeekableReadStreamEndian *stream)
		: AudioDecoder() {
	_format = format;
	_stream = stream;
}

MoaStreamDecoder::~MoaStreamDecoder() {
	if (_stream) {
		delete _stream;
		_stream = nullptr;
	}
}

Audio::AudioStream *MoaStreamDecoder::getAudioStream(bool looping, bool forPuppet, DisposeAfterUse::Flag disposeAfterUse) {
	if (!_stream)
		return nullptr;

	// Each player reads its own copy: the member can be playing already, in
	// this channel or another, and the mixer reads from its own thread
	_stream->seek(0, SEEK_SET);
	Common::SeekableReadStream *copy = _stream->readStream(_stream->size());

	Audio::RewindableAudioStream *stream = nullptr;
	if (_format.equalsIgnoreCase("kMoaCfFormat_AIFF") || _format.equalsIgnoreCase("MoaCfFormat_AIFF")) {
		stream = Audio::makeAIFFStream(copy, DisposeAfterUse::YES);
	} else if (_format.equalsIgnoreCase("MoaCfFormat_MPEG3")) {
		// Bare MP3 frames (Tokimemo GS Typing's music)
#ifdef USE_MAD
		stream = Audio::makeMP3Stream(copy, DisposeAfterUse::YES);
#else
		warning("MoaStreamDecoder: MP3 support not compiled in");
		delete copy;
#endif
	} else {
		warning("Unsupported Moa stream type '%s'", _format.c_str());
		delete copy;
	}

	if (stream) {
		if (looping) {
			return new Audio::LoopingAudioStream(stream, 0);
		}
		return stream;
	}

	return nullptr;
}

MoaSoundFormatDecoder::MoaSoundFormatDecoder() {
}

MoaSoundFormatDecoder::~MoaSoundFormatDecoder() {
	if (_data) {
		free(_data);
		_data = nullptr;
	}
}

bool MoaSoundFormatDecoder::loadHeaderStream(Common::SeekableReadStreamEndian &stream) {
	_format.offset = stream.readSint32BE();
	_format.size = stream.readSint32BE();
	_format.playbackStart = stream.readSint32BE();
	_format.playbackStartFrame = stream.readSint32BE();
	_format.loopStart = stream.readSint32BE();
	_format.loopStartFrame = stream.readSint32BE();
	_format.loopEnd = stream.readSint32BE();
	_format.loopEndFrame = stream.readSint32BE();
	_format.playbackEnd = stream.readSint32BE();
	_format.playbackEndFrame = stream.readSint32BE();
	_format.numFrames = stream.readSint32BE();
	_format.frameRate = stream.readSint32BE();
	_format.byteRate = stream.readSint32BE();
	stream.read(_format.compressionType, 16);
	_format.bitsPerSample = stream.readSint32BE();
	_format.bytesPerSample = stream.readSint32BE();
	_format.numChannels = stream.readSint32BE();
	_format.bytesPerFrame = stream.readSint32BE();
	stream.read(_format.soundHeaderType, 16);
	// The D8.5 sndH ends here (100 bytes, Sly Cooper's minigame music)
	for (int i = 0; i < 63; i++) {
		_format.platformData[i] = (stream.size() - stream.pos() >= 4) ? stream.readUint32BE() : 0;
	}
	_format.bytesPerBlock = (stream.size() - stream.pos() >= 4) ? stream.readSint32BE() : 0;

	if (debugChannelSet(5, kDebugLoading)) {
		debugC(5, kDebugLoading, "MoaSoundFormatDecoder: Loading header");
		debugC(5, kDebugLoading, "offset: %d, size: %d, playbackStart: %d, playbackStartFrame: %d",
		_format.offset, _format.size, _format.playbackStart, _format.playbackStartFrame);
		debugC(5, kDebugLoading, "loopStart: %d, loopStartEndFrame: %d, loopEnd: %d, loopEndFrame: %d",
		_format.loopStart, _format.loopStartFrame, _format.loopEnd, _format.loopEndFrame);
		debugC(5, kDebugLoading, "playbackEnd: %d, playbackEndFrame: %d, numFrames: %d, frameRate: %d, byteRate: %d",
		_format.playbackEnd, _format.playbackEndFrame, _format.numFrames, _format.frameRate, _format.byteRate);
		debugC(5, kDebugLoading, "bitsPerSample: %d, bytesPerSample: %d, numChannels: %d, bytesPerFrame: %d, bytesPerBlock: %d",
		_format.bitsPerSample, _format.bytesPerSample, _format.numChannels, _format.bytesPerFrame, _format.bytesPerBlock);

	}
	return false;
}

bool MoaSoundFormatDecoder::loadSampleStream(Common::SeekableReadStreamEndian &stream) {
	_size = stream.size();
	if (_data) {
		free(_data);
		_data = nullptr;
	}
	_data = (byte *)malloc(_size);
	stream.read(_data, _size);
	return false;
}

Audio::AudioStream *MoaSoundFormatDecoder::getAudioStream(bool looping, bool forPuppet, DisposeAfterUse::Flag disposeAfterUse) {
	if (!_data)
		return nullptr;
	byte *buffer = (byte *)malloc(_size);
	memcpy(buffer, _data, _size);

	// The header keeps the sound's own rate; the channel plays the samples
	// at the snapped one (D7 Iml32.dll 0x69008399 changes its own copy)
	const int rate = windowsPlayRate(_format.frameRate);
	Audio::SeekableAudioStream *stream = Audio::makeRawStream(buffer,
			_size, rate,
			((_format.bitsPerSample == 16) ? Audio::RawFlags::FLAG_16BITS : 0) |
			((_format.numChannels == 2) ? Audio::RawFlags::FLAG_STEREO : 0) |
			((_format.bitsPerSample == 8) ? Audio::RawFlags::FLAG_UNSIGNED : 0),
			disposeAfterUse);

	if (looping) {
		if (_format.loopEndFrame <= _format.loopStartFrame) {
			return new Audio::LoopingAudioStream(stream, 0);
		} else {
			return new Audio::SubLoopingAudioStream(stream, 0, Audio::Timestamp(0, _format.loopStartFrame, rate), Audio::Timestamp(0, _format.loopEndFrame, rate));
		}
	}
	return stream;
}

} // End of namespace Director
