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

#include "common/scummsys.h"

#ifdef USE_RUFFLE

#include "audio/audiostream.h"
#include "audio/mixer.h"
#include "common/file.h"
#include "common/util.h"
#include "common/hashmap.h"
#include "common/system.h"

#include "graphics/macgui/macwidget.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/util.h"
#include "director/window.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/xtras-cast/flash.h"
#include "director/lingo/xtras-cast/ruffle.h"

namespace Director {

// Ruffle mixes on the audio thread; its mixer is shared safely with the
// player, which runs on the main thread
class FlashAudioStream : public Audio::AudioStream {
public:
	FlashAudioStream(RufflePlayer *player, int rate) : _player(player), _rate(rate) {}

	int readBuffer(int16 *buffer, const int numSamples) override {
		ruffle_player_mix_audio(_player, buffer, numSamples / 2);
		return numSamples;
	}
	bool isStereo() const override { return true; }
	int getRate() const override { return _rate; }
	bool endOfData() const override { return false; }

private:
	RufflePlayer *_player;
	int _rate;
};

struct FlashInstance {
	Channel *channel = nullptr;
	Score *score = nullptr;
	RufflePlayer *player = nullptr;
	Audio::SoundHandle sound;
	uint32 lastTick = 0;
	int w = 0, h = 0;
	// The alpha of the last picture, when the ink leaves out the background
	bool transparent = false;
	Graphics::ManagedSurface alpha;
	bool seen = true;
	// Sprite settings that are stored but change nothing (static, quality)
	Common::HashMap<Common::String, Datum, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> settings;
	// Variables set before the movie had a root timeline, set at the next ticks
	Common::Array<Common::Pair<Common::String, Common::String> > pendingVars;
};

// Flash Asset sprite properties that are kept on the sprite without
// changing how ScummVM plays it
static const char *const kStoredSpriteProps[] = {
	"static", "directToStage", "playBackMode", "quality", "scaleMode", "viewScale", "viewH", "viewV",
	"viewPoint", "originMode", "originH", "originV", "originPoint", "eventPassMode",
	"clickMode", "actionsEnabled", "buttonsEnabled", "soundMixMedia", "sound",
	"obeyScoreRotation", "imageEnabled", "centerRegPoint", "fixedRate", "broadcastProps",
	"pausedAtStart", "bufferSize", "streamMode", "defaultRectMode", nullptr
};

static Datum defaultSpriteProp(const Common::String &name) {
	if (name.equalsIgnoreCase("playBackMode") || name.equalsIgnoreCase("eventPassMode")
			|| name.equalsIgnoreCase("clickMode") || name.equalsIgnoreCase("quality")
			|| name.equalsIgnoreCase("scaleMode") || name.equalsIgnoreCase("originMode")
			|| name.equalsIgnoreCase("defaultRectMode") || name.equalsIgnoreCase("streamMode")) {
		Datum d;
		d.type = SYMBOL;
		if (name.equalsIgnoreCase("playBackMode"))
			d.u.s = new Common::String("normal");
		else if (name.equalsIgnoreCase("eventPassMode"))
			d.u.s = new Common::String("passAlways");
		else if (name.equalsIgnoreCase("clickMode"))
			d.u.s = new Common::String("boundingBox");
		else if (name.equalsIgnoreCase("quality"))
			d.u.s = new Common::String("high");
		else if (name.equalsIgnoreCase("scaleMode"))
			d.u.s = new Common::String("showAll");
		else if (name.equalsIgnoreCase("originMode"))
			d.u.s = new Common::String("center");
		else if (name.equalsIgnoreCase("defaultRectMode"))
			d.u.s = new Common::String("flash");
		else
			d.u.s = new Common::String("frame");
		return d;
	}
	if (name.equalsIgnoreCase("viewScale"))
		return Datum(100);
	if (name.equalsIgnoreCase("actionsEnabled") || name.equalsIgnoreCase("buttonsEnabled")
			|| name.equalsIgnoreCase("soundMixMedia") || name.equalsIgnoreCase("sound")
			|| name.equalsIgnoreCase("imageEnabled") || name.equalsIgnoreCase("centerRegPoint")
			|| name.equalsIgnoreCase("obeyScoreRotation"))
		return Datum(1);
	return Datum(0);
}

static bool isStoredSpriteProp(const Common::String &name) {
	for (const char *const *p = kStoredSpriteProps; *p; p++)
		if (name.equalsIgnoreCase(*p))
			return true;
	return false;
}

// The Flash members that exist; freed along with the last of them
static Common::Array<FlashCastMember *> *s_flashMembers = nullptr;

static Common::Array<FlashCastMember *> &flashMembers() {
	if (!s_flashMembers)
		s_flashMembers = new Common::Array<FlashCastMember *>();
	return *s_flashMembers;
}

static const char kMovieUrlBase[] = "file:///scummvm/";

static Common::String percentDecode(const Common::String &in) {
	Common::String out;
	for (uint i = 0; i < in.size(); i++) {
		if (in[i] == '%' && i + 2 < in.size() && Common::isXDigit(in[i + 1]) && Common::isXDigit(in[i + 2])) {
			out += (char)strtol(in.substr(i + 1, 2).c_str(), nullptr, 16);
			i += 2;
		} else {
			out += in[i];
		}
	}
	return out;
}

// Answers the movies' file requests (loadVariables, XML.load, loadMovie)
// from the game's folder.
static void fetchFile(void *, const char *url, void *ctx) {
	Common::String name(url);
	if (name.hasPrefix(kMovieUrlBase))
		name = name.substr(sizeof(kMovieUrlBase) - 1);
	else if (name.hasPrefix("file:///"))
		name = name.substr(8);
	else if (name.contains("://")) {
		warning("Flash: not fetching %s", url);
		return;
	}
	size_t query = name.findFirstOf('?');
	if (query != Common::String::npos)
		name = name.substr(0, query);
	name = percentDecode(name);

	Common::Path path = findPath(name);
	Common::File f;
	if (path.empty() || !f.open(path)) {
		warning("Flash: file %s not found", name.c_str());
		return;
	}
	Common::Array<byte> data(f.size());
	if (f.size())
		f.read(data.data(), f.size());
	debugC(2, kDebugImages, "Flash: loaded %s (%d bytes)", name.c_str(), (int)f.size());
	ruffle_fetch_supply(ctx, data.data(), data.size());
}

static FlashCastMember *asFlash(CastMember *member) {
	if (!member || member->_type != kCastXtra)
		return nullptr;
	for (auto &m : flashMembers())
		if (m == member)
			return m;
	return nullptr;
}

namespace Flash {

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new FlashCastMember(cast, castId, *xtra);
}

CastMember *createEmptyCastMember(Cast *cast, uint16 castId) {
	return new FlashCastMember(cast, castId);
}

CastMember *replaceForFile(Cast *cast, uint16 castId, CastMember *member, const Common::String &fileName) {
	if (!cast || asFlash(member))
		return nullptr;
	Common::Path path = findPath(fileName);
	Common::File f;
	if (path.empty() || !f.open(path) || f.size() < 4)
		return nullptr;
	uint32 sig = f.readUint32BE() >> 8;
	if (sig != MKTAG(0, 'F', 'W', 'S') && sig != MKTAG(0, 'C', 'W', 'S') && sig != MKTAG(0, 'Z', 'W', 'S'))
		return nullptr;

	debugC(2, kDebugLoading, "Flash::replaceForFile(): member %d becomes a Flash member for %s", castId, fileName.c_str());
	CastMember *flash = new FlashCastMember(cast, castId);
	// Replacing the member drops its cast info: keep the name and fileName
	CastMemberInfo *info = cast->getCastMemberInfo(castId);
	CastMemberInfo saved;
	if (info)
		saved = *info;
	cast->createCastMember(castId, flash);
	if (info)
		*cast->getCastMemberInfo(castId) = saved;
	return flash;
}

void updateScore(Score *score, bool &redraw, bool canRunLingo) {
	redraw = false;
	if (!s_flashMembers || s_flashMembers->empty())
		return;

	for (auto &m : flashMembers())
		m->beginPass();

	Common::Array<uint> flashChannels;
	for (uint i = 0; i < score->_channels.size(); i++) {
		Channel *channel = score->_channels[i];
		FlashCastMember *flash = channel->_sprite ? asFlash(channel->_sprite->_cast) : nullptr;
		if (!flash)
			continue;
		flashChannels.push_back(i);
		if (flash->tick(score, channel))
			redraw = true;
	}

	for (uint i = 0; i < flashMembers().size(); i++)
		flashMembers()[i]->endPass(score);

	if (!canRunLingo)
		return;

	for (auto &i : flashChannels) {
		if (i >= score->_channels.size())
			break;
		Channel *channel = score->_channels[i];
		FlashCastMember *flash = channel->_sprite ? asFlash(channel->_sprite->_cast) : nullptr;
		if (flash)
			flash->dispatchUrls(score, channel, i);
	}
}

void processKeyEvent(Score *score, const Common::Event &event) {
	if (!s_flashMembers || s_flashMembers->empty())
		return;
	if (event.type != Common::EVENT_KEYDOWN && event.type != Common::EVENT_KEYUP)
		return;
	for (auto &channel : score->_channels) {
		FlashCastMember *flash = channel->_sprite ? asFlash(channel->_sprite->_cast) : nullptr;
		if (flash)
			flash->keyEvent(channel, event);
	}
}

void processMouseEvent(Score *score, const Common::Event &event) {
	static Channel *hovered = nullptr, *pressed = nullptr;

	if (!s_flashMembers || s_flashMembers->empty())
		return;
	if (event.type != Common::EVENT_MOUSEMOVE && event.type != Common::EVENT_LBUTTONDOWN &&
			event.type != Common::EVENT_LBUTTONUP)
		return;

	auto validChannel = [score](Channel *c) -> FlashCastMember * {
		for (auto &channel : score->_channels)
			if (channel == c)
				return c->_sprite ? asFlash(c->_sprite->_cast) : nullptr;
		return nullptr;
	};

	// The mouse goes through sprites without a handler for it, clicks and moves
	// apart, as it does for scripts (Dirapi 8.5 0x68068e6d): the tabs of the
	// Westwood press kit lie under a bitmap as large as the stage
	uint16 spriteId = event.type == Common::EVENT_MOUSEMOVE ?
		score->getRolloverSpriteIDFromPos(event.mouse, true) :
		score->getMouseSpriteIDFromPos(event.mouse, true);
	Channel *channel = spriteId ? score->_channels[spriteId] : nullptr;
	FlashCastMember *flash = channel && channel->_sprite ? asFlash(channel->_sprite->_cast) : nullptr;
	if (!flash)
		channel = nullptr;

	if (hovered && hovered != channel && hovered != pressed) {
		if (FlashCastMember *old = validChannel(hovered)) {
			Common::Event leave;
			leave.type = Common::EVENT_MOUSEMOVE;
			leave.mouse = Common::Point(-1, -1);
			old->mouseEvent(hovered, leave);
		}
	}
	hovered = channel;

	// A press keeps the mouse until it is released
	if (pressed && pressed != channel) {
		if (FlashCastMember *old = validChannel(pressed))
			old->mouseEvent(pressed, event);
		else
			pressed = nullptr;
	}

	if (flash)
		flash->mouseEvent(channel, event);

	if (event.type == Common::EVENT_LBUTTONDOWN)
		pressed = channel;
	else if (event.type == Common::EVENT_LBUTTONUP)
		pressed = nullptr;
}

} // End of namespace Flash

