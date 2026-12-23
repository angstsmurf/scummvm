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

#include "common/file.h"
#include "common/memstream.h"
#include "common/system.h"

#include "graphics/macgui/macwidget.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/xtras-cast/animgif.h"
#include "director/util.h"

// Differences from the original Xtra:
// - directToStage sprites are drawn with the rest of the score, not by themselves
// - the user input flag, which advances an image on a mouse click, is ignored
// - bad property values give a warning instead of a script error

namespace Director {

namespace AnimGif {

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new AnimGifCastMember(cast, castId, *xtra);
}

static void readPalette(Common::SeekableReadStream &s, uint count, Common::Array<uint32> &palette) {
	palette.clear();
	palette.resize(256);
	for (uint i = 0; i < count; i++) {
		byte rgb[3] = { 0, 0, 0 };
		s.read(rgb, 3);
		palette[i] = (rgb[0] << 16) | (rgb[1] << 8) | rgb[2];
	}
}

// Appends the data of a chain of sub-blocks to out
static void readSubBlocks(Common::SeekableReadStream &s, Common::Array<byte> &out) {
	for (;;) {
		byte len = s.readByte();
		if (!len || s.eos())
			return;
		uint start = out.size();
		out.resize(start + len);
		uint got = s.read(&out[start], len);
		if (got < len) {
			out.resize(start + got);
			return;
		}
	}
}

// Fills out with the decoded indices; returns how many there were
static uint decodeLZW(const Common::Array<byte> &in, uint minBits, Common::Array<byte> &out) {
	const uint clearCode = 1 << minBits, endCode = clearCode + 1;
	uint16 prefix[4096];
	byte suffix[4096], stack[4097];
	uint bits = minBits + 1, next = clearCode + 2;
	int prev = -1;
	byte first = 0;
	uint32 acc = 0;
	uint accBits = 0, pos = 0, written = 0;

	for (uint i = 0; i < clearCode; i++) {
		prefix[i] = 0;
		suffix[i] = i;
	}

	while (written < out.size()) {
		while (accBits < bits) {
			if (pos >= in.size())
				return written;
			acc |= (uint32)in[pos++] << accBits;
			accBits += 8;
		}
		uint code = acc & ((1 << bits) - 1);
		acc >>= bits;
		accBits -= bits;

		if (code == clearCode) {
			bits = minBits + 1;
			next = clearCode + 2;
			prev = -1;
			continue;
		}
		if (code == endCode)
			return written;
		if (code > next || (code == next && prev < 0) || (prev < 0 && code >= clearCode))
			return written;

		uint depth = 0;
		uint cur = code;
		if (code == next) {
			stack[depth++] = first;
			cur = prev;
		}
		while (cur >= clearCode) {
			stack[depth++] = suffix[cur];
			cur = prefix[cur];
		}
		first = suffix[cur];
		stack[depth++] = first;
		while (depth && written < out.size())
			out[written++] = stack[--depth];

		if (prev >= 0 && next < 4096) {
			prefix[next] = prev;
			suffix[next] = first;
			next++;
			if (next == (1U << bits) && bits < 12)
				bits++;
		}
		prev = code;
	}
	return written;
}

bool decode(const Common::Array<byte> &data, Image &image) {
	image = Image();
	Common::MemoryReadStream s(data.data(), data.size());
	if (data.size() < 13 || s.readUint32BE() != MKTAG('G', 'I', 'F', '8'))
		return false;
	s.skip(2);
	image.width = s.readUint16LE();
	image.height = s.readUint16LE();
	byte flags = s.readByte();
	image.background = s.readByte();
	s.readByte();	// aspect ratio
	Common::Array<uint32> globalPalette;
	readPalette(s, (flags & 0x80) ? 2 << (flags & 7) : 0, globalPalette);
	if (!image.width || !image.height)
		return false;

	// The fields of a graphic control extension, for the image after it
	Frame control;
	while (!s.eos()) {
		byte tag = s.readByte();
		if (s.eos() || tag == 0x3b)
			break;

		if (tag == 0x21) {
			byte label = s.readByte();
			Common::Array<byte> ext;
			readSubBlocks(s, ext);
			if (label == 0xf9 && ext.size() >= 4) {
				control.restore = ((ext[0] >> 2) & 7) > 1;
				control.transparent = ext[0] & 1;
				control.delay = (ext[1] | (ext[2] << 8)) * 10;
				control.transparentIndex = ext[3];
			}
			continue;
		}
		if (tag != 0x2c) {
			warning("AnimGif::decode(): unknown block 0x%02x", tag);
			break;
		}

		Frame frame = control;
		control = Frame();
		int x = s.readUint16LE(), y = s.readUint16LE();
		int w = s.readUint16LE(), h = s.readUint16LE();
		flags = s.readByte();
		if (flags & 0x80)
			readPalette(s, 2 << (flags & 7), frame.palette);
		else
			frame.palette = globalPalette;
		uint minBits = s.readByte();
		Common::Array<byte> packed;
		readSubBlocks(s, packed);
		if (minBits < 1 || minBits > 8 || x + w > 0x7fff || y + h > 0x7fff || (uint32)w * h > 0x4000000) {
			warning("AnimGif::decode(): bad image");
			break;
		}

		frame.rect = Common::Rect(x, y, x + w, y + h);
		Common::Array<byte> pixels(w * h);
		uint count = decodeLZW(packed, minBits, pixels);
		if (count < pixels.size()) {
			warning("AnimGif::decode(): image data ends early");
			memset(&pixels[count], frame.transparent ? frame.transparentIndex : image.background, pixels.size() - count);
		}
		if (flags & 0x40) {
			static const int starts[] = { 0, 4, 2, 1 }, steps[] = { 8, 8, 4, 2 };
			frame.pixels.resize(w * h);
			int row = 0;
			for (int pass = 0; w && pass < 4; pass++)
				for (int to = starts[pass]; to < h; to += steps[pass])
					memcpy(&frame.pixels[to * w], &pixels[row++ * w], w);
		} else {
			frame.pixels = pixels;
		}
		image.frames.push_back(frame);
	}
	return !image.frames.empty();
}

} // End of namespace AnimGif

