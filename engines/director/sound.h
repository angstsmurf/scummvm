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

#ifndef DIRECTOR_SOUND_H
#define DIRECTOR_SOUND_H

#include "audio/mixer.h"
#include "common/list.h"

namespace Audio {
	class AudioStream;
	class SoundHandle;
	class PCSpeaker;
	class RewindableAudioStream;
	class SeekableAudioStream;
	class LoopableAudioStream;
}

namespace Common {
	class MacResManager;
}

namespace Director {

class AudioDecoder;
class MacroMixStream;
class Movie;
class Window;

struct FadeParams {
	int startVol;
	int targetVol;
	int totalTicks;
	int startTicks;
	int lapsedTicks;
	bool fadeIn;
	bool autoStop;
	bool scripted = false; // By Lingo's sound fadeIn/fadeOut, not by an XObject
	bool keepOnSound = false; // Goes on when the sound stops or a new one starts
	bool restoreOnStop = false; // D8.5: starts over once when the sound stops
	bool hadSound = false; // The channel played a sound at the last step
	int heldVolume = -1; // SoundChannel::heldVolume to set at the end

	FadeParams(int sv, int tv, int tt, int st, bool f, bool as) :
		startVol(sv), targetVol(tv), totalTicks(tt), startTicks(st), lapsedTicks(0), fadeIn(f), autoStop(as) {}
};

// The part of a sound that sound(n).play([#member: m, #startTime: t, ...])
// plays, D8. All times are in milliseconds.
struct SoundRange {
	int start = 0;
	int end = -1; // -1: the end of the sound
	int loopStart = -1; // -1: start
	int loopEnd = -1; // -1: end
	int loops = 1; // how often the loop plays, 0 for ever
	bool broken = false; // breakLoop() ended the loop: loops is where it ends
	int brokenPasses = 0; // passes begun when it did

	bool resolve(int length);
	uint32 totalTime() const;
	uint32 timeAt(uint32 elapsed) const;
	int loopsRemainingAt(uint32 elapsed) const;
	int breakLoopAt(uint32 elapsed);

private:
	int64 loopsBegun(uint32 elapsed) const;
};

const uint16 kMinSampledMenu = 10;
const uint16 kMaxSampledMenu = 63;
const uint16 kNumSampledMenus = kMaxSampledMenu - kMinSampledMenu + 1;

struct ExternalSoundID {
	uint16 menu;
	uint16 submenu;

	ExternalSoundID() : menu(0), submenu(0) {}
	ExternalSoundID(uint16 menuID, uint16 submenuID)
		: menu(menuID), submenu(submenuID) {}

	bool operator==(const ExternalSoundID &b) {
		return menu == b.menu && submenu == b.submenu;
	}
	bool operator!=(const ExternalSoundID &b) {
		return !(*this == b);
	}
};

enum SoundIDType {
	kSoundCast,
	kSoundExternal,
	kSoundNone // a puppet that plays nothing: D4 puppetSound with a number
};

struct SoundID {
	SoundIDType type;
	union {
		struct {
			int member;
			int castLib;
		} cast;
		struct {
			uint16 menu;
			uint16 submenu;
		} external;
	} u;

	SoundID() {
		type = kSoundCast;
		u.cast.member = 0;
		u.cast.castLib = 0;
	}
	SoundID(SoundIDType type_, int a, int b) {
		type = type_;
		u.cast.member = 0;
		u.cast.castLib = 0;
		switch (type) {
		case kSoundCast:
			u.cast.member = a;
			u.cast.castLib = b;
			break;
		case kSoundExternal:
			u.external.menu = a;
			u.external.submenu = b;
			break;
		case kSoundNone:
			break;
		}
	}
	SoundID(CastMemberID memberID) {
		type = kSoundCast;
		u.cast.member = memberID.member;
		u.cast.castLib = memberID.castLib;
	}

