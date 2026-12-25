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

#define FORBIDDEN_SYMBOL_EXCEPTION_getenv

#include "common/config-manager.h"
#include "common/file.h"
#include "common/rational.h"
#include "common/memstream.h"
#include "common/punycode.h"
#include "common/substream.h"

#include "audio/audiostream.h"

#include "graphics/macgui/mactext.h"

#ifdef USE_PNG
#include "image/png.h"
#endif

#include "director/director.h"
#include "director/debugger.h"
#include "director/cast.h"
#include "director/frame.h"
#include "director/score.h"
#include "director/movie.h"
#include "director/sound.h"
#include "director/channel.h"
#include "director/sprite.h"
#include "director/videoworks-window.h"
#include "director/window.h"
#include "director/castmember/castmember.h"
#include "director/castmember/digitalvideo.h"
#include "director/castmember/filmloop.h"
#include "director/castmember/movie.h"
#include "director/castmember/text.h"
#include "director/castmember/transition.h"
#include "director/debugger/debugtools.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/xlibs/w/window.h"
#include "director/lingo/xtras-cast/flash.h"

namespace Director {

#include "director/palette-fade.h"

Score::Score(Movie *movie, bool haveInteractivity) {
	_movie = movie;
	_window = movie->getWindow();
	_vm = _movie->getVM();
	_lingo = _vm->getLingo();
	_haveInteractivity = haveInteractivity;

	_soundManager = _window->getSoundManager();

	_puppetTempo = 0;
	_puppetRate = 0;
	_puppetRateSet = false;
	_puppetRateHeld = false;
	_puppetRateSetBeforeDraw = false;
	_puppetPalette = false;
	_framePaletteHold = kNotHeld;
	_recording = false;
	_paletteTransitionIndex = 0;
	memset(_paletteSnapshotBuffer, 0, 768);

	_labels = nullptr;

	_currentFrameRate = 20;
	_currentDigitalVideoTimeScale = 60;
	_nextFrame = 0;
	_currentLabel = 0;
	_nextFrameTime = 0;
	_nextFrameDelay = 0;
	_startMovieState = nullptr;
	_restoreScoreTempo = true;
	_waitForChannel = 0;
	_waitForChannelCue = 0;
	_waitForVideoChannel = 0;
	_cursorDirty = false;
	_waitForClick = false;
	_waitForClickCursor = false;
	_waitRestarted = false;
	_activeFade = true; // A fade goes on in the next movie
	_exitFrameCalled = false;
	_stopPlayCalled = false;
	_playState = kPlayNotStarted;

	_numChannelsDisplayed = 0;
	_skipTransition = false;
	_frameDrawPending = false;
	_skipIdle = false;
	_idleWentToFrame = false;

	_curFrameNumber = 1;
	_framesStream = nullptr;
	_currentFrame = nullptr;

	_disableGoPlayUpdateStage = false;
	_sendingBeginOrPrepare = false;
	_mouseWithinSent = false;
	_frameLoadedNotDrawn = false;
	_perFrameHookSent = false;
}

Score::~Score() {
	for (uint i = 0; i < _channels.size(); i++)
		delete _channels[i];

	if (_labels)
		for (auto &it : *_labels)
			delete it;

	delete _labels;

	// Each frame may share sprites with the one before it
	for (int i = (int)_scoreCache.size() - 1; i >= 0; i--)
		delete _scoreCache[i];

	if (_framesStream)
		delete _framesStream;

	if (_currentFrame) {
		delete _currentFrame;
	}
}

void Score::setPuppetTempo(int16 puppetTempo) {
	if (_version >= kFileVer700) {
		// Always a frame rate here, never one of the wait instructions of the
		// tempo channel, and not limited to a byte. It lasts until a frame
		// sets a rate of its own. Measured in Director 7.0.2 and 8.0, where
		// 999 really runs at 1000 fps, and 0 or less gives 1 fps.
		setFrameRate(MAX<int16>(puppetTempo, 1));
		return;
	}

	if (_version >= kFileVer600) {
		// Director 6 also takes it as a frame rate, but writes it to the tempo
		// channel, which is read with the next frame. See loadFrameTempo().
		_puppetRate = puppetTempo;
		_puppetRateSet = true;
		_puppetRateHeld = puppetTempo != 0;
		if (_frameLoadedNotDrawn)
			_puppetRateSetBeforeDraw = true;
		return;
	}

	// Before Director 6 this is the tempo of the next draw, whatever the score
	// has there. The new rate then stays, see updateNextFrameTime(). It is the
	// byte from the tempo channel, so -3 is a delay of three seconds.
	_puppetTempo = (byte)puppetTempo;
}

void Score::setFrameRate(int16 frameRate) {
	// A Director 6 movie can have a rate of 0 or less, which means no delay
	_currentFrameRate = frameRate;
	if (_vm->_fpsLimit && (frameRate <= 0 || frameRate > (int)_vm->_fpsLimit))
		_currentFrameRate = _vm->_fpsLimit;
}

bool Score::hasD6PuppetTempo() const {
	return _version >= kFileVer600 && _version < kFileVer700;
}

// Director 6 keeps the tempo channel of the score in a record that each frame
// only changes where the score does. puppetTempo overwrites that record:
// - The next frame to be read runs at the new rate, whatever its own tempo is.
// - Once a frame is drawn, the record is cleared, but the rate stays. A tempo
//   that started earlier in the score doesn't come back, only a new one does.
// - A jump reads the record from the score again, and with it the last frame
//   rate set at or before the target frame.
// - 0 doesn't hold the channel: a jump or a new tempo in the score wins.
// Checked in the disassembly of Director 6.0.2 and in the real projector
// (T_TMPO50-52).
void Score::loadFrameTempo(bool jumping) {
	MainChannels &channels = _currentFrame->_mainChannels;

	if (jumping && _curFrameNumber >= 1 && _curFrameNumber <= _scoreCache.size()) {
		const MainChannels &score = _scoreCache[_curFrameNumber - 1]->_mainChannels;
		channels.tempo = score.tempo;
		channels.tempoCuePoint = score.tempoCuePoint;
		channels.tempoSpriteListIdx = score.tempoSpriteListIdx;

		for (int frame = _curFrameNumber; frame >= 1; frame--) {
			const MainChannels &earlier = _scoreCache[frame - 1]->_mainChannels;
			if (earlier.tempo == kTempoFrameRateD6) {
				setFrameRate((int16)earlier.tempoCuePoint);
				break;
			}
		}
	}

	if (_puppetRateHeld)
		writePuppetTempo();
	_puppetRateSet = false;
	_puppetRateSetBeforeDraw = false;
}

void Score::writePuppetTempo() {
	if (!_puppetRateSet)
		return;
	_currentFrame->_mainChannels.tempo = kTempoFrameRateD6;
	_currentFrame->_mainChannels.tempoCuePoint = _puppetRate;
}

void Score::releasePuppetTempo() {
	if (!_puppetRateHeld)
		return;
	_puppetRateHeld = false;
	_puppetRateSet = false;
	_currentFrame->_mainChannels.tempo = 0;
	_currentFrame->_mainChannels.tempoCuePoint = 0;
}

// updateStage applies a puppetTempo at once
void Score::updateStageTempo() {
	if (_version < kFileVer600) {
		if (_puppetTempo && _puppetTempo <= 120) {
			setFrameRate(_puppetTempo);
			_puppetTempo = 0;
		}
		return;
	}
	if (!hasD6PuppetTempo())
		return;

	const MainChannels &channels = _currentFrame->_mainChannels;
	if (!_frameLoadedNotDrawn) {
		writePuppetTempo();
		_puppetRateSet = false;
	}
	// Before the frame is drawn, e.g. in stepFrame, Director 6 uses the rate
	// field the frame was read with instead of the new rate: 0 in a frame
	// without a tempo.
	if (channels.tempo == kTempoFrameRateD6 || (_frameLoadedNotDrawn && _puppetRateSetBeforeDraw))
		setFrameRate((int16)channels.tempoCuePoint);
	_puppetRateSetBeforeDraw = false;
	releasePuppetTempo();
}

CastMemberID Score::getCurrentPalette() {
	return hasPuppetPalette() ? _vm->_lastPuppetPalette : _vm->_lastPalette;
}

// The first palette, or nullptr before anything has been drawn
const PaletteV4 *Score::peekFirstPalette() const {
	return _firstPalette.isNull() ? nullptr : _vm->getPalette(_firstPalette);
}

CastMemberID Score::getFirstPalette() {
	if (_firstPalette.isNull())
		_firstPalette = getCurrentPalette();
	return _firstPalette;
}

bool Score::hasPuppetPalette() {
	if (controlsPalette())
		return _puppetPalette;

	// A movie in a window shows the stage's palette
	Movie *stageMovie = _vm->getStage()->getCurrentMovie();
	if (stageMovie && stageMovie->getScore())
		return stageMovie->getScore()->_puppetPalette;
	return false;
}

bool Score::controlsPalette() {
	// In D4 to D6, only the stage's palette channel (and puppetPalette)
	// changes the screen palette; movies in windows have it disabled and
	// show the stage's palette. In real D5 for Windows, a window whose
	// palette channel sets Rainbow still reads framePalette -101 and draws
	// in the stage's colours, with or without a stage puppet palette
	// (T_SPRT05). In real D6 for Windows such a window reads the stage's
	// puppet palette as well (T_SPRT05 on a true-colour screen). D7 is not
	// measured, so windows keep their palette there.
	if (_version < kFileVer700)
		return _window->isStage();
	return true;
}

// Whether the score's palette channel sets the screen palette right now
bool Score::scorePaletteActive() {
	return !_puppetPalette && controlsPalette();
}

bool Score::processFrozenScripts(bool recursion, int count) {
	if (!_haveInteractivity)
		return true;

	// Unfreeze any in-progress scripts and attempt to run them
	// to completion.
	bool limit = count != 0;
	uint32 remainCount = recursion ? _window->frozenLingoRecursionCount() : _window->frozenLingoStateCount();
	while (remainCount && (limit ? count > 0 : true)) {
		_window->thawLingoState();
		LingoState *state = _window->getLingoState();
		Symbol currentScript;
		if (state && !state->callstack.empty())
			currentScript = state->callstack.front()->sp;
		g_lingo->switchStateFromWindow();
		bool completed = g_lingo->execute();
		if (!completed || (recursion ? _window->frozenLingoRecursionCount() : _window->frozenLingoStateCount()) >= remainCount) {
			debugC(3, kDebugLingoExec, "Score::processFrozenScripts(): State froze again mid-thaw, interrupting");
			// Workaround for if a state gets moved to to the play state
			if (currentScript == g_lingo->_currentInputEvent && state == _window->getLingoPlayState()) {
				debugC(3, kDebugEvents, "Score::processFrozenScripts(): Input event got moved to the play state, clearing block");
				g_lingo->_currentInputEvent = Symbol();
			}

			return false;
		} else if (currentScript == g_lingo->_currentInputEvent) {
			// script that just completed was the current input event, clear the flag
			debugC(3, kDebugEvents, "Score::processFrozenScripts(): Input event completed");
			g_lingo->_currentInputEvent = Symbol();
		}

		// Director 4 and later send stepMovie and enterFrame from one routine,
		// and a go inside stepMovie returns to it. Once that stepMovie is done,
		// it sends enterFrame to whatever frame is current by then.
		if (enterFrameFollowsStepMovie() && currentScript.name &&
				currentScript.name->equalsIgnoreCase("stepMovie") &&
				!_nextFrame && !_window->hasPendingMovieSwitch() &&
				_playState != kPlayStopped && !_window->_playbackPaused) {
			uint32 frozenCount = _window->frozenLingoStateCount();
			_exitFrameCalled = false;
			_movie->processEvent(kEventEnterFrame);
			if (_window->frozenLingoStateCount() > frozenCount)
				return false;
		}
		// Director 7 sends startMovie between drawing the first frame and
		// its enterFrame. A go in startMovie enters the new frame at once,
		// and when startMovie is done that frame gets the enterFrame of the
		// first one as well.
		bool wasStartMovie = state == _startMovieState;
		if (wasStartMovie)
			_startMovieState = nullptr;
		if (wasStartMovie && startMovieGoRepeatsEnterFrame() &&
				!_nextFrame && !_window->hasPendingMovieSwitch() &&
				_playState != kPlayStopped && !_window->_playbackPaused) {
			uint32 frozenCount = _window->frozenLingoStateCount();
			_movie->processEvent(kEventEnterFrame);
			if (_window->frozenLingoStateCount() > frozenCount)
				return false;
		}
		remainCount = recursion ? _window->frozenLingoRecursionCount() : _window->frozenLingoStateCount();
		count -= 1;
	}
	return true;
}

uint16 Score::getLabel(Common::String &label) {
	if (!_labels) {
		warning("Score::getLabel: No labels set");
		return 0;
	}

	for (auto &i : *_labels) {
		if (i->name.equalsIgnoreCase(label)) {
			return i->number;
		}
	}

	return 0;
}

Common::String *Score::getLabelList() {
	Common::String *res = new Common::String;

	for (auto &i : *_labels) {
		*res += i->name;
		*res += '\r';
	}

	return res;
}

Common::String Score::getFrameLabel(uint id) {
	if (!_labels)
		return Common::String();

	for (auto &i : *_labels) {
		if (i->number == id)
			return i->name;
	}

	return Common::String();
}

void Score::setStartToLabel(Common::String &label) {
	uint16 num = getLabel(label);

	if (num == 0)
		warning("Label %s not found", label.c_str());
	else
		_nextFrame = num;
}

void Score::gotoLoop() {
	// This command has the playback head continuously return to the first marker to the left and then loop back.
	// If no marker are to the left of the playback head, the playback head continues to the right.
	if (_labels == nullptr) {
		_nextFrame = 1;
		return;
	} else {
		_nextFrame = _currentLabel;
	}

	_window->_skipFrameAdvance = true;
}

int Score::getCurrentLabelNumber() {
	if (!_labels)
		return 0;

	int frame = 0;

	for (auto &i : *_labels) {
		if (i->number <= _curFrameNumber)
			frame = i->number;
	}

	return frame;
}

void Score::gotoNext() {
	// we can just try to use the current frame and get the next label
	_nextFrame = getNextLabelNumber(_curFrameNumber);
}

void Score::gotoPrevious() {
	// we actually need the frame of the label prior to the most recent label.
	_nextFrame = getPreviousLabelNumber(getCurrentLabelNumber());
}

int Score::getNextLabelNumber(int referenceFrame) {
	if (_labels == nullptr || _labels->size() == 0)
		return 0;

	for (auto &it : *_labels) {
		if (it->number > referenceFrame) {
			return it->number;
		}
	}
	// if no markers are to the right of the playback head,
	// return the last marker
	return _labels->back()->number;
}

int Score::getPreviousLabelNumber(int referenceFrame) {
	if (_labels == nullptr || _labels->size() == 0)
		return 0;

	// One label
	if (_labels->begin() == _labels->end())
		return (*_labels->begin())->number;

	Common::SortedArray<Label *>::iterator previous = _labels->begin();
	Common::SortedArray<Label *>::iterator i;

	for (i = (previous + 1); i != _labels->end(); ++i, ++previous) {
		if ((*i)->number >= referenceFrame)
			return (*previous)->number;
	}

	return 0;
}

void Score::startPlay() {
	_playState = kPlayStarted;
	_nextFrameTime = 0;
	_nextFrameDelay = 0;

	if (!_currentFrame) {
		warning("Score::startLoop(): Movie has no frames");
		_playState = kPlayStopped;

		return;
	}

	// load first frame (either 1 or _nextFrame)
	updateCurrentFrame();

	// All frames in the same movie have the same number of channels
	if (_playState != kPlayStopped && _channels.size() == 0)
		for (uint i = 0; i < _currentFrame->_sprites.size(); i++)
			_channels.push_back(new Channel(this, _currentFrame->_sprites[i], i));

	// The channels are created with the sprites of the first frame, so a
	// video in that frame is never seen as a new member. Start it here.
	for (uint i = 0; i < _channels.size() && i < _currentFrame->_sprites.size(); i++) {
		Channel *channel = _channels[i];
		CastMember *cast = channel->_sprite ? channel->_sprite->_cast : nullptr;
		if (!cast || cast->_type != kCastDigitalVideo || channel->_sprite->_castId != _currentFrame->_sprites[i]->_castId)
			continue;
		DigitalVideoCastMember *video = (DigitalVideoCastMember *)cast;
		if (!video->loadVideoFromCast())
			continue;
		channel->_movieTime = 0;
		channel->_movieRate = 1.0;
		channel->_startTime = 0;
		video->setChannel(channel);
		channel->_stopTime = video->getMovieTotalTime();
		video->rewindVideo();
		video->startVideo();
	}

	updateSprites(kRenderForceUpdate, true);

	// Director 7 steps the actorList and sends prepareFrame for the first
	// frame before startMovie: prepareMovie, beginSprite, stepFrame,
	// prepareFrame, startMovie, enterFrame (T_PREP02 in Director 7.0.2 for
	// Windows). Not measured in Director 6.
	_preparedFrame = 0;
	if (_haveInteractivity && _version >= kFileVer700 && _playState != kPlayStopped) {
		bool prevDis = _disableGoPlayUpdateStage;
		bool prevSending = _sendingBeginOrPrepare;
		_disableGoPlayUpdateStage = true;
		_sendingBeginOrPrepare = true;

		_lingo->executePerFrameHook(_curFrameNumber, 0);
		_movie->broadcastEvent(kEventPrepareFrame);
		_preparedFrame = _curFrameNumber;

		_disableGoPlayUpdateStage = prevDis;
		_sendingBeginOrPrepare = prevSending;
	}

	// Stage has been set up, run the StartMovie script
	_startMovieState = nullptr;
	if (_haveInteractivity && _version >= kFileVer300) {
		uint32 frozenCount = _window->frozenLingoStateCount();
		_inStartMovie = true;
		_movie->processEvent(kEventStartMovie);
		_inStartMovie = false;
		if (_window->frozenLingoStateCount() > frozenCount)
			_startMovieState = _window->getLastFrozenLingoState();
	}
}

bool Score::canProcessInput() const {
	return _haveInteractivity && _playState == kPlayStarted && _nextFrame == 0 &&
			!_window->hasPendingMovieSwitch() && !_window->frozenLingoStateCount();
}

// Send the clicks and keys that waited in the queue while Lingo ran.
bool Score::hasQueuedInput() {
	if (!_movie->_inputEventQueue.empty())
		return true;
	for (auto &id : _linkedMoviesPlaying) {
		CastMember *member = _movie->getCastMember(id);
		if (member && member->_type == kCastMovie && ((MovieCastMember *)member)->hasQueuedInput())
			return true;
	}
	return false;
}

void Score::processQueuedInput() {
	// The clicks that linked movies got while a handler ran
	for (uint i = 0; i < _linkedMoviesPlaying.size() && canProcessInput(); i++) {
		CastMember *member = _movie->getCastMember(_linkedMoviesPlaying[i]);
		if (member && member->_type == kCastMovie)
			((MovieCastMember *)member)->sendQueuedInput();
	}

	if (_movie->_inputEventQueue.empty() || !canProcessInput())
		return;
	_lingo->processEvents(_movie->_inputEventQueue, true);
	if (_movie->_inputEventQueue.empty())
		_movie->_holdOldSelection = false;
}

// Typed text and the blinking insertion point show at once, also while the
// movie waits for its next frame (T_TYPE01 in the D4 Windows projector, at one
// frame per second).
void Score::redrawActiveField() {
	if (syncFieldFocus())
		_window->render();

	uint16 channelId = getSpriteIDOfActiveWidget();
	if (!channelId)
		return;

	// Text that Lingo has set shows with the next frame. Updating the member
	// from the widget now would undo it.
	Channel *channel = _channels[channelId];
	CastMember *cast = channel->_sprite->_cast;
	if (!cast || cast->_type != kCastText || cast->isModified() || !channel->_sprite->_editable)
		return;

	if (channel->updateWidget()) {
		channel->setNeedsDraw();
		_window->render();
	}
}

// The scroll bar of a field works at once, whatever the movie does
void Score::trackFieldScrollBar() {
	Graphics::MacText *text = (Graphics::MacText *)_vm->_wm->getScrollingWidget();
	if (!text)
		return;

	for (Channel *channel : _channels) {
		if (channel->_widget != text)
			continue;

		// The loop of the projectors asks for the button itself: a click that
		// Lingo sent (UTLeftMouseDown) scrolls once and doesn't hold up the
		// movie (T_WMOV01), a held button does (checked in real D4)
		if (g_system->getEventManager()->getButtonState() == 0)
			text->endScrolling();
		else
			text->stepScrollBar();
		// The other sprites of the member scroll as well
		if (channel->_sprite->_cast && channel->_sprite->_cast->_type == kCastText) {
			TextCastMember *member = (TextCastMember *)channel->_sprite->_cast;
			if (member->_scroll != text->getScrollPos())
				member->setScrollTop(text->getScrollPos());
		}
		if (text->needsRedraw()) {
			text->draw();
			channel->setNeedsDraw();
			_window->render();
		}
		if (!text->isTrackingScrollBar())
			_vm->_wm->setScrollingWidget(nullptr);
		break;
	}
}

void Score::step() {
	if (_playState == kPlayStopped)
		return;

	trackFieldScrollBar();

	if (_playState == kPlayPaused)
		return;

	bool hasJump = (_nextFrame != 0) || _window->hasPendingMovieSwitch();

	_fieldsRedrawn |= syncFieldFocus();

	// The projectors stay in a loop while the mouse button is held down in the
	// scroll bar of a field, also if the field can't be edited
	Graphics::MacWidget *scrolling = _vm->_wm->getScrollingWidget();
	if (!hasJump && !_window->frozenLingoStateCount() && _movie->_inputEventQueue.empty() &&
			(g_director->isTrackingFieldClick() || (scrolling && scrolling->isTrackingScrollBar()))) {
		// Only draw the selection
		redrawActiveField();
		return;
	}

	if (_haveInteractivity && !hasJump) {
		_movie->applyPendingDrag();
		if (!_window->frozenLingoStateCount())
			WindowXObj::processEvents();
		// Before D7 the stage's queue is sent after its frame instead, from
		// DirectorEngine::run(), so a click waiting on the stage comes after
		// the stage's exitFrame and enterFrame (T_MIAW03 in real D4, D5 and
		// D6). D7 sends every window's queue after each movie's frame, from
		// there as well (T_MIAW03 in real D7).
		if (_version < kFileVer700 && _window != g_director->getStage())
			processQueuedInput();
		if (_version >= kFileVer300 && !_window->_newMovieStarted && _playState != kPlayStopped) {
			// Like input events, idle is only sent when no Lingo is mid-execution,
			// in this window or any other one (Gus Goes to the Megarific Museum
			// jumps to another area from the idle handler of the stage).
			// Otherwise a handler frozen by "go" (e.g. one called from idle itself)
			// can be overtaken by a re-entrant idle before it resumes.
			//
			// From D4 on, the projectors send idle and then poll the frame
			// timer. A "go" from idle restarts that timer before drawing the
			// new frame, so when the drawing outlasts the tempo, the poll that
			// follows exits the frame before idle runs again. Here the go is
			// only carried out by update(), after which the next step would
			// send idle first. So after a go from idle, skip that idle if the
			// frame time is up. (The D3 Mac projector restarts the timer after
			// drawing, and the D3 Windows one is handled by _skipIdle.)
			// The Daedalus Encounter relies on this: at Door C, idle keeps
			// going to the "Thrust" frame, a tempo 60 frame whose exitFrame
			// starts the puzzle and stops the idle loop.
			bool pollFirst = _idleWentToFrame && g_system->getMillis() >= _nextFrameTime;
			_idleWentToFrame = false;
			// In D7, the frame step returns at once while a "delay" runs, before
			// it sends idle (checked in DIRAPI.DLL 7.0.2).
			// The pass that finds the delay over goes on to the next frame,
			// so no idle is sent then either.
			bool delayed = delayBlocksIdle() && _nextFrameDelay;
			if (!_skipIdle && !g_lingo->isHandlerUnfinished() && !pollFirst && !delayed) {
				_movie->processEvent(kEventIdle);
				_idleWentToFrame = goFromIdleRestartsTimer() && _nextFrame != 0 && !_window->hasPendingMovieSwitch();
			}

			if (_version >= kFileVer600) {
				// D7 sends mouseWithin once for each frame, after the first idle
				if (_movie->_currentHoveredSpriteId && !(_version >= kFileVer700 && _mouseWithinSent)) {
					_mouseWithinSent = true;
					_movie->processEvent(kEventMouseWithin, _movie->_currentHoveredSpriteId);
				}

				_soundManager->processCuePoints();
			} else 	if (_version >= kFileVer500) {
				// In D5, these events are only generated if a mouse button is pressed
				bool isButtonDown = !Director::DT::isMouseInputIgnored() && (g_system->getEventManager()->getButtonState() != 0);
				if (_movie->_currentHoveredSpriteId && isButtonDown) {
					_movie->processEvent(kEventMouseWithin, _movie->_currentHoveredSpriteId);
				}
			}
		}
	}

	update();

	// After enterFrame, and not inside a handler that went to a frame
	if (!_window->frozenLingoStateCount() && !_nextFrame && !_window->hasPendingMovieSwitch() && _playState != kPlayStopped)
		autoFocusField();

	if (debugChannelSet(-1, kDebugFewFramesOnly) || debugChannelSet(-1, kDebugScreenshot)) {
		warning("Score::startLoop(): ran frame %0d", _vm->_framesRan);
		_vm->_framesRan++;
	}

	if (debugChannelSet(-1, kDebugFewFramesOnly) && _vm->_framesRan > kFewFamesMaxCounter) {
		warning("Score::startLoop(): exiting due to debug few frames only");
		_playState = kPlayStopped;
		return;
	}

	if (debugChannelSet(-1, kDebugScreenshot))
		screenShot();
}

void Score::stopPlay() {
	if (_stopPlayCalled)
		return;
	_stopPlayCalled = true;

	if (_haveInteractivity) {
		if (_version >= kFileVer300)
			_movie->processEvent(kEventStopMovie);

		// Director 7 doesn't step the actorList when a movie ends (T_PREP02)
		_lingo->executePerFrameHook(-1, 0, _version < kFileVer700);
	}
}

void Score::setDelay(uint32 ticks) {
	// While the delay runs, D4 to D6 keep calling the exitFrame handler
	// (see Score::update()). Even if the handler sets a new delay value, only
	// the first one is acknowledged. Checked in D4.
	if (!_nextFrameDelay) {
		_nextFrameDelay = g_system->getMillis() + (ticks * 1000 / 60);
		debugC(5, kDebugEvents, "Score::setDelay(): delaying %d ticks, next frame time at %d", ticks, _nextFrameDelay);
	}
}

void Score::setCurrentFrame(uint16 frameId) {
	_nextFrame = frameId;
}

bool Score::isWaitingForNextFrame() {
	bool keepWaiting = false;
	debugC(8, kDebugEvents, "Score::isWaitingForNextFrame(): nextFrameTime: %d, time: %d, sound: %d, click: %d, video: %d", _nextFrameTime, g_system->getMillis(false), _waitForChannel, _waitForClick, _waitForVideoChannel);

	bool goingTo = _nextFrame && _nextFrame != _curFrameNumber;

	// In D2 to D7, "go" to a frame in the same movie returns to the handler
	// without waiting for the frame timer; it restarts the timer instead.
	// The tempo only paces the playback head while no Lingo runs. So a
	// handler that loops on "go" (e.g. "repeat while the mouseDown") runs as
	// fast as frames can be drawn. The Daedalus Encounter's planets puzzle
	// relies on this: dragging the sun moves the planet 1 degree per loop
	// pass, on frames with a tempo of 4 fps. Not gated: every version this
	// was checked in (D2 Warlock, D3 Mac and Windows, D4 to D6, D7 DIRAPI)
	// behaves the same.
	bool goFromFrozenHandler = _nextFrame &&
		_window->frozenLingoStateCount() > 0 &&
		!_window->hasPendingMovieSwitch();

	if (_waitForChannel) {
		if (_waitForChannelCue != 0 && _waitForChannelCue != -2) {
			 // -1: next, -2: end, else specific cue point
			 warning("STUB: Implement waiting for sound channel %d cue point %d", _waitForChannel, _waitForChannelCue);
		}

		if (_soundManager->isChannelActive(_waitForChannel) && !goingTo) {
			keepWaiting = true;
		} else {
			_waitForChannel = 0;
		}
	} else if (_waitForClick) {
		if (!goingTo) {
			if (g_system->getMillis() >= _nextFrameTime + 1000) {
				_waitForClickCursor = !_waitForClickCursor;
				renderCursor(_movie->getWindow()->getMousePos());
				_nextFrameTime = g_system->getMillis();
			}
			keepWaiting = true;
		}
	} else if (_waitForVideoChannel) {
		Channel *movieChannel = _channels[_waitForVideoChannel];
		// A D7 movie can stay at its end with its movieRate still 1
		CastMember *movieCast = movieChannel->_sprite ? movieChannel->_sprite->_cast : nullptr;
		bool heldAtEnd = movieCast && movieCast->_type == kCastDigitalVideo &&
			((DigitalVideoCastMember *)movieCast)->isHeldAtEnd();
		if (movieChannel->isActiveVideo() && movieChannel->_movieRate != 0.0 && !heldAtEnd && !goingTo) {
			keepWaiting = true;
		} else {
			_waitForVideoChannel = 0;
		}
	} else if (g_system->getMillis() < _nextFrameTime && !goFromFrozenHandler) {
		keepWaiting = true;
	}

	if (!keepWaiting) {
		debugC(8, kDebugEvents, "Score::isWaitingForNextFrame(): end of wait cycle");
	}
	return keepWaiting;
}

// How long the main loop can sleep before this score needs attention again. It
// must not sleep past the time of the next frame: Director keeps its tempo
// almost exactly (60 frames at 60 fps take 65 ticks in D4).
uint32 Score::getIdleSleep() const {
	const uint32 kMaxSleep = 10;
	if (_playState != kPlayStarted || _window->_playbackPaused || _nextFrameDelay ||
			_waitForChannel || _waitForClick || _waitForVideoChannel)
		return kMaxSleep;

	// Not recorded, as it only decides how long to sleep
	int32 left = (int32)(_nextFrameTime - g_system->getMillis(true));
	return CLIP<int32>(left, 1, kMaxSleep);
}

void Score::updateCurrentFrame() {
	_framePaletteHold = kNotHeld;
	uint32 nextFrameNumberToLoad = _curFrameNumber;
	bool jumping = _nextFrame != 0;

	if (!_window->_playbackPaused) {
		if (_nextFrame) {
			// With the advent of demand loading frames and due to partial updates, we rebuild our channel data
			// when jumping.
			nextFrameNumberToLoad = _nextFrame;
		} else if (!_window->_newMovieStarted) {
			nextFrameNumberToLoad = (_curFrameNumber+1);

			// Stepping to the next frame counts as activity with the
			// timeoutPlay on, but a "go" does not (T_TMOT01). I Spy Spooky
			// Mansion waits for a timeout while it loops in a frame.
			if (_movie->_timeOutPlay && _movie->getScore() == this)
				_movie->_lastTimeOut = _vm->getMacTicks();
		}
	}

	// whether this frame is held by an explicit jump (go the frame), which
	// film loops treat differently from a natural single-frame loop
	_frameHeldByJump = (_nextFrame != 0);

	_nextFrame = 0;
	_window->_skipFrameAdvance = false;

	if (nextFrameNumberToLoad >= getFramesNum()) {
		Window *window = _vm->getCurrentWindow();
		// reached the end of the movie
		if (!window->_movieStack.empty()) {
			MovieReference ref = window->_movieStack.back();
			window->_movieStack.pop_back();
			if (!ref.movie.empty()) {
				_playState = kPlayStopped;
				window->setNextMovie(ref.movie);
				window->_nextMovie.frameI = ref.frameI;
				return;
			}
			if (window->getLingoPlayState()) {
				window->requeueLingoPlayState();
			}
			nextFrameNumberToLoad = ref.frameI;
		} else {
			if (debugChannelSet(-1, kDebugNoLoop) || window->_isVideoWorksPlayer || window->isPlayingMovieList()) {
				_playState = kPlayStopped;
				processFrozenScripts();
				return;
			}

			nextFrameNumberToLoad = 1;
		}
		jumping = true;
	}

	if (_labels != nullptr) {
		for (auto &i : *_labels) {
			if (i->number == nextFrameNumberToLoad) {
				_currentLabel = nextFrameNumberToLoad;
			}
		}
	}

	// D2-D5 rebuild the frame from the score on every jump, including a
	// jump to the current frame (e.g. "go to the frame"). D5 skips a jump to
	// the current frame while score recording is on.
	bool reloadFrame = _curFrameNumber != nextFrameNumberToLoad ||
		(jumping && jumpRebuildsFrame() && !_window->_playbackPaused && !_recording);

	_restoreScoreTempo |= jumping;

	if (reloadFrame) {
		// Cache the previous bounding box for the purposes of rollOver.
		// If the sprite is blank, D4 and below will use whatever the previous valid bounding
		// box was for rollOver testing.
		if (_version < kFileVer500) {
			for (uint ch = 0; ch < _channels.size(); ch++) {
				if (_channels[ch]->_sprite->_castId.member != 0 || _channels[ch]->_sprite->isQDShape()) {
					_channels[ch]->_rollOverBbox = _channels[ch]->getBbox();
				}
			}
		}

		// Load the current sprite information into the _currentFrame data store.
		// This copies in the frame data and updates _curFrameNumber.
		const byte oldTempo = _currentFrame->_mainChannels.scoreCachedTempo ? _currentFrameRate : 0;
		if (hasD6PuppetTempo())
			writePuppetTempo();
		loadFrame(nextFrameNumberToLoad, true);
		if (hasD6PuppetTempo())
			loadFrameTempo(jumping);
		if (jumping && isWindowsD3())
			keepTempoAfterJump(oldTempo);

		// Stepping to the next frame only copies the fields the score delta
		// changes, so Lingo changes to non-puppet sprites survive. D2-D5 do
		// this too, but when jumping (go to frame, go to the frame, looping)
		// they clear all non-puppet channels and rebuild them from the score,
		// so Lingo changes to non-puppet sprites are lost. The Daedalus
		// Encounter relies on this: after Continue from the main menu, it
		// moves the video sprite off-screen, unpuppets it, and expects the
		// "go to the frame" loop to bring it back.
		//
		// D6 keeps the fields Lingo set (auto-puppet) until the sprite span
		// ends, so it doesn't take this path.
		if (jumping && jumpRebuildsFrame()) {
			for (uint ch = 0; ch < _currentFrame->_sprites.size(); ch++) {
				Sprite *next = _currentFrame->_sprites[ch];
				next->_copyBackMask = static_cast<uint32>(-1);

				// A D2/D3 score sprite has no editable or moveable bit.
				// Only the immediate sprite scripts (editableText,
				// moveableSprite) set them, so a rebuild keeps them while
				// the channel shows the same member. Otherwise the field
				// would lose its focus and edit state on every jump
				// (Spaceship Warlock: STAMBUL/FNCOPS loops with go marker(0)).
				if (_version < kFileVer400 && ch < _channels.size()) {
					Sprite *cur = _channels[ch]->_sprite;
					if (cur->_castId.member && cur->_castId == next->_castId) {
						next->_editable |= cur->_editable;
						next->_moveable |= cur->_moveable;
					}
				}
			}
		}

		// The VideoWorks II players keep a field active for as long as its
		// channel has the editable text action and the same rect (version 3.8,
		// 0xea18; version 2.2, 0xf640; version 1.00, 0xade8). In a frame
		// without the action, the field stops being active, and the next frame
		// that has it selects the text again. The Macintosh Portable tour does
		// that after a click outside the Save button.
		if (_movie->getArchive() && _movie->getArchive()->isVideoWorks()) {
			for (uint ch = 0; ch < _currentFrame->_sprites.size() && ch < _channels.size(); ch++) {
				Sprite *cur = _channels[ch]->_sprite;
				Sprite *next = _currentFrame->_sprites[ch];
				next->_editable = cur->_editable && cur->_spriteType == kTextSprite && next->_spriteType == kTextSprite &&
					_immediateActions.getValOrDefault(next->_scriptId.member) == kActionEditableText &&
					cur->_startPoint == next->_startPoint && cur->_width == next->_width && cur->_height == next->_height;
			}
		}

		// Finally, update the channels and buffer any dirty rectangles.
		// This will ignore any channel data that is overridden with the puppet flag.
		updateSprites(kRenderModeNormal, true);
	} else if (!_window->_playbackPaused) {
		// Loading the same frame; e.g. "go to frame" in D6+.
		// This is mostly a no-op.
		if (jumping && hasD6PuppetTempo())
			loadFrameTempo(true);

		// If playback has been paused on a frame, the sprites aren't cleaned.
		updateSprites(kRenderModeNormal, true);

	}
	return;
}

bool Score::perFrameHookDue() const {
	return _haveInteractivity && !_window->_newMovieStarted && !_window->_playbackPaused &&
		_currentFrame->_mainChannels.transType == 0 && _currentFrame->_mainChannels.trans.isNull();
}

bool Score::isWindowsD3() const {
	return _version >= kFileVer300 && _version < kFileVer400 && g_director->getPlatform() == Common::kPlatformWindows;
}

// When a frame that starts now is over, at the current frame rate
uint32 Score::getFrameEndTime() const {
	const uint32 now = g_system->getMillis();
	if (isWindowsD3() && _currentFrameRate) {
		// Director 3 for Windows reads the time with GetTickCount(), which
		// moves on about every 55 ms, and lets a frame end up to 27 ms early
		// (YBR.EXE, 1160:006a). A frame at 30 fps therefore takes 55 ms, and
		// one at 10 fps 110 ms. From 36 fps the original doesn't wait at all.
		const double kTick = 1000.0 / 18.2065;
		const int duration = 1000 / _currentFrameRate;
		if (duration > 27) {
			const double ticks = floor(now / kTick) + ceil((duration - 27) / kTick);
			return MAX<uint32>(now, (uint32)ceil(ticks * kTick));
		}
	}
	if (_currentFrameRate <= 0)
		return now;
	return now + 1000.0 / (float)_currentFrameRate;
}

// The tempo of a frame without one of its own, after a jump. Director usually
// looks for the last tempo before it. Director 3 for Windows doesn't read the
// whole score to jump, but starts from the last of up to 10 snapshots before
// the target (YBR.EXE, 10f8:0000). It forgets to restore their tempo, so the
// old one stays unless the score has another between the snapshot and the
// target. Most animations of Gus Goes to Cybertown play at the 30 fps of the
// main loop because of this, not at the 60 fps set earlier in the score.
void Score::keepTempoAfterJump(byte oldTempo) {
	uint first = 0;
	for (uint frame : _tempoSnapshots) {
		if (frame > _curFrameNumber)
			break;
		first = frame;
	}

	byte tempo = oldTempo;
	for (uint frame = first + 1; frame <= _curFrameNumber && frame <= _scoreCache.size(); frame++) {
		const byte frameTempo = _scoreCache[frame - 1]->_mainChannels.tempo;
		if (frameTempo && frameTempo <= 120)
			tempo = frameTempo;
	}
	if (tempo)
		_currentFrame->_mainChannels.scoreCachedTempo = tempo;
}

void Score::updateNextFrameTime() {
	byte tempo = _currentFrame->_mainChannels.tempo;
	if (_version >= kFileVer600) {
		if (!tempo && !hasD6PuppetTempo())
			tempo = _currentFrame->_mainChannels.scoreCachedTempo;
	} else {
		// A puppetTempo is the tempo of the next frame that is drawn, even if
		// the score has one there. The rate then stays until the score or
		// Lingo sets another. A jump without a new puppetTempo goes back to the
		// last rate in the score. Measured in Director 4.0.4 and 5.0
		// (T_TMPO01). VideoWorks II has no tempo in the score, so the rate of
		// TEMPO stays until the next one.
		if (_puppetTempo)
			tempo = _puppetTempo;
		else if (!tempo && _restoreScoreTempo)
			tempo = _currentFrame->_mainChannels.scoreCachedTempo;
		_puppetTempo = 0;
		_restoreScoreTempo = false;
	}

	if (tempo) {
		if (_version < kFileVer600) {
			const bool waitForClickOnly = _version < kFileVer300;
			int maxDelay = 60;
			if (_version < kFileVer300) {
				maxDelay = 120;
			} else if (_version < kFileVer400) {
				// Director 3 has a slider that goes up to 120, but any value
				// beyond 95 gets converted into a video wait instruction.
				maxDelay = 95;
			}
			if (tempo >= 256 - maxDelay) {
				// Delay
				_nextFrameTime = g_system->getMillis() + (256 - tempo) * 1000;
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): setting _nextFrameTime to %d based on a delay of %d", _nextFrameTime, 256 - tempo);
			} else if (tempo <= 120) {
				// FPS
				_currentFrameRate = tempo;
				if (_vm->_fpsLimit)
					_currentFrameRate = MIN<uint16>(_vm->_fpsLimit, _currentFrameRate);
				_nextFrameTime = getFrameEndTime();
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): setting _nextFrameTime to %d based on a framerate of %d", _nextFrameTime, _currentFrameRate);
			} else {
				if (tempo == 128 && keyEndsClickWait() && _movie->hasQueuedClickOrKey()) {
					// A click or key that Lingo has not handled yet ends the
					// wait at once. It is still sent to Lingo afterwards.
					// This happens when a handler clicks or types (e.g.
					// through an XObject) and then does "go" to a frame that
					// waits for a click. Checked in D4 and D5 for Windows.
					debugC(5, kDebugEvents, "Score::updateNextFrameTime(): a queued click or key ends the wait for a mouse click");
				} else if (tempo == 128) {
					_waitForClick = true;
					_waitForClickCursor = false;
					renderCursor(_movie->getWindow()->getMousePos());
					debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for mouse click before next frame");
				} else if (!waitForClickOnly && tempo == 135) {
					// Wait for sound channel 1
					_waitForChannel = 1;
					debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for sound channel 1 before next frame");
				} else if (!waitForClickOnly && tempo == 134) {
					// Wait for sound channel 2
					_waitForChannel = 2;
					debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for sound channel 2 before next frame");
				} else if (!waitForClickOnly && tempo >= 136 && tempo <= 135 + _numChannelsDisplayed) {
					// Wait for a digital video in a channel to finish playing
					_waitForVideoChannel = tempo - 135;
					debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for video in channel %d before next frame", _waitForVideoChannel);
				} else {
					warning("Score::updateNextFrameTime(): Unhandled tempo instruction: %d", tempo);
				}
				_nextFrameTime = g_system->getMillis();
			}
		} else { // D6+
			int16 tempoCuePoint = _currentFrame->_mainChannels.tempoCuePoint;

			if (tempo == 255) {
				// Wait for sound channel 1
				_waitForChannel = 1;
				_waitForChannelCue = tempoCuePoint; // -1: next, -2: end, else specific cue point
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for sound channel 1, cue point %d before next frame", _waitForChannelCue);
				_nextFrameTime = g_system->getMillis();
			} else if (tempo == 254) {
				// Wait for sound channel 2
				_waitForChannel = 2;
				_waitForChannelCue = tempoCuePoint;
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for sound channel 2, cue point %d before next frame", _waitForChannelCue);
				_nextFrameTime = g_system->getMillis();
			} else if (tempo == 248 && _version < kFileVer700 && keyEndsClickWait() && _movie->hasQueuedClickOrKey()) {
				// Same as tempo 128 above. D6 and D7 end the wait in their
				// event dispatchers on the next mouseDown or keyDown, which
				// is still sent to Lingo. In Director 7 a click from before
				// the wait began does not end it.
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): a queued click or key ends the wait for a mouse click");
				_nextFrameTime = g_system->getMillis();
			} else if (tempo == 248) {
				_waitForClick = true;
				_waitForClickCursor = false;
				renderCursor(_movie->getWindow()->getMousePos());
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for mouse click before next frame");
				_nextFrameTime = g_system->getMillis();
			} else if (tempo == 247) {
				// Delay
				_nextFrameTime = g_system->getMillis() + tempoCuePoint * 1000;
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): setting _nextFrameTime to %d based on a delay of %d", _nextFrameTime, tempoCuePoint);
			} else if (tempo == kTempoFrameRateD6) {
				// FPS
				setFrameRate(tempoCuePoint);
				_nextFrameTime = getFrameEndTime();
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): setting _nextFrameTime to %d based on a framerate of %d", _nextFrameTime, _currentFrameRate);
			} else {
				// Wait for a digital video in a channel to finish playing
				_waitForVideoChannel = tempo;
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for video in channel %d before next frame", _waitForVideoChannel);
				_nextFrameTime = g_system->getMillis();
			}
		}
	} else {
		_nextFrameTime = getFrameEndTime();
	}

	if (debugChannelSet(-1, kDebugSlow))
		_nextFrameTime += 1000;
}

