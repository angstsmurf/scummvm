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

#include "common/memstream.h"
#include "graphics/surface.h"
#include "graphics/macgui/macwidget.h"

#include "video/avi_decoder.h"
#include "video/qt_decoder.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"
#include "director/castmember/bitmap.h"
#include "director/castmember/filmloop.h"


namespace Director {

FilmLoopCastMember::FilmLoopCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version)
		: CastMember(cast, castId, stream) {
	_type = kCastFilmLoop;
	_looping = true;
	_enableSound = true;
	_crop = false;
	_center = false;
	_index = -1;
	_score = nullptr;
	_flags = 0;

	if (cast->_version >= kFileVer300) {
		_initialRect = Movie::readRect(stream);
		_flags = stream.readUint32BE();
		uint16 unk1 = stream.readUint16BE();
		_unk1 = unk1;
		_looping = _flags & 32 ? 0 : 1;
		_enableSound = _flags & 8 ? 1 : 0;
		_crop = _flags & 2 ? 0 : 1;
		_center = _flags & 1 ? 1 : 0;

		debugC(5, kDebugLoading, "FilmLoopCastMember::FilmLoopCastMember(): initialRect: %s, flags: %d, unk1: %d, looping: %d, enableSound: %d, crop: %d, center: %d", _initialRect.toString().c_str(), _flags, unk1, _looping, _enableSound, _crop, _center);
	}
}

FilmLoopCastMember::FilmLoopCastMember(Cast *cast, uint16 castId, FilmLoopCastMember &source)
		: CastMember(cast, castId) {
	_type = kCastFilmLoop;
	// force a load so we can copy the cast resource information
	source.load();
	_loaded = true;

	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	if (cast == source._cast)
		_children = source._children;

	_flags = source._flags;
	_enableSound = source._enableSound;
	_crop = source._crop;
	_center = source._center;
	_score = nullptr;
	if (source._score)
		_score = new Score(*source._score);
	_subchannels = source._subchannels;
	_looping = source._looping;
}

FilmLoopCastMember::~FilmLoopCastMember() {
	if (_score) {
		delete _score;
		_score = nullptr;
	}
}

bool FilmLoopCastMember::isModified() {
	if (_score && _score->_scoreCache.size())
		return true;

	if (_initialRect.width() && _initialRect.height())
		return true;

	return false;
}

