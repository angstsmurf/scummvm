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

#include "director/director.h"
#include "director/movie.h"
#include "director/sprite.h"

#include "director/castmember/movie.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/lingo/lingo-the.h"
#include "director/frame.h"
#include "director/score.h"
#include "director/window.h"
#include "director/lingo/lingo.h"

namespace Director {

MovieCastMember::MovieCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version)
		: FilmLoopCastMember(cast, castId, stream, version) {
	_type = kCastMovie;

	_enableScripts = _flags & 0x10;
	_linkedMovie = nullptr;

	if (debugChannelSet(2, kDebugLoading))
		_initialRect.debugPrint(2, "MovieCastMember(): rect:");
	debugC(2, kDebugLoading, "MovieCastMember(): flags: (%d 0x%04x)", _flags, _flags);
	debugC(2, kDebugLoading, "_looping: %d, _enableScripts %d, _enableSound: %d, _crop %d, _center: %d",
			_looping, _enableScripts, _enableSound, _crop, _center);

}

MovieCastMember::MovieCastMember(Cast *cast, uint16 castId, MovieCastMember &source)
	: FilmLoopCastMember(cast, castId, source) {
	_type = kCastMovie;

	_enableScripts = source._enableScripts;

	// the copy loads its own linked movie (this member owns it)
	_linkedMovie = nullptr;
	_score = nullptr;
	_loaded = false;
}

MovieCastMember::~MovieCastMember() {
	g_director->_runningLinkedMovies.remove(_linkedMovie);
	delete _linkedMovie;
	delete _embeddedLingoState;
	for (auto &it : _embeddedFrozenStates)
		delete it;
	_score = nullptr;	// Prevent use-after-free in Filmloop
}

Common::Array<Channel> *MovieCastMember::getSubChannels(Common::Rect &bbox, uint frame) {
	if (_needsReload) {
		_loaded = false;
		load();
	}

	// Composite the embedded score's live channels (frame ignored) so
	// script-driven changes show, unlike a film loop's fixed frames.
	Common::Rect widgetRect(bbox.width() ? bbox.width() : _initialRect.width(),
			bbox.height() ? bbox.height() : _initialRect.height());

	_subchannels.clear();

	if (!_score || _score->_channels.empty())
		return &_subchannels;

	// The member's rect is the linked movie's stage rect on the screen: only
	// its size matters here, sprite positions are relative to that stage.
	// With "crop" the linked stage keeps its size, with its top left at the
	// sprite's, or centred on the sprite with "center"; otherwise it is
	// scaled to the sprite's rect (Sprite_setupLinkedMovie, 6807f21c in the
	// Director 8.5 DIRAPI).
	bool needToScale = isScaled(bbox);
	float scaleX = needToScale ? (float)bbox.width() / _initialRect.width() : 1.0f;
	float scaleY = needToScale ? (float)bbox.height() / _initialRect.height() : 1.0f;
	Common::Point origin = mapOrigin(bbox);

	// channel 0 is the score's own frame channel; sprites start at 1
	for (uint i = 1; i < _score->_channels.size(); ++i) {
		Sprite *chanSprite = _score->_channels[i]->_sprite;
		if (!chanSprite || chanSprite->_castId.isNull())
			continue;

		Sprite src = *chanSprite;

		if (needToScale) {
			int width = src.getDrawnWidth() * scaleX;
			int height = src.getDrawnHeight() * scaleY;
			src._startPoint.x = src._startPoint.x * scaleX + origin.x;
			src._startPoint.y = src._startPoint.y * scaleY + origin.y;
			src._width = width;
			src._height = height;
			src._stretch = true;
		} else {
			src._startPoint.x = src._startPoint.x + origin.x;
			src._startPoint.y = src._startPoint.y + origin.y;
		}

		Channel chan(nullptr, &src);
		_subchannels.push_back(chan);
	}

	for (auto &iter : _subchannels)
		iter.replaceWidget();

	return &_subchannels;
}

bool MovieCastMember::isScaled(const Common::Rect &bbox) const {
	return !_crop && bbox.width() && bbox.height() && _initialRect.width() && _initialRect.height() &&
		(bbox.width() != _initialRect.width() || bbox.height() != _initialRect.height());
}

Common::Point MovieCastMember::mapOrigin(const Common::Rect &bbox) const {
	Common::Point origin(bbox.left, bbox.top);
	if (_crop && _center) {
		origin.x += (bbox.width() - _initialRect.width()) / 2;
		origin.y += (bbox.height() - _initialRect.height()) / 2;
	}
	return origin;
}