FlashCastMember::FlashCastMember(Cast *cast, uint16 castId)
		: CastMember(cast, castId) {
	_type = kCastXtra;
	_loaded = true;
	flashMembers().push_back(this);
}

FlashCastMember::FlashCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: CastMember(cast, castId) {
	_type = kCastXtra;

	const Common::Array<byte> &data = source.getXtraData();
	if (data.size() >= 0x3c && READ_BE_UINT32(&data[0]) == MKTAG('F', 'L', 'S', 'H')) {
		_regPoint = Common::Point(READ_BE_INT32(&data[0x28]), READ_BE_INT32(&data[0x24]));
		Common::Rect rect(READ_BE_INT32(&data[0x30]), READ_BE_INT32(&data[0x2c]),
			READ_BE_INT32(&data[0x38]), READ_BE_INT32(&data[0x34]));
		if (rect.isValidRect() && rect.width() < 0x4000 && rect.height() < 0x4000) {
			_initialRect = rect;
			// centerRegPoint is TRUE by default and keeps the reg point in
			// the middle of the member; the stored one can be stale when the
			// media was replaced (Thievius Raccoonus' 563x422 minigames still
			// store 160,120 and would hang off the stage)
			_regPoint = Common::Point(rect.width() / 2, rect.height() / 2);
		}
	}
	// The playback options. Paula y el Imperio Romano waits for its logo, which
	// has loop off, to stop playing.
	if (data.size() >= 0x54 && READ_BE_UINT32(&data[0]) == MKTAG('F', 'L', 'S', 'H')) {
		_settings["imageEnabled"] = Datum(READ_BE_UINT32(&data[0x44]) ? 1 : 0);
		_settings["sound"] = Datum(READ_BE_UINT32(&data[0x48]) ? 1 : 0);
		_settings["pausedAtStart"] = Datum(READ_BE_UINT32(&data[0x4c]) ? 1 : 0);
		_settings["loop"] = Datum(READ_BE_UINT32(&data[0x50]) ? 1 : 0);
	}
	flashMembers().push_back(this);
}

