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

#include "audio/decoders/aiff.h"
#include "common/platform.h"
#include "common/stream.h"
#include "common/macresman.h"

#include "graphics/paletteman.h"
#include "graphics/surface.h"
#include "graphics/macgui/macwidget.h"

#include "video/video_decoder.h"
#include "video/avi_decoder.h"
#include "video/mpegps_decoder.h"
#include "video/qt_decoder.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/images.h"
#include "director/movie.h"
#include "director/lingo/lingo.h"
#include "director/score.h"
#include "director/window.h"
#include "director/castmember/digitalvideo.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-the.h"

namespace Director {


class NoVideoAIFFDecoder : public Video::VideoDecoder {

protected:
	class AIFFAudioTrack : public Video::VideoDecoder::AudioTrack {
	private:
		Audio::RewindableAudioStream *_audioStream = nullptr;
	public:
		AIFFAudioTrack(Audio::Mixer::SoundType soundType, Audio::RewindableAudioStream *stream) : AudioTrack(soundType) {
			_audioStream = stream;
		}

		virtual Audio::AudioStream *getAudioStream() const {
			return _audioStream;
		}
	};

public:
	bool loadFile(const Common::Path &filename) override {
		Common::SeekableReadStream *file = Common::MacResManager::openFileOrDataFork(filename);
		if (!file) {
			delete file;
			return false;
		}

		return loadStream(file);
	}

	virtual bool loadStream(Common::SeekableReadStream *stream) override {
		addTrack(new AIFFAudioTrack(Audio::Mixer::SoundType::kSFXSoundType, Audio::makeAIFFStream(stream, DisposeAfterUse::Flag::NO)));
		return true;
	}

};

DigitalVideoCastMember::DigitalVideoCastMember(Cast *cast, uint16 castId)
		: CastMember(cast, castId) {
	_type = kCastDigitalVideo;
	_video = nullptr;
	_lastFrame = nullptr;
	_channel = nullptr;

	_getFirstFrame = false;
	_frameStale = false;
	_startPending = false;
	_keepSurroundings = false;

	_vflags = 0;
	_frameRate = 0;

	_frameRateType = kFrameRateDefault;
	_videoType = kDVUnknown;
	_qtmovie = true;
	_avimovie = false;
	_preload = false;
	_enableVideo = true;
	_pausedAtStart = false;
	_showControls = false;
	_directToStage = false;
	_looping = false;
	_enableSound = true;
	_crop = false;
	_center = false;
	_scaleX = _scaleY = 100;
	_dirty = false;
	_emptyFile = false;
	_useLinkedPath = false;

	memset(_ditheringPalette, 0, 256*3);
	memset(_ditheringSource, 0, 256*3);
}



DigitalVideoCastMember::DigitalVideoCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version)
		: CastMember(cast, castId, stream) {
	_type = kCastDigitalVideo;
	_video = nullptr;
	_lastFrame = nullptr;
	_channel = nullptr;

	_getFirstFrame = false;
	_frameStale = false;
	_startPending = false;
	_keepSurroundings = false;

	_initialRect = Movie::readRect(stream);
	_vflags = stream.readUint32();
	_frameRate = (_vflags >> 24) & 0xff;

	_frameRateType = kFrameRateDefault;
	_videoType = kDVUnknown;
	if (_vflags & 0x0800) {
		_frameRateType = (FrameRateType)((_vflags & 0x3000) >> 12);
	}
	_qtmovie = _vflags & 0x8000;
	_avimovie = _vflags & 0x4000;
	_preload = _vflags & 0x0400;
	_enableVideo = !(_vflags & 0x0200);
	_pausedAtStart = _vflags & 0x0100;
	_showControls = _vflags & 0x40;
	_directToStage = _vflags & 0x20;
	_looping = _vflags & 0x10;
	_enableSound = _vflags & 0x08;
	_crop = !(_vflags & 0x02);
	_center = _vflags & 0x01;
	_scaleX = _scaleY = 100;
	_dirty = false;
	_emptyFile = false;
	_useLinkedPath = false;

	memset(_ditheringPalette, 0, 256*3);
	memset(_ditheringSource, 0, 256*3);

	if (debugChannelSet(2, kDebugLoading))
		_initialRect.debugPrint(2, "DigitalVideoCastMember(): rect:");

	debugC(2, kDebugLoading, "DigitalVideoCastMember(): flags: (%d 0x%04x)", _vflags, _vflags);

	debugC(2, kDebugLoading, "_frameRate: %d", _frameRate);
	debugC(2, kDebugLoading, "_frameRateType: %d, _preload: %d, _enableVideo %d, _pausedAtStart %d",
			_frameRateType, _preload, _enableVideo, _pausedAtStart);
	debugC(2, kDebugLoading, "_showControls: %d, _looping: %d, _enableSound: %d, _crop %d, _center: %d, _directToStage: %d",
			_showControls, _looping, _enableSound, _crop, _center, _directToStage);
	debugC(2, kDebugLoading, "_avimovie: %d, _qtmovie: %d", _avimovie, _qtmovie);
}

DigitalVideoCastMember::DigitalVideoCastMember(Cast *cast, uint16 castId, DigitalVideoCastMember &source)
	: CastMember(cast, castId) {
	_type = kCastDigitalVideo;
	_loaded = source._loaded;

	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	if (cast == source._cast)
		_children = source._children;

	_filename = source._filename;
	_xtraPath = source._xtraPath;
	_directMedia = source._directMedia;
	_mpegAdvance = source._mpegAdvance;
	_cuePoints = source._cuePoints;
	_cuePointNames = source._cuePointNames;

	_vflags = source._vflags;
	_looping = source._looping;
	_pausedAtStart = source._pausedAtStart;
	_enableVideo = source._enableVideo;
	_enableSound = source._enableSound;
	_crop = source._crop;
	_center = source._center;
	_scaleX = source._scaleX;
	_scaleY = source._scaleY;
	_preload = source._preload;
	_showControls = source._showControls;
	_volume = source._volume;
	_directToStage = source._directToStage;
	_avimovie = source._avimovie;
	_qtmovie = source._qtmovie;
	_dirty = source._dirty;
	_useLinkedPath = source._useLinkedPath;
	_frameRateType = source._frameRateType;
	_videoType = source._videoType;
	_fromXtra = source._fromXtra;

	_frameRate = source._frameRate;
	_getFirstFrame = source._getFirstFrame;
	_frameStale = source._frameStale;
	_startPending = source._startPending;
	_keepSurroundings = false;

	_video = nullptr;
	_lastFrame = nullptr;

	_channel = nullptr;
}

DigitalVideoCastMember::~DigitalVideoCastMember() {
	freeLastFrame();

	if (_video)
		delete _video;
}

// QuickTime Asset Xtra property flags, stored as a BE32 word after the
// 16-bit serialization version in the member's Xtra payload.
enum {
	kQTflag_Controller  = 0x1,
	kQTflag_Crop        = 0x2,
	kQTflag_Center      = 0x4,
	kQTflag_Video       = 0x8,
	kQTflag_DTS         = 0x10,
	kQTflag_InvertMask  = 0x20,
	kQTflag_Loop        = 0x40,
	kQTflag_Preload     = 0x80,
	kQTflag_PAS         = 0x100,
	kQTflag_Sound       = 0x200,
	kQTflag_Mask        = 0x400,
	kQTflag_Rotation    = 0x800,
	kQTflag_Translation = 0x1000,
	kQTflag_Scale       = 0x2000,
	kQTflag_FrameRate   = 0x4000,
	kQTflag_AlphaMask   = 0x8000,
	kQTflag_Stream      = 0x10000
};

// The flags of the QuickTime 3 Asset Xtra (serialization version 0x1007
// and below), stored as a BE16 word after the version.
enum {
	kQT3flag_Controller = 0x1,
	kQT3flag_Crop       = 0x2,
	kQT3flag_Center     = 0x4,
	kQT3flag_DTS        = 0x10,
	kQT3flag_Loop       = 0x80,
	kQT3flag_PAS        = 0x100,
	kQT3flag_Sound      = 0x200,
	kQT3flag_Video      = 0x2000
};