// Invert getSubChannels()'s placement to map a point of the host's stage
// into the linked movie's coordinate space
Common::Point MovieCastMember::mapPoint(Common::Point hostPos, const Common::Rect &bbox) const {
	Common::Point origin = mapOrigin(bbox);
	Common::Point p(hostPos.x - origin.x, hostPos.y - origin.y);
	if (isScaled(bbox)) {
		p.x = p.x * _initialRect.width() / bbox.width();
		p.y = p.y * _initialRect.height() / bbox.height();
	}
	return p;
}

// The mouse position and the clickLoc that the linked movie sees are those
// of the host, in its own coordinates (T_LNKM03 in real Director 8.5)
Common::Point MovieCastMember::hostToLinked(Common::Point hostPos) const {
	if (!_linkedMovie || !_linkedMovie->_parentMovie)
		return hostPos;
	Score *hostScore = _linkedMovie->_parentMovie->getScore();
	for (auto &it : hostScore->_channels) {
		if (it->_sprite && it->_sprite->_cast == this)
			return mapPoint(hostPos, it->getBbox());
	}
	return hostPos;
}

void MovieCastMember::load() {
	if (_loaded)
		return;

	// Not while a handler of the linked movie runs
	if (!_hostContexts.empty()) {
		_loaded = true;
		return;
	}
	_linkedNewMovieStarted = true;
	_linkedSkipFrameAdvance = false;
	delete _embeddedLingoState;
	_embeddedLingoState = nullptr;
	for (auto &it : _embeddedFrozenStates)
		delete it;
	_embeddedFrozenStates.clear();

	// A reload rebuilds the linked movie
	g_director->_runningLinkedMovies.remove(_linkedMovie);
	delete _linkedMovie;
	_linkedMovie = nullptr;
	_score = nullptr;

	_loaded = true;
	_needsReload = false;

	Common::String rawMoviePath = _cast->getLinkedPath(_castId);
	if (rawMoviePath.empty()) {
		warning("MovieCastMember::load(): No filename for linked movie in castId %d", _castId);
		return;
	}

	Common::Path moviePath = findMoviePath(rawMoviePath);
	if (moviePath.empty()) {
		warning("MovieCastMember::load(): Linked movie %s not found", rawMoviePath.c_str());
		return;
	}

	Common::SharedPtr<Archive> archive = g_director->openArchive(moviePath);
	if (!archive) {
		warning("MovieCastMember::load(): Failed to load archive at %s", moviePath.toString().c_str());
		return;
	}

	// The linked movie borrows the host's window, so it must not take over
	// the stage (resize, recolour, reset palette) like a normal movie does.
	_linkedMovie = new Movie(_cast->getMovie()->getWindow());
	_linkedMovie->_isEmbedded = true;
	_linkedMovie->_parentMovie = _cast->getMovie();
	_linkedMovie->_linkedMember = this;
	_linkedMovie->setArchive(archive);
	_linkedMovie->loadArchive();
	_score = _linkedMovie->getScore();

	// scriptsEnabled off makes the linked movie a passive flipbook: its score
	// advances and its channels refresh, but it runs no Lingo of its own.
	_score->_haveInteractivity = _enableScripts;

	// resolve the sprites against the linked movie's own cast
	for (auto &frame : _score->_scoreCache) {
		for (auto &sprite : frame->_sprites) {
			if (sprite && !sprite->_castId.isNull())
				sprite->setCast(sprite->_castId);
		}
	}
}

void MovieCastMember::swapWindowFlags() {
	Window *window = _linkedMovie->getWindow();
	SWAP(window->_newMovieStarted, _linkedNewMovieStarted);
	SWAP(window->_skipFrameAdvance, _linkedSkipFrameAdvance);
	if (_enableScripts) {
		if (!_embeddedLingoState)
			_embeddedLingoState = new LingoState;
		window->swapLingoState(_embeddedLingoState, _embeddedFrozenStates);
		g_lingo->switchStateFromWindow();
	}
}

// Scripts resolve context via getCurrentMovie(), so point the shared window
// at the linked movie while it runs. This lets its go()/globals/events act on
// itself. The window also holds where a movie is in its frame step, and the
// Lingo state: the linked movie has its own, so that its go()/freeze does
// not block the host's scripts.
void MovieCastMember::enterLinkedMovie() {
	Window *window = _linkedMovie->getWindow();
	HostContext context;
	context.movie = window->getCurrentMovie();
	context.newMovieStarted = false;
	context.skipFrameAdvance = false;
	window->setCurrentMovie(_linkedMovie);
	if (_hostContexts.empty()) {
		g_director->_runningLinkedMovies.push_back(_linkedMovie);
		swapWindowFlags();
		context.newMovieStarted = _linkedNewMovieStarted;
		context.skipFrameAdvance = _linkedSkipFrameAdvance;
	}
	_hostContexts.push_back(context);
}