// Whether a click or a key ends the frame's wait for a sound or a video. In the
// Mac players of Director 3 before 3.1.3 both always do (0x3f835 in that of
// Rosetta Stone, seen there). In 3.1.3 and 4 a click does while the menu bar is
// shown, so if the movie installed a menu, and a key while the exitLock is off
// (D3.1.3 0x35e28 and 0x3603e, D4 0x48c2e and 0x48f5a; only read in the
// disassembly). Not so Director 4 and 5 for Windows (T_UPTW01).
bool Score::inputEndsSoundWait(bool isKey) const {
	if (_vm->getPlatform() != Common::kPlatformMacintosh || _version < kFileVer300 || _version >= kFileVer500)
		return false;
	if (_version < kFileVer400 && _vm->getDescriptionVersion() < 313)
		return true;
	return isKey ? !g_lingo->_exitLock : _vm->getMacWindowManager()->getMenu() != nullptr;
}

// A mouse click or a key ends the frame's wait for a click, and on the Mac
// maybe that for a sound or a video. The event is still sent to Lingo: up to
// Director 4 it only leaves the event queue in a movie without scripts.
void Score::inputEndsWait(bool isKey) {
	if (_waitForClick && (!isKey || keyEndsClickWait())) {
		_waitForClick = false;
		renderCursor(_window->getMousePos(), true);
	}
	if (inputEndsSoundWait(isKey)) {
		_waitForChannel = 0;
		_waitForVideoChannel = 0;
	}
}