FlashCastMember::FlashCastMember(Cast *cast, uint16 castId, FlashCastMember &source)
		: CastMember(cast, castId) {
	_type = kCastXtra;
	_initialRect = source._initialRect;
	_regPoint = source._regPoint;
	_swf = source._swf;
	_swfWidth = source._swfWidth;
	_swfHeight = source._swfHeight;
	_frameCount = source._frameCount;
	_frameRate = source._frameRate;
	_settings = source._settings;
	_loaded = source._loaded;
	if (cast == source._cast)
		_children = source._children;
	flashMembers().push_back(this);
}

FlashCastMember::~FlashCastMember() {
	for (auto &inst : _instances)
		freeInstance(inst);
	_instances.clear();
	Common::Array<FlashCastMember *> &members = flashMembers();
	for (uint i = 0; i < members.size(); i++) {
		if (members[i] == this) {
			members.remove_at(i);
			break;
		}
	}
	if (members.empty()) {
		delete s_flashMembers;
		s_flashMembers = nullptr;
	}
}

void FlashCastMember::load() {
	if (_loaded)
		return;
	_loaded = true;

	for (auto &it : _children) {
		if (it.tag != MKTAG('X', 'M', 'E', 'D'))
			continue;
		if (!_cast->getArchive()->hasResource(it.tag, it.index)) {
			warning("FlashCastMember::load(): XMED %d not found", it.index);
			break;
		}
		Common::SeekableReadStreamEndian *r = _cast->getArchive()->getResource(it.tag, it.index);
		Common::Array<byte> data(r->size());
		r->read(data.data(), r->size());
		delete r;

		if (data.size() < 12 + 8) {
			warning("FlashCastMember::load(): XMED %d too short", it.index);
			break;
		}
		uint32 len = MIN<uint32>(READ_BE_UINT32(&data[8]), data.size() - 12);
		uint32 sig = READ_BE_UINT32(&data[12]) >> 8;
		if (sig != MKTAG(0, 'F', 'W', 'S') && sig != MKTAG(0, 'C', 'W', 'S') && sig != MKTAG(0, 'Z', 'W', 'S')) {
			warning("FlashCastMember::load(): XMED %d holds no SWF", it.index);
			break;
		}
		_swf = Common::Array<byte>(&data[12], len);
		debugC(3, kDebugLoading, "FlashCastMember::load(): member %d: SWF %d bytes, version %d", _castId, len, data[15]);
		break;
	}

	if (_swf.empty())
		loadLinkedSwf();
	readMovieInfo();
}