Common::Array<Channel> *FilmLoopCastMember::getSubChannels(Common::Rect &bbox, uint frame) {

	_subchannels.clear();
	// _scoreCache is 0-indexed
	frame--;
	if (!_score || frame >= _score->_scoreCache.size()) {
		warning("FilmLoopCastMember::getSubChannels(): Film loop frame %d requested, only %d available", frame, _score ? _score->_scoreCache.size() : 0);
		return &_subchannels;
	}

	// get the list of sprite IDs for this frame
	Common::Array<int> spriteIds;
	for (uint i = 0; i < _score->_scoreCache[frame]->_sprites.size(); ++i) {
		if (_score->_scoreCache[frame]->_sprites[i] && !_score->_scoreCache[frame]->_sprites[i]->_castId.isNull())
			spriteIds.push_back(i);
	}

	debugC(5, kDebugImages, "FilmLoopCastMember::getSubChannels(): castId: %d, frame: %d, count: %d, initRect: %d,%d %dx%d, bbox: %d,%d %dx%d",
			_castId, frame, spriteIds.size(),
			_initialRect.left + _initialRect.width()/2,
			_initialRect.top + _initialRect.height()/2,
			_initialRect.width(), _initialRect.height(),
			bbox.left + bbox.width()/2,
			bbox.top + bbox.height()/2,
			bbox.width(), bbox.height());

	// A cropped film loop plays at its own size, clipped to the sprite
	// (Window::renderChannel clips it). Without "center" its top left sits at
	// the sprite's top left, with it the two are centred on each other.
	// Total Distortion's Intro Menu screens rely on this.
	bool needToScale = !_crop && (bbox.width() != _initialRect.width() || bbox.height() != _initialRect.height());
	float scaleX = 1.0f;
	float scaleY = 1.0f;
	Common::Point origin(bbox.left, bbox.top);
	if (_crop && _center) {
		origin.x += (bbox.width() - _initialRect.width()) / 2;
		origin.y += (bbox.height() - _initialRect.height()) / 2;
	}

	if (needToScale) {
		scaleX = (float)bbox.width() / _initialRect.width();
		scaleY = (float)bbox.height() / _initialRect.height();
	}

	// copy the sprites in order to the list
	for (auto &iter : spriteIds) {
		Sprite src = *_score->_scoreCache[frame]->_sprites[iter];
		if (src._castId.isNull())
			continue;

		if (src._cast == nullptr && _cast != nullptr)
			src.setCast(resolveSubChannelCastId(src._castId));
		debugCN(5, kDebugImages, "FilmLoopCastMember::getSubChannels(): sprite: %d - cast: %s, orig: %d,%d %dx%d",
				iter, src._castId.asString().c_str(),
				src._startPoint.x, src._startPoint.y, src._width, src._height);

		// translate sprite relative to the global bounding box
		Common::Point widgetDelta(src._startPoint.x - _initialRect.left, src._startPoint.y - _initialRect.top);
		if (needToScale) {
			src._startPoint.x = widgetDelta.x * scaleX + bbox.left;
			src._startPoint.y = widgetDelta.y * scaleY + bbox.top;
			int width = src.getDrawnWidth() * scaleX;
			int height = src.getDrawnHeight() * scaleY;
			src._width = width;
			src._height = height;
			src._stretch = true;

			debugC(5, kDebugImages, ", scaled: %d,%d %dx%d", src._startPoint.x, src._startPoint.y, src._width, src._height);
		} else {
			src._startPoint.x = widgetDelta.x + origin.x;
			src._startPoint.y = widgetDelta.y + origin.y;

			debugC(5, kDebugImages, ", no scaling");
		}

		// Film loop frames are constructed as a series of Channels, much like how a normal frame
		// is rendered by the Score. We don't include a pointer to the current Score here,
		// that's only for querying the constraint channel which is not used.
		Channel chan(nullptr, &src);

		// A film loop inside a film loop plays along, counting its frames
		// from the first frame of its span (the fish in Total Distortion's
		// aquarium, CCTWRRAD.DXR member 38).
		if (src._cast && src._cast->_type == kCastFilmLoop) {
			FilmLoopCastMember *inner = (FilmLoopCastMember *)src._cast;
			inner->load();
			uint count = inner->_score ? inner->_score->_scoreCache.size() : 0;
			if (count) {
				uint start = frame;
				while (start > 0) {
					Frame *prev = _score->_scoreCache[start - 1];
					if (iter >= (int)prev->_sprites.size() || !prev->_sprites[iter] || prev->_sprites[iter]->_castId != src._castId)
						break;
					start--;
				}
				uint step = frame - start;
				chan._filmLoopFrame = inner->_looping ? (step % count) + 1 : MIN(step + 1, count);
			}
		}

		_subchannels.push_back(chan);
	}

	// Initialise the widgets on all of the subchannels.
	// This has to be done once the list has been constructed, otherwise
	// the list grow operation will erase the widgets as they aren't
	// part of the Channel assignment constructor.
	for (auto &iter : _subchannels) {
		iter.replaceWidget();
	}

	return &_subchannels;
}

CastMemberID FilmLoopCastMember::getSubChannelSound1(uint frame) {
	// The loop has not started yet
	if (!frame)
		return CastMemberID();
	// _scoreCache is 0-indexed
	frame--;
	if (!_score || frame >= _score->_scoreCache.size()) {
		warning("FilmLoopCastMember::getSubChannelSound1(): Film loop frame %d requested, only %d available", frame, _score ? _score->_scoreCache.size() : 0);
		return CastMemberID();
	}

	return resolveSubChannelCastId(_score->_scoreCache[frame]->_mainChannels.sound1);
}