void MovieCastMember::leaveLinkedMovie() {
	Window *window = _linkedMovie->getWindow();
	HostContext context = _hostContexts.back();
	_hostContexts.pop_back();
	if (_hostContexts.empty()) {
		_linkedNewMovieStarted = context.newMovieStarted;
		_linkedSkipFrameAdvance = context.skipFrameAdvance;
		swapWindowFlags();
		g_director->_runningLinkedMovies.remove(_linkedMovie);
	}
	window->setCurrentMovie(context.movie);
}

bool MovieCastMember::isPlaying() const {
	return _linkedMovie && _linkedMovie->getScore()->_playState == kPlayStarted;
}

void MovieCastMember::update() {
	if (_needsReload)
		_loaded = false;
	if (!_loaded)
		load();
	if (!_linkedMovie)
		return;

	// Step the linked score once per host frame. Its renderFrame() is
	// short-circuited (see Score::renderFrame) to refresh channels without
	// drawing to the host window; the host composites them via getSubChannels().
	Score *score = _linkedMovie->getScore();
	// A step from a go of the host that a handler of this movie asked for
	// has the host's context in the window already
	bool nested = _inHostGo;
	Movie *hostMovie = _linkedMovie->getWindow()->getCurrentMovie();
	if (nested)
		swapWindowFlags();
	else
		enterLinkedMovie();
	_linkedMovie->getWindow()->setCurrentMovie(_linkedMovie);

	// The linked movie starts like any other one when its sprite comes in:
	// prepareMovie, startMovie, and its first frame, which it leaves in the
	// next frame of the host (T_LNKM02 in real Director 8.5)
	if (score->_playState != kPlayStarted) {
		_linkedMovie->getWindow()->_newMovieStarted = true;
		_linkedMovie->getWindow()->_skipFrameAdvance = false;
		if (_enableScripts && _linkedMovie->_version >= kFileVer600)
			_linkedMovie->processEvent(kEventPrepareMovie);
		score->startPlay();
	}

	// Its Lingo may have sent the host to another movie
	if (hostMovie->getScore()->_playState != kPlayStopped) {
		// One step for each frame of the host, whatever its own tempo
		score->_nextFrameTime = 0;
		score->step();
	}

	if (nested) {
		swapWindowFlags();
		_linkedMovie->getWindow()->setCurrentMovie(hostMovie);
	} else {
		leaveLinkedMovie();
	}
}

void MovieCastMember::stop() {
	if (!_linkedMovie)
		return;
	Score *score = _linkedMovie->getScore();
	if (score->_playState != kPlayStarted)
		return;

	if (_enableScripts) {
		bool nested = _inHostGo;
		Movie *hostMovie = _linkedMovie->getWindow()->getCurrentMovie();
		if (nested)
			swapWindowFlags();
		else
			enterLinkedMovie();
		_linkedMovie->getWindow()->setCurrentMovie(_linkedMovie);
		_linkedMovie->processEvent(kEventStopMovie);
		if (nested) {
			swapWindowFlags();
			_linkedMovie->getWindow()->setCurrentMovie(hostMovie);
		} else {
			leaveLinkedMovie();
		}
	}
	score->_playState = kPlayStopped;
	// It starts from its first frame when its sprite comes back
	_needsReload = true;
}

bool MovieCastMember::routeInputEvent(LEvent event, Common::Point hostPos, const Common::Rect &bbox, bool defer) {
	if (!_linkedMovie || !_enableScripts || !isPlaying())
		return false;

	_linkedMovie->queueInputEvent(event, 0, mapPoint(hostPos, bbox));
	// The host sends it later when a handler is running now
	if (!defer)
		sendQueuedInput();
	return true;
}

bool MovieCastMember::hasQueuedInput() const {
	return _linkedMovie && _enableScripts && !_linkedMovie->_inputEventQueue.empty();
}

void MovieCastMember::sendQueuedInput() {
	if (!_linkedMovie || !_enableScripts || !isPlaying() || _linkedMovie->_inputEventQueue.empty())
		return;
	if (_dispatchingInput || !_hostContexts.empty() || g_lingo->_currentInputEvent.type != VOIDSYM)
		return;

	enterLinkedMovie();
	_dispatchingInput = true;
	g_lingo->processEvents(_linkedMovie->_inputEventQueue, true);
	_dispatchingInput = false;
	leaveLinkedMovie();
}