	bool operator==(const SoundID &b) {
		if (type != b.type)
			return false;

		switch (type) {
		case kSoundCast:
			return u.cast.member == b.u.cast.member && u.cast.castLib == b.u.cast.castLib;
		case kSoundExternal:
			return u.external.menu == b.u.external.menu && u.external.submenu == b.u.external.submenu;
		case kSoundNone:
			return true;
		}

		return false;
	}
	bool operator!=(const SoundID &b) {
		return !(*this == b);
	}
	bool isZero() {
		if (type == kSoundCast)
			return u.cast.member == 0;
		return false;
	}
};

struct SoundChannel {
	Audio::SoundHandle handle;
	SoundID lastPlayedSound;
	// The window whose cast lastPlayedSound is in. The stage and every
	// window share these channels, but member numbers belong to one movie.
	Window *lastPlayedWindow;
	bool stopOnZero; // Should the sound be stopped when the channel contains cast member 0?
	bool fromLastMovie; // Was this sound carried over from a movie switch?
	byte volume;
	int pan = 0; // -100 (left) to 100 (right), kept from sound to sound
	int pitchShiftPercent;
	int originalRate;
	FadeParams *fade;
	bool fadedOut = false; // Silent since the end of a fade out
	// The volume from before a D8 fadeTo(0), which "the volume of sound"
	// reports until the next sound starts; -1 when there is none
	int heldVolume = -1;
	int lastCuePointIndex;
	// The cue points (ms) and their names of the file the channel plays
	// with "sound playFile", which has no cast member to keep them
	Common::Array<int32> fileCuePoints;
	Common::StringArray fileCuePointNames;

	// a non-zero sound ID if the channel is a puppet. i.e. it's controlled by lingo
	SoundID puppet;
	Window *puppetWindow; // the window whose Lingo set the puppet sound
	// The windows whose score has this channel as a puppet (nullptr = the
	// stage). D4 keeps the puppet flags per window but one record of the
	// channel's sound for all (Mac D4 Jewels: Lingo mask at +0x1074 of each
	// score state, the sound record at A5-0x1a96; T_SNDW01).
	Common::Array<Window *> puppetHolders;
	// D5: the scores whose puppetSound 0 waits for their next frame update
	Common::Array<Window *> pendingStops;
	bool newPuppet;
	bool puppetOneFrame; // D4 puppetSound 22: released once the next update has played it
	bool restartOnEnable; // was this puppet sound cut off by the soundEnabled?

	// this indicate whether the sound is playing across the movie. Because the cast name may be the same while the actual sounds are changing.
	// And we will override the sound when ever the sound is changing. thus we use a flag to indicate whether the movie is changed.
	bool movieChanged;

	// Pointer for keeping track of a looping sound, used to signal
	// a stop at the end of a loop.
	Audio::LoopableAudioStream *loopPtr;

	// The stream in the handle when MacroMix plays it, else nullptr. Only
	// valid while the handle is active: see DirectorSound::lockedMixStream()
	MacroMixStream *mixStream = nullptr;
	// The silence before the sound in milliseconds, see mixDelay()
	uint32 startDelay = 0;

	// The sound came from the FPlay XCMD, whose loops only FPlay itself ends
	bool fromFPlay;

	// The length of the playing sound in milliseconds, 0 if not known
	uint32 lengthMs;

	// The part that plays, when Lingo gave its times (D8)
	bool hasRange = false;
	SoundRange range;

	SoundChannel(): handle(), lastPlayedSound(SoundID()), lastPlayedWindow(nullptr), stopOnZero(true), fromLastMovie(false), volume(255), originalRate(-1),
		pitchShiftPercent(100), fade(nullptr), puppet(SoundID()), puppetWindow(nullptr), newPuppet(false), puppetOneFrame(false), restartOnEnable(false), movieChanged(false), loopPtr(nullptr), fromFPlay(false), lengthMs(0),
		lastCuePointIndex(-1) {}
};

class DirectorSound {

private:
	Window *_window;
	Common::HashMap<int, SoundChannel *> _channels;
	Common::HashMap<int, int> _volumes;
	Audio::SoundHandle _scriptSound;
	// The MCI alias stream playing in _scriptSound
	Audio::SeekableAudioStream *_mciStream = nullptr;
	Audio::Mixer *_mixer;
	Audio::PCSpeaker *_speaker;

	// these two were used in fplay xobj
	struct FPlayEntry {
		Common::String name;
		bool looping;
		FPlayEntry(const Common::String &n) : name(n), looping(false) {}
	};
	Common::List<FPlayEntry> _fplayQueue;
	Common::String _currentSoundName;

	bool _enable;
	// the soundLevel, 0-7: the computer's volume, which scales every
	// channel's own volume (the volume of sound n). See mixerVolume()
	uint8 _soundLevel = 7;

	Common::Array<AudioDecoder *> _sampleSounds[kNumSampledMenus];
	// The file with the current movie's sampled sounds, see openSoundsFile()
	Common::Path _soundsFile;
	Movie *_soundsFileMovie = nullptr;