CastMemberID FilmLoopCastMember::getSubChannelSound2(uint frame) {
	// The loop has not started yet
	if (!frame)
		return CastMemberID();
	// _scoreCache is 0-indexed
	frame--;
	if (!_score || frame >= _score->_scoreCache.size()) {
		warning("FilmLoopCastMember::getSubChannelSound2(): Film loop frame %d requested, only %d available", frame, _score ? _score->_scoreCache.size() : 0);
		return CastMemberID();
	}

	return resolveSubChannelCastId(_score->_scoreCache[frame]->_mainChannels.sound2);
}

static Common::String castPathStem(const Common::String &path) {
	// Last component of a Mac (:) or Windows (\) path, without extension
	Common::String name = path;
	for (int i = (int)name.size() - 1; i >= 0; i--) {
		if (name[i] == ':' || name[i] == '\\' || name[i] == '/') {
			name = name.substr(i + 1);
			break;
		}
	}
	for (int i = (int)name.size() - 1; i >= 0; i--) {
		if (name[i] == '.') {
			name = name.substr(0, i);
			break;
		}
	}
	return name;
}

CastMemberID FilmLoopCastMember::resolveSubChannelCastId(const CastMemberID &id) {
	// The castLib of a sprite in a film loop is not a castLib number. Director
	// remaps it when the loop is made (D7 DIRAPI FUN_680691ff) and when it is
	// copied out (FUN_68069116): -1 is the castLib holding the loop, n >= 0 is
	// entry n of the 'ccl ' list of that cast. Meister Zufall's D6 loops store
	// -1; Rhem 4's D11.5 loops store 0, the external picture cast.
	if (id.member == 0 || !_cast || _cast->_version < kFileVer600)
		return id;

	int16 castLib = (int16)id.castLib;
	if (castLib == -1)
		return CastMemberID(id.member, _cast->_castLibID);

	if (castLib < 0 || castLib >= (int)_cast->_filmLoopCastLibs.size())
		return id;

	const Cast::FilmLoopCastLibRef &ref = _cast->_filmLoopCastLibs[castLib];
	Movie *movie = _cast->getMovie();
	if (ref.castLib > 0)
		return CastMemberID(id.member, ref.castLib);

	if (movie && !ref.path.empty()) {
		Common::String stem = castPathStem(ref.path);
		for (auto &it : *movie->getCasts()) {
			if (it._value->_isExternal && castPathStem(it._value->_castPath).equalsIgnoreCase(stem))
				return CastMemberID(id.member, it._key);
		}
	}
	warning("FilmLoopCastMember::resolveSubChannelCastId(): castLib %d of %s not found (castLib %d, path '%s')",
			castLib, id.asString().c_str(), ref.castLib, ref.path.c_str());
	return id;
}

Common::String FilmLoopCastMember::formatInfo() {
	return Common::String::format(
		"initialRect: %dx%d@%d,%d, boundingRect: %dx%d@%d,%d, frameCount: %d, subchannelCount: %d, enableSound: %d, looping: %d, crop: %d, center: %d",
		_initialRect.width(), _initialRect.height(),
		_initialRect.left, _initialRect.top,
		_boundingRect.width(), _boundingRect.height(),
		_boundingRect.left, _boundingRect.top,
		_score ? _score->_scoreCache.size() : -1, _score ? _subchannels.size() : -1, _enableSound, _looping,
		_crop, _center
	);
}