// Up to Director 4 the wait in the tempo channel is part of drawing the frame,
// so an updateStage carries it out too, before it returns to Lingo. The seconds
// count from the start of the drawing. Director 5 returns at once (T_UPTW01 in
// Director 4.0.4 and 5.0 for Windows; D2 0x17ab6, D3 0x38214 and D4 0x491e2 in
// Mac players). Rosetta Stone lights a button for as long as a sound plays.
//
// Clicks and keys that come during the wait reach Lingo afterwards. They end a
// wait for a click, but not one for seconds. See inputEndsSoundWait() for the
// wait for a sound or a video.
void Score::waitInUpdateStage(uint32 startTime) {
	if (_version < kFileVer200 || _version >= kFileVer600 || _playState != kPlayStarted)
		return;

	byte tempo = _currentFrame->_mainChannels.tempo;
	if (tempo < 128)
		return;

	if (_version >= kFileVer500) {
		// Director 5 only starts the wait again. An exitFrame that does this
		// doesn't leave the frame, and is sent once more after the wait
		// (T_UPTW01 in Director 5.0; Mac D5 0x1009cb00 and 0x1008d854).
		if (!_nextFrame && !_window->hasPendingMovieSwitch()) {
			updateNextFrameTime();
			_waitRestarted = true;
		}
		return;
	}

	uint32 endTime = 0;
	int soundChannel = 0;
	int videoChannel = 0;
	bool forClick = false;
	// Director 2 only knows seconds and the wait for a click
	const int maxDelay = _version < kFileVer300 ? 127 : _version < kFileVer400 ? 95 : 60;
	if (tempo == 128)
		forClick = true;
	else if (tempo >= 256 - maxDelay)
		endTime = startTime + (256 - tempo) * 1000;
	else if (tempo == 134 || tempo == 135)
		soundChannel = 136 - tempo;
	else if (tempo >= 136 && tempo <= 135 + _numChannelsDisplayed)
		videoChannel = tempo - 135;
	else
		return;

	debugC(5, kDebugEvents, "Score::waitInUpdateStage(): tempo %d", tempo);

	const bool clickEnds = forClick || (!endTime && inputEndsSoundWait(false));
	const bool keyEnds = forClick || (!endTime && inputEndsSoundWait(true));
	bool done = _movie->hasQueuedClickOrKey(clickEnds, keyEnds);
	bool quit = false;
	uint32 blinkTime = g_system->getMillis();
	Common::Array<Common::Event> held;

	if (forClick && !done) {
		_waitForClick = true;
		_waitForClickCursor = false;
		renderCursor(_window->getMousePos());
	}

	while (!done) {
		uint32 now = g_system->getMillis();
		if (endTime && (int32)(now - endTime) >= 0)
			break;
		if (soundChannel && !_soundManager->isChannelActive(soundChannel))
			break;
		if (videoChannel) {
			Channel *channel = _channels[videoChannel];
			if (!channel->isActiveVideo() || channel->_movieRate == 0.0)
				break;
		}
		if (forClick && now - blinkTime >= 1000) {
			blinkTime = now;
			_waitForClickCursor = !_waitForClickCursor;
			renderCursor(_window->getMousePos());
		}

		Common::Event event;
		while (!done && _vm->pollModalEvent(event, quit)) {
			if (Window::isQueuedInputEvent(event)) {
				if ((clickEnds && event.type == Common::EVENT_LBUTTONDOWN) || (keyEnds && event.type == Common::EVENT_KEYDOWN))
					done = true;
				// Only the last of several moves matters
				if (event.type == Common::EVENT_MOUSEMOVE && !held.empty() && held.back().type == Common::EVENT_MOUSEMOVE)
					held.back() = event;
				else
					held.push_back(event);
			} else {
				_vm->getMacWindowManager()->processEvent(event);
			}
		}
		if (quit)
			break;

		if (_activeFade)
			_activeFade = _soundManager->fadeChannels();
		if (_movie->_videoPlayback) {
			updateWidgets(true);
			_window->render();
		}
		_vm->draw();
		_vm->delayMillis(endTime ? CLIP<int32>((int32)(endTime - g_system->getMillis()), 0, 10) : 10);
	}

	// pollEvent returns these before new ones
	for (uint i = 0; i < held.size(); i++)
		_vm->_injectedEvents.insert_at(i, held[i]);

	if (forClick && _waitForClick) {
		_waitForClick = false;
		renderCursor(_window->getMousePos(), true);
	}
}

// Up to Director 4 a go or play in a handler also carries out the wait in the
// tempo channel of the new frame, before that frame gets its enterFrame and
// before the handler goes on (T_GOFL01 in Director 4.0.4 for Windows; D3
// 0x1e83e and 0x35e74 in the Mac player of L-Zone).
void Score::waitInGo(uint32 startTime) {
	if (!_window->_goStartTick || _version < kFileVer200 || _version >= kFileVer500 || !(_waitForChannel || _waitForClick ||
			_waitForVideoChannel || _currentFrame->_mainChannels.tempo > 128))
		return;

	_waitForChannel = 0;
	_waitForVideoChannel = 0;
	_waitForClick = false;
	waitInUpdateStage(startTime);
	_nextFrameTime = g_system->getMillis();
}

// If a go or play in a handler took more than a second, Director throws away
// the mouse clicks that came in meanwhile, but not the keys: D2 0x1fe14, D3
// 0x1ea2c, D4 0x5800e, D5 0x100265a0 in Mac players, T_GOFL01 in Director
// 4.0.4 and 5.0 for Windows. The time includes loading, drawing, a transition
// and the enterFrame handlers of the new frame, and up to Director 4 the wait
// in its tempo channel. In Director 6 and 7 the clicks arrive (T_GOFL01).
void Score::finishGo() {
	const uint32 startTick = _window->_goStartTick;
	_window->_goStartTick = 0;
	if (startTick && _version < kFileVer600 && _vm->getMacTicks() - startTick > 60)
		_movie->flushClicks();
}

// Sprites with action 9 are the places where VideoWorks II shows its window.
// It looks for them after the frame's own action, which can set up the window
// (version 3.8, 0x139ea and 0x136c6).
void Score::showVideoWorksWindow() {
	if (_immediateActions.empty() || _movie->_isEmbedded || _nextFrame || _window->hasPendingMovieSwitch())
		return;

	for (uint i = 1; i < _currentFrame->_sprites.size() && i < _channels.size(); i++) {
		const Common::Rect bbox = _channels[i]->getBbox();
		if (_immediateActions.getValOrDefault(_currentFrame->_sprites[i]->_scriptId.member, kActionNormal) == kActionVideoWorksWindow && !bbox.isEmpty())
			_window->getVideoWorksWindow()->showAt(bbox);
	}
}

void Score::update() {
	if (_activeFade) {
		_activeFade = _soundManager->fadeChannels();
	}

#ifdef USE_RUFFLE
	// Flash sprites play on their own clock, also between score frames
	bool flashRedraw;
	Flash::updateScore(this, flashRedraw, !_window->frozenLingoStateCount());
	if (flashRedraw)
		_window->render();
#endif

	// Process timeout events independently of the frame delay
	if (_haveInteractivity && !_window->_playbackPaused) {
		if (_vm->getMacTicks() - _movie->_lastTimeOut >= _movie->_timeOutLength) {
			_movie->processEvent(kEventTimeout);
			_movie->_lastTimeOut = _vm->getMacTicks();
		}
	}

	// Timeout objects (D7+) belong to the stage movie
	if (_window == _vm->getStage() && _movie->getScore() == this && _playState == kPlayStarted && !_window->_playbackPaused)
		g_lingo->updateTimeoutObjects();
	g_lingo->updateSoundQueues();

	// Don't process frozen script if we use jump instructions
	// like "go to frame", or open a new movie.
	bool hasJump = (_nextFrame != 0) || _window->hasPendingMovieSwitch();
	if ((g_director->getVersion() < 400) && hasJump)
		_skipIdle = true;

	if (!debugChannelSet(-1, kDebugFast)) {
		// end update cycle if we're still waiting for the next frame
		if (isWaitingForNextFrame()) {
			if (_movie->_videoPlayback) {
				updateWidgets(true);
				_window->render();
			}
			redrawActiveField();

			if (!hasJump) {
				processFrozenScripts();
			}
			return;
		}
	}

	// For previous frame
	if (!_window->_newMovieStarted && !_window->_playbackPaused) {
		// When Lingo::func_goto* is called, _nextFrame is set
		// and _skipFrameAdvance is set to true.
		// exitFrame is not called in this case.
		//
		// In D4 and D5, while a "delay" runs, each pass of the score loop sends
		// idle and then exitFrame again, until the delay is over
		// (thousands of re-runs per second in the D4 projector). Otherwise,
		// exitFrame is only sent once per frame; pausing the movie from
		// exitFrame must not repeat it. The delay is checked after
		// exitFrame, so the pass that ends the delay sends exitFrame too.
		// D6 (T_EVNT32) and D7 check the delay first and send nothing until
		// it is over (D7 checked in DIRAPI.DLL 7.0.2).
		bool exitFrameAgain = exitFrameRepeatsDuringDelay() &&
			_nextFrameDelay && !_window->frozenLingoStateCount();
		if (_haveInteractivity && !_window->_skipFrameAdvance && (!_exitFrameCalled || exitFrameAgain)) {
			// Exit the current frame. This can include scopeless ScoreScripts.
			_waitRestarted = false;
			_movie->processEvent(kEventExitFrame);
			_exitFrameCalled = true;
			_skipIdle = false;
			showVideoWorksWindow();

			// An updateStage started the frame's wait again (D5)
			if (_waitRestarted && _playState != kPlayStopped) {
				_waitRestarted = false;
				if (_nextFrame || _window->hasPendingMovieSwitch()) {
					_waitForChannel = 0;
					_waitForVideoChannel = 0;
					_waitForClick = false;
					_nextFrameTime = g_system->getMillis();
				} else if (isWaitingForNextFrame()) {
					_exitFrameCalled = false;
					return;
				}
			}
		}
	}

	// In every projector from D3 to D7 (D7: DIRAPI.DLL), "go" clears
	// any pending delay when it enters the new frame, so a go from idle during
	// a "delay" cuts the delay short. That includes "go to the frame":
	// Director 4 re-enters the frame at once, and only then resumes the
	// handler that called go. D2 isn't checked; the clear is left ungated.
	if (_nextFrameDelay && hasJump && !_window->hasPendingMovieSwitch())
		_nextFrameDelay = 0;

	// Check for delay
	if (g_system->getMillis() < _nextFrameDelay) {
		if (_movie->_videoPlayback) {
			updateWidgets(true);
			_window->render();
		}
		redrawActiveField();

		if (!hasJump || _nextFrame == _curFrameNumber) {
			processFrozenScripts();
		}

		return;
	}
	_nextFrameDelay = 0;

	// the exitFrame event handler may have stopped this movie
	if (_playState == kPlayStopped) {
		return;
	}

	// Kill behaviors if they are going to expire next frame
	// (the first step of a movie stays in its first frame)
	if (!_window->_playbackPaused)
		killScriptInstances(_nextFrame ? _nextFrame : _window->_newMovieStarted ? _curFrameNumber : _curFrameNumber + 1);

	CastMemberID oldSound1 = _currentFrame->_mainChannels.sound1;
	CastMemberID oldSound2 = _currentFrame->_mainChannels.sound2;

	// change current frame and load frame data, if required
	// (beginSprite is sent from there, with the frame already loaded)
	_frameLoadedNotDrawn = true;
	updateCurrentFrame();

	// set the delay time/condition until the next frame
	updateNextFrameTime();

	debugC(1, kDebugEvents, "##############################");
	debugC(1, kDebugEvents, "###### Current frame: %d, time: %d", _curFrameNumber, g_system->getMillis(false));
	debugC(1, kDebugEvents, "##############################");
	g_debugger->frameHook();

	uint32 count = 0;

	if (_haveInteractivity) {
		// movie could have been stopped by a window switch or a debug flag
		if (_playState == kPlayStopped) {
			processFrozenScripts();
			return;
		}

		count = _window->frozenLingoStateCount();

		// Director 4 and below will allow infinite recursion via the perFrameHook.
		if (_version < kFileVer500) {
			// new frame, first call the perFrameHook (if one exists)
			if (!_window->_newMovieStarted && !_window->_playbackPaused) {
				// Call the perFrameHook as soon as a frame switch is done.
				// If there is a transition, the perFrameHook is called
				// after each transition subframe instead of here.
				if (_currentFrame->_mainChannels.transType == 0 && _currentFrame->_mainChannels.trans.isNull()) {
					_lingo->executePerFrameHook(_curFrameNumber, 0);
				}
			}
			if (_window->frozenLingoStateCount() > count)
				return;
		}

		// Check to see if we've hit the recursion limit
		if (hasGoNestingLimit() && _window->frozenLingoRecursionCount() >= 2) {
			debugC(1, kDebugEvents, "Score::update(): hitting D4 recursion depth limit, defrosting");
			processFrozenScripts(true);
			return;
		} else if (_window->frozenLingoStateCount() >= 64) {
			warning("Score::update(): Stopping runaway script recursion. By this point D3 will have run out of stack space");
			processFrozenScripts();
			return;
		}

		_frameSteps++;

		// Director 5 and above actually check for recursion for the perFrameHook.
		if (_version >= kFileVer500) {
			// new frame, first call the perFrameHook (if one exists)
			// Call the perFrameHook as soon as a frame switch is done.
			// If there is a transition, the perFrameHook is called
			// after each transition subframe instead of here.
			//
			// This also sends stepFrame message to actorList
			if (perFrameHookDue() && !_perFrameHookSent)
				_lingo->executePerFrameHook(_curFrameNumber, 0);
			_perFrameHookSent = false;
			if (_window->frozenLingoStateCount() > count)
				return;
		}

		if (_version >= kFileVer600) {
			bool prevDis = _disableGoPlayUpdateStage;
			bool prevSending = _sendingBeginOrPrepare;
			_disableGoPlayUpdateStage = true;
			_sendingBeginOrPrepare = true;

			_mouseWithinSent = false;
			dropLostFieldFocus();
			// The first frame of a D7 movie got it before startMovie
			if (_preparedFrame != _curFrameNumber)
				_movie->broadcastEvent(kEventPrepareFrame);
			_preparedFrame = 0;

			_disableGoPlayUpdateStage = prevDis;
			_sendingBeginOrPrepare = prevSending;
		}
	}

	bool sound1Changed = true;
	bool sound2Changed = true;

	if (_version >= kFileVer500 && !_firstRun) {
		// We check if the sound channels have changed, and only restart
		// the sound if they have. Even if the sound was stopped
		//
		// We need to check _firstRun, because we come here with the
		// first frame already loaded.
		sound1Changed = oldSound1 != _currentFrame->_mainChannels.sound1;
		sound2Changed = oldSound2 != _currentFrame->_mainChannels.sound2;
	}

	_firstRun = false;

	// Force cursor update if a new movie's started.
	if (_window->_newMovieStarted)
		renderCursor(_movie->getWindow()->getMousePos(), true);

	_window->_newMovieStarted = false;

	if (!_haveInteractivity)
		return;

	const uint32 drawTime = g_system->getMillis();
	// Window is drawn between the prepareFrame and enterFrame events (Lingo in a Nutshell, p.100)
	renderFrame(_curFrameNumber, kRenderModeNormal, sound1Changed, sound2Changed);

	// A linked movie in this frame told this one to go to another movie
	if (_playState == kPlayStopped && _window->hasPendingMovieSwitch())
		return;

	waitInGo(drawTime);

	// then call the stepMovie hook (if one exists)
	// D4 and above only call it if _allowOutdatedLingo is enabled.
	count = _window->frozenLingoStateCount();
	if (!_window->_playbackPaused && (_version < kFileVer400 || _movie->_allowOutdatedLingo)) {
		_movie->processEvent(kEventStepMovie);
	}
	// If this stepMovie call is frozen, drop the next enterFrame event
	if (_window->frozenLingoStateCount() > count)
		return;

	// If we've hit the recursion limit, don't enterFrame
	if (hasGoNestingLimit() && _window->frozenLingoRecursionCount() >= 2) {
		debugC(1, kDebugEvents, "Score::update: exiting early due to recursion depth limit");
		return;
	}

	// then call the enterFrame hook (if one exists)
	count = _window->frozenLingoStateCount();
	if (!_window->_playbackPaused) {
		_exitFrameCalled = false;
		if (_version >= kFileVer400) {
			_movie->processEvent(kEventEnterFrame);
			// A go to movie in a startMovie handler: the first frame of the
			// new movie gets enterFrame twice in Director 7, as the frame
			// that a go to frame in startMovie leads to (T_PREP02)
			if (_window->_goMovieFromStartMovie) {
				_window->_goMovieFromStartMovie = false;
				if (startMovieGoRepeatsEnterFrame() && _window->frozenLingoStateCount() <= count)
					_movie->processEvent(kEventEnterFrame);
			}
		}
	}
	if (_window->frozenLingoStateCount() > count)
		return;

	// then execute any immediate scripts, i.e. handlers attached to sprites
	count = _window->frozenLingoStateCount();
	_lingo->executeImmediateScripts(_currentFrame);
	if (_window->frozenLingoStateCount() > count)
		return;

	if (!_nextFrame && !_window->hasPendingMovieSwitch())
		finishGo();

	// Attempt to thaw and continue any frozen execution after startMovie and enterFrame.
	// If they don't complete (i.e. another freezing event like a "go to frame"),
	// force another cycle of Score::update().
	if (!_nextFrame && !_window->hasPendingMovieSwitch() && !processFrozenScripts())
		return;

	// TODO Director 6 - another order
}

// Before D6, the left, top, right and bottom of a sprite that Lingo moves
// or resizes will only return the new values once the sprite is drawn again.
// In D6, they give the new values at once, between the loading of a frame
// and its drawing, and in D7 while beginSprite or prepareFrame are sent.
bool Score::spriteRectsFollowLingo() {
	if (g_director->getVersion() >= 700)
		return _sendingBeginOrPrepare;
	if (g_director->getVersion() >= 600)
		return _frameLoadedNotDrawn;
	return false;
}