static const char *const kPlaybackModes[] = { "normal", "fixed", "lockStep" };

AnimGifCastMember::AnimGifCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: CastMember(cast, castId) {
	_type = kCastXtra;

	const Common::Array<byte> &data = source.getXtraData();
	if (data.size() < 52) {
		warning("AnimGifCastMember: member %d: xtra data too short (%d bytes)", castId, data.size());
		return;
	}
	_linked = READ_BE_UINT32(&data[16]) != 0;
	_directToStage = READ_BE_UINT32(&data[20]) != 0;
	_playbackMode = CLIP<int>(READ_BE_INT32(&data[24]), kPlaybackNormal, kPlaybackLockStep);
	_fixedRate = CLIP<int>(READ_BE_INT32(&data[28]), 1, 1000);
	_regPoint = Common::Point(READ_BE_INT32(&data[32]), READ_BE_INT32(&data[36]));
	_centerRegPoint = READ_BE_UINT32(&data[40]) != 0;
	int width = READ_BE_INT32(&data[44]), height = READ_BE_INT32(&data[48]);
	if (width > 0 && height > 0 && width < 0x7fff && height < 0x7fff)
		_initialRect = Common::Rect(width, height);
}

AnimGifCastMember::AnimGifCastMember(Cast *cast, uint16 castId, AnimGifCastMember &source)
		: CastMember(cast, castId) {
	_type = kCastXtra;
	source.load();
	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	if (cast == source._cast)
		_children = source._children;
	_image = source._image;
	_linked = source._linked;
	_directToStage = source._directToStage;
	_playbackMode = source._playbackMode;
	_fixedRate = source._fixedRate;
	_centerRegPoint = source._centerRegPoint;
	_regPoint = source._regPoint;
	_loaded = true;
}

bool AnimGifCastMember::setImage(const Common::Array<byte> &data) {
	_players.clear();
	_colorsValid = false;
	if (!AnimGif::decode(data, _image)) {
		warning("AnimGifCastMember: member %d holds no GIF", _castId);
		_image = AnimGif::Image();
		return false;
	}
	_initialRect = Common::Rect(_image.width, _image.height);
	debugC(3, kDebugLoading, "AnimGifCastMember: member %d: %s", _castId, formatInfo().c_str());
	return true;
}