CastMember *DigitalVideoCastMember::createFromXtra(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	DigitalVideoCastMember *dv = new DigitalVideoCastMember(cast, castId);
	dv->_qtmovie = true;
	dv->_fromXtra = true;
	const Common::Array<byte> &data = xtra->getXtraData();
	if (data.size() >= 8 && READ_BE_UINT16(&data[2]) <= 0x1007) {
		// The QuickTime 3 Asset Xtra of Director 6 keeps its flags in
		// 16-bit words, with some other bits than the later versions
		uint16 flags = READ_BE_UINT16(&data[4]);
		dv->_showControls = (flags & kQT3flag_Controller) != 0;
		dv->_crop = (flags & kQT3flag_Crop) != 0;
		dv->_center = (flags & kQT3flag_Center) != 0;
		dv->_directToStage = (flags & kQT3flag_DTS) != 0;
		dv->_looping = (flags & kQT3flag_Loop) != 0;
		dv->_pausedAtStart = (flags & kQT3flag_PAS) != 0;
		dv->_enableSound = (flags & kQT3flag_Sound) != 0;
		dv->_enableVideo = (flags & kQT3flag_Video) != 0;
	} else if (data.size() >= 8) {
		uint32 flags = READ_BE_UINT32(&data[4]);
		dv->_showControls = (flags & kQTflag_Controller) != 0;
		dv->_crop = (flags & kQTflag_Crop) != 0;
		dv->_center = (flags & kQTflag_Center) != 0;
		dv->_enableVideo = (flags & kQTflag_Video) != 0;
		dv->_directToStage = (flags & kQTflag_DTS) != 0;
		dv->_looping = (flags & kQTflag_Loop) != 0;
		dv->_preload = (flags & kQTflag_Preload) != 0;
		dv->_pausedAtStart = (flags & kQTflag_PAS) != 0;
		dv->_enableSound = (flags & kQTflag_Sound) != 0;
	}
	// The movie file path follows as a length-prefixed string, e.g. "@\10001.MOV"
	// (Mean City: Learn Spanish or Die!)
	if (data.size() >= 20) {
		uint32 len = READ_BE_UINT32(&data[16]);
		if (len > 0 && 20 + len <= data.size())
			dv->_xtraPath = Common::String((const char *)&data[20], len);
	}
	return dv;
}

// The DirectMedia Xtra of Tabuleiro plays MPEG and AVI files (the Paula
// games). Its member data is a little endian structure that was saved
// straight from memory, with leftovers after each string.
CastMember *DigitalVideoCastMember::createFromDirectMedia(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	enum {
		kWidth = 0x3c,
		kHeight = 0x40,
		kCuePointCount = 0x44,
		kFilePath = 0x6c,
		kFirstCuePoint = 0x26a,	// the time, then the name
		kMaxPath = 255
	};

	DigitalVideoCastMember *dv = new DigitalVideoCastMember(cast, castId);
	dv->_directMedia = true;
	dv->_avimovie = true;
	dv->_enableVideo = true;
	dv->_enableSound = true;
	dv->_directToStage = true;

	const Common::Array<byte> &data = xtra->getXtraData();
	if (data.size() < kFirstCuePoint + 4 + kMaxPath) {
		warning("DigitalVideoCastMember::createFromDirectMedia(): Member %d has only %d bytes of data", castId, data.size());
		return dv;
	}

	dv->_initialRect = Common::Rect(READ_LE_UINT32(&data[kWidth]), READ_LE_UINT32(&data[kHeight]));
	for (uint i = kFilePath; i < kFilePath + kMaxPath && data[i]; i++)
		dv->_xtraPath += (char)data[i];

	uint32 cuePoints = READ_LE_UINT32(&data[kCuePointCount]);
	if (cuePoints > 0) {
		// No known member has more than one
		if (cuePoints > 1)
			warning("STUB: DigitalVideoCastMember::createFromDirectMedia(): Reading only the first of %d cue points of member %d", cuePoints, castId);
		dv->_cuePoints.push_back(READ_LE_INT32(&data[kFirstCuePoint]));
		Common::String name;
		for (uint i = kFirstCuePoint + 4; i < kFirstCuePoint + 4 + kMaxPath && data[i]; i++)
			name += (char)data[i];
		dv->_cuePointNames.push_back(name);
	}

	debugC(2, kDebugLoading, "DigitalVideoCastMember::createFromDirectMedia(): member %d: '%s', %dx%d, %d cue points",
			castId, dv->_xtraPath.c_str(), dv->_initialRect.width(), dv->_initialRect.height(), cuePoints);
	return dv;
}

// The Mpeg Advance Xtra, also of Tabuleiro, plays the MPEG files of Grand
// Prix 2006. The member data is little endian: fifteen or so settings, then
// the file name, its path from the movie and its full path. Each string has
// its length in front, with the final NUL and the padding counted.
CastMember *DigitalVideoCastMember::createFromMpegAdvance(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	enum {
		kVolume = 16,
		kWidth = 36,
		kHeight = 40,
		kFirstString = 72
	};

	DigitalVideoCastMember *dv = new DigitalVideoCastMember(cast, castId);
	dv->_mpegAdvance = true;
	dv->_qtmovie = false;
	dv->_avimovie = true;
	dv->_directToStage = true;

	const Common::Array<byte> &data = xtra->getXtraData();
	if (data.size() < kFirstString) {
		warning("DigitalVideoCastMember::createFromMpegAdvance(): Member %d has only %d bytes of data", castId, data.size());
		return dv;
	}

	dv->_volume = CLIP<int32>(READ_LE_INT32(&data[kVolume]), 0, 255);
	dv->_initialRect = Common::Rect(READ_LE_UINT32(&data[kWidth]), READ_LE_UINT32(&data[kHeight]));

	// The second string is the path from the movie, "@\Video\intro.mpg"
	uint32 pos = kFirstString;
	for (int i = 0; i < 2 && pos + 4 <= data.size(); i++) {
		uint32 len = READ_LE_UINT32(&data[pos]);
		pos += 4;
		if (len > data.size() - pos)
			break;
		Common::String path;
		for (uint32 j = pos; j < pos + len && data[j]; j++)
			path += (char)data[j];
		if (!path.empty())
			dv->_xtraPath = path;
		pos += len;
	}

	debugC(2, kDebugLoading, "DigitalVideoCastMember::createFromMpegAdvance(): member %d: '%s', %dx%d",
			castId, dv->_xtraPath.c_str(), dv->_initialRect.width(), dv->_initialRect.height());
	return dv;
}

// The position of the video in milliseconds
uint DigitalVideoCastMember::getSpriteTimeMillis() {
	if (!_video)
		return 0;
	uint total = getMovieTotalTimeMillis();
	uint time = _video->getTime();
	return total ? MIN(time, total) : time;
}

// The sprite properties of the Mpeg Advance Xtra that Director doesn't have
bool DigitalVideoCastMember::getSpriteProp(Channel *channel, const Common::String &name, Datum &result) {
	if (!_mpegAdvance)
		return false;

	if (name.equalsIgnoreCase("duration")) {
		getDuration();	// loads the video
		result = Datum((int)getMovieTotalTimeMillis());
	} else if (name.equalsIgnoreCase("rate")) {
		result = Datum(channel->_movieRate);
	} else {
		return false;
	}
	return true;
}

bool DigitalVideoCastMember::setSpriteProp(Channel *channel, const Common::String &name, const Datum &value) {
	if (!_mpegAdvance || !name.equalsIgnoreCase("rate"))
		return false;

	setChannel(channel);
	setMovieRate(value.asFloat());
	return true;
}