void Score::renderFrame(uint16 frameId, RenderMode mode, bool sound1Changed, bool sound2Changed) {
	// An embedded movie only refreshes its own channels for the host to
	// composite via getSubChannels(); it must never touch the shared window.
	if (_movie->_isEmbedded) {
		updateSprites(mode);
		return;
	}

	uint32 start = g_system->getMillis(false);
	// Force cursor update if a new movie's started.
	if (_window->_newMovieStarted)
		renderCursor(_movie->getWindow()->getMousePos(), true);

	// If we have transitions, sounds start in parallel
	playSoundChannel(false, sound1Changed, sound2Changed);

	// Entering the last frame of the score while locked leaves no
	// transition pending in the D5 projector: the frame loader then takes
	// the pending flag from a score field that the stage leaves at 0. The
	// D6 projector does the same; in D7 the unlock plays the transition of
	// the last frame as of any other (T_LOCK01).
	_frameDrawPending = _window->_updateLock && (frameId + 1 < _numFrames || _version >= kFileVer700);
	if (_window->_updateLock) {
		// The D5 projector skips the whole frame draw while the stage is
		// locked, transition included. The frame stays
		// pending for the unlock to draw.
		updateSprites(mode);
		incrementFilmLoops();
		_skipTransition = false;
	} else if (_skipTransition) {
		// Without a fade, but the first frame of the first movie is shown in
		// the palette of its palette channel, also when the movie stays there
		// (T_TSHD01 held in frame 1 in Director 4 for the Mac)
		setLastPalette();
		if (scorePaletteActive() && !_currentFrame->_mainChannels.palette.paletteId.isNull() && !_vm->_lastPalette.isNull())
			_vm->setPalette(_vm->_lastPalette);
		getFirstPalette();
		updateSprites(kRenderForceUpdate);
		incrementFilmLoops();
		_window->render();
		_skipTransition = false;
	} else if (_window->_playbackPaused) {
		updateSprites(mode);
		incrementFilmLoops();
		_window->render();
	} else if (!renderTransition(frameId, mode)) {
		bool skip = renderPrePaletteCycle(mode);
		setLastPalette();
		getFirstPalette();
		updateSprites(mode);
		incrementFilmLoops();
		_window->render();
		if (!skip)
			renderPaletteCycle(mode);
	}

	_movie->trackHiliteAfterDraw();

	playQueuedSound(); // this is currently only used in FPlayXObj

	if (_cursorDirty) {
		renderCursor(_movie->getWindow()->getMousePos(), true);
		_cursorDirty = false;
	}
	_frameLoadedNotDrawn = false;
	_perFrameHookSent = false;
	if (hasD6PuppetTempo())
		releasePuppetTempo();

	uint32 end = g_system->getMillis(false);
	debugC(5, kDebugEvents, "Score::renderFrame() finished in %d millis", end - start);
}

void Score::renderUnlockedStage() {
	// Unlocking runs the normal stage update in the D5 projector,
	// the same one that draws a new frame. A frame entered
	// while locked has not been drawn yet, so its transition plays now.
	if (_frameDrawPending) {
		_frameDrawPending = false;
		if (renderTransition(_curFrameNumber, kRenderModeNormal))
			return;
	}
	_window->render();
}

bool Score::renderTransition(uint16 frameId, RenderMode mode) {
	Frame *currentFrame = _currentFrame;
	TransParams *tp = _window->_puppetTransition;

	if (tp) {
		setLastPalette();
		getFirstPalette();
		_window->playTransition(frameId, mode, tp->duration, tp->area, tp->chunkSize, tp->type, currentFrame->_mainChannels.scoreCachedPaletteId);
		delete _window->_puppetTransition;
		_window->_puppetTransition = nullptr;
		return true;
	} else if (currentFrame->_mainChannels.transType) {
		setLastPalette();
		getFirstPalette();
		_window->playTransition(frameId, mode, currentFrame->_mainChannels.transDuration, currentFrame->_mainChannels.transArea, currentFrame->_mainChannels.transChunkSize, currentFrame->_mainChannels.transType, currentFrame->_mainChannels.scoreCachedPaletteId);
		return true;
	} else if (!currentFrame->_mainChannels.trans.isNull()) {
		CastMember *member = _movie->getCastMember(currentFrame->_mainChannels.trans);
		if (member && member->_type == kCastTransition) {
			TransitionCastMember *trans = static_cast<TransitionCastMember *>(member);
			setLastPalette();
			getFirstPalette();
			_window->playTransition(frameId, mode, trans->_durationMillis, trans->_area, trans->getPlayedChunkSize(), trans->getPlayedType(), currentFrame->_mainChannels.scoreCachedPaletteId);
			return true;
		}
	}
	return false;
}

// increment filmloops or movie cast members
void Score::incrementFilmLoops() {
	// Film loops do not advance while the movie is paused
	if (_window->_playbackPaused)
		return;

	// In D4, film loops freeze while an explicit jump holds the playhead on
	// one frame (a natural single-frame loop still advances them); D5+ always
	// animate. Movie cast members are independent and always keep running.
	bool filmLoopsFrozen = (_vm->getVersion() < 500 && _curFrameNumber == _filmLoopsLastFrame && _frameHeldByJump);
	if (!filmLoopsFrozen)
		_filmLoopsLastFrame = _curFrameNumber;

	// A linked movie ends with stopMovie when its sprite is gone
	Common::Array<CastMemberID> playing;
	for (auto &it : _channels) {
		if (it->_sprite->_cast && it->_sprite->_cast->_type == kCastMovie)
			playing.push_back(it->_sprite->_castId);
	}
	for (auto &id : _linkedMoviesPlaying) {
		bool found = false;
		for (auto &it : playing)
			found |= it == id;
		CastMember *member = found ? nullptr : _movie->getCastMember(id);
		if (member && member->_type == kCastMovie)
			((MovieCastMember *)member)->stop();
	}
	_linkedMoviesPlaying = playing;

	for (auto &it : _channels) {
		if (!it->_sprite->_cast)
			continue;
		CastType type = it->_sprite->_cast->_type;

		if (type == kCastMovie) {
			// A movie cast member steps its own embedded score like a normal
			// movie, not the film loop flipbook.
			((MovieCastMember *)it->_sprite->_cast)->update();
		} else if (type == kCastFilmLoop && !filmLoopsFrozen) {
			FilmLoopCastMember *fl = ((FilmLoopCastMember *)it->_sprite->_cast);
			if (fl->_score && !fl->_score->_scoreCache.empty()) {
				// scoreCache is 0-indexed, the regular frame loader is 1-indexed
				if (fl->_looping) {
					it->_filmLoopFrame += 1;
					if (it->_filmLoopFrame > fl->_score->_scoreCache.size())
						it->_filmLoopFrame = 1;
				} else if (it->_filmLoopFrame < fl->_score->_scoreCache.size()) {
					it->_filmLoopFrame += 1;
				}
			} else {
				warning("Score::incrementFilmLoops(): invalid film loop in castId %s", it->_sprite->_castId.asString().c_str());
			}
		}
	}
}

void Score::updateSprites(RenderMode mode, bool withClean) {
	if (_window->_newMovieStarted)
		mode = kRenderForceUpdate;

	debugC(5, kDebugImages, "Score::updateSprites(): starting render cycle, mode %d", mode);

	notifyVideosOfUpdate();

	_movie->_videoPlayback = false;

	_movie->_currentKeyDownCastID = CastMemberID();
	_movie->_currentKeyDownSpriteScriptID = CastMemberID();
	_movie->_currentKeyDownSpriteImmediate = false;

	// A cast member's modified state is cleared by the first channel that
	// recreates its widget (a bitmap also forgets a palette change once it
	// has been redithered), so decide for every channel before any of them
	// redraws, or only the first sprite showing the member gets updated.
	Common::Array<bool> memberModified = modifiedMembers();

	syncFieldFocus();

	for (uint16 i = 0; i < _channels.size(); i++) {
		Channel *channel = _channels[i];
		Sprite *currentSprite = channel->_sprite;
		Sprite *nextSprite = _currentFrame->_sprites[i];

		if (currentSprite->_cast && currentSprite->_cast->_type == kCastDigitalVideo)
			((DigitalVideoCastMember *)currentSprite->_cast)->startPendingVideo();

		// The sprite is drawn now: Lingo reads its new rect from here on
		channel->_hasLingoBbox = false;

		// widget content has changed and needs a redraw.
		// this doesn't include changes in dimension or position!
		bool widgetRedrawn = channel->updateWidget();

		if (withClean)
			channel->updateDragPosition(nextSprite);

		if (channel->isActiveVideo()) {
			channel->updateVideoTime();
			_movie->_videoPlayback = true;
		}

		if (channel->isDirty(nextSprite) || memberModified[i] || widgetRedrawn || mode == kRenderForceUpdate) {
			// Only clean out the channel if we're moving to a different frame.
			// Otherwise (e.g. while paused) still rebuild the widget of a
			// modified member, such as a text member whose text Lingo set
			// (The Apartment, PopUp Menus).
			// An earlier channel showing the same text has already cleared
			// the modified state. Set it again, or this channel keeps its
			// old widget (T_TINK03).
			if (memberModified[i] && hasTextCastMember(currentSprite) &&
					(currentSprite->_puppet || (nextSprite && nextSprite->_castId == currentSprite->_castId)))
				currentSprite->_cast->setModified(true);
			if (withClean)
				channel->setClean(nextSprite);
			else if (memberModified[i])
				channel->replaceWidget();
			bool invalidCastMember = currentSprite ? (currentSprite->_spriteType == kCastMemberSprite && currentSprite->_cast == nullptr) : false;
			// Check again to see if a video has just been started by setClean.
			if (channel->isActiveVideo())
				_movie->_videoPlayback = true;

			// flag channel for drawing
			channel->setNeedsDraw();

			if (currentSprite) {
				Common::Rect bbox = channel->getBbox();
				debugC(5, kDebugImages,
					"Score::updateSprites(): CH: %-3d castId: %s invalid: %d [ink: %d, puppet: %d, moveable: %d, trails: %d, visible: %d] [bbox: %d,%d,%d,%d] [type: %d fg: %d bg: %d] [script: %s]",
					i, currentSprite->_castId.asString().c_str(), invalidCastMember,
					currentSprite->_ink, currentSprite->_puppet, currentSprite->_moveable,
					currentSprite->_trails, channel->_visible,
					PRINT_RECT(bbox), currentSprite->_spriteType, currentSprite->_foreColor, currentSprite->_backColor,
					currentSprite->_scriptId.asString().c_str());
			} else {
				debugC(5, kDebugImages, "Score::updateSprites(): CH: %-3d: No sprite", i);
			}
		} else {
			channel->setClean(nextSprite, true);
		}

		// update editable text channel after we render the sprites. because for the current frame, we may get those sprites only when we finished rendering
		// (because we are creating widgets and setting active state when we rendering sprites)
		if (channel->isActiveText())
			_movie->_currentEditableTextChannel = i;
	}

	// D6 sends stepFrame to the actorList before beginSprite; D7 after it.
	if (_version >= kFileVer600 && _version < kFileVer700 && withClean && _frameLoadedNotDrawn && perFrameHookDue()) {
		_perFrameHookSent = true;
		_lingo->executePerFrameHook(_curFrameNumber, 0);
	}

	createScriptInstances(_curFrameNumber);

	// We've updated the channels from the frame, reset the copyback mask so that e.g.
	// disabling the puppet flag copies all the data as expected.
	for (auto &it : _currentFrame->_sprites) {
		it->_copyBackMask = static_cast<uint32>(kSCBNoMask);
	}
}

// The number of steps, of one tick each, in a palette fade that takes place
// between two frames
int Score::getPaletteFadeFrames() const {
	const PaletteInfo &palette = _currentFrame->_mainChannels.palette;
	int frameRate = CLIP<int>(palette.speed, 1, 30);

	if (debugChannelSet(-1, kDebugFast))
		frameRate = 30;

	if (_vm->_fpsLimit)
		frameRate = MIN((int)_vm->_fpsLimit, frameRate);

	if (_version >= kFileVer500)
		return kFadeColorFramesD5[frameRate - 1];

	// The Mac players take ten steps for each unit below 30, and half as many
	// for each part of a fade through black or white. They have no timer, but
	// every step waits for the screen refresh.
	if (_vm->getPlatform() == Common::kPlatformMacintosh) {
		int steps = (30 - frameRate) * 10;
		if (!palette.normal)
			steps /= 2;
		return MAX(steps, 1);
	}

	return kFadeColorFrames[frameRate - 1];
}

// The palette in the middle of a fade through black or white
const byte *Score::getPlainFadePalette() const {
	const PaletteInfo &palette = _currentFrame->_mainChannels.palette;
	if (!palette.fadeToBlack && !palette.fadeToWhite)
		return nullptr;

	// The D2 to D4 players for the Mac give every entry the same colour
	if (_version < kFileVer500 && _vm->getPlatform() == Common::kPlatformMacintosh) {
		static byte plain[768];
		memset(plain, palette.fadeToBlack ? 0x00 : 0xff, sizeof(plain));
		return plain;
	}

	// Otherwise entry 0 stays white in a fade to black, and entry 255 black
	// in a fade to white
	return palette.fadeToBlack ? kBlackPalette : kWhitePalette;
}

bool Score::renderPrePaletteCycle(RenderMode mode) {
	if (!scorePaletteActive())
		return false;

	// Skip this if we don't have a palette instruction
	CastMemberID currentPalette = _currentFrame->_mainChannels.palette.paletteId;
	if (currentPalette.isNull())
		return false;

	if (!_currentFrame->_mainChannels.palette.colorCycling &&
		!_currentFrame->_mainChannels.palette.overTime) {

		int frameDelay = 1000 / 60;
		int fadeFrames = getPaletteFadeFrames();
		byte calcPal[768];

		// Copy the current palette into the snapshot buffer
		memset(_paletteSnapshotBuffer, 0, 768);
		memcpy(_paletteSnapshotBuffer, _vm->getPalette(), _vm->getPaletteColorCount() * 3);
		PaletteV4 *destPal = _vm->getPalette(currentPalette);
		if (!destPal) {
			warning("Unable to fetch palette %s", currentPalette.asString().c_str());
			return false;
		}
		_vm->updateScreenDepth(destPal);

		if (_currentFrame->_mainChannels.palette.normal) {
			// If the target palette ID is the same as the previous palette ID,
			// a normal fade is a no-op.
			if (_currentFrame->_mainChannels.palette.paletteId == _vm->_lastPalette) {
				return false;
			}

			// For fade palette transitions, the whole fade happens with
			// the previous frame's layout.
			debugC(2, kDebugImages, "Score::renderPrePaletteCycle(): fading palette to %s over %d frames", currentPalette.asString().c_str(), fadeFrames);
			for (int i = 0; i < fadeFrames; i++) {
				uint32 startTime = g_system->getMillis();
				lerpPalette(
					calcPal,
					_paletteSnapshotBuffer, 256,
					destPal->palette, destPal->length,
					i + 1,
					fadeFrames
				);
				_vm->setPalette(calcPal, 256);
				_vm->draw();
				if (_activeFade) {
					_activeFade = _soundManager->fadeChannels();
				}
				// On click, stop loop and reset palette
				if (_vm->processSysEvents(true)) {
					debugC(2, kDebugImages, "Score::renderPrePaletteCycle(): interrupted, setting palette to %s", currentPalette.asString().c_str());
					_vm->setPalette(currentPalette);
					return true;
				}
				uint32 endTime = g_system->getMillis();
				int diff = (int)frameDelay - (int)(endTime - startTime);
				_vm->delayMillis(MAX(0, diff));
			}

		} else {
			// For fade to black and fade to white palette transitions,
			// the first half happens with the previous frame's layout.

			const byte *fadePal = getPlainFadePalette();
			if (!fadePal)
				return false; // Shouldn't reach here
			debugC(2, kDebugImages, "Score::renderPrePaletteCycle(): fading palette to %s over %d frames", _currentFrame->_mainChannels.palette.fadeToBlack ? "black" : "white", fadeFrames);

			for (int i = 0; i < fadeFrames; i++) {
				uint32 startTime = g_system->getMillis();
				lerpPalette(
					calcPal,
					_paletteSnapshotBuffer, 256,
					fadePal, 256,
					i + 1,
					fadeFrames
				);
				_vm->setPalette(calcPal, 256);
				_vm->draw();
				if (_activeFade) {
					_activeFade = _soundManager->fadeChannels();
				}
				// On click, stop loop and reset palette
				if (_vm->processSysEvents(true)) {
					debugC(2, kDebugImages, "Score::renderPrePaletteCycle(): interrupted, setting palette to %s", currentPalette.asString().c_str());
					_vm->setPalette(currentPalette);
					return true;
				}
				uint32 endTime = g_system->getMillis();
				int diff = (int)frameDelay - (int)(endTime - startTime);
				_vm->delayMillis(MAX(0, diff));
			}

			// The new frame is drawn while everything is black or white,
			// so match its colours to the palette it will be shown in
			_vm->setLookupPalette(destPal->palette, destPal->length);
		}
	}
	return false;
}

void Score::setLastPalette() {
	if (!scorePaletteActive())
		return;

	bool isCachedPalette = false;
	CastMemberID currentPalette = _currentFrame->_mainChannels.palette.paletteId;
	// Director allows you to use palette IDs for cast members
	// that have long since been erased. Check all of them.
	if (!_vm->hasPalette(currentPalette))
		currentPalette = CastMemberID();
	// Palette not specified in the frame
	if (currentPalette.isNull()) {
		// Use the score cached palette ID
		isCachedPalette = true;
		currentPalette = _currentFrame->_mainChannels.scoreCachedPaletteId;
		if (!_vm->hasPalette(currentPalette))
			currentPalette = CastMemberID();
		// The cached ID is created before the cast gets loaded; if it's zero,
		// this corresponds to the movie default palette.
		if (currentPalette.isNull()) {
			currentPalette = _vm->getCurrentMovie()->_defaultPalette;
		}
		// If for whatever reason this doesn't resolve, abort.
		if (currentPalette.isNull())
			return;
	}

	// If the palette is defined in the frame and doesn't match
	// the current one, set it
	bool paletteChanged = (currentPalette != _vm->_lastPalette) && (!currentPalette.isNull());
	if (paletteChanged) {
		debugC(2, kDebugImages, "Score::setLastPalette(): palette changed to %s, from %s", currentPalette.asString().c_str(), isCachedPalette ? "cache" :"frame");
		_vm->_lastPalette = currentPalette;
		_paletteTransitionIndex = 0;

		// Switch to a new palette immediately if:
		// - this is color cycling mode, or
		// - the cached palette ID is different (i.e. we jumped in the score)
		if (_currentFrame->_mainChannels.palette.colorCycling || isCachedPalette)
			_vm->setPalette(_vm->_lastPalette);
	}

}

bool Score::isPaletteColorCycling() {
	return _currentFrame->_mainChannels.palette.colorCycling;
}