bool AnimGifCastMember::loadLinkedFile() {
	Common::String name = _cast->getLinkedPath(_castId);
	Common::Path path = name.empty() ? Common::Path() : findPath(name);
	Common::File f;
	if (path.empty() || !f.open(path)) {
		warning("AnimGifCastMember: member %d: file '%s' not found", _castId, name.c_str());
		return false;
	}
	Common::Array<byte> data(f.size());
	f.read(data.data(), data.size());
	return setImage(data);
}

void AnimGifCastMember::load() {
	if (_loaded)
		return;
	_loaded = true;

	if (_linked) {
		loadLinkedFile();
		return;
	}
	for (auto &it : _children) {
		if (it.tag != MKTAG('X', 'M', 'E', 'D'))
			continue;
		Common::SeekableReadStreamEndian *r = _cast->getResource(it.tag, it.index);
		if (!r)
			continue;
		Common::Array<byte> data(r->size());
		r->read(data.data(), data.size());
		delete r;
		setImage(data);
		return;
	}
	warning("AnimGifCastMember: member %d has no media", _castId);
}

// ---- Playing ----

AnimGifCastMember::Player &AnimGifCastMember::getPlayer(Channel *channel) {
	// The score is set each time, as an old one may have been freed
	Movie *movie = g_director->getCurrentMovie();
	Player &player = _players[channel];
	player.score = movie ? movie->getScore() : nullptr;
	return player;
}

void AnimGifCastMember::startTimer(Player &player) const {
	player.nextTime = g_system->getMillis() +
		(_playbackMode == kPlaybackFixed ? 1000 / _fixedRate : _image.frames[player.frame].delay);
	player.lastStep = player.score ? player.score->_frameSteps : 0;
}

bool AnimGifCastMember::isDue(const Player &player) const {
	if (player.paused || _image.frames.size() < 2)
		return false;
	if (!player.drawn)
		return true;
	if (_playbackMode == kPlaybackLockStep)
		return player.score && player.score->_frameSteps != player.lastStep;
	return (int32)(g_system->getMillis() - player.nextTime) >= 0;
}

// Whether a sprite of the member has to be drawn again
bool AnimGifCastMember::isModified() {
	if (CastMember::isModified())
		return true;
	if (_players.empty())
		return false;
	if (_colorsValid && g_director->_wm->_pixelformat.bytesPerPixel == 1 &&
			memcmp(_builtPalette, g_director->getPalette(), sizeof(_builtPalette)) != 0)
		return true;

	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie ? movie->getScore() : nullptr;
	if (!score)
		return false;

	bool modified = false;
	Common::Array<Channel *> gone;
	for (auto &it : _players) {
		if (it._value.score != score)
			continue;
		bool found = false;
		for (auto &channel : score->_channels) {
			if (channel != it._key || !channel->_sprite || channel->_sprite->_cast != this)
				continue;
			found = true;
			// The ink decides how the transparent pixels are drawn
			if (isDue(it._value) || it._value.ink != channel->_sprite->_ink ||
					it._value.backColor != channel->_sprite->getBackColor())
				modified = true;
			break;
		}
		if (!found)
			gone.push_back(it._key);
	}
	// A sprite that has left the member starts at the first frame next time
	for (auto &channel : gone)
		_players.erase(channel);
	return modified;
}

// Puts the player's frame on its canvas
void AnimGifCastMember::drawFrame(Player &player) const {
	const AnimGif::Frame &frame = _image.frames[player.frame];
	byte clear = frame.transparent ? frame.transparentIndex : _image.background;
	Common::Rect bounds(_image.width, _image.height);

	if (player.canvas.empty()) {
		player.canvas.resize(_image.width * _image.height);
		memset(player.canvas.data(), clear, player.canvas.size());
	}

	// The Xtra looks at the disposal of the new frame, not of the old one
	if (frame.restore) {
		const AnimGif::Frame &old = _image.frames[(player.frame + _image.frames.size() - 1) % _image.frames.size()];
		Common::Rect rect = old.rect.findIntersectingRect(bounds);
		for (int y = rect.top; y < rect.bottom; y++)
			memset(&player.canvas[y * _image.width] + rect.left, clear, rect.width());
	}

	Common::Rect rect = frame.rect.findIntersectingRect(bounds);
	for (int y = rect.top; y < rect.bottom; y++) {
		for (int x = rect.left; x < rect.right; x++) {
			byte pixel = frame.pixels[(y - frame.rect.top) * frame.rect.width() + x - frame.rect.left];
			if (!frame.transparent || pixel != frame.transparentIndex)
				player.canvas[y * _image.width + x] = pixel;
		}
	}
	player.drawn = true;
}