void FilmLoopCastMember::load() {
	if (_loaded)
		return;

	Common::SeekableReadStreamEndian *loop = nullptr;
	uint32 filmLoopId = 0;
		uint32 tag = 0;

	if (_cast->_version < kFileVer400) {
		// Director 3 and below should have a SCVW resource
		filmLoopId = _castId + _cast->_castIDoffset;
		tag = MKTAG('S', 'C', 'V', 'W');
		loop = _cast->getResource(tag, filmLoopId);
	} else {
		// D4 and later (checked up to D11.5, Rhem 4): the score is an SCVW child
		for (auto &it : _children) {
			if (it.tag == MKTAG('S', 'C', 'V', 'W')) {
				filmLoopId = it.index;
				tag = it.tag;
				loop = _cast->getResource(tag, filmLoopId);
				break;
			} else {
				debugC(5, kDebugLoading, "FilmLoopCastMember::load(): Ignoring child with tag '%s' id: %d", tag2str(it.tag), it.index);
			}
		}
	}

	if (_score) {
		delete _score;
		_score = nullptr;
	}

	if (loop) {
		debugC(2, kDebugLoading, "****** FilmLoopCastMember::load(): Loading '%s' id: %d, %d bytes", tag2str(tag), filmLoopId, (int)loop->size());
		_score = new Score(g_director->getCurrentMovie(), false);
		_score->loadFrames(*loop, _cast->_version, true);
		delete loop;
	} else {
		warning("FilmLoopCastMember::load(): Film loop not found");
	}

	_loaded = true;
}

void FilmLoopCastMember::unload() {
	// No unload necessary.
}

Common::Point FilmLoopCastMember::getRegistrationOffset() {
	return Common::Point(_initialRect.width() / 2, _initialRect.height() / 2);
}

Common::Point FilmLoopCastMember::getRegistrationOffset(int16 currentWidth, int16 currentHeight) {
	return Common::Point(currentWidth / 2, currentHeight / 2);
}

bool FilmLoopCastMember::canWriteCastData() {
	return _cast->_version >= kFileVer400 && _cast->_version < kFileVer700;
}

uint32 FilmLoopCastMember::savedFlags() const {
	uint32 flags = _flags & ~(uint32)(32 | 8 | 2 | 1);
	flags |= (_looping) ? 0 : 32;
	flags |= (_enableSound) ? 8 : 0;
	flags |= (_crop) ? 0 : 2;
	flags |= (_center) ? 1 : 0;
	return flags;
}

uint32 FilmLoopCastMember::getCastDataSize() {
	// We're only reading the _initialRect and _vflags from the Cast Data
	// _initialRect : 8 bytes + flags : 4 bytes + 2 bytes unk1 + 2 bytes (castType and _flags1 (see Cast::loadCastData() for Director 4 only)
	if (_cast->_version >= kFileVer400 && _cast->_version < kFileVer500) {
		// It has been observed that the FilmCastMember has _flags as 0x00
		return 8 + 4 + 2 + 2;
	} else if (_cast->_version >= kFileVer500 && _cast->_version < kFileVer1200) {
		// The same in D7 to D10, where only a linked movie is written
		// (see MovieCastMember::canWriteCastData())
		return 8 + 4 + 2;
	}

	warning("FilmLoopCastMember::getCastDataSize(): unhandled or invalid cast version: %d", _cast->_version);
	return 0;
}

void FilmLoopCastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	Movie::writeRect(writeStream, _initialRect);

	// Big endian like the rest of the member data, as it is read. The bits
	// with no known meaning (4 is set in every movie member that real 8.5
	// writes) and the last word stay as they were read.
	writeStream->writeUint32BE(savedFlags());
	writeStream->writeUint16BE(_unk1);
}