bool DigitalVideoCastMember::callSpriteMethod(Channel *channel, const Common::String &name, const Common::Array<Datum> &args, Datum &result) {
	if (!channel)
		return false;

	if (_mpegAdvance) {
		const int kFrameMs = 40;
		if (name.equalsIgnoreCase("play")) {
			setChannel(channel);
			setMovieRate(1.0);
		} else if (name.equalsIgnoreCase("pause")) {
			setChannel(channel);
			setMovieRate(0.0);
		} else if (name.equalsIgnoreCase("seek") && args.size() >= 1) {
			setChannel(channel);
			seekToMillis(MAX(0, args[0].asInt()));
		} else if (name.equalsIgnoreCase("stepforward") || name.equalsIgnoreCase("stepback")) {
			setChannel(channel);
			setMovieRate(0.0);
			int step = name.equalsIgnoreCase("stepback") ? -kFrameMs : kFrameMs;
			seekToMillis(MAX(0, (int)getSpriteTimeMillis() + step));
		} else {
			return false;
		}
		return true;
	}

	if (!_directMedia)
		return false;

	if (name.equalsIgnoreCase("videoPlay")) {
		setChannel(channel);
		setMovieRate(1.0);
	} else if (name.equalsIgnoreCase("videoPause")) {
		setChannel(channel);
		setMovieRate(0.0);
	} else if (name.equalsIgnoreCase("videoSeek") && args.size() >= 1) {
		setChannel(channel);
		seekToMillis(MAX(0, args[0].asInt()));
	} else {
		return false;
	}
	return true;
}

// How many of the cue points the video has reached
uint DigitalVideoCastMember::getPassedCuePoints() {
	if (!_video)
		return 0;
	uint32 time = _video->getTime();
	uint passed = 0;
	while (passed < _cuePoints.size() && (_video->endOfVideo() || _cuePoints[passed] <= (int32)time))
		passed++;
	return passed;
}

// For what was checked in D4 and D5 for Windows (T_DVID13 gives the same
// results and screenshots in both)
static bool isD4orD5() {
	return g_director->getVersion() >= 400 && g_director->getVersion() < 600;
}

// The same rules, measured in D6 for Windows too (T_DVID13 passes in the
// real 6.0.2 projector with QuickTime 2.1.1)
static bool isD4toD6() {
	return g_director->getVersion() >= 400 && g_director->getVersion() < 700;
}

// D6 for Windows plays QuickTime direct to stage: the directToStage of a
// QuickTime member reads 1 and can't be cleared, a Video for Windows one
// keeps its own. Changed to a video for Windows, the member keeps the 1.
// Checked in the 6.0.2 projector with QuickTime 2.1.1 (T_DVID07).
bool DigitalVideoCastMember::isQuickTimeDirectToStage() {
	return g_director->getPlatform() == Common::kPlatformWindows &&
		g_director->getVersion() >= 600 && g_director->getVersion() < 700 &&
		_videoType != kDVVideoForWindows;
}

bool DigitalVideoCastMember::loadVideoFromCast() {
	// Once Lingo has set the fileName, it takes precedence over any
	// alias stored in the embedded MooV resource
	Common::String path = _useLinkedPath ? getCast()->getLinkedPath(_castId) : getCast()->getVideoPath(_castId);
	if (path.empty() && !_useLinkedPath)
		path = _xtraPath;
	if (!path.empty())
		return loadVideo(path);
	return false;
}

// An MPEG-1 system stream has no duration field. Take it from the system
// clock reference (90 kHz) in the first and last pack headers.
static uint32 readMPEGDurationMs(const Common::Path &location) {
	Common::SeekableReadStream *stream = Common::MacResManager::openFileOrDataFork(location);
	if (!stream)
		return 0;

	auto findSCR = [stream](int64 start, int64 size, bool last, uint64 &scr) {
		stream->seek(start);
		Common::Array<byte> buf(size);
		size = stream->read(buf.data(), size);
		bool found = false;
		for (int64 i = 0; i + 9 <= size; i++) {
			if (buf[i] != 0 || buf[i + 1] != 0 || buf[i + 2] != 1 || buf[i + 3] != 0xBA)
				continue;
			const byte *b = &buf[i + 4];
			if ((b[0] & 0xF0) != 0x20)	// MPEG-1 pack header
				continue;
			scr = ((uint64)((b[0] >> 1) & 7) << 30) | (b[1] << 22) | ((b[2] >> 1) << 15) | (b[3] << 7) | (b[4] >> 1);
			found = true;
			if (!last)
				break;
		}
		return found;
	};

	const int64 window = 65536;
	int64 size = stream->size();
	uint64 first = 0, last = 0;
	uint32 result = 0;
	if (findSCR(0, MIN(size, window), false, first) &&
			findSCR(MAX<int64>(0, size - window), MIN(size, window), true, last) && last > first)
		result = (uint32)((last - first) / 90);
	delete stream;
	return result;
}

// QuickTime on the Mac played MPEG-1 files through a reference movie: a
// moov whose only track has the 'MPEG' media handler and an alias data
// reference to the .MPG (Egypt's .mhi files). QuickTimeDecoder has no MPEG
// media, so play the referenced file directly. It is looked up next to the
// reference movie, by the file name in the alias record.
static Common::Path findMPEGReference(const Common::Path &location) {
	Common::SeekableReadStream *stream = Common::MacResManager::openFileOrDataFork(location);
	if (!stream)
		return Common::Path();
	int64 size = MIN<int64>(stream->size(), 65536);
	Common::Array<byte> buf(size);
	size = stream->read(buf.data(), size);
	delete stream;

	auto find = [&buf, size](const char *tag, int64 from) {
		int64 len = strlen(tag);
		for (int64 i = from; i + len <= size; i++)
			if (!memcmp(&buf[i], tag, len))
				return i;
		return (int64)-1;
	};

	// hdlr: version/flags, component type 'mhlr', subtype 'MPEG'
	int64 hdlr = find("mhlrMPEG", 0);
	if (hdlr < 0)
		return Common::Path();
	// the data handler's subtype is 'alis' too, so look inside the dref
	int64 dref = find("dref", hdlr);
	int64 alis = dref < 0 ? -1 : find("alis", dref);
	// dref entry 'alis' + version/flags, then the alias record: user type,
	// record size, version, kind, volume name (Str27), volume date, FS type,
	// drive type, parent dir ID, then the file name (Str63)
	int64 nameOff = alis + 8 + 4 + 2 + 2 + 2 + 28 + 4 + 2 + 2 + 4;
	if (alis < 0 || nameOff + 64 > size)
		return Common::Path();
	byte len = buf[nameOff];
	if (len == 0 || len > 63)
		return Common::Path();
	Common::String name((const char *)&buf[nameOff + 1], len);
	Common::Path target = location.getParent().appendComponent(name);
	debugC(2, kDebugLoading, "findMPEGReference: '%s' refers to MPEG file '%s'",
		location.toString().c_str(), name.c_str());
	return target;
}