void Score::renderPaletteCycle(RenderMode mode) {
	if (!scorePaletteActive())
		return;

	// If the palette is defined in the frame and doesn't match
	// the current one, set it
	CastMemberID currentPalette = _currentFrame->_mainChannels.palette.paletteId;
	if (currentPalette.isNull())
		return;

	// For palette cycling, the only thing that is checked is if
	// the palette ID is the same. Different cycling configs with
	// the same palette ID will persist any mutated state.
	// e.g. if you use overTime to cycle the palette partially
	// through a cycle, then switch to doing a full color cycle
	// on the same palette, it will not reset and the weird
	// offset will remain.

	// Cycle speed in FPS
	int speed = _currentFrame->_mainChannels.palette.speed;
	if (speed == 0)
		return;

	if (_currentFrame->_mainChannels.palette.colorCycling) {
		// Cycle the colors of a chosen palette. The first and the last entry
		// of the palette, white and black, always stay in place.
		int firstColor = MAX<int>(_currentFrame->_mainChannels.palette.firstColor, 1);
		int lastColor = MIN<int>(_currentFrame->_mainChannels.palette.lastColor, 254);
		bool autoReverse = _currentFrame->_mainChannels.palette.autoReverse;

		// With auto reverse the direction changes after one step less than it
		// takes to get back to the start
		int turnSteps = lastColor - firstColor;
		if (turnSteps < 1)
			return;

		if (_currentFrame->_mainChannels.palette.overTime) {
			// Do a single color step in one frame transition
			debugC(2, kDebugImages, "Score::renderPaletteCycle(): color cycle palette %s, from colors %d to %d, by 1 frame", currentPalette.asString().c_str(), firstColor, lastColor);
			_vm->shiftPalette(firstColor, lastColor, !(autoReverse && (_paletteTransitionIndex / turnSteps) % 2));
			_paletteTransitionIndex++;
			// It starts again, forwards, after the given number of frames
			if (_paletteTransitionIndex >= _currentFrame->_mainChannels.palette.frameCount)
				_paletteTransitionIndex = 0;
			_vm->draw();
		} else {
			// Short circuit for few frames renderer
			if (debugChannelSet(-1, kDebugFast)) {
				_vm->setPalette(currentPalette);
				return;
			}

			// Do a full color cycle in one frame transition. The original
			// waits 30 - speed ticks after every step but the last. At full
			// speed a step still takes a tick (a screen refresh on the Mac).
			// This doesn't depend on the speed of the computer, so
			// _fpsLimit does not apply.
			int steps = (autoReverse ? 2 * turnSteps : turnSteps + 1) * _currentFrame->_mainChannels.palette.cycleCount;
			int ticks = MAX(30 - speed, 1);
			debugC(2, kDebugImages, "Score::renderPaletteCycle(): color cycle palette %s, from colors %d to %d, %d steps of %d ticks", currentPalette.asString().c_str(), firstColor, lastColor, steps, ticks);
			uint32 startTime = g_system->getMillis();
			for (int i = 0; i < steps; i++) {
				_vm->shiftPalette(firstColor, lastColor, !(autoReverse && (i / turnSteps) % 2));
				_vm->draw();
				if (_activeFade) {
					_activeFade = _soundManager->fadeChannels();
				}
				if (i == steps - 1)
					break;
				// On click, stop loop and reset palette
				if (_vm->processSysEvents(true)) {
					_vm->setPalette(currentPalette);
					return;
				}
				int diff = (int)(startTime + (uint32)(i + 1) * ticks * 1000 / 60 - g_system->getMillis());
				_vm->delayMillis(MAX(0, diff));
			}
		}
	} else {
		// Transition from the current palette to a new palette
		PaletteV4 *destPal = _vm->getPalette(currentPalette);
		if (!destPal) {
			warning("Score::renderPaletteCycle(): no match for palette id %s", currentPalette.asString().c_str());
			return;
		}
		_vm->updateScreenDepth(destPal);
		int frameCount = _currentFrame->_mainChannels.palette.frameCount;
		byte calcPal[768];

		if (_currentFrame->_mainChannels.palette.overTime) {
			// Transition over a series of frames
			if (_paletteTransitionIndex == 0) {
				// Copy the current palette into the snapshot buffer
				memset(_paletteSnapshotBuffer, 0, 768);
				memcpy(_paletteSnapshotBuffer, _vm->getPalette(), _vm->getPaletteColorCount() * 3);
				debugC(2, kDebugImages, "Score::renderPaletteCycle(): fading palette to %s over %d frames", currentPalette.asString().c_str(), frameCount);
			}

			if (_currentFrame->_mainChannels.palette.normal) {
				// Fade the palette directly to the new palette
				lerpPalette(
					calcPal,
					_paletteSnapshotBuffer, 256,
					destPal->palette, destPal->length,
					_paletteTransitionIndex + 1,
					frameCount
				);
			} else {
				// Fade the palette to an intermediary color (black or white),
				// then to the new palette
				int halfway = frameCount / 2;

				const byte *fadePal = getPlainFadePalette();
				if (!fadePal)
					return; // Shouldn't reach here

				if (_paletteTransitionIndex < halfway) {
					lerpPalette(
						calcPal,
						_paletteSnapshotBuffer, 256,
						fadePal, 256,
						_paletteTransitionIndex + 1,
						halfway
					);
				} else {
					lerpPalette(
						calcPal,
						fadePal, 256,
						destPal->palette, destPal->length,
						_paletteTransitionIndex - halfway + 1,
						frameCount - halfway
					);
				}
			}
			_vm->setPalette(calcPal, 256);
			_paletteTransitionIndex++;
			_paletteTransitionIndex %= frameCount;
		} else {
			// Short circuit for fast renderer
			if (debugChannelSet(-1, kDebugFast)) {
				debugC(2, kDebugImages, "Score::renderPaletteCycle(): setting palette to %s", currentPalette.asString().c_str());
				_vm->setPalette(currentPalette);
				return;
			}

			// Do a full cycle in one frame transition
			// For normal mode, we've already faded the palette in renderPrePaletteCycle
			if (!_currentFrame->_mainChannels.palette.normal) {
				const byte *fadePal = getPlainFadePalette();
				if (!fadePal)
					return; // Shouldn't reach here
				int frameDelay = 1000 / 60;
				int fadeFrames = getPaletteFadeFrames();

				// Wait for a fixed time
				_vm->setPalette(fadePal, 256);
				_vm->draw();
				for (int i = 0; i < kFadeColorWait; i++) {
					uint32 startTime = g_system->getMillis();
					if (_activeFade) {
						_activeFade = _soundManager->fadeChannels();
					}
					// On click, stop loop and reset palette
					if (_vm->processSysEvents(true)) {
						debugC(2, kDebugImages, "Score::renderPaletteCycle(): interrupted, setting palette to %s", currentPalette.asString().c_str());
						_vm->setPalette(currentPalette);
						return;
					}
					uint32 endTime = g_system->getMillis();
					int diff = (int)frameDelay - (int)(endTime - startTime);
					_vm->delayMillis(MAX(0, diff));
				}

				debugC(2, kDebugImages, "Score::renderPaletteCycle(): fading palette to %s over %d frames", currentPalette.asString().c_str(), fadeFrames);

				for (int i = 0; i < fadeFrames; i++) {
					uint32 startTime = g_system->getMillis();
					lerpPalette(
						calcPal,
						fadePal, 256,
						destPal->palette, destPal->length,
						i + 1,
						fadeFrames
					);
					_vm->setPalette(calcPal, 256);
					_vm->draw();
					if (_activeFade) {
						_activeFade = _soundManager->fadeChannels();
					}
					// On click, stop loop and reset palette
					if (_vm->processSysEvents(true)) {
						debugC(2, kDebugImages, "Score::renderPaletteCycle(): interrupted, setting palette to %s", currentPalette.asString().c_str());
						_vm->setPalette(currentPalette);
						return;
					}
					uint32 endTime = g_system->getMillis();
					int diff = (int)frameDelay - (int)(endTime - startTime);
					_vm->delayMillis(MAX(0, diff));
				}

			}
		}
	}
}

void Score::renderCursor(Common::Point pos, bool forceUpdate) {
	if (Director::DT::isMouseInputIgnored()) {
		pos = _movie->_lastMousePos;
	}

	if (_window != _vm->getCursorWindow()) {
		// The cursor is outside of this window.
		return;
	}

	if (_waitForClick) {
		_vm->setCursor(_waitForClickCursor ? kCursorMouseDown : kCursorMouseUp);
		return;
	}

	if (!_channels.empty() && _playState != kPlayStopped) {
		uint spriteId = 0;

		Common::Array<uint> order = getLayerOrder();
		for (int n = (int)order.size() - 1; n >= 0; n--) {
			int i = order[n];
			CollisionTest test = _channels[i]->isMouseIn(pos);
			if (test == kCollisionYes && !_channels[i]->_cursor.isEmpty()) {
				spriteId = i;
				break;
			} else if (test == kCollisionHole) {
				break;
			}
		}

		if (!_channels[spriteId]->_cursor.isEmpty()) {
			if (!forceUpdate && _currentCursor == _channels[spriteId]->_cursor)
				return;

			// try to use the cursor read from exe file.
			// currently, we are using mac arrow to represent custom win cursor since we didn't find where it stores. So i comment it out here.
//			if (_vm->getPlatform() == Common::kPlatformWindows && _channels[spriteId]->_cursor._cursorType == Graphics::kMacCursorCustom)
//				_vm->_wm->replaceCursor(_channels[spriteId]->_cursor._cursorType, _vm->_winCursor[_channels[spriteId]->_cursor._cursorResId]);
			_vm->_wm->replaceCursor(_channels[spriteId]->_cursor._cursorType, &_channels[spriteId]->_cursor);
			_currentCursor = _channels[spriteId]->_cursor.getRef();
			return;
		}
	}

	// No sprite cursor: an XObject's cursor, else the default one
	Cursor *cursor = _vm->getXObjCursor();
	if (!cursor)
		cursor = &_defaultCursor;

	if (!forceUpdate && _currentCursor == *cursor)
		return;

	_vm->_wm->replaceCursor(cursor->_cursorType, cursor);
	_currentCursor = cursor->getRef();
}

// The stage is updated: the videos take up what Lingo did to them since the
// last time
void Score::notifyVideosOfUpdate() {
	for (auto &channel : _channels) {
		CastMember *cast = channel->_sprite ? channel->_sprite->_cast : nullptr;
		if (cast && cast->_type == kCastDigitalVideo)
			((DigitalVideoCastMember *)cast)->stageUpdated();
	}
}

Common::Array<bool> Score::modifiedMembers() {
	Common::Array<bool> modified(_channels.size(), false);
	for (uint16 i = 0; i < _channels.size(); i++) {
		CastMember *cast = _channels[i]->_sprite ? _channels[i]->_sprite->_cast : nullptr;
		modified[i] = cast && cast->isModified();
		// Not a bitmap that only needs dithering again
		if (cast && (cast->_type == kCastText || cast->_type == kCastBitmap) && cast->CastMember::isModified())
			_channels[i]->_contentChanged = true;
	}
	return modified;
}

void Score::updateWidgets(bool hasVideoPlayback) {
	// Decided up front for every channel, see updateSprites()
	Common::Array<bool> memberModified = modifiedMembers();

	for (uint16 i = 0; i < _channels.size(); i++) {
		Channel *channel = _channels[i];
		CastMember *cast = channel->_sprite->_cast;
		if (hasVideoPlayback)
			channel->updateVideoTime();
		if (cast && (cast->_type != kCastDigitalVideo || hasVideoPlayback) && memberModified[i]) {
			channel->replaceWidget();
			channel->setNeedsDraw();
		}
	}
}

void Score::invalidateRectsForMember(CastMember *member) {
	for (uint16 i = 0; i < _channels.size(); i++) {
		Channel *channel = _channels[i];
		if (channel->_sprite->_cast == member) {
			channel->setDirty();
		}
	}
}

bool Score::checkShotSimilarity(const Graphics::Surface *oldSurface, const Graphics::Surface *newSurface) {
	if (oldSurface->w != newSurface->w || oldSurface->h != newSurface->h || oldSurface->format != newSurface->format) {
		warning("BUILDBOT: Score::checkShotSimilarity(): Dimensions or format do not match");
		return false;
	}

	uint32 absolute_pixel_differences = 0;
	uint32 different_pixel_count = 0;
	uint32 total_pixel_count = oldSurface->w * oldSurface->h;

	for (int y = 0; y < oldSurface->h; y++) {
		const uint32 *oldPtr = (const uint32 *)oldSurface->getBasePtr(0, y);
		const uint32 *newPtr = (const uint32 *)newSurface->getBasePtr(0, y);

		for (int x = 0; x < oldSurface->w; x++) {
			uint32 newColor = *newPtr++;
      		uint32 oldColor = *oldPtr++;

			if (newColor != oldColor) {
				absolute_pixel_differences++;

				for (int c = 0; c < 4; c++) {
					if (ABS<int32>((newColor & 0xFF) - (oldColor & 0xFF)) > kShotColorDiffThreshold) {
						different_pixel_count++;
						break;
					}

					newColor >>= 8;
					oldColor >>= 8;
				}
			}
		}
	}

	// Check 1: If two images are absolutely same, we don't need to check further
	if (absolute_pixel_differences == 0) {
		return true;
	}

	// Check 2: Images are different, but the difference can be small enough to be in threshold
	Common::Rational difference_percentage = Common::Rational(different_pixel_count, total_pixel_count);
	if (difference_percentage > kShotPercentPixelThreshold)
		warning("BUILDBOT: Score::checkShotSimilarity(): Screenshot is %d%% different from previous one, threshold is %d percent", difference_percentage.getNumerator() * 100 / difference_percentage.getDenominator(), kShotPercentPixelThreshold);

	return false;
}

void Score::screenShot() {
#ifndef USE_PNG
		warning("Screenshot requested, but PNG support is not compiled in");

		return;
#else

	Graphics::Surface rawSurface = _window->getSurface()->rawSurface();
	const Graphics::PixelFormat requiredFormat_4byte = Graphics::PixelFormat::createFormatRGBA32();
	Graphics::Surface *newSurface = rawSurface.convertTo(requiredFormat_4byte, _vm->getPalette());

	Common::String currentPath = _vm->getCurrentPath().c_str();
	Common::replace(currentPath, Common::String(_vm->_dirSeparator), "-"); // exclude dir separator from screenshot filename prefix
	Common::String prefix = Common::String::format("%s%s", currentPath.c_str(), Common::punycode_encodefilename(_movie->getMacName()).c_str());
	Common::Path filename = dumpScriptName(prefix.c_str(), kMovieScript, _vm->_framesRan, "png");

	const char *buildNumber = getenv("BUILD_NUMBER");

	// If we are not inside of buildbot, we just dump it
	if (buildNumber && ConfMan.hasKey("screenshotpath")) {
		// The filename is in the form:
		// ./dumps/theapartment/25/xn--Main Menu-zd0e-19.png

		Common::Path buildDir(Common::String::format("%s/%s", ConfMan.get("screenshotpath").c_str(),
			_vm->getTargetName().c_str()), '/');

		// We run for the first time, let's check if we had the directory previously
		if (_previousBuildBotBuild == -1) {
			Common::FSNode dir(buildDir);

			if (!dir.exists())
				_previousBuildBotBuild = 0; // We will skip attempts to search screenshots
			else
				_previousBuildBotBuild = atoi(buildNumber) - 1;
		}

		int prevbuild = _previousBuildBotBuild;

		// Now we try to find any previous dump
		while (prevbuild > 0) {
			filename = buildDir.join(Common::Path(Common::String::format("%d/%s-%d.png", prevbuild, prefix.c_str(), _vm->_framesRan), '/'));

			Common::FSNode fs(filename);

			if (fs.exists())
				break;

			prevbuild--;
		}

		// We found a previous screenshot. Let's compare it
		if (prevbuild > 0) {
			Common::FSNode fs(filename);
			Image::PNGDecoder decoder;
			Common::SeekableReadStream *stream = fs.createReadStream();

			if (stream && decoder.loadStream(*stream)) {
				if (checkShotSimilarity(decoder.getSurface(), newSurface)) {
					warning("Screenshot is equal to previous one, skipping: %s", filename.toString(Common::Path::kNativeSeparator).c_str());
					newSurface->free();
					delete newSurface;
					delete stream;
					return;
				}
			} else {
				warning("Error loading previous screenshot %s", filename.toString(Common::Path::kNativeSeparator).c_str());
			}

			delete stream;
		}

		// We are here because we either have nothing to compare with or
		// the screenshot was different from the previous one.
		//
		// Regenerate file name with the correct build number
		filename = buildDir.join(Common::Path(Common::String::format("%s/%s-%d.png", buildNumber, prefix.c_str(), _vm->_framesRan), '/'));
	}

	Common::DumpFile screenshotFile;
	if (screenshotFile.open(filename, true)) {
		debug("Dumping screenshot to %s", filename.toString(Common::Path::kNativeSeparator).c_str());

		Image::writePNG(screenshotFile, *newSurface);
	} else {
		warning("Cannot write screenshot to %s", filename.toString(Common::Path::kNativeSeparator).c_str());
	}

	newSurface->free();
	delete newSurface;

#endif // USE_PNG
}

uint16 Score::getSpriteIDOfActiveWidget() {
	Graphics::MacWidget *active = _vm->_wm->getActiveWidget();
	if (!active)
		return 0;
	for (int i = _channels.size() - 1; i >= 0; i--) {
		if (active == _channels[i]->_widget)
			return i;
	}
	return 0;
}

// The keyboard focus from D7 on (DIRAPI 7.0.2: FUN_6800e387, FUN_680129f8,
// FUN_68012b80; T_FOCP01 and T_FOCP02 in D7-unit).
//
// A movie has at most one focused sprite. While there is none, and Lingo
// didn't turn the focus off, each frame step gives it to the last sprite that
// had it, or else to the first editable one, on the stage or not. The selection
// and the insertion point belong to the cast member. Every sprite that
// shows the member draws the selection.
//
// The widget of the focused sprite holds the current selection, as it takes the
// keys and the mouse. It is copied to the member and from there to the
// widgets of the other sprites.
bool Score::hasFieldFocus() const {
	return g_director->getVersion() >= 700 && _haveInteractivity && !_movie->_isEmbedded;
}

// Only the movie in the active window has a focused sprite
bool Score::focusAllowed() const {
	int active = _vm->_wm->getActiveWindow();
	return active == -1 || active == _window->getId();
}

bool Score::canFocusField(uint16 spriteId) {
	if (!spriteId || spriteId >= _channels.size())
		return false;
	Channel *channel = _channels[spriteId];
	Sprite *sprite = channel->_sprite;
	return channel->_visible && sprite->_cast && sprite->_cast->_type == kCastText &&
		channel->isTextSprite() && sprite->getEditable();
}

// Whether the sprite takes part in tabbing. Its text is selected when it gets
// the focus from anything but a click.
bool Score::focusSelectsAll(uint16 spriteId) {
	Sprite *sprite = _channels[spriteId]->_sprite;
	return sprite->_editable || ((TextCastMember *)sprite->_cast)->hasAutoTab();
}

TextCastMember *Score::getFocusedMember() {
	if (_focusState != kFocusField || _focusSprite >= _channels.size())
		return nullptr;
	CastMember *cast = _channels[_focusSprite]->_sprite->_cast;
	return (cast && cast->_type == kCastText) ? (TextCastMember *)cast : nullptr;
}

// Copies the selection of the focused widget to the member
void Score::storeFieldSelection() {
	TextCastMember *member = hasFieldFocus() ? getFocusedMember() : nullptr;
	if (!member || _selectionSetByLingo)
		return;

	Channel *channel = _channels[_focusSprite];
	if (!channel->_widget || channel->_widget != _vm->_wm->getActiveWidget() || channel->_widgetCastId != channel->_sprite->_castId)
		return;

	Graphics::MacText *text = (Graphics::MacText *)channel->_widget;
	Graphics::MacText::EditPosition position = text->getEditPosition();
	bool hasSelection = position.hasSelection && position.selStart != position.selEnd;
	member->_selStart = hasSelection ? MIN(position.selStart, position.selEnd) : 0;
	member->_selEnd = hasSelection ? MAX(position.selStart, position.selEnd) : 0;
	member->_caretPos = hasSelection ? member->_selEnd : position.cursor;
}

// The focused widget is about to lose its selection to a new text
void Score::holdFieldSelection() {
	storeFieldSelection();
	if (hasFieldFocus() && _focusState == kFocusField)
		_selectionSetByLingo = true;
}

// Makes the widget of the channel show the selection of its member
void Score::showFieldSelection(Channel *channel) {
	if (!hasFieldFocus() || !channel->_widget || !channel->_sprite->_cast ||
			channel->_sprite->_cast->_type != kCastText || !channel->isTextSprite())
		return;

	TextCastMember *member = (TextCastMember *)channel->_sprite->_cast;
	Graphics::MacText *text = (Graphics::MacText *)channel->_widget;
	bool focused = _focusState == kFocusField && channel == _channels[_focusSprite];
	bool changed = false;

	if (focused) {
		if (_vm->_wm->getActiveWidget() != text) {
			text->setEditable(true);
			_vm->_wm->setActiveWidget(text);
			changed = true;
		}
		_selectionSetByLingo = false;
	}

	Graphics::MacText::EditPosition old = text->getEditPosition();
	Graphics::MacText::EditPosition position;
	position.hasSelection = member->_selStart != member->_selEnd;
	position.cursor = member->_caretPos;
	position.selStart = member->_selStart;
	position.selEnd = member->_selEnd;
	if (old.hasSelection != position.hasSelection || (focused && old.cursor != position.cursor))
		changed = true;
	else if (position.hasSelection && (old.selStart != position.selStart || old.selEnd != position.selEnd))
		changed = true;
	if (!changed)
		return;

	text->setEditPosition(position);
	text->draw(true);
	channel->setNeedsDraw();
	_fieldsRedrawn = true;
}

void Score::showMemberSelection(TextCastMember *member) {
	// Widgets with an old text are rebuilt before they are drawn, which
	// shows the selection too
	if (member->isModified()) {
		_selectionSetByLingo = _focusState == kFocusField;
		return;
	}
	for (auto &channel : _channels) {
		if (channel->_sprite->_cast == member && channel->_widgetCastId == channel->_sprite->_castId)
			showFieldSelection(channel);
	}
}

// Takes the focus from the focused sprite, whose cast member is now cast. The
// member loses its selection, but not its insertion point. A sprite that left
// the score has no member any more, so then the selection stays.
void Score::clearFieldFocus(FocusState state, CastMember *cast) {
	if (_focusState == kFocusField) {
		storeFieldSelection();
		Graphics::MacWidget *active = _vm->_wm->getActiveWidget();
		bool wasActive = active && active == _channels[_focusSprite]->_widget;
		_focusState = state;
		_selectionSetByLingo = false;
		if (wasActive)
			_vm->_wm->setActiveWidget(nullptr);
		if (cast && cast->_type == kCastText) {
			TextCastMember *member = (TextCastMember *)cast;
			member->_selStart = member->_selEnd = 0;
			showMemberSelection(member);
		} else if (wasActive) {
			// Losing the focus cleared the selection of the widget
			showFieldSelection(_channels[_focusSprite]);
		}
	}
	_focusState = state;
}

void Score::focusField(uint16 spriteId, bool selectAll) {
	if (!hasFieldFocus())
		return;
	if (_focusState == kFocusField && _focusSprite == spriteId && spriteId < _channels.size()) {
		if (_focusMember == _channels[spriteId]->_sprite->_castId)
			return;
		selectAll = true;
	}
	if (!canFocusField(spriteId))
		return;

	if (_focusState == kFocusField)
		clearFieldFocus(kFocusNone, _channels[_focusSprite]->_sprite->_cast);

	Channel *channel = _channels[spriteId];
	TextCastMember *member = (TextCastMember *)channel->_sprite->_cast;
	_focusState = kFocusField;
	_focusSprite = spriteId;
	_focusMember = channel->_sprite->_castId;
	if (selectAll) {
		member->load();
		member->_selStart = 0;
		member->_selEnd = member->_caretPos = member->getText().size();
	}
	showMemberSelection(member);
}