// A linked member reads its SWF from the file its fileName names
bool FlashCastMember::loadLinkedSwf() {
	Common::String name = _cast->getLinkedPath(_castId);
	if (name.empty())
		return false;
	Common::Path path = findPath(name);
	Common::File f;
	if (path.empty() || !f.open(path)) {
		warning("FlashCastMember: member %d: SWF %s not found", _castId, name.c_str());
		return false;
	}
	Common::Array<byte> data(f.size());
	if (f.size())
		f.read(data.data(), f.size());
	uint32 sig = data.size() >= 4 ? READ_BE_UINT32(data.data()) >> 8 : 0;
	if (sig != MKTAG(0, 'F', 'W', 'S') && sig != MKTAG(0, 'C', 'W', 'S') && sig != MKTAG(0, 'Z', 'W', 'S')) {
		warning("FlashCastMember: member %d: %s is no SWF", _castId, name.c_str());
		return false;
	}
	_swf = data;
	debugC(3, kDebugLoading, "FlashCastMember: member %d: linked SWF %s, %d bytes", _castId, name.c_str(), (int)data.size());
	return true;
}

void FlashCastMember::readMovieInfo() {
	if (_swf.empty())
		return;

	// Read the movie's size, rate and length from a throwaway player
	ruffle_set_fetch_callback(fetchFile, nullptr);
	RufflePlayer *p = ruffle_player_new(_swf.data(), _swf.size(), "file:///scummvm/member.swf", 1, 1, 44100);
	if (p) {
		ruffle_player_movie_info(p, &_swfWidth, &_swfHeight, &_frameRate);
		_frameCount = MAX<uint32>(1, ruffle_player_total_frames(p));
		ruffle_player_free(p);
	}
	if (_initialRect.isEmpty() && _swfWidth && _swfHeight)
		_initialRect = Common::Rect(_swfWidth, _swfHeight);
}

FlashInstance *FlashCastMember::getInstance(Channel *channel, bool create) {
	for (auto &inst : _instances)
		if (inst->channel == channel)
			return inst;
	if (!create)
		return nullptr;

	load();
	if (_swf.empty())
		return nullptr;

	Common::Rect bbox = channel->getBbox();
	int w = bbox.width() > 0 ? bbox.width() : _initialRect.width();
	int h = bbox.height() > 0 ? bbox.height() : _initialRect.height();
	if (w <= 0 || h <= 0)
		return nullptr;

	uint rate = g_system->getMixer()->getOutputRate();
	Common::String url = Common::String::format("file:///scummvm/member%d.swf", _castId);
	ruffle_set_fetch_callback(fetchFile, nullptr);
	RufflePlayer *player = ruffle_player_new(_swf.data(), _swf.size(), url.c_str(), w, h, rate);
	if (!player) {
		warning("FlashCastMember: member %d: Ruffle could not load the SWF", _castId);
		return nullptr;
	}

	FlashInstance *inst = new FlashInstance;
	inst->channel = channel;
	inst->score = g_director->getCurrentMovie() ? g_director->getCurrentMovie()->getScore() : nullptr;
	inst->player = player;
	inst->w = w;
	inst->h = h;
	inst->lastTick = g_system->getMillis();
	if (getProp("pausedAtStart").asInt())
		ruffle_player_stop(player);
	g_system->getMixer()->playStream(Audio::Mixer::kSFXSoundType, &inst->sound,
		new FlashAudioStream(player, rate), -1, Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::YES);
	_instances.push_back(inst);
	debugC(2, kDebugImages, "FlashCastMember: new player for member %d, %dx%d at %d,%d (sprite loc %d,%d size %dx%d, member rect %d,%d %dx%d reg %d,%d)", _castId, w, h, bbox.left, bbox.top, channel->_sprite->_startPoint.x, channel->_sprite->_startPoint.y, channel->_sprite->_width, channel->_sprite->_height, _initialRect.left, _initialRect.top, _initialRect.width(), _initialRect.height(), _regPoint.x, _regPoint.y);
	return inst;
}