bool DigitalVideoCastMember::loadVideo(Common::String path) {
	if (_filename == path) {
		// we've already loaded this video, or not. no point trying again.
		return _video ? true : false;
	}

	if (_video) {
		delete _video;
		_video = nullptr;
	}
	_mpegDurationMs = 0;

	_filename = path;

	Common::Path location = findPath(path);
	if (location.empty()) {
		warning("DigitalVideoCastMember::loadVideo(): unable to resolve path %s", path.c_str());
		return false;
	}

	Common::SeekableReadStream *copiedStream = Common::MacResManager::openFileOrDataFork(location);
	if (!copiedStream) {
		warning("DigitalVideoCastMember::loadVideo Failed to open %s", path.c_str());
		return false;
	}

	uint32 magic1 = copiedStream->readUint32BE();
	uint32 magic2 = copiedStream->readUint32BE();
	uint32 magic3 = copiedStream->readUint32BE();
	delete copiedStream;
	bool result = false;
	bool tryQuickTime = false;

	debugC(2, kDebugLoading, "Loading video %s -> %s", path.c_str(), location.toString(Common::Path::kNativeSeparator).c_str());
	if (magic1 == MKTAG('F', 'O', 'R', 'M') &&
				(magic3 == MKTAG('A', 'I', 'F', 'F') || magic3 == MKTAG('A', 'I', 'F', 'C'))) {
		_video = new NoVideoAIFFDecoder();
		result = _video->loadFile(location);
		if (!result) {
			delete _video;
			_video = nullptr;
			return false;
		} else {
			// Pretend that this is our friend QuickTime
			_videoType = kDVQuickTime;
		}

	} else if (magic2 == MKTAG('m', 'o', 'o', 'v') || magic2 == MKTAG('m', 'd', 'a', 't')) {
		Common::Path mpeg;
		if (magic2 == MKTAG('m', 'o', 'o', 'v'))
			mpeg = findMPEGReference(location);
		if (!mpeg.empty()) {
			location = mpeg;
			magic1 = 0x000001BA;
		} else {
			tryQuickTime = true;
		}
	} else if (magic1 == MKTAG('R', 'I', 'F', 'F') && (magic3 == MKTAG('A', 'V', 'I', ' '))) {
		_video = new Video::AVIDecoder();
		result = _video->loadFile(location);
		if (!result) {
		    warning("DigitalVideoCastMember::loadVideo(): format not supported, skipping video '%s'", path.c_str());
		    delete _video;
		    _video = nullptr;
			return false;
		} else {
			_videoType = kDVVideoForWindows;
		}
	}

	if (magic1 == 0x000001BA && !tryQuickTime && !_video) {
		// MPEG-1 system stream, played by an MPEG Xtra (Egypt's #MMVideo)
#ifndef USE_MPEG2
		warning("DigitalVideoCastMember::loadVideo(): '%s' is MPEG video, which needs libmpeg2; playing sound only", path.c_str());
#endif
		_video = new Video::MPEGPSDecoder();
		result = _video->loadFile(location);
		_mpegDurationMs = readMPEGDurationMs(location);
		if (!result) {
			warning("DigitalVideoCastMember::loadVideo(): could not load MPEG video '%s'", path.c_str());
			delete _video;
			_video = nullptr;
			return false;
		}
		_videoType = kDVVideoForWindows;
	} else if (!_video && !tryQuickTime) {
		// early QuickTime videos are a nightmare for magic ID detection,
		// but let's be honest it's probably going to be QuickTime with Cinepak,
		// the little postage-stamp-sized video format that could
		debugC(8, kDebugLevelGVideo, "DigitalVideoCastMember::loadVideo(): couldn't find magic ID, trying QuickTime");
		tryQuickTime = true;
	}

	if (tryQuickTime) {
		_video = new Video::QuickTimeDecoder();
		result = _video->loadFile(location);
		if (!result) {
			delete _video;
			_video = nullptr;

			// Probe for empty file
			Common::MacResManager mgr;
			if (mgr.open(location)) {
				if (!mgr.hasDataFork()) {
					debugC(8, kDebugLevelGVideo, "DigitalVideoCastMember::loadVideo(): skipping empty stream");
					_emptyFile = true;
				}

				return false;
			}
		} else {
			_videoType = kDVQuickTime;
		}
	}

	if (!result) {
		warning("DigitalVideoCastMember::loadVideo: Unknown file format for video '%s', skipping", path.c_str());
	}

	if (result && g_director->_pixelformat.bytesPerPixel == 1) {
		setDitheringPalette(g_director->getPalette());
	}

	if (_video) {
		// Setting the initial rect to the actual movie dimensions
		// The Mpeg Advance Xtra has the width rounded up to 16 in the member
		if (!_mpegAdvance || _initialRect.isEmpty()) {
			_initialRect.setWidth(_video->getWidth());
			_initialRect.setHeight(_video->getHeight());
		}
		_video->setVolume(_volume);
	}

	return result;
}

bool DigitalVideoCastMember::setDitheringPalette(const byte *palette) {
	// Director supports playing back RGB and paletted video in 256 colour mode.
	// In both cases they are dithered to match the Director palette.
	memcpy(_ditheringSource, palette, 256*3);
	memcpy(_ditheringPalette, palette, 256*3);
	// In Windows, the first 8 and last 8 colors are reserved for the system palette.
	// Generally you don't want these as part of the video, and Video for Windows
	// seems to deliberately exclude them.
	// Keep colour 0 and 255 as they are pure white and pure black, respectively.
	if (g_director->_vfwPaletteHack && g_director->getPlatform() == Common::kPlatformWindows) {
		for (int i = 1; i < 8; i++) {
			_ditheringPalette[i*3+0] = _ditheringPalette[0];
			_ditheringPalette[i*3+1] = _ditheringPalette[1];
			_ditheringPalette[i*3+2] = _ditheringPalette[2];
		}
		for (int i = 248; i < 255; i++) {
			_ditheringPalette[i*3+0] = _ditheringPalette[0];
			_ditheringPalette[i*3+1] = _ditheringPalette[1];
			_ditheringPalette[i*3+2] = _ditheringPalette[2];
		}
	}
	return _video->setDitheringPalette(_ditheringPalette);
}

// QuickTime draws with the colors of the screen, so when the score switches to
// another palette, the video has to be dithered again. Color cycling and fades
// only change the screen colors, so compare with the palette member.
void DigitalVideoCastMember::updateDitheringPalette() {
	if (g_director->_pixelformat.bytesPerPixel != 1 || !_channel)
		return;

	CastMemberID id = g_director->getCurrentMovie()->getScore()->getCurrentPalette();
	if (id.isNull() || !g_director->hasPalette(id))
		return;

	const PaletteV4 *pal = g_director->getPalette(id);
	if (pal->length != 256 || memcmp(pal->palette, _ditheringSource, 256*3) == 0)
		return;

	debugC(5, kDebugImages, "DigitalVideoCastMember::updateDitheringPalette(): cast %d now uses palette %s", _castId, id.asString().c_str());
	if (!setDitheringPalette(pal->palette))
		return;

	// Decode the whole current frame again
	_video->seek(timestampFor(getMovieCurrentTime()));
	afterSeek();
}

bool DigitalVideoCastMember::isModified() {
	if (!_video || !_video->isVideoLoaded())
		return true;

	updateDitheringPalette();

	if (_dirty) {
		_dirty = false;
		return true;
	}

	// Inelegant, but necessary. isModified will get called on
	// every screen update, so use it to keep the playback
	// status up to date.
	if (endOfVideo()) {
		if (_looping) {
			// D7 goes back to the startTime only from a stopTime that counts
			if (playsWithQuickTimeAsset() && !hasActiveStopTime())
				seekToMillis(0);
			else
				rewindVideo();
		} else {
			bool reachedStopTime = playsWithQuickTimeAsset() && hasActiveStopTime() &&
				!_pastStopTime && _channel->_movieRate != 0.0;
			double rate = _channel->_movieRate;
			stopVideo();
			// A D7 movie that is not direct to stage and whose stopTime
			// doesn't count stays at its end with the movieRate it had
			// (T_DVID51 in Director 7.0.2)
			if (keepsRateAtEnd())
				_channel->_movieRate = rate;
			// D7 stops exactly at the stopTime
			if (reachedStopTime && _channel->_stopTime < (int)getMovieTotalTime())
				seekToMillis(getStopTimeMillis());
		}
	}

	if (_getFirstFrame)
		return true;

	if (_channel && _channel->_movieRate == 0.0)
		return false;

	return _video->needsUpdate();
}

void DigitalVideoCastMember::startPendingVideo() {
	if (!_startPending)
		return;
	_startPending = false;
	startVideo();
}

void DigitalVideoCastMember::startVideo() {
	if (!_video || !_video->isVideoLoaded()) {
		warning("DigitalVideoCastMember::startVideo: No video %s", !_video ? "decoder" : "loaded");
		return;
	}

	// D3 leaves a movie with a control bar to its play button, D4 starts it.
	// Checked in D3 for Mac (0x4511c in the L-Zone projector) and in the code
	// of D4 for Mac.
	bool waitsForController = g_director->getVersion() < 400 && _showControls && _directToStage && _videoType == kDVQuickTime;

	if (_pausedAtStart || waitsForController) {
		// Only the first frame is shown, so the movie is stopped.
		// Opera Fatal's instrument screens pick the play or pause
		// cursor from the movieRate.
		_getFirstFrame = true;
		// Draw the first frame without starting the clock, or the
		// movieTime reads 1 instead of 0. Checked in D4.
		_video->stop();
		if (_channel) {
			_channel->_movieRate = 0.0;
			rewindVideo();
		} else {
			_video->seek(Audio::Timestamp(0, 0, 1000));
		}
	} else {
		if (_channel && _channel->_movieRate == 0.0)
			_channel->_movieRate = 1.0;

		// A first frame still pending from a fileName change must not
		// stop the video once it is drawn. Frankenstein sets the fileName,
		// then the castNum of a sprite, and waits for the video to end.
		_getFirstFrame = false;
		_startPending = false;

		if (_video->isPlaying())
			rewindVideo();
		else
			_video->start();

		// start() plays at rate 1; apply a fixed frameRate
		_video->setRate(getPlaybackRate(_channel ? _channel->_movieRate : 1.0));
	}

	debugC(2, kDebugImages, "STARTING VIDEO %s %d/%d", _filename.c_str(), getMovieCurrentTime(), getMovieTotalTime());

	if (_channel && _channel->_stopTime == 0)
		_channel->_stopTime = getMovieTotalTime();
}