// The editable or the visible of the sprite was turned off
void Score::unfocusSprite(uint16 spriteId) {
	if (hasFieldFocus() && _focusState == kFocusField && _focusSprite == spriteId)
		clearFieldFocus(kFocusNone, _channels[spriteId]->_sprite->_cast);
}

void Score::autoFocusField() {
	if (!hasFieldFocus() || _focusState != kFocusNone || !focusAllowed())
		return;

	uint16 spriteId = canFocusField(_focusSprite) ? _focusSprite : 0;
	for (uint16 i = 1; !spriteId && i < _channels.size(); i++) {
		if (canFocusField(i))
			spriteId = i;
	}
	if (spriteId)
		focusField(spriteId, focusSelectsAll(spriteId));
}

// The Tab key moves the focus, if the focused sprite takes part in tabbing
bool Score::focusNextField() {
	syncFieldFocus();
	if (_focusState != kFocusField || !canFocusField(_focusSprite) || !focusSelectsAll(_focusSprite))
		return false;

	uint count = _channels.size();
	for (uint n = 1; n < count; n++) {
		uint16 i = (_focusSprite + n) % count;
		if (canFocusField(i)) {
			focusField(i, focusSelectsAll(i));
			return true;
		}
	}
	return false;
}

// A new frame was loaded: the focus goes if the sprite isn't editable there
void Score::dropLostFieldFocus() {
	if (!hasFieldFocus() || _focusState != kFocusField)
		return;

	Channel *channel = _channels[_focusSprite];
	Sprite *sprite = channel->_sprite;
	if (!sprite->_puppet && !sprite->getAutoPuppet(kAPCast) && _focusSprite < _currentFrame->_sprites.size())
		sprite = _currentFrame->_sprites[_focusSprite];
	bool editable = sprite->getEditable() || (sprite->_castId == channel->_sprite->_castId && channel->_sprite->getEditable());
	if (!sprite->_cast || sprite->_cast->_type != kCastText || !editable)
		clearFieldFocus(kFocusNone, sprite->_cast);
}

// Follows what keys and clicks did to the active widget, and brings the
// widgets of the other sprites of the member up to date. Returns true if
// one of them has to be drawn.
bool Score::syncFieldFocus() {
	if (!hasFieldFocus())
		return false;

	Graphics::MacWidget *active = _vm->_wm->getActiveWidget();
	uint16 activeId = getSpriteIDOfActiveWidget();

	if (!focusAllowed()) {
		if (_focusState != kFocusNone)
			clearFieldFocus(kFocusNone, getFocusedMember());
	} else if (activeId && !(_focusState == kFocusField && _focusSprite == activeId)) {
		if (canFocusField(activeId)) {
			// A click. The widget already has its new insertion point.
			if (_focusState == kFocusField) {
				clearFieldFocus(kFocusNone, getFocusedMember());
				_vm->_wm->setActiveWidget(active);
			}
			_focusState = kFocusField;
			_focusSprite = activeId;
			_focusMember = _channels[activeId]->_sprite->_castId;
			_selectionSetByLingo = false;
		} else if (_channels[activeId]->_sprite->_cast && _channels[activeId]->_sprite->_cast->_type != kCastText && active->isEditable()) {
			if (_focusState == kFocusField)
				clearFieldFocus(kFocusNone, getFocusedMember());
			_focusState = kFocusXtra;
			_focusSprite = activeId;
		}
	}
	if (_focusState == kFocusXtra && !(activeId && activeId == _focusSprite && active->isEditable()))
		_focusState = kFocusNone;

	TextCastMember *member = getFocusedMember();
	Channel *channel = member ? _channels[_focusSprite] : nullptr;
	if (channel && channel->_widget && !member->isModified() && channel->_widgetCastId == channel->_sprite->_castId) {
		active = _vm->_wm->getActiveWidget();
		if (active != channel->_widget && !_vm->_wm->_mouseDown) {
			// Clicking elsewhere doesn't take the focus away
			showFieldSelection(channel);
		} else if (active == channel->_widget && !((Graphics::MacText *)active)->isTrackingClick()) {
			storeFieldSelection();

			Common::U32String typed = ((Graphics::MacText *)active)->getEditedString();
			for (uint i = 0; i < typed.size(); i++) {
				if (typed[i] == '\n')
					typed.setChar('\r', i);
			}
			bool textChanged = typed != member->getText();
			if (textChanged)
				member->updateFromWidget(active, true);
			for (auto &other : _channels) {
				if (other == channel || other->_sprite->_cast != member || other->_widgetCastId != other->_sprite->_castId || !other->_widget)
					continue;
				if (textChanged) {
					other->replaceWidget(other->_sprite->_castId, true);
					other->setNeedsDraw();
					_fieldsRedrawn = true;
				}
				showFieldSelection(other);
			}
		}
	}

	bool redrawn = _fieldsRedrawn;
	_fieldsRedrawn = false;
	return redrawn;
}

int Score::getKeyboardFocusSprite() {
	_fieldsRedrawn |= syncFieldFocus();
	switch (_focusState) {
	case kFocusNone:
		return -1;
	case kFocusOff:
		return 0;
	default:
		return _focusSprite;
	}
}

// 0 turns the focus off until Lingo or a click gives it to a sprite, -1 lets
// the next frame step choose one
void Score::setKeyboardFocusSprite(int spriteId) {
	if (!hasFieldFocus())
		return;
	_fieldsRedrawn |= syncFieldFocus();
	if (spriteId <= 0) {
		if (spriteId == 0 || spriteId == -1)
			clearFieldFocus(spriteId ? kFocusNone : kFocusOff, getFocusedMember());
	} else if (canFocusField(spriteId)) {
		focusField(spriteId, focusSelectsAll(spriteId));
	}
}

// The selection of the focused field, in characters. Without one it is
// the insertion point twice.
bool Score::getFieldSelection(int &start, int &end, Common::U32String *text) {
	start = end = 0;
	_fieldsRedrawn |= syncFieldFocus();
	TextCastMember *member = getFocusedMember();
	if (!member)
		return false;

	// Lingo sees the old selection until the click is done (T_SEL01)
	Graphics::MacWidget *active = _vm->_wm->getActiveWidget();
	if (active && active == _channels[_focusSprite]->_widget &&
			(((Graphics::MacText *)active)->isTrackingClick() || _movie->_holdOldSelection)) {
		Graphics::MacText *widget = (Graphics::MacText *)active;
		start = widget->getSelectionIndexBeforeClick(true);
		end = widget->getSelectionIndexBeforeClick(false);
		if (text) {
			*text = widget->getSelectionBeforeClick();
			for (uint i = 0; i < text->size(); i++) {
				if ((*text)[i] == '\n')
					text->setChar('\r', i);
			}
		}
		return true;
	}

	int size = member->getText().size();
	if (member->_selStart == member->_selEnd) {
		start = end = MIN(member->_caretPos, size);
	} else {
		start = MIN(member->_selStart, size);
		end = MIN(member->_selEnd, size);
	}
	if (text)
		*text = member->getText().substr(start, end - start);
	return true;
}

void Score::setFieldSelection(int start, int end) {
	TextCastMember *member = getFocusedMember();
	if (!member)
		return;

	int size = member->getText().size();
	start = CLIP(start, 0, size);
	end = CLIP(end, 0, size);
	member->_selStart = start == end ? 0 : start;
	member->_selEnd = start == end ? 0 : end;
	member->_caretPos = end;
	_selectionSetByLingo = true;
	showMemberSelection(member);
}

// Only the field that has the focus can be hilited (T_HILT01 in D7-unit)
void Score::hiliteField(CastMemberID memberId, int start, int end) {
	_fieldsRedrawn |= syncFieldFocus();
	TextCastMember *member = getFocusedMember();
	if (member && _channels[_focusSprite]->_sprite->_castId == memberId)
		setFieldSelection(start, end < 0 ? (int)member->getText().size() : end);
}

uint16 Score::getSpriteIDFromPos(Common::Point pos, bool includeInvisible) {
	Common::Array<uint> order = getLayerOrder();
	for (int n = (int)order.size() - 1; n >= 0; n--) {
		int i = order[n];
		CollisionTest test = _channels[i]->isMouseIn(pos, includeInvisible);
		if (test == kCollisionYes)
			return i;
		else if (test == kCollisionHole)
			break;
	}

	return 0;
}

// D7 asks the same of a sprite's instances as of its behaviors: one of
// them must handle a click event (see Sprite::scriptTakesClicks). Handlers
// of an ancestor don't count, but setting the ancestor property of any object
// while a script of the sprite runs makes the sprite take clicks and rollovers
// alike, even when the ancestor has no mouse handler (T_EVNT55 in D7-unit;
// Dirapi 8.5 FUN_68012ef9, 7.0.2 FUN_6801f442). Changing the scriptInstanceList
// does the same. Winnie the Pooh Preschool's hotspots depend on it.
static bool instancesTakeClicks(Channel *channel) {
	if (g_director->getVersion() < 700)
		return !channel->scriptInstances().empty();

	if (channel->_scriptsTakeMouse)
		return true;

	for (auto &instance : channel->scriptInstances()) {
		if (instance.type == OBJECT && instance.u.obj->getObjType() == kScriptObj &&
				Sprite::scriptTakesClicks(static_cast<ScriptContext *>(instance.u.obj)))
			return true;
	}
	return false;
}

static bool isFlashSprite(Channel *channel) {
#ifdef USE_RUFFLE
	return channel->_sprite && dynamic_cast<FlashCastMember *>(channel->_sprite->_cast);
#else
	return false;
#endif
}

uint16 Score::getMouseSpriteIDFromPos(Common::Point pos, bool flashResponds) {
	// A sprite that is being dragged keeps the mouse, also when it is
	// dragged under a sprite in a higher channel
	Channel *dragged = _movie->getDraggedChannel();
	if (dragged) {
		for (uint i = 0; i < _channels.size(); i++) {
			if (_channels[i] == dragged) {
				if (_channels[i]->isMouseIn(pos) == kCollisionYes)
					return i;
				break;
			}
		}
	}

	Common::Array<uint> order = getLayerOrder();
	for (int n = (int)order.size() - 1; n >= 0; n--) {
		int i = order[n];
		CollisionTest test = _channels[i]->isMouseIn(pos);
		// D6+: script instances added by Lingo (add(the scriptInstanceList
		// of sprite n, ...)) make the sprite respond like score behaviors
		bool responds = (flashResponds && isFlashSprite(_channels[i])) || _channels[i]->_sprite->respondsToMouse() ||
			(g_director->getVersion() >= 600 && instancesTakeClicks(_channels[i]));
		if (test == kCollisionYes && responds)
			return i;
		else if (test == kCollisionHole)
			break;
	}

	return 0;
}

// D7: the sprite that gets mouseEnter, mouseLeave and mouseWithin
uint16 Score::getRolloverSpriteIDFromPos(Common::Point pos, bool flashResponds) {
	Common::Array<uint> order = getLayerOrder();
	for (int n = (int)order.size() - 1; n >= 0; n--) {
		int i = order[n];
		CollisionTest test = _channels[i]->isMouseIn(pos);
		if (test == kCollisionHole)
			break;
		if (test != kCollisionYes)
			continue;
		if (_channels[i]->_scriptsTakeMouse || (flashResponds && isFlashSprite(_channels[i])) ||
				_channels[i]->_sprite->respondsToRollover())
			return i;
		for (auto &instance : _channels[i]->scriptInstances()) {
			if (instance.type == OBJECT && instance.u.obj->getObjType() == kScriptObj &&
					Sprite::scriptTakesRollover(static_cast<ScriptContext *>(instance.u.obj)))
				return i;
		}
	}
	return 0;
}

uint16 Score::getActiveSpriteIDFromPos(Common::Point pos) {
	Common::Array<uint> order = getLayerOrder();
	for (int n = (int)order.size() - 1; n >= 0; n--) {
		int i = order[n];
		CollisionTest test = _channels[i]->isMouseIn(pos);
		if (test == kCollisionYes && _channels[i]->_sprite->isActive())
			return i;
		else if (test == kCollisionHole)
			break;
	}
	return 0;
}

bool Score::checkSpriteRollOver(uint16 spriteId, Common::Point pos) {
	if (_channels[spriteId]->getRollOverBbox().contains(pos))
		return true;

	return false;
}

uint16 Score::getRollOverSpriteIDFromPos(Common::Point pos) {
	Common::Array<uint> order = getLayerOrder();
	for (int n = (int)order.size() - 1; n >= 0; n--) {
		int i = order[n];
		if (_channels[i]->getRollOverBbox().contains(pos))
			return i;
	}

	return 0;
}


// Channel numbers from back to front. D7 draws sprites in order of their
// locZ, which is the sprite number until Lingo sets it; ties keep the
// channel order.
Common::Array<uint> Score::getLayerOrder() {
	Common::Array<uint> order;
	bool anyLocZ = false;

	for (uint i = 0; i < _channels.size(); i++) {
		order.push_back(i);
		Sprite *sprite = _channels[i]->_sprite;
		if (sprite && sprite->_locZSet)
			anyLocZ = true;
	}
	if (!anyLocZ)
		return order;

	Common::Array<int> z(_channels.size(), 0);
	for (uint i = 0; i < _channels.size(); i++) {
		Sprite *sprite = _channels[i]->_sprite;
		z[i] = sprite && sprite->_locZSet ? sprite->_locZ : (int)i;
	}
	// Insertion sort, stable
	for (uint i = 1; i < order.size(); i++) {
		uint ch = order[i];
		int j = i - 1;
		while (j >= 0 && z[order[j]] > z[ch]) {
			order[j + 1] = order[j];
			j--;
		}
		order[j + 1] = ch;
	}
	return order;
}

Common::Array<Channel *> Score::getSpriteIntersections(const Common::Rect &r) {
	Common::Array<Channel *> intersections;
	Common::Array<Channel *> appendix;
	Common::Array<uint> order = getLayerOrder();

	for (uint n = 0; n < order.size(); n++) {
		uint i = order[n];
		if (!_channels[i]->isEmpty() && !r.findIntersectingRect(_channels[i]->getDrawnRect()).isEmpty()) {
			// Editable text sprites will (more or less) always be rendered in front of other sprites,
			// regardless of their order in the channel list.
			if (_channels[i]->getEditable()) {
				appendix.push_back(_channels[i]);
			} else {
				intersections.push_back(_channels[i]);
			}
		}
	}
	for (auto &ch : appendix) {
		intersections.push_back(ch);
	}

	return intersections;
}

uint16 Score::getSpriteIdByMemberId(CastMemberID id) {
	for (uint i = 0; i < _channels.size(); i++)
		if (_channels[i]->_sprite->_castId == id)
			return i;

	return 0;
}

Common::Rect Score::getChannelDirtyRectBounds() {
	// if we've just started a new movie, we need to redraw everything.
	if (_window->_newMovieFirstDraw) {
		// Relative to the window, like the sprite rects
		Common::Rect stage = _window->_window->getInnerDimensions();
		stage.moveTo(0, 0);
		return stage;
	}
	Common::Array<Common::Rect> dirtyRects;
	for (auto &it : _channels) {
		if (it->_needsDraw) {
			if (!it->_lastRenderedBbox.isEmpty())
				dirtyRects.push_back(it->_lastRenderedBbox);
			Common::Rect bbox = it->getDrawnRect();
			if (!bbox.isEmpty())
				dirtyRects.push_back(bbox);
		}
	}

	Common::Rect result;
	if (dirtyRects.size() == 0)
		return result;
	result = Common::Rect(dirtyRects.front());
	for (auto &r : dirtyRects) {
		result.extend(r);
	}
	return result;
}

bool Score::refreshPointersForCastMemberID(CastMemberID id) {
	// FIXME: This can be removed once Sprite is refactored to not
	// keep a pointer to a CastMember.
	bool hit = false;
	for (auto &it : _channels) {
		if (it->_sprite->_castId == id) {
			it->_sprite->_cast = nullptr;
			it->setCast(id);
			hit = true;
		}
	}

	for (auto &it : _currentFrame->_sprites) {
		if (it->_castId == id) {
			it->_cast = nullptr;
			it->setCast(id);
			hit = true;
		}
	}
	return hit;
}

bool Score::refreshPointersForCastLib(uint16 castLib) {
	// FIXME: This can be removed once Sprite is refactored to not
	// keep a pointer to a CastMember.
	bool hit = false;
	for (auto &it : _channels) {
		if (it->_sprite->_castId.castLib == castLib) {
			it->_sprite->_cast = nullptr;
			it->setCast(it->_sprite->_castId);
			hit = true;
		}
	}

	// The frame may not be loaded yet, e.g. when Lingo swaps a cast lib
	// before the score started playing.
	if (!_currentFrame)
		return hit;

	for (auto &it : _currentFrame->_sprites) {
		if (it->_castId.castLib == castLib) {
			it->_cast = nullptr;
			it->setCast(it->_castId);
			hit = true;
		}
	}
	return hit;
}

Sprite *Score::getSpriteById(uint16 id) {
	Channel *channel = getChannelById(id);

	if (channel) {
		return channel->_sprite;
	} else {
		warning("Score::getSpriteById(): sprite on frame %d with id %d not found", _curFrameNumber, id);
		return nullptr;
	}
}

Sprite *Score::getOriginalSpriteById(uint16 id) {
	if (id < _currentFrame->_sprites.size())
		return _currentFrame->_sprites[id];
	warning("Score::getOriginalSpriteById(%d): out of bounds, >= %d", id, _currentFrame->_sprites.size());
	return nullptr;
}

Channel *Score::getChannelById(uint16 id) {
	if (id >= _channels.size()) {
		warning("Score::getChannelById(%d): out of bounds, >= %d", id, _channels.size());
		return nullptr;
	}

	return _channels[id];
}

// VideoWorks II takes any menu whose number + 0x200 is a CSND resource (Touring
// Engine 0x620c). The Sounds file of the Adobe Illustrator 88 tour goes up to
// 16, and that of the Music Publisher tour to 17.
static bool isSampledMenu(byte type, uint16 version) {
	const byte last = version < kFileVer200 ? kMaxSampledMenu : version < kFileVer300 ? 16 : 15;
	return type >= kMinSampledMenu && type <= last;
}

// In Director 3 for the Mac, pause stops the sounds of the score and forgets
// them, so that they start again from the beginning on continue, or in the
// next frame with a sound. Sound channels taken over by Lingo go on.
// (Accelerator Driver of Player 3.0, 0xec3d in CPU Demo Movie, and of 3.1.1,
// 0x10930 in ModernTimes; both compared with the players)
void Score::stopSoundsForPause() {
	if (g_director->getPlatform() != Common::kPlatformMacintosh || _version < kFileVer300 || _version >= kFileVer400)
		return;

	DirectorSound *sound = _window->getSoundManager();
	for (int i = 1; i <= 2; i++) {
		if (!sound->isChannelPuppet(i, _window))
			sound->stopSound(i);
	}
	_soundsStoppedByPause = true;
}

void Score::restartSoundsAfterPause() {
	if (_soundsStoppedByPause && _currentFrame)
		playSoundChannel(false, false, false);
}