void FilmLoopCastMember::writeSCVWResource(Common::SeekableWriteStream *writeStream, uint32 offset) {
	// Load it before writing
	if (!_loaded) {
		load();
	}
	if (!_score) {
		warning("FilmLoopCastMember::writeSCVWResource: Film loop has no score, skipping");
		return;
	}

	uint32 channelSize = 0;
	if (_cast->_version >= kFileVer400 && _cast->_version < kFileVer500) {
		channelSize = kSprChannelSizeD4;
	} else if (_cast->_version >= kFileVer500 && _cast->_version < kFileVer600) {
		channelSize = kSprChannelSizeD5;
	} else {
		warning("FilmLoopCastMember::writeSCVWResource: Writing Director Version 6+ not supported yet");
		return;
	}

	// Go to the desired offset put in the memory map
	writeStream->seek(offset);

	uint32 filmloopSize = getSCVWResourceSize();
	debugC(5, kDebugSaving, "FilmLoopCastmember::writeSCVWResource: Saving FilmLoop 'SCVW' data of size: %d", filmloopSize);

	writeStream->writeUint32LE(MKTAG('S', 'C', 'V', 'W'));
	writeStream->writeUint32LE(filmloopSize);	// Size of the resource

	writeStream->writeUint32BE(filmloopSize);

	uint32 frameOffset = 20;							// Should be greater than 20
	writeStream->writeUint32BE(frameOffset);			// framesOffset
	writeStream->seek(6, SEEK_CUR);						// Ignored data
	writeStream->writeUint16BE(channelSize);
	writeStream->seek(frameOffset - 16, SEEK_CUR);				// Ignored data

	// The structure of the filmloop 'SCVW' data is as follows
	// The 'SCVW' tag -> the size of the resource ->
	// frameoffset (This offset is where the frame date actually starts) ->
	// Some headers which we ignore except the Sprite Channel Size (which we also ignore during loading) ->

	// until there are no more frames
		// size of the frame ->
		// until there are no more channels in the frame
			// width of message (One chunk of data) (This is the size of data for the sprite that needs to be read) ->
			// order of message (this order tells us the channel we're reading) ->
			// 1-20 bytes of Sprite data

	for (Frame *frame : _score->_scoreCache) {
		writeStream->writeUint16BE(frame->_sprites.size() * (channelSize + 4) + 2);					// Frame Size

		for (uint channel = 0; channel < frame->_sprites.size(); ++channel) {
			// TODO: For now writing the order considering that each sprite will have 20 bytes of data
			// In the future, for optimization, we can actually calculate the data of each sprite
			// And write the order accordingly
			// But for this we'll need a way to find how many data values (out of 20) of a sprite are valid, i.e. determine message width
			// this means while loading, the channelOffset will always be 0, order will always be multiple of 20
			// And message width will always be 20
			// Channel indexes start with 0
			writeStream->writeUint16BE(channelSize);						// message width
			writeStream->writeUint16BE(channel * channelSize);

			Sprite *sprite = frame->_sprites[channel];

			if (_cast->_version >= kFileVer400 && _cast->_version < kFileVer500) {
				writeSpriteDataD4(writeStream, *sprite);
			} else if (_cast->_version >= kFileVer500 && _cast->_version < kFileVer600) {
				writeSpriteDataD5(writeStream, *sprite);
			}
		}

	}

	// FIXME: can't dereference SeekableWriteStream
	/*if (debugChannelSet(7, kDebugSaving)) {
		// Adding +8 because the stream doesn't include the header and the entry for the size itself
		byte *dumpData = (byte *)calloc(filmloopSize + 8, sizeof(byte));

		Common::SeekableMemoryWriteStream *dumpStream = new Common::SeekableMemoryWriteStream(dumpData, filmloopSize + 8);

		uint32 currentPos = writeStream->pos();
		writeStream->seek(offset);
		dumpStream->write(writeStream, filmloopSize + 8);
		writeStream->seek(currentPos);

		dumpFile("FilmLoopData", 0, MKTAG('V', 'W', 'C', 'F'), dumpData, filmloopSize);
		free(dumpData);
		delete dumpStream;
	}*/
}

uint32 FilmLoopCastMember::getSCVWResourceSize() {
	uint32 channelSize = 0;
	if (_cast->_version >= kFileVer400 && _cast->_version < kFileVer500) {
		channelSize = kSprChannelSizeD4;
	} else if (_cast->_version >= kFileVer500) {
		channelSize = kSprChannelSizeD5;
	} else {
		warning("FilmLoopCastMember::getSCVWResourceSize: Director version unsupported");
	}

	uint32 framesSize = 0;
	if (!_score)
		return 0;
	for (Frame *frame : _score->_scoreCache) {
		// Frame size
		framesSize += 2;

		// message width: 2 bytes
		// order: 2 bytes
		// Sprite data: 20 bytes
		framesSize += (2 + 2 + channelSize) * frame->_sprites.size();
	}

	// Size: 4 bytes
	// frameoffset: 4 bytes
	// Header (Ignored data): 16 bytes
	return 4 + 4 + 16 + framesSize;
}

} // End of namespace Director