void DigitalVideoCastMember::stopVideo() {
	if (!_video || !_video->isVideoLoaded()) {
		if (!_emptyFile)
			warning("DigitalVideoCastMember::stopVideo: No video decoder");
		return;
	}

	_video->stop();

	if (_channel) {
		_channel->_movieRate = 0.0;
	}

	debugC(2, kDebugImages, "STOPPING VIDEO %s", _filename.c_str());
}

void DigitalVideoCastMember::rewindVideo() {
	if (!_video || !_video->isVideoLoaded()) {
		if (!_emptyFile)
			warning("DigitalVideoCastMember::rewindVideo: No video decoder");
		return;
	}

	seekMovie(_channel->_startTime);

	debugC(2, kDebugImages, "REWINDING VIDEO %s", _filename.c_str());
}

bool DigitalVideoCastMember::endOfVideo() {
	// No decoder or channel means nothing is playing; avoid a null deref.
	if (!_video || !_channel)
		return false;
	// The decoder is at its end once it has shown the last frame, D7 when the
	// time is up
	if (playsWithQuickTimeAsset() && getMovieTotalTimeMillis() > 0)
		return _video->getTime() >= (hasActiveStopTime() ? getStopTimeMillis() : getMovieTotalTimeMillis());

	// A stopTime of 0 means it was never initialised (e.g. the video was
	// started via Lingo's movieRate rather than via startVideo()), so only
	// honour the decoder's own end-of-stream in that case.
	return (_video->endOfVideo() ||
			(_channel->_stopTime > 0 &&
			 getMovieCurrentTimeMillis() >= (uint)(_channel->_stopTime*1000/getTimeScale())));
}

// D3 for Mac asks QuickTime to update a direct-to-stage movie when something
// around it is redrawn (UpdateMovie at 0x44afc in the L-Zone projector). At the
// very end of a movie QuickTime has no picture to show, so the box turns black.
// Until then the last frame stays. Seen in Charles Chaplin in Modern Times with
// QuickTime 2.1. Returns true if the picture changed.
bool DigitalVideoCastMember::blankAtEnd() {
	if (g_director->getPlatform() != Common::kPlatformMacintosh || g_director->getVersion() < 300 || g_director->getVersion() >= 400)
		return false;
	if (_videoType != kDVQuickTime || !_directToStage || !_enableVideo || _showControls || _looping)
		return false;
	if (!_video || !_channel || !_lastFrame || _getFirstFrame || _frameStale || !_video->endOfVideo())
		return false;

	_lastFrame->fillRect(Common::Rect(_lastFrame->w, _lastFrame->h), g_director->_wm->_colorBlack);
	return true;
}

// The QuickTime Asset Xtra plays the QuickTime movies in D7 and later. Its rules
// for the startTime and stopTime were checked in D7 for Windows (T_DVID13).
bool DigitalVideoCastMember::playsWithQuickTimeAsset() {
	return g_director->getVersion() >= 700 && _videoType == kDVQuickTime && !_directMedia;
}

// The Xtra stops at the stopTime with a QuickTime time callback, which it only
// sets when the stopTime is after the startTime and not past the end
bool DigitalVideoCastMember::hasActiveStopTime() {
	return _channel && _channel->_startTime >= 0 && _channel->_startTime < _channel->_stopTime &&
		_channel->_stopTime <= (int)getMovieTotalTime();
}

bool DigitalVideoCastMember::keepsRateAtEnd() {
	return playsWithQuickTimeAsset() && !_directToStage && !_looping && !hasActiveStopTime();
}

// Whether a movie that keeps its movieRate has played to its end
bool DigitalVideoCastMember::isHeldAtEnd() {
	return keepsRateAtEnd() && endOfVideo();
}

uint DigitalVideoCastMember::getStopTimeMillis() {
	return MIN<uint>(_channel->_stopTime * 1000 / getTimeScale(), getMovieTotalTimeMillis());
}

// A movie that is past its stopTime already stops where it is, not at the stopTime
void DigitalVideoCastMember::updatePastStopTime() {
	_pastStopTime = _video && hasActiveStopTime() && _video->getTime() > getStopTimeMillis();
}

// Stretch the frame to the sprite, or with the crop on, show it in its own size:
// in the middle of the sprite with the center on, else at its top left
void DigitalVideoCastMember::drawLastFrame(Graphics::ManagedSurface *target, const Common::Rect &bbox) {
	Common::Rect videoRect((int16)_video->getWidth(), (int16)_video->getHeight());

	if (!_crop || (videoRect.width() == bbox.width() && videoRect.height() == bbox.height())) {
		copyStretchImg(_lastFrame, target->surfacePtr(), videoRect, bbox);
		return;
	}

	Common::Rect spriteRect(bbox.width(), bbox.height());
	Common::Point pos;
	if (_center)
		pos = Common::Point((bbox.width() - videoRect.width()) / 2, (bbox.height() - videoRect.height()) / 2);

	videoRect.moveTo(pos);
	Window *window = g_director->getCurrentWindow();
	target->fillRect(spriteRect, window->getStageColor());
	// A video that was cropped while on the stage leaves its old image there.
	// Checked in D4 and D5 for Windows.
	if (_keepSurroundings)
		target->simpleBlitFrom(*window->getSurface(), bbox, Common::Point(0, 0));

	Common::Rect visible = videoRect.findIntersectingRect(spriteRect);
	if (visible.isEmpty())
		return;
	Common::Rect source = visible;
	source.translate(-pos.x, -pos.y);
	target->surfacePtr()->copyRectToSurface(*_lastFrame, visible.left, visible.top, source);
}

void DigitalVideoCastMember::setChannel(Channel *channel) {
	if (_channel != channel)
		_keepSurroundings = false;
	_channel = channel;
}

Graphics::MacWidget *DigitalVideoCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (_emptyFile)
		return nullptr;

	if (!_video || !_video->isVideoLoaded()) {
		// try and load the video if not already
		if (!loadVideoFromCast()) {
			return nullptr;
		}
	}

	// Zero-sized bbox: nothing to render. Still pump the decoder so an
	// invisible video used only as a timing/audio clock keeps advancing.
	// The same goes for a member with its video turned off.
	if (bbox.width() <= 0 || bbox.height() <= 0 || !_enableVideo) {
		if (!_enableVideo)
			setChannel(channel);
		if (_channel && _channel->_movieRate != 0.0 && _video->needsUpdate())
			_video->decodeNextFrame();
		return nullptr;
	}

	Graphics::MacWidget *widget = new Graphics::MacWidget(g_director->getCurrentWindow()->getMacWindow(), bbox.left, bbox.top, bbox.width(), bbox.height(), g_director->_wm, false);

	setChannel(channel);

	// Do not render stopped videos
	if (_channel->_movieRate == 0.0 && !_getFirstFrame && _lastFrame) {
		// Stretch like a playing frame does, so a paused video keeps
		// the sprite's size.
		drawLastFrame(widget->getSurface(), bbox);

		return widget;
	}

	// Recreating the widget, e.g. when the sprite is resized, must not
	// advance a playing video: only decode when a new frame is due
	const Graphics::Surface *frame = nullptr;
	if (!_lastFrame || _getFirstFrame || _frameStale || _video->needsUpdate())
		frame = _video->decodeNextFrame();

	// If the video gets stopped, for whatever reason, _video->getPalette() will not work.
	// Cache it when possible.
	if (g_director->_pixelformat.bytesPerPixel != 1) {
		const byte *videoPalette = _video->getPalette();
		if (videoPalette) {
			memcpy(_ditheringPalette, videoPalette, 256*3);
		}
	}

	debugC(1, kDebugImages, "Video time: %d  rate: %f frame: %p dims: %d x %d", _channel->_movieTime, _channel->_movieRate, (const void *)frame, bbox.width(), bbox.height());

	if (frame) {
		freeLastFrame();

		if (frame->getPixels()) {
			// Video should have the dithering palette set, decode using whatever palette we have now
			if (g_director->_pixelformat.bytesPerPixel == 1 && frame->format.bytesPerPixel != 1) {
				// This codec cannot dither on its own, like Indeo 3 in an AVI
				// (STAR.AVI in Mega Puzzle Pack)
				_lastFrame = frame->convertTo(g_director->_pixelformat, nullptr, 0, _ditheringPalette, 256);
			} else {
				_lastFrame = frame->convertTo(g_director->_pixelformat, _ditheringPalette);
			}
			_frameStale = false;
		} else {
			warning("DigitalVideoCastMember::createWidget(): frame has no pixel data");
		}
	}
	if (_lastFrame)
		drawLastFrame(widget->getSurface(), bbox);

	if (_getFirstFrame) {
		_video->stop();
		_getFirstFrame = false;
	}

	return widget;
}