// ---- Drawing ----

uint32 AnimGifCastMember::mapColor(uint32 rgb) {
	if (_colors.contains(rgb))
		return _colors[rgb];
	Graphics::MacWindowManager *wm = g_director->_wm;
	byte r = rgb >> 16, g = rgb >> 8, b = rgb;
	uint32 color = wm->_pixelformat.bytesPerPixel == 1 ? wm->findBestColor(r, g, b) : wm->_pixelformat.RGBToColor(r, g, b);
	_colors[rgb] = color;
	return color;
}

// Matches the colours of the GIF, and finds a screen colour it does not use.
// The Xtra keys on the transparent colour itself, but here an opaque pixel
// may have been matched to the same screen colour.
void AnimGifCastMember::updateColors() {
	bool indexed = g_director->_wm->_pixelformat.bytesPerPixel == 1;
	if (_colorsValid && (!indexed || memcmp(_builtPalette, g_director->getPalette(), sizeof(_builtPalette)) == 0))
		return;

	_colors.clear();
	if (indexed)
		memcpy(_builtPalette, g_director->getPalette(), sizeof(_builtPalette));

	Common::HashMap<uint32, bool> used;
	for (auto &frame : _image.frames) {
		bool seen[256] = { false };
		for (auto &pixel : frame.pixels)
			seen[pixel] = true;
		for (int i = 0; i < 256; i++) {
			if (seen[i] && !(frame.transparent && i == frame.transparentIndex))
				used[mapColor(frame.palette[i])] = true;
		}
		used[mapColor(frame.palette[_image.background])] = true;
	}
	const AnimGif::Frame &first = _image.frames[0];
	_keyColor = mapColor(first.palette[first.transparent ? first.transparentIndex : _image.background]);
	for (uint i = 0; i < 256 && used.contains(_keyColor); i++)
		_keyColor = indexed ? 255 - i : g_director->_wm->_pixelformat.RGBToColor(255 - i, 0, 255);
	_colorsValid = true;
}

bool AnimGifCastMember::getOwnBackColor(uint32 &color, Channel *channel) {
	if (!_colorsValid)
		return false;
	color = _keyColor;
	return true;
}

Graphics::MacWidget *AnimGifCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	load();
	if (!bbox.width() || !bbox.height() || _image.frames.empty())
		return nullptr;

	Player temp;
	Player &player = channel ? getPlayer(channel) : temp;
	if (!player.drawn) {
		drawFrame(player);
		startTimer(player);
	} else if (isDue(player)) {
		player.frame = (player.frame + 1) % _image.frames.size();
		drawFrame(player);
		startTimer(player);
	}
	if (channel) {
		player.ink = channel->_sprite->_ink;
		player.backColor = channel->_sprite->getBackColor();
	}
	updateColors();

	// Background Transparent leaves out the GIF's transparent colour, or the
	// sprite's back colour for a frame that has none
	const AnimGif::Frame &frame = _image.frames[player.frame];
	bool keyed = player.ink == kInkTypeBackgndTrans;
	uint32 colors[256];
	for (int i = 0; i < 256; i++) {
		colors[i] = mapColor(frame.palette[i]);
		if (keyed && (frame.transparent ? i == frame.transparentIndex : colors[i] == player.backColor))
			colors[i] = _keyColor;
	}

	Graphics::MacWidget *widget = new Graphics::MacWidget(g_director->getCurrentWindow()->getMacWindow(),
		bbox.left, bbox.top, bbox.width(), bbox.height(), g_director->_wm, false);
	Graphics::ManagedSurface *surf = widget->getSurface();
	for (int y = 0; y < bbox.height(); y++) {
		const byte *src = &player.canvas[y * _image.height / bbox.height() * _image.width];
		for (int x = 0; x < bbox.width(); x++)
			surf->setPixel(x, y, colors[src[x * _image.width / bbox.width()]]);
	}
	return widget;
}

// ---- Lingo ----

Common::Point AnimGifCastMember::getRegPoint() {
	if (_centerRegPoint)
		return Common::Point(_initialRect.width() / 2, _initialRect.height() / 2);
	return _regPoint;
}