void Score::playSoundChannel(bool puppetOnly, bool sound1Changed, bool sound2Changed) {
	DirectorSound *sound = _window->getSoundManager();
	CastMemberID sound1 = _currentFrame->_mainChannels.sound1;
	CastMemberID sound2 = _currentFrame->_mainChannels.sound2;
	if (_version < kFileVer300) {
		// D2 has one sound channel. The Mac D2 player plays it only when
		// soundType1 is non-zero and never reads the sound2 bytes, which
		// can hold leftover data (FM Towns MACROMND.MMM).
		if (_currentFrame->_mainChannels.soundType1 == 0)
			sound1 = CastMemberID();
		sound2 = CastMemberID();
		sound2Changed = false;
	}
	if (_version >= kFileVer400 && _version < kFileVer500) {
		// The Mac D4 player (Jewels FUN_0001b602) starts a cast sound only
		// for type 0x17. Any other type stops the old sound and plays
		// nothing. Cosmology of Kyoto's KON_00 has a type 0x15 voice in the
		// frame it loops back to, which is silent in the original.
		const byte type1 = _currentFrame->_mainChannels.soundType1;
		const byte type2 = _currentFrame->_mainChannels.soundType2;
		if (type1 != 0x17 && !isSampledMenu(type1, _version))
			sound1 = CastMemberID();
		if (type2 != 0x17 && !isSampledMenu(type2, _version))
			sound2 = CastMemberID();
	}
	for (int i = (int)_channels.size() - 1; i >= 0; i--) {
		if (_channels[i]->hasSubChannels()) {
			if (sound1.isNull())
				sound1 = _channels[i]->getSubChannelSound1();
			if (sound2.isNull())
				sound2 = _channels[i]->getSubChannelSound2();
		}
	}

	debugC(5, kDebugSound, "Score::playSoundChannel(): movie: %s, frame: %d, Sound1: %s [changed: %d, puppet: %d, type: %d, volume: %d], Sound2: %s [changed: %d, puppet: %d, type: %d, volume: %d]",
			_movie->getMacName().c_str(), _curFrameNumber,
			sound1.asString().c_str(), sound1Changed, sound->isChannelPuppet(1, _window), _currentFrame->_mainChannels.soundType1, sound->getChannelVolume(1),
			sound2.asString().c_str(), sound2Changed, sound->isChannelPuppet(2, _window), _currentFrame->_mainChannels.soundType2, sound->getChannelVolume(2));

	// Win D4 (MacroMix): a looping sound whose channel turns empty plays to
	// the end of its loop only when the other score channel changes nothing
	// in the same update. If that one starts or stops a sound, the loop is
	// cut at once (T_SNDZ02/03; The Rat's slider loop, frame 8 of THERAT.EXE
	// goes from sound 1 = 105 to sound 2 = 105). Mac D4 keeps every channel
	// apart (Jewels FUN_0001b602, one Sound Manager channel each).
	const bool winD4 = !puppetOnly && _version >= kFileVer400 && _version < kFileVer500 &&
		g_director->getPlatform() == Common::kPlatformWindows;
	bool hadLoop[3] = { false, false, false };
	bool wasActive[3] = { false, false, false };
	SoundID lastSound[3];
	if (winD4) {
		for (int i = 1; i <= 2; i++) {
			hadLoop[i] = sound->hasLoopToRelease(i);
			wasActive[i] = sound->isChannelActive(i);
			lastSound[i] = sound->getLastPlayedSound(i);
		}
	}

	if (!puppetOnly && _soundsStoppedByPause) {
		if (_window->_playbackPaused) {
			// The frame is only drawn again
			puppetOnly = true;
		} else {
			_soundsStoppedByPause = false;
			sound1Changed |= !sound1.isNull();
			sound2Changed |= !sound2.isNull();
		}
	}

	if (!puppetOnly) {
		if (sound->applyPendingStop(1, _window) && !sound1.isNull())
			sound1Changed = true;
		if (sound->applyPendingStop(2, _window) && !sound2.isNull())
			sound2Changed = true;
	}

	if (sound->isChannelPuppet(1, _window)) {
		sound->playPuppetSound(1, _window);
	} else if (!puppetOnly && sound1Changed) {
		if (isSampledMenu(_currentFrame->_mainChannels.soundType1, _version)) {
			sound->playExternalSound(_currentFrame->_mainChannels.soundType1, _currentFrame->_mainChannels.sound1.member, 1);
		} else {
			sound->playCastMember(sound1, 1, false, _window);
		}
	}

	if (sound->isChannelPuppet(2, _window)) {
		sound->playPuppetSound(2, _window);
	} else if (!puppetOnly && sound2Changed) {
		if (isSampledMenu(_currentFrame->_mainChannels.soundType2, _version)) {
			sound->playExternalSound(_currentFrame->_mainChannels.soundType2, _currentFrame->_mainChannels.sound2.member, 2);
		} else {
			sound->playCastMember(sound2, 2, false, _window);
		}
	}

	if (winD4) {
		bool released[3] = { false, false, false };
		bool changed[3] = { false, false, false };
		for (int i = 1; i <= 2; i++) {
			bool active = sound->isChannelActive(i);
			released[i] = hadLoop[i] && !sound->hasLoopToRelease(i) && active;
			changed[i] = !(sound->getLastPlayedSound(i) == lastSound[i]) && (wasActive[i] || active);
		}
		for (int i = 1; i <= 2; i++) {
			if (released[i] && changed[3 - i]) {
				debugC(5, kDebugSound, "Score::playSoundChannel(): channel %d changed, cutting the released loop in channel %d", 3 - i, i);
				sound->stopSound(i);
			}
		}
	}

	// Channels above 2 are only usable by Lingo.
	if (_version >= kFileVer300) {
		sound->playPuppetSound(3, _window);
		sound->playPuppetSound(4, _window);
	}
}

void Score::playQueuedSound() {
	DirectorSound *sound = _window->getSoundManager();
	sound->playFPlaySound();
}

void Score::loadFrames(Common::SeekableReadStreamEndian &stream, uint16 version, bool loadSprites) {
	debugC(1, kDebugLoading, "****** Loading frames VWSC");

	// Setup our streams for frames processing
	uint dataSize = stream.size();
	byte *data = (byte *)malloc(dataSize);
	stream.read(data, dataSize);

	_framesStream = new Common::MemoryReadStreamEndian(data, dataSize, stream.isBE(), DisposeAfterUse::YES);

	if (debugChannelSet(8, kDebugLoading)) {
		_framesStream->hexdump(_framesStream->size());
	}

	_frameDataOffset = 0;
	_maxChannelsUsed = 0;

	if (version < kFileVer400) {
		_framesStreamSize = _framesStream->readUint32();
		// A D3 frame has room for 30 sprite records, but the player only
		// knows 24 channels: L-Zone 3.1.3 maps sprite n to slot n + 5,
		// rejects numbers above 24 (FUN_00014efe) and draws slots 6-29
		// (FUN_00035326). The Seven Colors player leaves channel 25 blank.
		// Movies for VideoWorks can have 31. They have versions below 1.0.
		const bool isVideoWorks = _movie && _movie->getArchive() && _movie->getArchive()->isVideoWorks();
		_numChannelsDisplayed = isVideoWorks ? 31 : 24;

		_firstFramePosition = _framesStream->pos();
	} else if (version >= kFileVer600) {
		_framesStreamSize = _framesStream->readUint32();
		_scoreWrapperVer = (int32)_framesStream->readUint32();
		int32 ver = _scoreWrapperVer;
		uint32 listStart = _framesStream->readUint32();

		debugC(1, kDebugLoading, "Score::loadFrames(): D6+ len: %d, version: %d, listStart: 0x%x",
			_framesStreamSize, ver, listStart);

		_framesStream->seek(listStart);
		int32 numEntries = (int32)_framesStream->readUint32();
		int32 listSize = (int32)_framesStream->readUint32();
		int32 maxDataLen = (int32)_framesStream->readUint32();

		debugC(1, kDebugLoading, "Score::loadFrames(): Sprite Details: numEntries: %d, maxVar: %d, maxDataLen: 0x%x",
			numEntries, listSize, maxDataLen);

		// 3 * 4 = 3 int32 from above
		_indexStart = listStart + 3 * 4;
		_frameDataOffset = _indexStart + listSize * 4;

		_spriteDetailOffsets.resize(numEntries);
		_spriteDetailAccessed.resize(numEntries);

		int prevOff = 0;
		for (int i = 0; i < numEntries; i++) {
			uint32 off = _framesStream->readUint32();
			_spriteDetailOffsets[i] = _frameDataOffset + off;
			_spriteDetailAccessed[i] = false;

			if (i > 0) {
				debugC(2, kDebugLoading, "  Detail entry %d offset: 0x%x (%d) -> 0x%x, size: %d",
					i - 1, prevOff, prevOff, _frameDataOffset + prevOff, off - prevOff);
			}
			prevOff = off;
		}

		// The index stores numEntries+1 offsets: the trailing one is an
		// end-of-data sentinel, needed to size the last detail entry
		if (numEntries > 0) {
			if (listSize == numEntries + 1) {
				uint32 endOff = _framesStream->readUint32();
				_spriteDetailOffsets.push_back(_frameDataOffset + endOff);
				_spriteDetailAccessed.push_back(true);
				_spriteDetailIndexValid = true;
			} else {
				warning("Score::loadFrames(): Unexpected sprite detail list size %d for %d entries; last entry may be truncated",
					listSize, numEntries);
			}

			// now seek to the header, which is position 0 in the list
			_framesStream->seek(_indexStart, SEEK_SET);
			uint32 off = _framesStream->readUint32();
			_framesStream->seek(_frameDataOffset + off, SEEK_SET);
			_spriteDetailAccessed[0] = true;
		}
	}

	if (version >= kFileVer400) {
		_framesStreamSize = _framesStream->readUint32();
		_frame1Offset = _framesStream->readUint32();
		_numOfFrames = _framesStream->readUint32();
		_framesVersion = _framesStream->readUint16();
		_spriteRecordSize = _framesStream->readUint16();
		_numChannels = _framesStream->readUint16();

		// Director 7 writes the movie's channel count here (120 for a
		// converted older movie, 150 by default, up to 1000)
		uint16 numChannelsDisplayed = _framesStream->readUint16();
		if (_framesVersion >= 13 && numChannelsDisplayed)
			_numChannelsDisplayed = numChannelsDisplayed;
		else if (_framesVersion <= 7)    // Director5
			_numChannelsDisplayed = 48;
		else
			_numChannelsDisplayed = 120;    // D6

		_firstFramePosition = _framesStream->pos();

		debugC(1, kDebugLoading, "Score::loadFrames(): size: %d, frame1Offset: %d, numOfFrames: %d, version: %d, spriteRecordSize: %d, numChannels: %d, numChannelsDisplayed: %d",
			_framesStreamSize, _frame1Offset, _numOfFrames, _framesVersion, _spriteRecordSize, _numChannels, _numChannelsDisplayed);
	}

	// partically by channels, hence we keep it and read the score from left to right
	// TODO Merge it with shared cast
	_currentFrame = new Frame(this, _numChannelsDisplayed);

	_currentTempo = 0;
	_currentPaletteId = CastMemberID(0, 0);

	// Prepare frameOffsets
	_version = version;

	// Pre-computing number of frames, as sometimes the frameNumber in stream mismatches
	debugC(1, kDebugLoading, "Score::loadFrames(): Precomputing total number of frames! First frame pos: 0x%x",
			_firstFramePosition);

	// Index 1 in the list contains the sprite order. We are not using it,
	if (_version >= kFileVer600) {
		Common::MemoryReadStreamEndian *stream1 = getSpriteDetailsStream(1);
		if (!stream1) {
			warning("Score::loadFrames: could not fetch sprite details stream");
		} else {
			int numSprites = stream1->readUint32();
			debugCN(2, kDebugLoading, "Sprites order: ");
			for (int i = 0; i < numSprites; i++) {
				int spriteId = stream1->readUint32();
				debugCN(2, kDebugLoading, "%d ", spriteId);
			}
			debugC(2, kDebugLoading, "%s", "");
			delete stream1;
		}
	}

	// Calculate number of frames and their positions
	// numOfFrames in the header is often incorrect
	_tempoSnapshots.clear();
	for (_numFrames = 1; loadFrame(_numFrames, loadSprites); _numFrames++) {
		// Most sprites stay the same for many frames. Sharing them saves a lot
		// of memory in long scores (Just Me & My Dad, bug #16674).
		_scoreCache.push_back(new Frame(*_currentFrame, _scoreCache.empty() ? nullptr : _scoreCache.back()));

		// A snapshot for each tenth of the score data
		if (isWindowsD3() && _tempoSnapshots.size() < 10 &&
				_framesStream->pos() >= (int64)_framesStreamSize * _tempoSnapshots.size() / 10)
			_tempoSnapshots.push_back(_numFrames);

		for (int i = 0; i < (int)_currentFrame->_sprites.size(); i++) {
			if (_currentFrame->_sprites[i]->_castId.member && i > _maxChannelsUsed)
				_maxChannelsUsed = i;
		}
	}

	debugC(1, kDebugLoading, "Score::loadFrames(): Calculated, total number of frames %d", _numFrames);

	if (_version >= kFileVer600) {
		for (uint i = 0; i < _spriteDetailAccessed.size() - 1; i++) {
			int size = _spriteDetailOffsets[i + 1] - _spriteDetailOffsets[i];
			if (!_spriteDetailAccessed[i] && size > 0) {
				int type = i % 3;
				const char *purpose = (type == 0) ? "spriteInfo" : (type == 1) ? "behavior" : "name";
				debugC(2, kDebugLoading, "Sprite detail %d not accessed, size: %d (%s)", i, size, purpose);

				Common::MemoryReadStreamEndian *stream1 = getSpriteDetailsStream(i);
				if (stream1) {
					stream1->hexdump(stream1->size());
					delete stream1;
				}
			}
		}
	}

	_currentFrame->reset();

	loadFrame(1, true);

	debugC(1, kDebugLoading, "Score::loadFrames(): Number of frames: %d, framesStreamSize: %d", _numFrames, _framesStreamSize);
}

BehaviorElement Score::loadSpriteBehavior(Common::MemoryReadStreamEndian *stream, bool skipLog) {
	BehaviorElement behavior;
	behavior.read(*stream);

	if (behavior.initializerIndex) {
		Common::MemoryReadStreamEndian *stream1 = getSpriteDetailsStream(behavior.initializerIndex);

		if (stream1) {
			behavior.initializerParams = stream1->readString();
			delete stream1;
		}
	}

	if (!skipLog)
		debugC(2, kDebugLoading, "    Behavior: %s", behavior.toString().c_str());

	return behavior;
}

SpriteInfo Score::loadSpriteInfo(int spriteId, bool skipLog) {
	SpriteInfo info;

	Common::MemoryReadStreamEndian *stream = getSpriteDetailsStream(spriteId);
	if (stream) {
		info.read(*stream);
		delete stream;
	}

	stream = getSpriteDetailsStream(spriteId + 2);
	if (stream) {
		info.name = stream->readString();
		delete stream;
	}

	if (!skipLog)
		debugC(2, kDebugLoading, "  SpriteInfo: %s", info.toString().c_str());

	return info;
}

void Score::loadFrameSpriteDetails(bool skipLog) {
	Common::MemoryReadStreamEndian *stream = nullptr;
	for (uint i = 0; i < _currentFrame->_sprites.size(); i++) {
		Sprite *sprite = _currentFrame->_sprites[i];
		sprite->_behaviors.clear();
		if (sprite->_spriteListIdx) {
			if (!skipLog)
				debugC(2, kDebugLoading, "Sprite %d", i);
			sprite->_spriteInfo = loadSpriteInfo(sprite->_spriteListIdx, skipLog);

			stream = getSpriteDetailsStream(sprite->_spriteListIdx + 1);
			if (stream) {
				while (stream->pos() < stream->size()) {
					BehaviorElement behavior = loadSpriteBehavior(stream, skipLog);

					sprite->_behaviors.push_back(behavior);
				}
				delete stream;
			}
		}
	}

	// Script channel
	_currentFrame->_mainChannels.behaviors.clear();
	if (_currentFrame->_mainChannels.scriptSpriteListIdx) {
		if (!skipLog)
			debugC(2, kDebugLoading, "Script channel");

		_currentFrame->_mainChannels.scriptSpriteInfo = loadSpriteInfo(_currentFrame->_mainChannels.scriptSpriteListIdx, skipLog);

		stream = getSpriteDetailsStream(_currentFrame->_mainChannels.scriptSpriteListIdx + 1);
		// We can have only one behavior here
		if (stream) {
			_currentFrame->_mainChannels.behaviors.push_back(loadSpriteBehavior(stream, skipLog));
			delete stream;
		}
	}

	// Tempo channel
	if (_currentFrame->_mainChannels.tempoSpriteListIdx) {
		if (!skipLog)
			debugC(2, kDebugLoading, "Tempo channel");
		_currentFrame->_mainChannels.tempoSpriteInfo = loadSpriteInfo(_currentFrame->_mainChannels.tempoSpriteListIdx, skipLog);
	}

	// Transition channel
	if (_currentFrame->_mainChannels.transSpriteListIdx) {
		if (!skipLog)
			debugC(2, kDebugLoading, "Transition channel");
		_currentFrame->_mainChannels.transSpriteInfo = loadSpriteInfo(_currentFrame->_mainChannels.transSpriteListIdx, skipLog);
	}

	// Sound2 channel
	if (_currentFrame->_mainChannels.sound2SpriteListIdx) {
		if (!skipLog)
			debugC(2, kDebugLoading, "Sound2 channel");
		_currentFrame->_mainChannels.sound2SpriteInfo = loadSpriteInfo(_currentFrame->_mainChannels.sound2SpriteListIdx, skipLog);
	}

	// Sound1 channel
	if (_currentFrame->_mainChannels.sound1SpriteListIdx) {
		if (!skipLog)
			debugC(2, kDebugLoading, "Sound1 channel");
		_currentFrame->_mainChannels.sound1SpriteInfo = loadSpriteInfo(_currentFrame->_mainChannels.sound1SpriteListIdx, skipLog);
	}

	// Palette channel
	if (_currentFrame->_mainChannels.palette.spriteListIdx) {
		if (!skipLog)
			debugC(2, kDebugLoading, "Palette channel");
		_currentFrame->_mainChannels.palette.spriteInfo = loadSpriteInfo(_currentFrame->_mainChannels.palette.spriteListIdx, skipLog);
	}
}

void Score::seekToMemberInList(int frameNum) {
	if (frameNum < 1 || frameNum >= _numOfFrames) {
		warning("Score::seekToMemberInList(): frameNum %d out of bounds [1, %d)", frameNum, _numOfFrames);
		return;
	}

	_framesStream->seek(_indexStart + frameNum * 4, SEEK_SET);
	uint32 off = _framesStream->readUint32();
	uint32 size = _framesStream->readUint32() - off;

	debugC(3, kDebugLoading, "    off: 0x%x size: %d", _frameDataOffset + off, size);

	_framesStream->seek(_frameDataOffset + off, SEEK_SET);
}

bool Score::loadFrame(int frameNum, bool loadCast) {
	debugC(7, kDebugLoading, "****** Frame request %d, current pos: 0x%x, current frame number: %d", frameNum, (uint32)_framesStream->pos(), _curFrameNumber);

	int sourceFrame = _curFrameNumber;
	int targetFrame = frameNum;

	if (frameNum <= (int)_curFrameNumber) {
		debugC(7, kDebugLoading, "****** Resetting frame %d to start 0x%x", sourceFrame, (uint32)_framesStream->pos());
		// If we are going back, we need to rebuild frames from start
		_currentFrame->reset();

		// Reset position to start
		_framesStream->seek(_firstFramePosition);
		sourceFrame = 0;

		// Reset sprite contents
		for (auto &it : _currentFrame->_sprites)
			it->reset();
	}

	// Reset the copyback mask on all sprites, so we know what changed
	for (auto &it : _currentFrame->_sprites) {
		if (frameNum <= (int)_curFrameNumber) {
			// starting from rewind, copy back everything
			it->_copyBackMask = static_cast<uint32>(-1);
		} else {
			// starting at delta, only copy back changes
			it->_copyBackMask = 0;
		}
	}

	debugC(7, kDebugLoading, "****** Source frame %d to Destination frame %d, current offset 0x%x", sourceFrame, targetFrame, (uint32)_framesStream->pos());

	_curFrameNumber = sourceFrame + 1;
	while (sourceFrame < targetFrame - 1 && readOneFrame()) {
		sourceFrame++;
		_curFrameNumber = sourceFrame + 1;
	}

	// Finally read the target frame!
	debugC(2, kDebugLoading, "Loading target frame %d", targetFrame);

	bool isFrameRead = readOneFrame();
	if (!isFrameRead)
		return false;

	int64 pos = _framesStream->pos();

	if (_version >= kFileVer600)
		loadFrameSpriteDetails(loadCast);

	_framesStream->seek(pos, SEEK_SET);

	// We have read the frame, now update current frame number
	_curFrameNumber = targetFrame;

	if (loadCast) {
		// Load frame cast
		setSpriteCasts();
	}

	return true;
}

bool Score::readOneFrame() {
	uint16 channelSize;
	uint16 channelOffset;

	if (_framesStream->pos() - _frameDataOffset >= _framesStreamSize || _framesStream->eos())
		return false;

	uint16 frameSize = _framesStream->readUint16();
	debugC(4, kDebugLoading, "  pos: 0x%x frameSize: %d (0x%x) streamSize: %d", (uint32)(_framesStream->pos() - 2)	, frameSize, frameSize, _framesStreamSize);
	assert(frameSize < _framesStreamSize);

	debugC(3, kDebugLoading, "++++++++++ score load frame %d (frameSize %d) saveOffset", _curFrameNumber, frameSize);
	if (debugChannelSet(8, kDebugLoading)) {
		_framesStream->hexdump(MAX(0, frameSize - 2));
	}
	if (frameSize > 0) {
		frameSize -= 2;

		while (frameSize != 0) {

			if (_version < kFileVer400) {
				channelSize = _framesStream->readByte() * 2;
				channelOffset = _framesStream->readByte() * 2;
				frameSize -= channelSize + 2;
			} else {
				channelSize = _framesStream->readUint16();
				channelOffset = _framesStream->readUint16();
				frameSize -= channelSize + 4;
			}

			_currentFrame->readChannel(*_framesStream, channelOffset, channelSize, _version);
		}
		_currentFrame->clearGarbageSizes(_version);

		if (debugChannelSet(9, kDebugLoading)) {
			debugC(9, kDebugLoading, "%s", _currentFrame->formatChannelInfo().c_str());
		}

		debugC(8, kDebugLoading, "Score::readOneFrame(): Frame %d actionId: %s", _curFrameNumber, _currentFrame->_mainChannels.actionId.asString().c_str());
		return true;
	} else {
		warning("Score::readOneFrame(): Zero sized frame!? exiting loop until we know what to do with the tags that follow.");
	}

	return false; // Error in loading frame
}

Frame *Score::getFrameData(int frameNum){
	// This function is for previewing selected frame,
	// It doesn't make any changes to current render state
	// In case of any problem, it returns nullptr
	// Be sure to delete this frame after use

	// The score stream holds deltas, so the live frame, its number and the
	// stream position all have to survive the detour
	Frame *liveFrame = _currentFrame;
	uint32 liveFrameNumber = _curFrameNumber;
	int64 livePos = _framesStream->pos();

	_currentFrame = new Frame(this, _numChannelsDisplayed);
	_curFrameNumber = frameNum; // makes loadFrame() start from the first frame
	bool isFrameRead = loadFrame(frameNum, true);
	Frame *frame = _currentFrame;

	_currentFrame = liveFrame;
	_curFrameNumber = liveFrameNumber;
	_framesStream->seek(livePos);

	if (!isFrameRead) {
		delete frame;
		return nullptr;
	}
	return frame;
}