void FlashCastMember::freeInstance(FlashInstance *inst) {
	// The audio stream uses the player: stop it first
	g_system->getMixer()->stopHandle(inst->sound);
	ruffle_player_free(inst->player);
	delete inst;
}

void FlashCastMember::beginPass() {
	for (auto &inst : _instances)
		inst->seen = false;
}

void FlashCastMember::endPass(Score *score) {
	// A sprite that no longer shows this member drops its player
	for (uint i = 0; i < _instances.size();) {
		if (_instances[i]->score == score && !_instances[i]->seen) {
			freeInstance(_instances[i]);
			_instances.remove_at(i);
		} else {
			i++;
		}
	}
}

// Stops a movie that has reached its last frame
static bool stopAtEnd(RufflePlayer *player) {
	if (!ruffle_player_is_playing(player) || ruffle_player_current_frame(player) < ruffle_player_total_frames(player))
		return false;
	ruffle_player_stop(player);
	return true;
}

bool FlashCastMember::tick(Score *score, Channel *channel) {
	FlashInstance *inst = getInstance(channel);
	if (!inst)
		return false;
	inst->seen = true;
	inst->score = score;

	uint32 now = g_system->getMillis();
	uint32 dt = MIN<uint32>(now - inst->lastTick, 200);
	inst->lastTick = now;
	if (dt && !getProp("loop").asInt()) {
		// Without the loop option the movie stops at its last frame, so go
		// on by no more than a frame at a time
		uint32 step = _frameRate > 0 ? MAX<uint32>(1, (uint32)(1000 / _frameRate)) : dt;
		while (dt > 0 && !stopAtEnd(inst->player)) {
			uint32 part = MIN(dt, step);
			ruffle_player_tick(inst->player, part);
			dt -= part;
		}
		// Clips inside the movie go on
		if (dt)
			ruffle_player_tick(inst->player, dt);
	} else if (dt) {
		ruffle_player_tick(inst->player, dt);
	}
	for (uint i = 0; i < inst->pendingVars.size();) {
		if (ruffle_player_set_variable(inst->player, inst->pendingVars[i].first.c_str(), inst->pendingVars[i].second.c_str())) {
			debugC(3, kDebugLingoExec, "FlashCastMember: late setVariable %s = %s", inst->pendingVars[i].first.c_str(), inst->pendingVars[i].second.c_str());
			inst->pendingVars.remove_at(i);
		} else {
			i++;
		}
	}

	Common::Rect bbox = channel->getBbox();
	if (bbox.width() > 0 && bbox.height() > 0 && (bbox.width() != inst->w || bbox.height() != inst->h)) {
		inst->w = bbox.width();
		inst->h = bbox.height();
		ruffle_player_set_size(inst->player, inst->w, inst->h);
	}

	const bool inkChanged = inst->transparent != drawsTransparent(channel->_sprite->_ink);
	if (!ruffle_player_needs_render(inst->player) && !inkChanged)
		return false;

	Graphics::ManagedSurface *surf = channel->_widget ? channel->_widget->getSurface() : nullptr;
	if (surf && surf->w == inst->w && surf->h == inst->h)
		render(inst, surf);
	else
		channel->replaceWidget(CastMemberID(), true);
	channel->setNeedsDraw();
	return true;
}

void FlashCastMember::render(FlashInstance *inst, Graphics::ManagedSurface *surf) {
	int w = MIN<int>(inst->w, surf->w), h = MIN<int>(inst->h, surf->h);
	Common::Array<byte> rgba(inst->w * inst->h * 4);
	inst->transparent = drawsTransparent(inst->channel->_sprite->_ink);
	ruffle_player_set_transparent(inst->player, inst->transparent);
	if (!ruffle_player_render(inst->player, rgba.data(), inst->w * 4))
		return;

	// The stage format may have no alpha, so it goes into its own surface
	if (inst->transparent) {
		if (inst->alpha.w != inst->w || inst->alpha.h != inst->h)
			inst->alpha.create(inst->w, inst->h, Graphics::PixelFormat::createFormatCLUT8());
		for (int y = 0; y < inst->h; y++) {
			const byte *src = &rgba[y * inst->w * 4 + 3];
			byte *dst = (byte *)inst->alpha.getBasePtr(0, y);
			for (int x = 0; x < inst->w; x++, src += 4)
				*dst++ = *src;
		}
	}

	const Graphics::PixelFormat &fmt = surf->format;
	if (fmt.bytesPerPixel == 1) {
		Common::HashMap<uint32, byte> cache;
		for (int y = 0; y < h; y++) {
			const byte *src = &rgba[y * inst->w * 4];
			byte *dst = (byte *)surf->getBasePtr(0, y);
			for (int x = 0; x < w; x++, src += 4) {
				uint32 key = (src[0] << 16) | (src[1] << 8) | src[2];
				if (!cache.contains(key))
					cache[key] = g_director->_wm->findBestColor(src[0], src[1], src[2]);
				*dst++ = cache[key];
			}
		}
		return;
	}

	for (int y = 0; y < h; y++) {
		const byte *src = &rgba[y * inst->w * 4];
		for (int x = 0; x < w; x++, src += 4) {
			uint32 color = fmt.ARGBToColor(0xff, src[0], src[1], src[2]);
			if (fmt.bytesPerPixel == 4)
				*(uint32 *)surf->getBasePtr(x, y) = color;
			else
				*(uint16 *)surf->getBasePtr(x, y) = color;
		}
	}
}