	// MacroMix: when the device started, and the sounds that have been
	// stopped or replaced but are still in its buffers
	uint32 _mixStartTime = 0;
	Common::Array<Audio::SoundHandle> _mixTails;

public:
	DirectorSound(Window *window);
	~DirectorSound();

	SoundChannel *getChannel(int soundChannel);
	void playFile(Common::String filename, int soundChannel);
	void playMCI(Audio::SeekableAudioStream *stream, uint32 from, uint32 to);
	void stopMCI(Audio::SeekableAudioStream *stream);
	bool isMCIPlaying(Audio::SeekableAudioStream *stream) const;
	void playStream(Audio::AudioStream &stream, int soundChannel);
	// source is the window whose cast the member is in; nullptr is the stage
	void playSound(SoundID soundId, int soundChannel, bool forPuppet = false, Window *source = nullptr);
	void playCastMember(CastMemberID memberID, int soundChannel, bool forPuppet = false, Window *source = nullptr, const SoundRange *range = nullptr);
	void forgetWindow(Window *window);
	void playExternalSound(uint16 menu, uint16 submenu, int soundChannel);
	void playFPlaySound(const Common::Array<Common::String> &fplayList);
	void playFPlaySound();
	void setSoundEnabled(bool enabled);
	void systemBeep();
	void changingMovie();

	void openSoundsFile();
	void loadSampleSounds(uint type);
	void unloadSampleSounds();

	// window is the one whose score or Lingo asks; nullptr is the stage
	bool isChannelPuppet(int soundChannel, Window *window = nullptr);
	void setPuppetSound(SoundID soundId, int soundChannel, bool oneFrame = false);
	void disablePuppetSound(int soundChannel, Window *window = nullptr);
	bool applyPendingStop(int soundChannel, Window *window);
	void playPuppetSound(int soundChannel, Window *window = nullptr);
	void forgetPuppets(Window *window);
	void playChannelSound(CastMemberID memberID, int soundChannel);

	bool getSoundEnabled() { return _enable; }
	int getSoundLevel() const { return _soundLevel; }
	void setSoundLevel(int level);

	Common::String getCurrentSound() { return _currentSoundName; }

	void registerFade(int soundChannel, int startVol, int targetVol, int ticks, bool autoStop = false);
	void restartFadeOut(int soundChannel);
	void registerFadeTo(int soundChannel, int targetVol, int ticks);
	void registerFade(int soundChannel, bool fadeIn, int ticks, bool autoStop = false);
	bool fadeChannels();

	bool usesMacroMix() const;

	bool isChannelActive(int soundChannel);
	bool hasLoopToRelease(int soundChannel);
	void setChannelLoops(int soundChannel, uint loops);
	void breakLoop(int soundChannel);
	void pauseChannel(int soundChannel, bool pause);
	SoundID getLastPlayedSound(int soundChannel);
	uint32 getChannelElapsedTime(int soundChannel);
	uint getPassedCuePoints(int soundChannel, Common::StringArray &names);
	uint32 getChannelEndTime(int soundChannel);
	const SoundRange *getChannelRange(int soundChannel);
	uint8 getChannelVolume(int soundChannel, bool live = false);
	void setChannelVolume(int channel, uint8 volume);
	int8 getChannelBalance(int soundChannel);
	int getChannelPan(int soundChannel);
	void setChannelPan(int soundChannel, int pan);
	void setChannelBalance(int soundChannel, int8 balance);
	uint8 getChannelFaderL(int soundChannel);
	void setChannelFaderL(int soundChannel, uint8 faderL);
	uint8 getChannelFaderR(int soundChannel);
	void setChannelFaderR(int soundChannel, uint8 faderR);
	void stopSound(int soundChannel);
	void stopSound();
	void setChannelDefaultVolume(int soundChannel);
	void setChannelPitchShift(int soundChannel, int pitchShiftPercent);

	void processCuePoints();

private:
	void setLastPlayedSound(int soundChannel, SoundID soundId, bool stopOnZero = true);
	bool isLastPlayedSound(int soundChannel, const SoundID &soundId);
	Movie *sourceMovie(Window *source) const;
	Window *puppetHolder(Window *window) const;
	bool shouldStopOnZero(int soundChannel);

	void setChannelVolumeInternal(int soundChannel, uint8 volume);
	uint8 mixerVolume(int volume) const;
	bool assertChannel(int soundChannel);
	void cancelFade(int soundChannel);