uint DigitalVideoCastMember::getDuration() {
	if (!_video || !_video->isVideoLoaded()) {
		loadVideoFromCast();
	}
	return getMovieTotalTime();
}

uint DigitalVideoCastMember::getTimeScale() {
	uint result = MAX(0, g_director->getCurrentMovie()->getScore()->_currentDigitalVideoTimeScale);
	// If the digitalVideoTimeScale gets set to 0, use the quicktime timescale default of 600
	if (result == 0) {
		result = 600;
	}
	return result;
}

uint DigitalVideoCastMember::getMovieCurrentTime() {
	if (!_video)
		return 0;
	int ticks = msToTicksCeil(_video->getTime());
	int stamp = MIN<int>(ticks, getMovieTotalTime());

	return stamp;
}

uint DigitalVideoCastMember::getMovieCurrentTimeMillis() {
	if (!_video)
		return 0;
	int ticks = _video->getTime();
	int stamp = MIN<int>(ticks, getMovieTotalTime());

	return stamp;
}


uint DigitalVideoCastMember::getMovieTotalTime() {
	if (!_video)
		return 0;

	int ticks = msToTicksCeil(getMovieTotalTimeMillis());
	return ticks;
}

uint DigitalVideoCastMember::getMovieTotalTimeMillis() {
	if (!_video)
		return 0;

	int ticks = _video->getDuration().msecs();
	if (ticks == 0)
		ticks = _mpegDurationMs;
	return ticks;
}

// Build the time from units rather than whole milliseconds. Rounding
// down to milliseconds lands just before the frame at that unit, so the
// previous frame shows. The Door F frescos in The Daedalus Encounter are
// single frames reached this way.
Audio::Timestamp DigitalVideoCastMember::timestampFor(int units) {
	return Audio::Timestamp(0, units, getTimeScale()).convertToFramerate(_video->getDuration().framerate());
}

// Round up to time scale units. The time is unsigned, so
// "1 + (ms * scale - 1) / 1000" would underflow to the end of the movie
// when the time is 0.
uint DigitalVideoCastMember::msToTicksCeil(uint32 ms) {
	return (ms * getTimeScale() + 999) / 1000;
}

// After a seek, the frame at the new position has to be shown
void DigitalVideoCastMember::afterSeek() {
	if (_channel->_movieRate == 0.0) {
		_getFirstFrame = true;
	} else {
		// If playback gets paused before the next frame has been
		// rendered, setMovieRate() needs to show the frame at the
		// new position
		_frameStale = true;
	}

	updatePastStopTime();
	_dirty = true;
}

// Whether starting playback rewinds the movie. Only restarting
// playback rewinds a movie that has ended.
// The D3 to D6 projectors set the rate with mcActionPlay or
// SetMovieRate, and in QuickTime 2.0 and 3.0 neither seeks
// at rate 0.
// Pausing keeps the position: The Daedalus Encounter seeks
// DE_FAVA.MOV past its end, sets movieRate to 0 and expects
// the floodlight button to see the movieTime at the end.
//
// The D4 to D6 projectors create a QuickTime movie controller
// only for direct-to-stage members, and set their rate with
// mcActionPlay. In QuickTime 2.0 and 3.0 that action, at a
// positive rate, goes to the start of a movie that has ended.
// Other members get a plain SetMovieRate, which never seeks,
// so they stay at the end. D3 always uses SetMovieRate, so it
// never rewinds here.
bool DigitalVideoCastMember::shouldRewindOnPlay() {
	// D7 goes to the start of a movie that has ended, direct-to-stage or not,
	// but one that is at its stopTime stays there.
	if (playsWithQuickTimeAsset())
		return getMovieTotalTimeMillis() > 0 && _video->getTime() >= getMovieTotalTimeMillis();

	return g_director->getVersion() >= 400 && _directToStage && endOfVideo();
}

// An unstretched sprite is drawn at the size of the new video,
// but keeps the size stored for it
void DigitalVideoCastMember::redrawChannel() {
	_channel->replaceWidget();
	_channel->setNeedsDraw();
}

void DigitalVideoCastMember::freeLastFrame() {
	if (_lastFrame) {
		_lastFrame->free();
		delete _lastFrame;
		_lastFrame = nullptr;
	}
}

void DigitalVideoCastMember::seekMovie(int stamp) {
	if (!_channel)
		return;

	if (!_video || !_video->isVideoLoaded()) {
		if (!loadVideoFromCast())
			return;
	}

	_channel->_startTime = stamp;

	_video->seek(timestampFor(_channel->_startTime));
	afterSeek();
}

// Move without changing the startTime
void DigitalVideoCastMember::seekToMillis(uint ms) {
	if (!_video || !_channel)
		return;

	_video->seek(Audio::Timestamp(ms, _video->getDuration().framerate()));
	afterSeek();
}

void DigitalVideoCastMember::setVolume(int volume) {
	_volume = CLIP(volume, 0, 255);
	if (_video)
		_video->setVolume(_volume);
}

void DigitalVideoCastMember::setStartTime(int stamp) {
	if (!_channel)
		return;

	_channel->_startTime = stamp;

	// In D4 and D5, only a playing movie moves, and only if it's now outside of its
	// segment. A paused one moves when it's started. Checked in D4 and D5 for Windows.
	if (isD4toD6() && (_channel->_movieRate == 0.0 || !isOutsideSegment()))
		return;

	// In D7, it never moves the movie, paused or playing. Checked in D7 for Windows (T_DVID13).
	if (g_director->getVersion() >= 700) {
		updatePastStopTime();
		return;
	}

	seekMovie(stamp);

	// The movieTime shows it at once
	if (isD4toD6())
		_channel->updateVideoTime();
}

// Whether the movie is before its startTime or past its stopTime
bool DigitalVideoCastMember::isOutsideSegment() {
	if (!_channel || !_video || !_video->isVideoLoaded())
		return false;

	int time = getMovieCurrentTime();
	int stopTime = _channel->_stopTime ? _channel->_stopTime : getMovieTotalTime();
	return time < _channel->_startTime || time > stopTime;
}

void DigitalVideoCastMember::setStopTime(int stamp) {
	if (!_channel)
		return;

	if (!_video || !_video->isVideoLoaded()) {
		if (!loadVideoFromCast())
			return;
	}

	_channel->_stopTime = stamp;

	if (playsWithQuickTimeAsset()) {
		// 0 stands for the end of the movie, and reads back as its duration
		if (stamp == 0)
			_channel->_stopTime = getMovieTotalTime();
		updatePastStopTime();
		// The movie stops with the next update of the stage, and the
		// movieRate reads 1 until then (T_DVID51 in Director 7.0.2)
		_stopTimeUnseen = _pastStopTime && _channel->_movieRate != 0.0;
		return;
	}

	_video->setEndTime(timestampFor(_channel->_stopTime));
}

void DigitalVideoCastMember::setMovieTime(int units) {
	if (!_video)
		return;

	// startTime and stopTime are always in ticks (1/60)
	// movieTime and duration are always in scaling units (1/digitalVideoTimeScale)

	// A playing movie can't go before its startTime. Checked in D4 and D5 for Windows.
	if (isD4toD6() && _channel && _channel->_movieRate != 0.0)
		units = MAX(units, _channel->_startTime);

	_video->seek(timestampFor(units));
	afterSeek();
}