const Graphics::Surface *FlashCastMember::getSpriteAlpha(Channel *channel) {
	FlashInstance *inst = getInstance(channel, false);
	return inst && inst->transparent && inst->alpha.w > 0 ? &inst->alpha.rawSurface() : nullptr;
}

Graphics::MacWidget *FlashCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (!bbox.width() || !bbox.height())
		return nullptr;

	Graphics::MacWidget *widget = new Graphics::MacWidget(g_director->getCurrentWindow()->getMacWindow(),
		bbox.left, bbox.top, bbox.width(), bbox.height(), g_director->_wm, false);
	FlashInstance *inst = channel ? getInstance(channel) : nullptr;
	if (!inst)
		return widget;

	if (bbox.width() != inst->w || bbox.height() != inst->h) {
		inst->w = bbox.width();
		inst->h = bbox.height();
		ruffle_player_set_size(inst->player, inst->w, inst->h);
	}
	render(inst, widget->getSurface());
	return widget;
}

Common::Point FlashCastMember::getRegistrationOffset(int16 currentWidth, int16 currentHeight) {
	if (_initialRect.width() <= 0 || _initialRect.height() <= 0)
		return _regPoint;
	return Common::Point(_regPoint.x * currentWidth / _initialRect.width(),
		_regPoint.y * currentHeight / _initialRect.height());
}

void FlashCastMember::setField(int field, const Datum &value) {
	if (field != kTheFileName) {
		CastMember::setField(field, value);
		return;
	}

	// New media: the sprites showing the member start over on the new SWF
	CastMember::setField(field, value);
	_needsReload = false;
	Common::Array<Channel *> channels;
	for (auto &inst : _instances) {
		channels.push_back(inst->channel);
		freeInstance(inst);
	}
	_instances.clear();
	_swf.clear();
	_frameCount = 1;
	_loaded = true;
	bool found = loadLinkedSwf();
	readMovieInfo();
	if (found && _swfWidth && _swfHeight) {
		_initialRect = Common::Rect(_swfWidth, _swfHeight);
		_regPoint = Common::Point(_swfWidth / 2, _swfHeight / 2);
	}
	// Like a bitmap, 0 when the file was read, -43 when not
	g_lingo->_theResult = found ? 0 : -43;
	for (auto &channel : channels) {
		channel->replaceWidget(CastMemberID(), true);
		channel->setNeedsDraw();
	}
}

// The sprite settings exist on the member too, as the defaults of its sprites
static bool isStoredMemberProp(const Common::String &name) {
	return isStoredSpriteProp(name) || name.equalsIgnoreCase("loop") || name.equalsIgnoreCase("posterFrame");
}

Datum FlashCastMember::getField(int field) {
	if (field == kTheType || field == kTheCastType) {
		Datum d = Common::String("flash");
		d.type = SYMBOL;
		return d;
	}
	return CastMember::getField(field);
}

bool FlashCastMember::hasProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("frameCount") || propName.equalsIgnoreCase("frameRate")
			|| isStoredMemberProp(propName))
		return true;
	return CastMember::hasProp(propName);
}

Datum FlashCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("frameCount")) {
		load();
		return Datum((int)_frameCount);
	}
	if (propName.equalsIgnoreCase("frameRate")) {
		load();
		return Datum((int)(_frameRate + 0.5));
	}
	if (isStoredMemberProp(propName)) {
		if (_settings.contains(propName))
			return _settings[propName];
		if (propName.equalsIgnoreCase("loop"))
			return Datum(1);
		if (propName.equalsIgnoreCase("posterFrame"))
			return Datum(1);
		return defaultSpriteProp(propName);
	}
	return CastMember::getProp(propName);
}

void FlashCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (isStoredMemberProp(propName)) {
		_settings[propName] = value;
		return;
	}
	CastMember::setProp(propName, value, force);
}

static uint32 frameArg(RufflePlayer *player, const Datum &d) {
	if (d.type == STRING || d.type == SYMBOL)
		return ruffle_player_frame_of_label(player, d.asString().c_str());
	return MAX(0, d.asInt());
}