void AnimGifCastMember::setRegPoint(const Common::Point &point) {
	_regPoint = point;
	_centerRegPoint = false;
	setModified(true);
}

Common::Point AnimGifCastMember::getRegistrationOffset(int16 currentWidth, int16 currentHeight) {
	Common::Point offset = getRegPoint();
	if (!_initialRect.width() || !_initialRect.height())
		return offset;
	return Common::Point(offset.x * currentWidth / _initialRect.width(), offset.y * currentHeight / _initialRect.height());
}

bool AnimGifCastMember::hasProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("directToStage") || propName.equalsIgnoreCase("linked") ||
		propName.equalsIgnoreCase("playbackMode") || propName.equalsIgnoreCase("fixedRate") ||
		propName.equalsIgnoreCase("pathName") || CastMember::hasProp(propName);
}

Datum AnimGifCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("directToStage"))
		return Datum(_directToStage ? 1 : 0);
	if (propName.equalsIgnoreCase("linked"))
		return Datum(_linked ? 1 : 0);
	if (propName.equalsIgnoreCase("playbackMode")) {
		Datum d = Common::String(kPlaybackModes[_playbackMode]);
		d.type = SYMBOL;
		return d;
	}
	if (propName.equalsIgnoreCase("fixedRate"))
		return Datum(_fixedRate);
	if (propName.equalsIgnoreCase("pathName"))
		return CastMember::getField(kTheFileName);
	return CastMember::getProp(propName);
}

void AnimGifCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("directToStage")) {
		_directToStage = value.asInt() != 0;
	} else if (propName.equalsIgnoreCase("linked")) {
		_linked = value.asInt() != 0;
	} else if (propName.equalsIgnoreCase("playbackMode")) {
		for (int i = 0; value.type == SYMBOL && i < ARRAYSIZE(kPlaybackModes); i++) {
			if (value.asString().equalsIgnoreCase(kPlaybackModes[i])) {
				_playbackMode = i;
				return;
			}
		}
		warning("AnimGifCastMember: bad playbackMode %s", value.asString(true).c_str());
	} else if (propName.equalsIgnoreCase("fixedRate")) {
		int rate = value.asInt();
		if (rate < 1 || rate > 1000)
			warning("AnimGifCastMember: bad fixedRate %d", rate);
		else
			_fixedRate = rate;
	} else if (propName.equalsIgnoreCase("pathName")) {
		setField(kTheFileName, value);
	} else {
		CastMember::setProp(propName, value, force);
	}
}

Datum AnimGifCastMember::getField(int field) {
	switch (field) {
	case kTheCastType:
	case kTheType: {
		Datum d = Common::String("animGif");
		d.type = SYMBOL;
		return d;
	}
	case kTheDirectToStage:
		return getProp("directToStage");
	default:
		return CastMember::getField(field);
	}
}

void AnimGifCastMember::setField(int field, const Datum &value) {
	if (field == kTheDirectToStage) {
		setProp("directToStage", value);
		return;
	}
	CastMember::setField(field, value);
	if (field == kTheFileName) {
		_linked = true;
		_loaded = true;
		_needsReload = false;
		loadLinkedFile();
		setModified(true);
	}
}

bool AnimGifCastMember::callSpriteMethod(Channel *channel, const Common::String &name, const Common::Array<Datum> &args, Datum &result) {
	if (!channel)
		return false;
	if (name.equalsIgnoreCase("rewind")) {
		Player &player = getPlayer(channel);
		player.frame = 0;
		player.drawn = false;
		setModified(true);
	} else if (name.equalsIgnoreCase("pause")) {
		getPlayer(channel).paused = true;
	} else if (name.equalsIgnoreCase("resume")) {
		getPlayer(channel).paused = false;
	} else {
		return false;
	}
	return true;
}

Common::String AnimGifCastMember::formatInfo() {
	Common::Point reg = getRegPoint();
	return Common::String::format("size: %dx%d, regPoint: %d,%d, frames: %d, linked: %d, directToStage: %d, playbackMode: %s, fixedRate: %d",
		_initialRect.width(), _initialRect.height(), reg.x, reg.y, _image.frames.size(), _linked, _directToStage,
		kPlaybackModes[_playbackMode], _fixedRate);
}

} // End of namespace Director