void DigitalVideoCastMember::setMovieRate(double rate) {
	if (!_channel)
		return;

	if (!_video || !_video->isVideoLoaded()) {
		if (!loadVideoFromCast())
			return;
	}

	_channel->_movieRate = rate;
	_startPending = false;
	_stopTimeUnseen = false;

	if (_channel->_stopTime == 0)
		_channel->_stopTime = getMovieTotalTime();

	if (rate < 0.0)
		warning("STUB: DigitalVideoCastMember::setMovieRate(%g)", rate);
	else if (rate == 0.0) {
		// The video was seeked or reloaded but has not been drawn since,
		// so render the frame at the current position once (e.g. a script
		// that sets the fileName, then movieTime and movieRate to 0
		// to show a still)
		if (_frameStale)
			_getFirstFrame = true;
		_video->setRate(0);
	} else {
		if (_getFirstFrame && rate != 0.0) {
			// playback got started before we rendered the first
			// frame in pause mode, keep going
			_getFirstFrame = false;
		}
		_video->setRate(getPlaybackRate(rate));
		if (!_video->isPlaying())
			_video->start();

		if (playsWithQuickTimeAsset()) {
			// The start of the movie, not the startTime
			if (shouldRewindOnPlay())
				seekToMillis(0);
			else
				updatePastStopTime();
		} else if (shouldRewindOnPlay() || (isD4toD6() && isOutsideSegment())) {
			rewindVideo();
			// The movieTime shows it at once
			if (isD4toD6())
				_channel->updateVideoTime();
		}
	}

	_channel->_movieRate = rate;
}

// The frameRate of member: 0 plays at the normal rate in sync with the
// sound, -1 plays every frame at the normal rate, -2 every frame as fast
// as possible, and 1-255 every frame at that many frames per second.
// Playing every frame is not emulated; -1 and -2 play at the normal rate.
void DigitalVideoCastMember::setFrameRate(int rate) {
	if (rate == -2) {
		_frameRateType = kFrameRateFastest;
		_frameRate = 0;
	} else if (rate == -1) {
		_frameRateType = kFrameRateNormal;
		_frameRate = 0;
	} else if (rate > 0) {
		_frameRateType = kFrameRateFixed;
		_frameRate = MIN(rate, 255);
	} else {
		_frameRateType = kFrameRateDefault;
		_frameRate = 0;
	}

	if (_video && _video->isVideoLoaded() && _video->isPlaying())
		_video->setRate(getPlaybackRate(_channel ? _channel->_movieRate : 1.0));
}

int DigitalVideoCastMember::getFrameRate() const {
	switch (_frameRateType) {
	case kFrameRateNormal:
		return -1;
	case kFrameRateFastest:
		return -2;
	case kFrameRateFixed:
		return _frameRate;
	default:
		return 0;
	}
}

// The decoder rate for a movieRate, scaled for a fixed frameRate
Common::Rational DigitalVideoCastMember::getPlaybackRate(double movieRate) {
	Common::Rational rate((int)(movieRate * 100.0), 100);

	if (_frameRateType != kFrameRateFixed || _frameRate == 0 || !_video || !_video->isVideoLoaded())
		return rate;

	int frameCount = _video->getFrameCount();
	int durationMs = _video->getDuration().msecs();
	if (frameCount <= 0 || durationMs <= 0)
		return rate;

	// fixed fps / native fps, native fps = frameCount / duration
	return rate * Common::Rational(_frameRate * durationMs, frameCount * 1000);
}

// Track numbers start at 1, with the picture first
int DigitalVideoCastMember::getTrackCount() {
	if (!_video)
		return 0;

	return (_video->getWidth() ? 1 : 0) + _video->getAudioTrackCount();
}

bool DigitalVideoCastMember::isSoundTrack(int track) {
	return _video && (track > 1 || !_video->getWidth());
}

bool DigitalVideoCastMember::getTrackEnabled(int track) {
	if (!_video)
		return false;

	return !_video->getAudioTrackMute(track);
}

void DigitalVideoCastMember::setTrackEnabled(int track, bool value) {
	if (!_video)
		return;

	_video->setAudioTrackMute(track, !value);
}


Common::String DigitalVideoCastMember::formatInfo() {
	return Common::String::format(
		"initialRect: %dx%d@%d,%d, boundingRect: %dx%d@%d,%d, filename: \"%s\", duration: %d, enableVideo: %d, enableSound: %d, looping: %d, crop: %d, center: %d, showControls: %d",
		_initialRect.width(), _initialRect.height(),
		_initialRect.left, _initialRect.top,
		_boundingRect.width(), _boundingRect.height(),
		_boundingRect.left, _boundingRect.top,
		_filename.c_str(), getMovieTotalTime(),
		_enableVideo, _enableSound,
		_looping, _crop, _center, _showControls
	);
}

Common::Rect DigitalVideoCastMember::getInitialRect() {
	// Sprites are sized from this rect, and the widget stretches the
	// decoded frame to the sprite bbox, so scaling here scales rendering.
	// A QuickTime Asset Xtra member keeps its size in the cast info's
	// xtraRect (centred on the registration point): use it until the movie
	// file is loaded, or a sprite set to this member gets no size.
	if (_qtmovie && _initialRect.isEmpty()) {
		CastMemberInfo *ci = getCast()->getCastMemberInfo(_castId);
		if (ci && ci->xtraRect.right > ci->xtraRect.left && ci->xtraRect.bottom > ci->xtraRect.top)
			_initialRect = Common::Rect(ci->xtraRect.right - ci->xtraRect.left, ci->xtraRect.bottom - ci->xtraRect.top);
	}
	Common::Rect rect = _initialRect;
	// A movie with only sound has no size of its own, but its control bar
	// has. Checked in D4 for Windows.
	if (_cast->_version >= kFileVer400 && _showControls && _directToStage && _videoType == kDVQuickTime && _video && _video->getWidth() == 0)
		rect = Common::Rect(160, 1);
	if (_scaleX > 0 && _scaleX != 100)
		rect.setWidth(rect.width() * _scaleX / 100);
	if (_scaleY > 0 && _scaleY != 100)
		rect.setHeight(rect.height() * _scaleY / 100);
	return rect;
}

Common::Point DigitalVideoCastMember::getRegistrationOffset() {
	Common::Rect rect = getInitialRect();
	return Common::Point(rect.width() / 2, rect.height() / 2);
}

Common::Point DigitalVideoCastMember::getRegistrationOffset(int16 width, int16 height) {
	return Common::Point(width / 2, height / 2);
}

bool DigitalVideoCastMember::hasField(int field) {
	switch (field) {
	case kTheCenter:
	case kTheController:
	case kTheCrop:
	case kTheCuePointNames:		// D6
	case kTheCuePointTimes:		// D6
	case kTheCurrentTime:		// D6
	case kTheDigitalVideoType:
	case kTheDirectToStage:
	case kTheDuration:
	case kTheFrameRate:
	case kTheLoop:
	case kThePausedAtStart:
	case kThePreLoad:
	case kTheScale:
	case kTheSound:
	case kTheTimeScale:
	case kTheVideo:
		return true;
	default:
		break;
	}
	return CastMember::hasField(field);
}