bool FlashCastMember::callSpriteMethod(Channel *channel, const Common::String &name, const Common::Array<Datum> &args, Datum &result) {
	if (!channel)
		return false;
	FlashInstance *inst = getInstance(channel);
	if (!inst)
		return false;
	RufflePlayer *p = inst->player;

	if (name.equalsIgnoreCase("goToFrame")) {
		uint32 frame = args.empty() ? 0 : frameArg(p, args[0]);
		if (frame)
			ruffle_player_goto_frame(p, frame);
	} else if (name.equalsIgnoreCase("play")) {
		// A movie that has stopped at its end starts over
		if (!getProp("loop").asInt() && ruffle_player_total_frames(p) > 1 && ruffle_player_current_frame(p) >= ruffle_player_total_frames(p))
			ruffle_player_goto_frame(p, 1);
		ruffle_player_play(p);
	} else if (name.equalsIgnoreCase("stop")) {
		ruffle_player_stop(p);
	} else if (name.equalsIgnoreCase("rewind")) {
		ruffle_player_goto_frame(p, 1);
	} else if (name.equalsIgnoreCase("findLabel")) {
		result = Datum((int)(args.empty() ? 0 : ruffle_player_frame_of_label(p, args[0].asString().c_str())));
	} else if (name.equalsIgnoreCase("setVariable")) {
		// Before the first frame there is no root timeline to hold it
		if (args.size() >= 2 && !ruffle_player_set_variable(p, args[0].asString().c_str(), args[1].asString().c_str()))
			inst->pendingVars.push_back(Common::Pair<Common::String, Common::String>(args[0].asString(), args[1].asString()));
	} else if (name.equalsIgnoreCase("getVariable")) {
		char *value = args.empty() ? nullptr : ruffle_player_get_variable(p, args[0].asString().c_str());
		if (value) {
			result = Datum(Common::String(value));
			ruffle_string_free(value);
		}
	} else {
		return false;
	}
	debugC(3, kDebugLingoExec, "FlashCastMember: member %d %s(%d args), now frame %d", _castId, name.c_str(), args.size(), ruffle_player_current_frame(p));
	return true;
}

bool FlashCastMember::getSpriteProp(Channel *channel, const Common::String &name, Datum &result) {
	if (!channel)
		return false;
	bool stored = isStoredSpriteProp(name);
	if (!stored && !name.equalsIgnoreCase("frame") && !name.equalsIgnoreCase("playing"))
		return false;
	FlashInstance *inst = getInstance(channel);
	if (!inst)
		return false;
	if (name.equalsIgnoreCase("frame"))
		result = Datum((int)ruffle_player_current_frame(inst->player));
	else if (name.equalsIgnoreCase("playing"))
		result = Datum(ruffle_player_is_playing(inst->player) ? 1 : 0);
	else if (inst->settings.contains(name))
		result = inst->settings[name];
	else
		result = _settings.contains(name) ? _settings[name] : defaultSpriteProp(name);
	return true;
}

bool FlashCastMember::setSpriteProp(Channel *channel, const Common::String &name, const Datum &value) {
	if (!channel)
		return false;
	bool stored = isStoredSpriteProp(name);
	if (!stored && !name.equalsIgnoreCase("frame"))
		return false;
	FlashInstance *inst = getInstance(channel);
	if (!inst)
		return false;
	if (name.equalsIgnoreCase("frame")) {
		uint32 frame = frameArg(inst->player, value);
		if (frame)
			ruffle_player_goto_frame(inst->player, frame);
	} else {
		inst->settings[name] = value;
	}
	debugC(3, kDebugLingoExec, "FlashCastMember: member %d sprite prop %s = %s", _castId, name.c_str(), value.asString(true).c_str());
	return true;
}

void FlashCastMember::mouseEvent(Channel *channel, const Common::Event &event) {
	FlashInstance *inst = getInstance(channel, false);
	if (!inst)
		return;
	if (event.mouse == Common::Point(-1, -1)) {
		ruffle_player_mouse_leave(inst->player);
		return;
	}
	Common::Rect bbox = channel->getBbox();
	double x = event.mouse.x - bbox.left, y = event.mouse.y - bbox.top;
	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		ruffle_player_mouse_move(inst->player, x, y);
		break;
	case Common::EVENT_LBUTTONDOWN:
		ruffle_player_mouse_button(inst->player, x, y, 1);
		break;
	case Common::EVENT_LBUTTONUP:
		ruffle_player_mouse_button(inst->player, x, y, 0);
		break;
	default:
		break;
	}
}