// The cast members of the sprites of the frames from..to, each one once
Common::Array<CastMember *> Score::getUsedCasts(int firstFrame, int lastFrame) {
	Common::Array<CastMember *> result;
	Common::HashMap<CastMemberID, bool> seen;

	firstFrame = MAX(firstFrame, 1);
	lastFrame = MIN<int>(lastFrame, getFramesNum());
	if (firstFrame > lastFrame || !_framesStream)
		return result;

	// As in getFrameData(), but going on from one frame to the next
	Frame *liveFrame = _currentFrame;
	uint32 liveFrameNumber = _curFrameNumber;
	int64 livePos = _framesStream->pos();

	_currentFrame = new Frame(this, _numChannelsDisplayed);
	_curFrameNumber = firstFrame; // makes loadFrame() start from the first frame
	for (int i = firstFrame; i <= lastFrame && loadFrame(i, true); i++) {
		for (auto &sprite : _currentFrame->_sprites) {
			if (!sprite->_cast || seen.contains(sprite->_castId))
				continue;
			seen[sprite->_castId] = true;
			result.push_back(sprite->_cast);
		}
	}
	delete _currentFrame;

	_currentFrame = liveFrame;
	_curFrameNumber = liveFrameNumber;
	_framesStream->seek(livePos);
	return result;
}

void Score::setSpriteCasts() {
	// Update sprite cache of cast pointers/info
	for (uint16 j = 0; j < _currentFrame->_sprites.size(); j++) {
		// A film loop's own score stores castLib -1 for the loop's own cast
		// (Loranga's menu). FilmLoopCastMember resolves it when it draws.
		if (!_haveInteractivity && _currentFrame->_sprites[j]->_castId.castLib < 0)
			continue;
		_currentFrame->_sprites[j]->setCast(_currentFrame->_sprites[j]->_castId);

		debugC(8, kDebugLoading, "Score::setSpriteCasts(): Frame: 0 Channel: %d castId: %s type: %d (%s)",
			 j, _currentFrame->_sprites[j]->_castId.asString().c_str(), _currentFrame->_sprites[j]->_spriteType,
			spriteType2str(_currentFrame->_sprites[j]->_spriteType));
	}

	if (_channels.size() == 0) {
		for (uint i = 0; i < _currentFrame->_sprites.size(); i++) {
			_channels.push_back(new Channel(this, _currentFrame->_sprites[i], i));
		}
	}
}

void Score::loadLabels(Common::SeekableReadStreamEndian &stream) {
	if (debugChannelSet(5, kDebugLoading)) {
		debug("Score::loadLabels()");
		stream.hexdump(stream.size());
	}

	_labels = new Common::SortedArray<Label *>(compareLabels);
	uint16 count = stream.readUint16() + 1;
	uint32 offset = count * 4 + 2;

	uint16 frame = stream.readUint16();
	uint32 stringPos = stream.readUint16() + offset;

	for (uint16 i = 1; i < count; i++) {
		uint16 nextFrame = stream.readUint16();
		uint32 nextStringPos = stream.readUint16() + offset;
		uint32 streamPos = stream.pos();

		stream.seek(stringPos);
		Common::String label;
		Common::String comment = "";
		char ch;

		uint32 j = stringPos;
		// handle label
		while (j < nextStringPos) {
			j++;
			ch = stream.readByte();
			if (ch == '\r')
				break;
			label += ch;
		}
		// handle label comments
		while (j < nextStringPos) {
			j++;
			ch = stream.readByte();
			if (ch == '\r')
				ch = '\n';
			comment += ch;
		}

		label = _movie->getCast()->decodeString(label).encode(Common::kUtf8);

		_labels->insert(new Label(label, frame, comment));
		stream.seek(streamPos);

		frame = nextFrame;
		stringPos = nextStringPos;
	}

	debugC(2, kDebugLoading, "****** Loading labels");
	for (auto &j : *_labels) {
		debugC(2, kDebugLoading, "Frame %d, Label '%s', Comment '%s'", j->number, utf8ToPrintable(j->name).c_str(), j->comment.c_str());
	}
}

int Score::compareLabels(const void *a, const void *b) {
	return ((const Label *)a)->number - ((const Label *)b)->number;
}

void Score::loadActions(Common::SeekableReadStreamEndian &stream) {
	debugC(2, kDebugLoading, "****** Loading Actions VWAC");

	uint16 count = stream.readUint16() + 1;
	uint32 offset = count * 4 + 2;

	byte id = stream.readByte();

	byte subId = stream.readByte(); // I couldn't find how it used in continuity (except print). Frame actionId = 1 byte.
	uint32 stringPos = stream.readUint16() + offset;

	// The subId is the action's type, which Director sets when the script
	// is entered. The player goes by the type, not the text: The
	// Apartment's D2 editableText makes its field editable with a script
	// reading "editableSprite", and a type-2 script of "zzz" works as well
	// in MacroMind Player 2.0.1.
	for (uint16 i = 1; i <= count; i++) {
		if (subId == kActionEditableText || subId == kActionMoveableSprite || subId == kActionVideoWorksWindow)
			_immediateActions[i] = static_cast<ActionType>(subId);

		uint16 nextId = stream.readByte();
		byte nextSubId = stream.readByte();
		uint32 nextStringPos = stream.readUint16() + offset;
		uint32 streamPos = stream.pos();

		stream.seek(stringPos);

		Common::String script = stream.readString(0, nextStringPos - stringPos);
		_actions[i] = _movie->getCast()->decodeString(script).encode(Common::kUtf8);

		debugC(3, kDebugLoading, "Action index: %d id: %d nextId: %d subId: %d, code: %s", i, id, nextId, subId, _actions[i].c_str());

		stream.seek(streamPos);

		id = nextId;
		subId = nextSubId;
		stringPos = nextStringPos;

		if ((int32)stringPos == stream.size())
			break;
	}

	for (auto &j : _actions) {
		if (!j._value.empty()) {
			if (ConfMan.getBool("dump_scripts"))
				_movie->getCast()->dumpScript(j._value.c_str(), kScoreScript, j._key);

			// An editableText or moveableSprite action only sets the
			// sprite's flag: clicking the sprite runs nothing
			if (_immediateActions.contains(j._key))
				continue;

			_movie->getMainLingoArch()->addCode(j._value, kScoreScript, j._key, nullptr, kLPPTrimGarbage);
		}
	}
}

Common::String Score::formatChannelInfo() {
	Frame &frame = *_currentFrame;
	Common::String result;
	CastMemberID defaultPalette = _vm->getCurrentMovie()->_defaultPalette;
	result += Common::String::format("TMPO:   tempo: %d, skipFrameFlag: %d, blend: %d, currentFPS: %d\n",
		frame._mainChannels.tempo, frame._mainChannels.skipFrameFlag, frame._mainChannels.blend, _currentFrameRate);
	if (!frame._mainChannels.palette.paletteId.isNull()) {
		result += Common::String::format("PAL:    paletteId: %s, firstColor: %d, lastColor: %d, flags: %d, cycleCount: %d, speed: %d, frameCount: %d, fade: %d, delay: %d, style: %d, currentId: %s, defaultId: %s\n",
			frame._mainChannels.palette.paletteId.asString().c_str(), frame._mainChannels.palette.firstColor, frame._mainChannels.palette.lastColor, frame._mainChannels.palette.flags,
			frame._mainChannels.palette.cycleCount, frame._mainChannels.palette.speed, frame._mainChannels.palette.frameCount,
			frame._mainChannels.palette.fade, frame._mainChannels.palette.delay, frame._mainChannels.palette.style, _vm->_lastPalette.asString().c_str(), defaultPalette.asString().c_str());
	} else {
		result += Common::String::format("PAL:    paletteId: 000, currentId: %s, defaultId: %s\n", _vm->_lastPalette.asString().c_str(), defaultPalette.asString().c_str());
	}
	result += Common::String::format("TRAN:   transType: %d, transDuration: %d, transChunkSize: %d\n",
		frame._mainChannels.transType, frame._mainChannels.transDuration, frame._mainChannels.transChunkSize);
	result += Common::String::format("SND: 1  sound1: %d, soundType1: %d\n", frame._mainChannels.sound1.member, frame._mainChannels.soundType1);
	result += Common::String::format("SND: 2  sound2: %d, soundType2: %d\n", frame._mainChannels.sound2.member, frame._mainChannels.soundType2);
	result += Common::String::format("LSCR:   actionId: %s\n", frame._mainChannels.actionId.asString().c_str());

	bool skipped = false;

	for (int i = 0; (i < frame._numChannels && ((i + 1) < (int)_channels.size())); i++) {
		Channel &channel = *_channels[i + 1];
		Sprite &sprite = *channel._sprite;
		if (sprite._castId.member) {
			result += Common::String::format("CH: %-3d - %s\n", i + 1, channel.formatInfo().c_str());
			if (!sprite._behaviors.empty()) {
				result += Common::String::format("        behaviours: ");
				for (auto &it : sprite._behaviors) {
					result += Common::String::format("(%s), ", it.toString().c_str());
				}
				result += Common::String::format("\n");
			}

			skipped = false;
		} else {
			if (i == frame._numChannels - 1 || (i > 0 && _channels[i]->_sprite->_castId.member)) {
				result += Common::String::format("CH: %-3d - [sprite: castId: 000]\n", i + 1);
			} else {
				if (!skipped) {
					result += "...\n";
					skipped = true;
				}
			}
		}
	}

	return result;

}

// Serializes the D6+ VWSC wrapper: 12-byte header, sprite-detail offset
// index, entry 0 (the frames stream, re-serialized as one full frame
// followed by channel deltas) and the remaining detail entries copied
// from the retained stream. Returns false when the loaded index isn't
// usable (the caller then keeps the original bytes).
bool Score::buildD6Score(Common::MemoryWriteStreamDynamic &out) {
	// The detail offsets include the trailing end-of-data sentinel
	if (!_framesStream || !_spriteDetailIndexValid || _spriteDetailOffsets.size() < 2 || _scoreCache.empty())
		return false;

	// Validate the retained offsets: monotonic and within the stream
	for (uint i = 1; i < _spriteDetailOffsets.size(); i++)
		if (_spriteDetailOffsets[i] < _spriteDetailOffsets[i - 1] || _spriteDetailOffsets[i] > (uint32)_framesStream->size())
			return false;

	uint32 channelSize, mainChannelSize;
	if (_version >= kFileVer600 && _version < kFileVer700) {
		channelSize = kSprChannelSizeD6;
		mainChannelSize = kMainChannelSizeD6;
	} else if (_version >= kFileVer700 && _version < kFileVer1200) {
		channelSize = kSprChannelSizeD7;
		mainChannelSize = kMainChannelSizeD7;
	} else {
		return false;
	}

	uint32 numEntries = _spriteDetailOffsets.size() - 1;

	// Serialize each frame's channels; emit a full first frame, then only
	// the channels that changed (the chunk format readOneFrame() consumes)
	Common::MemoryWriteStreamDynamic frames(DisposeAfterUse::YES);
	Common::Array<byte> prev;
	for (uint f = 0; f < _scoreCache.size(); f++) {
		Frame &frame = *_scoreCache[f];
		uint numSprites = frame._sprites.size();

		// Serialize the frame's whole channel buffer
		Common::MemoryWriteStreamDynamic cur(DisposeAfterUse::YES);
		frame.writeMainChannels(&cur, _version);
		for (uint ch = 1; ch < numSprites; ch++) {
			if (_version < kFileVer700)
				writeSpriteDataD6(&cur, *frame._sprites[ch]);
			else
				writeSpriteDataD7(&cur, *frame._sprites[ch]);
		}

		// The chunk offsets below assume exactly this layout; a mismatch
		// means a channel writer is out of sync with its reader
		if ((uint32)cur.size() != mainChannelSize + (numSprites - 1) * channelSize) {
			warning("Score::buildD6Score(): channel buffer is %d bytes, expected %d; falling back",
				(int)cur.size(), mainChannelSize + (numSprites - 1) * channelSize);
			return false;
		}

		// Collect the chunks that differ from the previous frame
		struct Chunk { uint32 offset, size; };
		Common::Array<Chunk> chunks;
		const byte *data = cur.getData();
		if (prev.empty()) {
			chunks.push_back({0, (uint32)cur.size()});
		} else {
			for (uint ch = 0; ch < numSprites; ch++) {
				uint32 off = ch ? mainChannelSize + (ch - 1) * channelSize : 0;
				uint32 size = ch ? channelSize : mainChannelSize;
				if (off + size > (uint32)cur.size() || off + size > prev.size() ||
						memcmp(data + off, prev.data() + off, size))
					chunks.push_back({off, size});
			}
		}

		uint32 frameSize = 2;
		for (auto &c : chunks)
			frameSize += 4 + c.size;
		// All the on-disk fields are 16-bit
		if (frameSize > 0xFFFF || (chunks.size() && chunks[chunks.size() - 1].offset > 0xFFFF))
			return false;
		frames.writeUint16BE(frameSize);
		for (auto &c : chunks) {
			frames.writeUint16BE(c.size);
			frames.writeUint16BE(c.offset);
			frames.write(data + c.offset, c.size);
		}

		prev.resize(cur.size());
		memcpy(prev.data(), data, cur.size());
	}

	// entry 0 = 20-byte frames header + the frame data
	uint32 entry0Size = 20 + frames.size();

	Common::Array<uint32> offsets(numEntries + 1);
	offsets[0] = 0;
	offsets[1] = entry0Size;
	for (uint i = 1; i < numEntries; i++)
		offsets[i + 1] = offsets[i] + (_spriteDetailOffsets[i + 1] - _spriteDetailOffsets[i]);

	uint32 dataLen = offsets[numEntries];
	uint32 total = 12 + 12 + (numEntries + 1) * 4 + dataLen;

	out.writeUint32BE(total);
	out.writeSint32BE(_scoreWrapperVer);
	out.writeUint32BE(12);					// the index follows this header

	out.writeSint32BE(numEntries);
	out.writeSint32BE(numEntries + 1);
	out.writeUint32BE(dataLen);
	for (uint i = 0; i <= numEntries; i++)
		out.writeUint32BE(offsets[i]);

	out.writeUint32BE(entry0Size);
	out.writeSint32BE(20);					// frame data follows this header
	out.writeUint32BE(_scoreCache.size());	// the loader recomputes this anyway
	out.writeUint16BE(_framesVersion);
	out.writeUint16BE(_spriteRecordSize);
	out.writeUint16BE(_numChannels);
	out.writeUint16BE(_numChannelsDisplayed);
	out.write(frames.getData(), frames.size());

	// The remaining detail entries (sprite info, behaviors, names) can't
	// change at runtime; copy them from the retained stream
	for (uint i = 1; i < numEntries; i++) {
		uint32 size = _spriteDetailOffsets[i + 1] - _spriteDetailOffsets[i];
		if (!size)
			continue;
		byte *buf = (byte *)malloc(size);
		_framesStream->seek(_spriteDetailOffsets[i], SEEK_SET);
		if (_framesStream->read(buf, size) != size) {
			free(buf);
			return false;
		}
		out.write(buf, size);
		free(buf);
	}

	return true;
}

void Score::writeVWSCResource(Common::SeekableWriteStream *writeStream, uint32 offset) {
	uint32 channelSize = 0;
	uint32 mainChannelSize = 0;
	if (_version >= kFileVer400 && _version < kFileVer500) {
		channelSize = kSprChannelSizeD4;
		mainChannelSize = kMainChannelSizeD4;
	} else if (_version >= kFileVer500 && _version < kFileVer600) {
		channelSize = kSprChannelSizeD5;
		mainChannelSize = kMainChannelSizeD5;
	} else if (_version >= kFileVer600 && _version < kFileVer1200) {
		Common::MemoryWriteStreamDynamic buf(DisposeAfterUse::YES);
		if (!buildD6Score(buf)) {
			warning("Score::writeVWSCResource: Could not serialize the D6+ score");
			return;
		}
		writeStream->seek(offset);
		writeStream->writeUint32LE(MKTAG('V', 'W', 'S', 'C'));
		writeStream->writeUint32LE(buf.size());
		writeStream->write(buf.getData(), buf.size());
		return;
	} else {
		warning("Score::writeVWSCResource: Writing this Director version is not supported yet");
		return;
	}

	writeStream->seek(offset);

	uint32 scoreSize = getVWSCResourceSize();

	writeStream->writeUint32LE(MKTAG('V', 'W', 'S', 'C'));
	writeStream->writeUint32LE(scoreSize);

	// The format of a score is similar to that of FilmLoopCastMember, or rather its vice-verca
	writeStream->writeUint32BE(scoreSize);

	// Headers
	writeStream->writeUint32BE(0);		// frame10Offset
	writeStream->writeUint32BE(0);		// numOfFrames
	writeStream->writeUint16BE(_framesVersion);
	writeStream->writeUint16BE(_spriteRecordSize);
	writeStream->writeUint16BE(_numChannels);

	writeStream->writeUint16BE(_numChannelsDisplayed);		// In case _framesVersion > 13, we ignore this while loading

	// until there are no more frames
		// size of the frame ->
		// until there are no more channels in the frame
			// width of message (One chunk of data) (This is the size of data for the sprite that needs to be read) ->
			// order of message (this order tells us the channel we're reading) ->
			// 1-20 bytes of Sprite data

	for (uint it = 0; it < _scoreCache.size(); it ++) {
		Frame frame = *(_scoreCache[it]);

		// The frame._sprites had an empty 0th index
		writeStream->writeUint16BE((mainChannelSize + 4) + (frame._sprites.size() - 1) * (channelSize + 4) + 2);		// frameSize

		// It's not necessary to make this code this modular, but for the sake of paralleling loading code
		// dividing this writing function into different parts
		// writeFrame is parallel to the combination of (loadFrame() and readOneFrame())
		writeFrame(writeStream, frame, channelSize, mainChannelSize);
	}
}

void Score::writeFrame(Common::SeekableWriteStream *writeStream, Frame frame, uint32 channelSize, uint32 mainChannelSize) {
	// The first sprite is the main channel
	writeStream->writeUint16BE(mainChannelSize);
	// the offset for the main channel should be 0 since we're writing all the 40/48 bytes
	writeStream->writeUint16BE(0);
	frame.writeMainChannels(writeStream, _version);

	for (uint it = 1; it < frame._sprites.size(); it++) {
		Sprite sprite = *(frame._sprites[it]);

		writeStream->writeUint16BE(channelSize);
		writeStream->writeUint16BE(((it - 1) * channelSize) + mainChannelSize);

		if (_version >= kFileVer400 && _version < kFileVer500) {
			writeSpriteDataD4(writeStream, sprite);
		} else if (_version >= kFileVer500 && _version < kFileVer600) {
			writeSpriteDataD5(writeStream, sprite);
		} else if (_version >= kFileVer600 && _version < kFileVer700) {
			writeSpriteDataD6(writeStream, sprite);
		} else if (_version >= kFileVer700 && _version < kFileVer1200) {
			writeSpriteDataD7(writeStream, sprite);
		}
	}
}

uint32 Score::getVWSCResourceSize() {
	uint32 channelSize = 0;
	uint32 mainChannelSize = 0;
	if (_version >= kFileVer400 && _version < kFileVer500) {
		channelSize = kSprChannelSizeD4;
		mainChannelSize = kMainChannelSizeD4;
	} else if (_version >= kFileVer500 && _version < kFileVer600) {
		channelSize = kSprChannelSizeD5;
		mainChannelSize = kMainChannelSizeD5;
	} else if (_version >= kFileVer600 && _version < kFileVer1200) {
		Common::MemoryWriteStreamDynamic buf(DisposeAfterUse::YES);
		if (!buildD6Score(buf))
			return 0;	// keep the original bytes
		return buf.size();
	} else {
		warning("Score::getVWSCResourceSize: Director version unsupported");
		return 0;
	}

	uint32 framesSize = 0;
	for (Frame *frame : _scoreCache) {
		// Frame size
		framesSize += 2;

		framesSize += (2 + 2 + mainChannelSize);
		for (uint it = 1; it < frame->_sprites.size(); it++) {
			// message width: 2 bytes
			// order: 2 bytes
			// Sprite data: 20 bytes
			framesSize += 2 + 2 + channelSize;
		}
	}
	// _firstFramePosition is the header size
	// header + frames (main channel + sprite channels) (20 bytes)
	return _firstFramePosition + framesSize;
}

Common::MemoryReadStreamEndian *Score::getSpriteDetailsStream(int spriteIdx) {
	Common::MemoryReadStreamEndian *stream = nullptr;

	if (!_framesStream || _spriteDetailOffsets.size() == 0)
		return nullptr;

	if (spriteIdx >= 0 && spriteIdx < (int)_spriteDetailOffsets.size() - 1) {
		uint32 size = _spriteDetailOffsets[spriteIdx + 1] - _spriteDetailOffsets[spriteIdx];

		_spriteDetailAccessed[spriteIdx] = true;

		if (!size)
			return nullptr;

		byte *data = (byte *)malloc(size);
		_framesStream->seek(_spriteDetailOffsets[spriteIdx], SEEK_SET);
		_framesStream->read(data, size);
		stream = new Common::MemoryReadStreamEndian(data, size, _framesStream->isBE(), DisposeAfterUse::YES);
	}

	return stream;
}

} // End of namespace Director
