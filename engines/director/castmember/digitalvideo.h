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

#ifndef DIRECTOR_CASTMEMBER_DIGITALVIDEO_H
#define DIRECTOR_CASTMEMBER_DIGITALVIDEO_H

#include "common/rational.h"

#include "director/castmember/castmember.h"

namespace Audio {
class Timestamp;
}

namespace Video {
class VideoDecoder;
}

namespace Director {

class XtraCastMember;

enum DigitalVideoType {
	kDVQuickTime,
	kDVVideoForWindows,
	kDVUnknown = -1,
};

class DigitalVideoCastMember : public CastMember {
public:
	DigitalVideoCastMember(Cast *cast, uint16 castId);
	DigitalVideoCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version);
	DigitalVideoCastMember(Cast *cast, uint16 castId, DigitalVideoCastMember &source);
	~DigitalVideoCastMember();

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new DigitalVideoCastMember(cast, castId, *this)); }

	static CastMember *createFromXtra(Cast *cast, uint16 castId, XtraCastMember *xtra);
	static CastMember *createFromDirectMedia(Cast *cast, uint16 castId, XtraCastMember *xtra);
	static CastMember *createFromMpegAdvance(Cast *cast, uint16 castId, XtraCastMember *xtra);
	bool callSpriteMethod(Channel *channel, const Common::String &name, const Common::Array<Datum> &args, Datum &result) override;
	bool getSpriteProp(Channel *channel, const Common::String &name, Datum &result) override;
	bool setSpriteProp(Channel *channel, const Common::String &name, const Datum &value) override;
	uint getPassedCuePoints();

	bool isModified() override;
	bool isOutsideSegment();
	bool isQuickTimeDirectToStage();
	void drawLastFrame(Graphics::ManagedSurface *target, const Common::Rect &bbox);
	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;

	bool loadVideoFromCast();
	bool loadVideo(Common::String path);
	void setChannel(Channel *channel);
	void startVideo();
	void startPendingVideo();
	// A new file waits for the next update of the stage to start playing
	bool isStartPending() const { return _startPending && !_pausedAtStart; }
	void stopVideo();
	void rewindVideo();
	bool endOfVideo();
	bool blankAtEnd();
	bool playsWithQuickTimeAsset();
	bool hasActiveStopTime();
	bool keepsRateAtEnd();
	bool isHeldAtEnd();
	bool isStopTimeUnseen() const { return _stopTimeUnseen; }
	void stageUpdated() { _stopTimeUnseen = false; }
	uint getStopTimeMillis();
	void updatePastStopTime();
	bool reloadVideo();

	uint getTimeScale();
	uint getMovieCurrentTime();
	uint getMovieCurrentTimeMillis();
	uint getSpriteTimeMillis();
	uint getDuration();
	uint getMovieTotalTime();
	uint getMovieTotalTimeMillis();
	void seekMovie(int stamp);
	void seekToMillis(uint ms);
	void setVolume(int volume);
	byte getVolume() const { return _volume; }
	void setStartTime(int stamp);
	void setStopTime(int stamp);
	void setMovieTime(int units);
	void setMovieRate(double rate);
	void setFrameRate(int rate);
	int getFrameRate() const;
	Common::Rational getPlaybackRate(double movieRate);
	int getTrackCount();
	bool isSoundTrack(int track);
	bool getTrackEnabled(int track);
	void setTrackEnabled(int track, bool value);

	bool hasField(int field) override;
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;

	Common::String formatInfo() override;

	Common::Rect getInitialRect() override;
	Common::Point getRegistrationOffset() override;
	Common::Point getRegistrationOffset(int16 width, int16 height) override;

	uint32 getCastDataSize() override;
	void writeCastData(Common::SeekableWriteStream *writeStream) override;
	bool canWriteCastData() override;

	Common::String _filename;
	uint32 _mpegDurationMs = 0;	// MPEG system streams carry no duration
	Common::String _xtraPath;	// file path stored in a QuickTime Asset Xtra member

	bool _directMedia = false;	// played by the DirectMedia Xtra
	bool _mpegAdvance = false;	// played by the Mpeg Advance Xtra
	Common::Array<int32> _cuePoints;	// in milliseconds
	Common::StringArray _cuePointNames;

	uint32 _vflags;
	bool _looping;
	bool _pausedAtStart;
	bool _enableVideo;
	bool _enableSound;
	bool _crop;
	bool _center;
	bool _preload;
	byte _volume = 255;
	int _scaleX, _scaleY;	// D7+: playback size percentages [x, y]; [100, 100] = original size
	bool _showControls;
	bool _directToStage;
	bool _avimovie, _qtmovie;
	bool _fromXtra = false;	// a #quickTimeMedia member of the QuickTime Asset Xtra
	bool _dirty;
	bool _emptyFile;
	bool _useLinkedPath;
	FrameRateType _frameRateType;
	DigitalVideoType _videoType;

	byte _ditheringPalette[256*3];
	byte _ditheringSource[256*3];	// before the reserved colors were taken out

	uint16 _frameRate;
	bool _getFirstFrame;
	bool _frameStale;	// the last rendered frame doesn't match the current movie position
	bool _startPending;
	bool _pastStopTime = false;	// D7+: the movie was past its stopTime when that was set
	bool _stopTimeUnseen = false;	// D7+: such a stopTime was set since the stage was last updated
	bool _keepSurroundings;	// the stage stays as it is around a cropped video

	Video::VideoDecoder *_video;
	Graphics::Surface *_lastFrame;

	Channel *_channel;

private:
	Audio::Timestamp timestampFor(int units);
	uint msToTicksCeil(uint32 ms);
	void afterSeek();
	bool shouldRewindOnPlay();
	void redrawChannel();
	bool setDitheringPalette(const byte *palette);
	void updateDitheringPalette();
	void freeLastFrame();
};

} // End of namespace Director

#endif