void FlashCastMember::keyEvent(Channel *channel, const Common::Event &event) {
	FlashInstance *inst = getInstance(channel, false);
	if (!inst)
		return;

	uint32 named = 0;
	switch (event.kbd.keycode) {
	case Common::KEYCODE_LEFT:		named = 1; break;
	case Common::KEYCODE_UP:		named = 2; break;
	case Common::KEYCODE_RIGHT:		named = 3; break;
	case Common::KEYCODE_DOWN:		named = 4; break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:	named = 5; break;
	case Common::KEYCODE_ESCAPE:	named = 6; break;
	case Common::KEYCODE_BACKSPACE:	named = 7; break;
	case Common::KEYCODE_TAB:		named = 8; break;
	case Common::KEYCODE_LSHIFT:
	case Common::KEYCODE_RSHIFT:	named = 9; break;
	case Common::KEYCODE_LCTRL:
	case Common::KEYCODE_RCTRL:		named = 10; break;
	case Common::KEYCODE_LALT:
	case Common::KEYCODE_RALT:		named = 11; break;
	case Common::KEYCODE_DELETE:	named = 12; break;
	case Common::KEYCODE_HOME:		named = 13; break;
	case Common::KEYCODE_END:		named = 14; break;
	case Common::KEYCODE_PAGEUP:	named = 15; break;
	case Common::KEYCODE_PAGEDOWN:	named = 16; break;
	default:
		break;
	}
	// The key up carries no character, so use the key code for letters
	uint32 ch = event.kbd.ascii;
	if (!named && !ch && event.kbd.keycode > 0 && event.kbd.keycode < 128)
		ch = event.kbd.keycode;
	if (!named && !ch)
		return;

	bool down = event.type == Common::EVENT_KEYDOWN;
	ruffle_player_key(inst->player, named, ch, down ? 1 : 0);
	if (down && !named && ch >= 32 && ch != 127)
		ruffle_player_text_input(inst->player, ch);
	else if (down && (named == 5 || named == 7))
		ruffle_player_text_input(inst->player, named == 5 ? '\r' : '\b');
}

// Runs a behavior handler with (me, args...) from the score loop
static bool callInstanceHandler(Datum instance, const Common::String &handler, const Common::Array<Datum> &args, int spriteNum) {
	Symbol sym = instance.u.obj->getMethod(handler);
	if (sym.type == VOIDSYM)
		return false;

	LingoState *state = g_lingo->_state;
	int prevChannelId = state->currentChannelId;
	Movie *movie = g_director->getCurrentMovie();
	uint prevSpriteNum = movie->_currentSpriteNum;
	state->currentChannelId = spriteNum;
	movie->_currentSpriteNum = spriteNum;

	g_lingo->push(instance);
	for (auto &arg : args)
		g_lingo->push(arg);
	LC::call(sym, 1 + args.size(), false);
	g_lingo->execute();

	if (g_lingo->_state == state)
		state->currentChannelId = prevChannelId;
	movie->_currentSpriteNum = prevSpriteNum;
	return true;
}

void FlashCastMember::dispatchUrls(Score *score, Channel *channel, int spriteNum) {
	FlashInstance *inst = getInstance(channel, false);
	if (!inst)
		return;

	// Collect first: the handlers may call back into the player
	Common::Array<Common::String> urls, targets;
	const char *url, *target;
	while (ruffle_player_next_url(inst->player, &url, &target)) {
		urls.push_back(url);
		targets.push_back(target);
	}

	for (uint i = 0; i < urls.size(); i++) {
		debugC(2, kDebugLingoExec, "FlashCastMember: sprite %d getURL(\"%s\", \"%s\")", spriteNum, urls[i].c_str(), targets[i].c_str());

		// The scripts may have moved the sprite on to another member
		if (spriteNum >= (int)score->_channels.size() || score->_channels[spriteNum] != channel ||
				!channel->_sprite || channel->_sprite->_cast != this)
			return;

		if (urls[i].hasPrefixIgnoreCase("lingo:")) {
			g_lingo->push(Datum(urls[i].substr(6)));
			LC::call("do", 1, false);
			g_lingo->execute();
			continue;
		}

		Common::String handler = "getURL";
		Common::Array<Datum> args;
		if (urls[i].hasPrefixIgnoreCase("FSCommand:")) {
			handler = "fsCommand";
			args.push_back(Datum(urls[i].substr(10)));
			args.push_back(Datum(targets[i]));
		} else if (urls[i].hasPrefixIgnoreCase("event:")) {
			// event:handler,arg1,arg2
			Common::String rest = urls[i].substr(6);
			size_t comma = rest.findFirstOf(',');
			handler = rest.substr(0, comma);
			while (comma != Common::String::npos) {
				size_t next = rest.findFirstOf(',', comma + 1);
				args.push_back(Datum(rest.substr(comma + 1, next == Common::String::npos ? Common::String::npos : next - comma - 1)));
				comma = next;
			}
		} else {
			args.push_back(Datum(urls[i]));
		}

		bool handled = false;
		Common::Array<Datum> instances = channel->scriptInstances();
		for (auto &instance : instances) {
			if (instance.type == OBJECT && callInstanceHandler(instance, handler, args, spriteNum))
				handled = true;
		}
		if (!handled)
			debugC(1, kDebugLingoExec, "FlashCastMember: sprite %d: no %s handler for \"%s\"", spriteNum, handler.c_str(), urls[i].c_str());
	}
}

Common::String FlashCastMember::formatInfo() {
	return Common::String::format("initialRect: %dx%d@%d,%d, regPoint: %d,%d, SWF %d bytes, %dx%d, %d frames at %.1f fps",
		_initialRect.width(), _initialRect.height(), _initialRect.left, _initialRect.top,
		_regPoint.x, _regPoint.y, _swf.size(), _swfWidth, _swfHeight, _frameCount, _frameRate);
}

} // End of namespace Director

#endif // USE_RUFFLE