Datum DigitalVideoCastMember::getField(int field) {
	Datum d;

	switch (field) {
	case kTheCenter:
		d = _center;
		break;
	case kTheController:
		d = _showControls;
		break;
	case kTheCrop:
		d = _crop;
		break;
	case kTheCuePointNames:
		d.type = ARRAY;
		d.u.farr = new FArray;
		for (auto &it : _cuePointNames)
			d.u.farr->arr.push_back(Datum(it));
		break;
	case kTheCuePointTimes:
		d.type = ARRAY;
		d.u.farr = new FArray;
		for (auto &it : _cuePoints)
			d.u.farr->arr.push_back(Datum((int)it));
		break;
	case kTheDigitalVideoType:
		if (_videoType == kDVVideoForWindows) {
			d = Datum("videoForWindows");
		} else {
			// for unknown, just pretend QuickTime
			d = Datum("quickTime");
		}
		d.type = SYMBOL;
		break;
	case kTheDirectToStage:
		d = _directToStage || isQuickTimeDirectToStage();
		break;
	case kTheDuration:
		// sometimes, we will get duration before we start video.
		// _duration is initialized in startVideo, thus we will not get the correct number.
		d = (int)getDuration();
		break;
	case kTheFrameRate:
		d = getFrameRate();
		break;
	case kTheLoop:
		d = _looping;
		break;
	case kThePausedAtStart:
		d = _pausedAtStart;
		break;
	case kThePreLoad:
		d = _preload;
		break;
	case kTheScale:
		d.type = ARRAY;
		d.u.farr = new FArray;
		d.u.farr->arr.push_back(_scaleX);
		d.u.farr->arr.push_back(_scaleY);
		break;
	case kTheSound:
		d = _enableSound;
		break;
	case kTheTimeScale:
		// quicktime defaults to 600
		// happens irrespective of what the digitalVideoTimeScale is set to
		d = Datum(600);
		break;
	case kTheVideo:
		d = _enableVideo;
		break;
	case kTheFileName:
		// A QuickTime Asset Xtra member keeps its path in the xtra data, not
		// in the cast info. Mean City swaps a video into a sprite only when
		// its fileName differs from the current member's.
		if (!_xtraPath.empty() && !_useLinkedPath) {
			d = _xtraPath;
			break;
		}
		d = CastMember::getField(field);
		break;
	default:
		d = CastMember::getField(field);
	}

	return d;
}

void DigitalVideoCastMember::setField(int field, const Datum &d) {
	switch (field) {
	case kTheCenter:
		_center = (bool)d.asInt();
		// Draws a paused video again too
		_dirty = true;
		_keepSurroundings = _channel && _lastFrame && isD4orD5() && g_director->getPlatform() == Common::kPlatformWindows;
		setModified(true);
		return;
	case kTheController:
		_showControls = (bool)d.asInt();
		return;
	case kTheCrop:
		_crop = (bool)d.asInt();
		// Draws a paused video again too
		_dirty = true;
		_keepSurroundings = _channel && _lastFrame && isD4orD5() && g_director->getPlatform() == Common::kPlatformWindows;
		setModified(true);
		return;
	case kTheDigitalVideoType:
		warning("DigitalVideoCastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->entity2str(field), _castId);
		return;
	case kTheDirectToStage:
		_directToStage = (bool)d.asInt();
		return;
	case kTheDuration:
		warning("DigitalVideoCastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->entity2str(field), _castId);
		return;
	case kTheFileName:
		// When the new file is missing, the member keeps the old video and
		// fileName, as in the Windows versions of D4 and D5. Die Hexenakademie
		// names an intro video that isn't on its disc and plays the one the
		// member was made with. An empty name does clear the member in D4.
		{
			Common::String newPath = d.asString();
			if ((!newPath.empty() || g_director->getVersion() >= 500) && findPath(newPath).empty()) {
				warning("DigitalVideoCastMember::setField(): '%s' not found, cast %d keeps its video", newPath.c_str(), _castId);
				g_lingo->_theResult = -43;
				return;
			}
		}

		// Update the filename, then force the video to be replaced.
		// An unstretched sprite is drawn at the size of the new video.
		if (isQuickTimeDirectToStage())
			_directToStage = true;
		CastMember::setField(field, d);
		if (_needsReload) {
			CastMemberInfo *info = _cast->getCastMemberInfo(_castId);
			if (isD4toD6() && info && info->fileName.empty()) {
				// The duration is 0 now, the size stays
				delete _video;
				_video = nullptr;
				_filename.clear();
				_startPending = false;
				if (_channel) {
					_channel->_movieRate = 0.0;
					_channel->_movieTime = 0;
				}
			} else if (g_director->getVersion() >= 400 && g_director->getPlatform() == Common::kPlatformWindows && info && info->directory.empty()) {
				// A name without a path gets that of the movie
				info->directory = g_director->getCurrentAbsolutePath();
				if (!info->directory.empty() && info->directory.lastChar() == g_director->_dirSeparator)
					info->directory.deleteLastChar();
			}
			_needsReload = false;
			_useLinkedPath = true;
			// Like a bitmap, 0 when the file was read, -43 when not
			g_lingo->_theResult = reloadVideo() ? 0 : -43;
			if (_channel)
				redrawChannel();
		}
		return;
	case kTheFrameRate:
		setFrameRate(d.asInt());
		return;
	case kTheLoop:
		_looping = (bool)d.asInt();
		if (_looping && _channel && _channel->_movieRate == 0.0) {
			setMovieRate(1.0);
		}
		return;
	case kThePausedAtStart:
		_pausedAtStart = (bool)d.asInt();
		return;
	case kThePreLoad:
		_preload = (bool)d.asInt();
		return;
	case kTheScale:
		if ((d.type == ARRAY || d.type == POINT) && d.u.farr->arr.size() >= 2) {
			_scaleX = d.u.farr->arr[0].asInt();
			_scaleY = d.u.farr->arr[1].asInt();
			if (_channel)
				redrawChannel();
		} else {
			warning("DigitalVideoCastMember::setField(): scale expects an [x, y] percentage list, got %s", d.type2str());
		}
		return;
	case kTheSound:
		_enableSound = (bool)d.asInt();
		return;
	case kTheTimeScale:
		warning("DigitalVideoCastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->entity2str(field), _castId);
		return;
	case kTheVideo:
		if (_enableVideo != (bool)d.asInt()) {
			_enableVideo = (bool)d.asInt();
			setModified(true);
			if (!_channel || !isD4toD6() || !_video || !_video->isVideoLoaded())
				return;
			if (!_enableVideo) {
				// This plays the movie from the beginning, also a paused
				// one. Like a new file, it starts with the next update of
				// the stage, and the rate reads 0 until then.
				_video->stop();
				_channel->_movieRate = 0.0;
				rewindVideo();
				_channel->updateVideoTime();
				_startPending = true;
			} else if (_channel->_movieRate == 0.0) {
				// A paused movie stays paused. The last frame may be from
				// before the video was turned off, so get the current one.
				_video->seek(timestampFor(getMovieCurrentTime()));
				afterSeek();
			}
		}
		return;
	default:
		break;
	}

	CastMember::setField(field, d);
}

bool DigitalVideoCastMember::canWriteCastData() {
	return _cast->_version >= kFileVer400 && _cast->_version < kFileVer1200;
}

bool DigitalVideoCastMember::reloadVideo() {
	_emptyFile = false;

	if (!loadVideoFromCast())
		return false;

	debugC(2, kDebugLoading, "DigitalVideoCastMember::reloadVideo(): cast %d now uses %s", _castId, _filename.c_str());

	// The last frame belongs to the previous file
	freeLastFrame();
	_frameStale = true;

	if (_channel) {
		// Restart playback on the new file; scripts usually set
		// movieTime/movieRate right after changing the fileName
		_channel->_movieTime = 0;
		_channel->_startTime = 0;
		_channel->_stopTime = 0;
		// The new video starts with the next update of the stage, unless
		// a script sets the movieRate first. Until then the rate reads 0.
		_channel->_movieRate = 0.0;
		_startPending = true;
		_getFirstFrame = true;
	}

	_dirty = true;
	return true;
}

uint32 DigitalVideoCastMember::getCastDataSize() {
	// We're only reading the _initialRect and _vflags from the Cast Data
	// _initialRect : 8 bytes + _vflags : 4 bytes + castType and flags1 (see Cast::loadCastData() for Director 4 only) 2 byte
	if (_cast->_version >= kFileVer400 && _cast->_version < kFileVer500) {
		// It has been observed that the DigitalVideoCastMember has _flags set to 0x00
		return (_flags1 == 0xFF) ? 13 : 14;
	} else if (_cast->_version >= kFileVer500 && _cast->_version < kFileVer1200) {
		return 8 + 4;
	}

	warning("DigitalVideoCastMember::getCastDataSize(): unhandled or invalid cast version: %d", _cast->_version);
	return 0;
}

void DigitalVideoCastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	Movie::writeRect(writeStream, _initialRect);
	writeStream->writeUint32BE(_vflags);
}

} // End of namespace Director