void MovieCastMember::hostWillGo() {
	// The go is the host's: the window has the flags of the linked movie now
	if (_inHostGo)
		_linkedSkipFrameAdvance = true;
	else if (!_hostContexts.empty())
		_hostContexts[0].skipFrameAdvance = true;
}

// A go to a frame of the host, in a `tell the stage` of a mouse handler of the
// linked movie: Director 8.5 goes at once. The new frame of the host gets
// enterFrame and the linked movie makes a step before the line after the go
// runs (T_LNKM02).
void MovieCastMember::runHostGo() {
	if (!_linkedMovie || _hostContexts.empty() || _inHostGo)
		return;
	Window *window = _linkedMovie->getWindow();
	Movie *host = _linkedMovie->_parentMovie;
	Score *hostScore = host->getScore();
	if (window->getCurrentMovie() != host || !hostScore->getNextFrame() || window->hasPendingMovieSwitch() ||
			hostScore->_playState != kPlayStarted)
		return;

	// Give the window back to the host
	_linkedNewMovieStarted = _hostContexts[0].newMovieStarted;
	_linkedSkipFrameAdvance = _hostContexts[0].skipFrameAdvance;
	swapWindowFlags();

	// The state of the running handler stays as it is; the step that the
	// linked movie makes in the new frame gets one of its own
	LingoState *running = _embeddedLingoState;
	Common::Array<LingoState *> runningFrozen = _embeddedFrozenStates;
	_embeddedLingoState = nullptr;
	_embeddedFrozenStates.clear();

	_inHostGo = true;
	hostScore->_nextFrameTime = 0;
	hostScore->update();
	_inHostGo = false;

	delete _embeddedLingoState;
	_embeddedLingoState = running;
	for (auto &it : _embeddedFrozenStates)
		runningFrozen.push_back(it);
	_embeddedFrozenStates = runningFrozen;

	swapWindowFlags();
	_hostContexts[0].newMovieStarted = _linkedNewMovieStarted;
	_hostContexts[0].skipFrameAdvance = _linkedSkipFrameAdvance;
}

bool MovieCastMember::hasField(int field) {
	switch (field) {
	case kTheCenter:
	case kTheCrop:
	case kTheLoop:
	case kTheScriptsEnabled:
	case kTheSound:
		return true;
	default:
		break;
	}
	return CastMember::hasField(field);
}

Datum MovieCastMember::getField(int field) {
	Datum d;

	switch (field) {
	case kTheCenter:
		d = Datum((int)_center);
		break;
	case kTheCrop:
		d = Datum((int)_crop);
		break;
	case kTheLoop:
		d = Datum((int)_looping);
		break;
	case kTheScriptsEnabled:
		d = Datum(_enableScripts);
		break;
	case kTheSound:
		d = Datum(_enableSound);
		break;
	default:
		d = CastMember::getField(field);
		break;
	}

	return d;
}

void MovieCastMember::setField(int field, const Datum &d) {
	switch (field) {
	case kTheCenter:
		_center = (bool)d.asInt();
		setModified(true);
		return;
	case kTheCrop:
		_crop = (bool)d.asInt();
		setModified(true);
		return;
	case kTheLoop:
		_looping = (bool)d.asInt();
		setModified(true);
		return;
	case kTheScriptsEnabled:
		_enableScripts = (bool)d.asInt();
		setModified(true);
		return;
	case kTheSound:
		_enableSound = (bool)d.asInt();
		setModified(true);
		return;
	default:
		break;
	}

	CastMember::setField(field, d);
}

bool MovieCastMember::canWriteCastData() {
	return _cast->_version >= kFileVer400 && _cast->_version < kFileVer1200;
}

// Real 8.5: 1 center, 2 not cropped, 8 sound, 0x10 scripts enabled,
// 0x20 not looping
uint32 MovieCastMember::savedFlags() const {
	uint32 flags = FilmLoopCastMember::savedFlags() & ~(uint32)0x10;
	if (_enableScripts)
		flags |= 0x10;
	return flags;
}

Common::String MovieCastMember::formatInfo() {
	return Common::String::format(
		"initialRect: %dx%d@%d,%d, boundingRect: %dx%d@%d,%d, enableScripts: %d, enableSound: %d, looping: %d, crop: %d, center: %d",
		_initialRect.width(), _initialRect.height(),
		_initialRect.left, _initialRect.top,
		_boundingRect.width(), _boundingRect.height(),
		_boundingRect.left, _boundingRect.top,
		_enableScripts, _enableSound, _looping,
		_crop, _center
	);
}

} // End of namespace Director