	void startStream(Audio::AudioStream *stream, int soundChannel);
	void endStream(int soundChannel);
	uint32 mixDelay();
	MacroMixStream *lockedMixStream(SoundChannel *channel);
	uint32 streamElapsedTime(SoundChannel *channel);
};

class AudioDecoder {
public:
	AudioDecoder() {};
	virtual ~AudioDecoder() {};
public:
	virtual Audio::AudioStream *getAudioStream(bool looping = false, bool forPuppet = false, DisposeAfterUse::Flag disposeAfterUse = DisposeAfterUse::YES) { return nullptr; }
	uint32 getLengthMs();
	virtual int getChannelCount() { return 0; }
	virtual int getSampleRate() { return 0; }
	virtual int getSampleSize() { return 0; }
};

class SNDDecoder : public AudioDecoder {
public:
	SNDDecoder();
	~SNDDecoder();

	bool loadStream(Common::SeekableReadStreamEndian &stream);
	void loadExternalSoundStream(Common::SeekableReadStreamEndian &stream);
	bool processCommands(Common::SeekableReadStreamEndian &stream);
	bool processBufferCommand(Common::SeekableReadStreamEndian &stream);
	bool processSoundHeader(Common::SeekableReadStreamEndian &stream);
	bool loadMPEGAudio(Common::SeekableReadStreamEndian &stream, uint32 frameCount);
	Audio::AudioStream *getAudioStream(bool looping = false, bool forPuppet = false, DisposeAfterUse::Flag disposeAfterUse = DisposeAfterUse::YES) override;
	bool hasLoopBounds();
	void resetLoopBounds();
	bool hasValidLoopBounds();
	int getChannelCount() override { return _channels; }
	int getSampleRate() override { return _rate; }
	int getSampleSize() override { return _bits; }

private:
	byte *_data;
	uint16 _channels;
	uint32 _size;
	uint16 _rate;
	uint16 _bits;
	byte _flags;
	uint32 _loopStart;
	uint32 _loopEnd;
};

class AudioFileDecoder : public AudioDecoder {
public:
	AudioFileDecoder(Common::String &path);
	~AudioFileDecoder();

	bool isValidFile();

	void setPath(Common::String &path);

	// The markers of the file, in milliseconds and in order of time
	void readCuePoints(Common::Array<int32> &cuePoints, Common::StringArray &names);

	Audio::AudioStream *getAudioStream(bool looping = false, bool forPuppet = false, DisposeAfterUse::Flag disposeAfterUse = DisposeAfterUse::YES) override;

private:
	Common::String _path;
	Common::MacResManager *_macresman;
};

class MoaStreamDecoder : public AudioDecoder {
public:
	MoaStreamDecoder(Common::String &format, Common::SeekableReadStreamEndian *stream);
	~MoaStreamDecoder();

	Audio::AudioStream *getAudioStream(bool looping = false, bool forPuppet = false, DisposeAfterUse::Flag disposeAfterUse = DisposeAfterUse::YES) override;

private:
	Common::String _format;
	Common::SeekableReadStreamEndian *_stream;
};

// Source: mixsnd.h in the Director 7 XDK
struct MoaSoundFormat {
	int32 offset;
	int32 size;
	int32 playbackStart;
	int32 playbackStartFrame;
	int32 loopStart;
	int32 loopStartFrame;
	int32 loopEnd;
	int32 loopEndFrame;
	int32 playbackEnd;
	int32 playbackEndFrame;
	int32 numFrames;
	int32 frameRate;
	int32 byteRate;
	byte compressionType[16];
	int32 bitsPerSample;
	int32 bytesPerSample;
	int32 numChannels;
	int32 bytesPerFrame;
	byte soundHeaderType[16];
	uint32 platformData[63];
	int32 bytesPerBlock;
};

class MoaSoundFormatDecoder : public AudioDecoder {
public:
	MoaSoundFormatDecoder();
	~MoaSoundFormatDecoder();

	bool loadHeaderStream(Common::SeekableReadStreamEndian &stream);
	bool loadSampleStream(Common::SeekableReadStreamEndian &stream);

	MoaSoundFormat _format;
	byte *_data = nullptr;
	uint32 _size = 0;

	Audio::AudioStream *getAudioStream(bool looping = false, bool forPuppet = false, DisposeAfterUse::Flag disposeAfterUse = DisposeAfterUse::YES) override;
};

} // End of namespace Director

#endif
