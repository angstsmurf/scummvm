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

#include "common/debug.h"
#include "common/file.h"
#include "common/system.h"
#include "common/macresman.h"

#include "graphics/macgui/macbutton.h"
#include "graphics/macgui/mactext.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/debugger.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-profiler.h"
#include "director/movie.h"
#include "director/videocontroller.h"
#include "director/window.h"
#include "director/score.h"
#include "director/channel.h"
#include "director/sound.h"
#include "director/sprite.h"
#include "director/util.h"
#include "director/videoworks-window.h"
#include "director/castmember/digitalvideo.h"
#include "director/castmember/bitmap.h"
#include "director/castmember/castmember.h"
#include "director/castmember/filmloop.h"
#include "director/castmember/text.h"
#include "director/debugger/debugtools.h"
#include "graphics/managed_surface.h"

namespace Director {

bool commandsWindowCallback(Graphics::WindowClick click, Common::Event &event, void *window) {
	Window *w = (Window*)window;
	return w->processWMEvent(click, event);
}

Window::Window(int id, bool scrollable, bool resizable, bool editable, Graphics::MacWindowManager *wm, DirectorEngine *vm, bool isStage)
: Object<Window>("Window") {
	_vm = vm;
	_wm = wm;
	_isStage = isStage;
	_stageColor = _wm->_colorBlack;
	_puppetTransition = nullptr;
	_soundManager = new DirectorSound(this);
	_videoControllers = new VideoControllers(this);
	_lingoState = new LingoState;
	_lingoPlayState = nullptr;
	_actorList = new Datum;
	_actorList->type = ARRAY;
	_actorList->u.farr = new FArray;

	_currentMovie = nullptr;
	_nextMovie.frameI = -1;
	_newMovieStarted = true;
	_newMovieFirstDraw = true;

	_objType = kWindowObj;
	// The start frame of --start-movie is for the stage only
	_startFrame = isStage ? _vm->getStartMovie().startFrame : -1;

	_windowType = -1;
	_isModal = false;
	_wasShown = false;
	_inOpenClose = false;
	_skipFrameAdvance = false;
	_goStartTick = 0;
	_resetScreen = false;
	_playbackPaused = false;

	// Owned by the window manager
	_window = new Graphics::MacWindow(id, scrollable, resizable, editable, wm);
	_window->setDraggable(!_isStage);

	_window->setCallback(commandsWindowCallback, this);

	updateBorderType();
}

Window::~Window() {
	delete _lingoState;
	if (_lingoPlayState)
		delete _lingoPlayState;
	delete _actorList;
	delete _soundManager;
	delete _videoControllers;
	delete _currentMovie;
	for (uint i = 0; i < _frozenLingoStates.size(); i++)
		delete _frozenLingoStates[i];
	if (_puppetTransition)
		delete _puppetTransition;
	if (_isModal) {
		_wm->setLockedWidget(nullptr);
		_isModal = false;
	}
	if (_videoWorksWindow)
		g_director->_wm->removeWindow(_videoWorksWindow);
	g_director->_wm->removeWindow(_window);
	g_director->_wm->removeMarked();
	_videoWorksWindow = nullptr;
	_window = nullptr;
}

void Window::invertChannel(Channel *channel, const Common::Rect &destRect) {
	const Graphics::Surface *mask;

	// in D3, we have inverted QDshape
	if (channel->_sprite->isQDShape() && channel->_sprite->_ink == kInkTypeMatte)
		mask = channel->_sprite->getQDMatte();
	else
		mask = channel->getMask(true);

	Common::Rect srcRect = channel->getBbox();
	srcRect.clip(destRect);

	// let compiler to optimize it
	int xoff = srcRect.left - channel->getBbox().left;
	int yoff = srcRect.top - channel->getBbox().top;

	Graphics::ManagedSurface *composeSurface = _window->getSurface();

	// Director flips the bits of the raw pixels, like QuickDraw's InvertRgn.
	// On an 8-bit screen that's the palette index, not the colour.
	const Graphics::PixelFormat &format = _wm->_pixelformat;
	const uint32 flip = format.bytesPerPixel == 1 ? 0xff : format.ARGBToColor(0, 0xff, 0xff, 0xff);

	for (int i = 0; i < srcRect.height(); i++) {
		const byte *msk = mask ? (const byte *)mask->getBasePtr(xoff, yoff + i) : nullptr;

		for (int j = 0; j < srcRect.width(); j++) {
			if (msk && !msk[j])
				continue;
			const int x = srcRect.left + j, y = srcRect.top + i;
			composeSurface->setPixel(x, y, composeSurface->getPixel(x, y) ^ flip);
		}
	}
}

// Invert the sprite on the screen, sprites above it included
void Window::invertHilite(Channel *channel) {
	if (!channel->_sprite->shouldHilite())
		return;
	invertChannel(channel, _window->getSurface()->getBounds());
	_window->setContentDirty(true);
}

void Window::drawFrameCounter(Graphics::ManagedSurface *blitTo) {
	const Graphics::Font *font = FontMan.getFontByUsage(Graphics::FontManager::kConsoleFont);
	Common::String msg = Common::String::format("Frame: %d", g_director->getCurrentMovie()->getScore()->getCurrentFrameNum());
	uint32 width = font->getStringWidth(msg);

	blitTo->fillRect(Common::Rect(blitTo->w - 3 - width, 1, blitTo->w - 1, font->getFontHeight() + 1), _wm->_colorBlack);
	font->drawString(blitTo, msg, blitTo->w - 1 - width, 3, width, _wm->_colorBlack);
	font->drawString(blitTo, msg, blitTo->w - 2 - width, 2, width, _wm->_colorWhite);
}

void Window::drawChannelBox(Director::Movie *currentMovie, Graphics::ManagedSurface *blitTo, int selectedChannel) {
	const Graphics::Font *font = FontMan.getFontByUsage(Graphics::FontManager::kConsoleFont);
	Channel *channel = currentMovie->getScore()->_channels[selectedChannel];

	if (!channel->isEmpty()) {
		Common::Rect bbox = channel->getBbox();
		blitTo->frameRect(bbox, g_director->_wm->_colorWhite);

		font->drawString(blitTo, Common::String::format("m: %d, l: %d, ch: %d, fr: %d", channel->_sprite->_castId.member, channel->_sprite->_castId.castLib, selectedChannel, channel->_filmLoopFrame ? channel->_filmLoopFrame : channel->_movieTime), bbox.left + 3, bbox.top + 3, 128, g_director->_wm->_colorBlack);
		font->drawString(blitTo, Common::String::format("m: %d, l: %d, ch: %d, fr: %d", channel->_sprite->_castId.member, channel->_sprite->_castId.castLib, selectedChannel, channel->_filmLoopFrame ? channel->_filmLoopFrame : channel->_movieTime), bbox.left + 2, bbox.top + 2, 128, g_director->_wm->_colorWhite);
	}
}

static void addMergedArea(Common::Array<Common::Rect> &areas, Common::Rect rect) {
	if (rect.isEmpty())
		return;
	// Absorb every area the rect overlaps (touching edges don't count, as
	// with SectRect), and repeat while the grown rect reaches new ones
	bool merged;
	do {
		merged = false;
		for (uint i = 0; i < areas.size(); i++) {
			if (rect.intersects(areas[i])) {
				rect.extend(areas[i]);
				areas.remove_at(i);
				merged = true;
				break;
			}
		}
	} while (merged);
	areas.push_back(rect);
}

// Up to D5, a digital video stays on the stage when its sprite moves or
// goes away, if it plays direct to stage or the player is the Windows one.
// Measured in Win D5 (T_DTSV01-03), Win D4 and Mac D4 (T_DVID11, and
// T_DVID12 with directToStage off, which only Mac D4 erases), and the Mac
// D3 projector: in Gadget's museum (13_museum-holo) each mirror keeps the
// last frame of its turning clip after the clip's span ends, over a
// background still that shows it unturned.
static bool keepsVideo(Channel *chan) {
	if (g_director->getVersion() >= 600)
		return false;
	if (!chan->_sprite->_cast || chan->_sprite->_cast->_type != kCastDigitalVideo)
		return false;
	return chan->isVideoDirectToStage() || g_director->getPlatform() == Common::kPlatformWindows;
}

// A sprite that was drawn with trails is not erased where it was. Neither
// is a digital video: never on Windows, nor when keepsVideo() says so, and
// otherwise not when it has trails now.
static bool keepsOldArea(Channel *chan) {
	// A new text or picture in the member itself replaces the old one even
	// with trails (T_TRLF01: the word labels of Me & My World)
	if (g_director->getVersion() < 600 && chan->_contentChanged && chan->_sprite->_cast &&
			chan->_lastRenderedCastId == chan->_sprite->_castId)
		return false;
	if (chan->_lastTrail)
		return true;

	const bool isVideo = chan->_sprite->_cast && chan->_sprite->_cast->_type == kCastDigitalVideo;
	// A video that takes over the channel erases whatever was there, another
	// video too: D3 for Mac, 0x358d4 (BioFlix: the film takes the channel of a
	// button), and T_DVID15 in D4.0.4 for Windows. Any other sprite leaves the
	// picture of the video.
	const bool newMember = chan->_lastRenderedCastId != chan->_sprite->_castId;
	if (isVideo && newMember)
		return false;
	if (chan->_lastVideoKept)
		return true;
	return isVideo && (keepsVideo(chan) || chan->isTrail() || g_director->getPlatform() == Common::kPlatformWindows);
}

void Window::renderChannel(Channel *channel, const Common::Rect &rect, Graphics::ManagedSurface *blitTo, bool invert) {
	renderRect(rect, blitTo, (channel->isTrail() || channel->isVideoDirectToStage()) ? channel : nullptr, invert ? channel : nullptr);
}

void Window::renderRect(const Common::Rect &rect, Graphics::ManagedSurface *blitTo, Channel *trailChannel, Channel *invertedChannel, const Common::Array<Channel *> *leftOut) {
	Score *score = _currentMovie->getScore();
	if (rect.isEmpty())
		return;
	Common::Array<Channel *> dirtyChannels = score->getSpriteIntersections(rect);
	Common::Array<Channel *> appendix;
	Common::Rect r = rect;
	r.clip(blitTo->getBounds());
	size_t idx = 0;
	// move direct-to-stage layers to the end of the list
	while (idx < dirtyChannels.size()) {
		Channel *ch = dirtyChannels[idx];
		if (ch->isActiveVideo() && ch->isVideoDirectToStage()) {
			appendix.push_back(ch);
			dirtyChannels.remove_at(idx);
			continue;
		}
		idx++;
	}
	for (auto &it : appendix) {
		dirtyChannels.push_back(it);
	}

	size_t startIdx = 0;
	if (trailChannel) {
		// don't redraw anything stationary below the target
		for (size_t i = 0; i < dirtyChannels.size(); i++) {
			if (dirtyChannels[i] == trailChannel) {
				startIdx = i;
				break;
			}
		}
	} else {
		blitTo->fillRect(r, _stageColor);
	}
	debugC(7, kDebugImages, "Window::renderChannel(): rect (%d, %d, %d, %d), %d overlapping channels", r.left, r.top, r.right, r.bottom, dirtyChannels.size());

	for (size_t i = startIdx; i < dirtyChannels.size(); i++) {
		Channel *ch = dirtyChannels[i];

		if (leftOut && Common::find(leftOut->begin(), leftOut->end(), ch) != leftOut->end())
			continue;

		if (ch->_visible && !ch->_hideFromStage) {
			if (ch->_sprite && ch->_sprite->_cast)
				ch->_sprite->_cast->setUnloaded(false);
			if (ch->hasSubChannels()) {
				renderSubChannels(ch, r, blitTo, nullptr);
			} else {
				inkBlitFrom(ch, r, blitTo);
				if (ch == invertedChannel)
					invertChannel(ch, r);
			}
		}
	}
	addDirtyRect(r);
}

void Window::renderSubChannels(Channel *ch, Common::Rect clip, Graphics::ManagedSurface *blitTo, const SubChannelParent *parent) {
	// A cropped film loop never draws outside its sprite, and neither does a
	// linked movie (Melody's Daring Dive in Unwrap the Magic).
	if (ch->_sprite->_cast->_type == kCastMovie ||
			(ch->_sprite->_cast->_type == kCastFilmLoop && ((FilmLoopCastMember *)ch->_sprite->_cast)->_crop))
		clip.clip(ch->getBbox());
	if (clip.isEmpty())
		return;

	Common::Array<Channel> *list = ch->getSubChannels();
	if (!list)
		return;
	for (uint i = 0; i < list->size(); i++) {
		Channel *k = &(*list)[i];
		// Film loops can hold film loops. Each member keeps one list of
		// subchannels, so a loop never opens one of its parents again.
		if (k->hasSubChannels() && k->_sprite->_cast->_type == kCastFilmLoop) {
			SubChannelParent self = { ch->_sprite->_cast, parent };
			bool nested = false;
			for (const SubChannelParent *p = &self; p; p = p->parent)
				nested |= (p->member == k->_sprite->_cast);
			if (!nested)
				renderSubChannels(k, clip, blitTo, &self);
		} else {
			inkBlitFrom(k, clip, blitTo);
		}
	}
}

// The player for VideoWorks II movies draws a frame around the text that is
// edited. It becomes part of the area that is drawn again when the sprite
// changes (version 3.8, 0x13818 and 0xea9a; version 2.2, 0x3ebe).
void Window::drawVideoWorksFieldFrame(Graphics::ManagedSurface *blitTo) {
	if (!_currentMovie->getArchive() || !_currentMovie->getArchive()->isVideoWorks() || !_currentMovie->_videoWorksFieldFrame)
		return;

	for (auto &chan : _currentMovie->getScore()->_channels) {
		if (!chan->_visible || !chan->isActiveText())
			continue;
		Common::Rect frame = chan->getBbox();
		frame.grow(2);
		frame.left -= 2;
		frame.right += 2;
		blitTo->frameRect(frame, g_director->_wm->_colorBlack);
		chan->_lastRenderedBbox = frame;
		addDirtyRect(frame);
		return;
	}
}

bool Window::render(bool forceRedraw, Graphics::ManagedSurface *blitTo) {
	if (!_currentMovie)
		return false;

	// An embedded movie is composited via getSubChannels(); it must never
	// render the shared window itself (e.g. from its own updateStage), which
	// would draw its channels at the embedded movie's native origin.
	if (_currentMovie->_isEmbedded)
		return false;

	// While "the updateLock" is set, the stage keeps its old picture.
	// Channels stay marked for redraw, so unlocking draws everything.
	if (_updateLock && !blitTo)
		return false;

	if (!blitTo)
		blitTo = _window->getSurface();

	Score *score = _currentMovie->getScore();

	// Up to D5 the highlight is only on the screen, see Movie::setHiliteChannel()
	Channel *hiliteChannel = nullptr;
	if (g_director->getVersion() >= 600)
		hiliteChannel = score->getChannelById(_currentMovie->_currentHiliteChannelId);

	if (_resetScreen) {
		_resetScreen = false;
		forceRedraw = true;
	}
	if (_newMovieFirstDraw) {
		_newMovieFirstDraw = false;
		forceRedraw = true;
	}

	if (forceRedraw) {
		blitTo->clear(_stageColor);
		_window->markAllDirty();
	}

	// for each channel
	// - check to see if it needs a redraw
	// - if it does:
	//	- if trails, just draw the sprite again
	//	- if not:
	//	 - draw every sprite underneath, then the sprite
	//	- disable redraw flag
	debugC(7, kDebugImages, "Window::render(): starting draw cycle for frame %d", score->getCurrentFrameNum());
	uint32 renderStartTime = g_system->getMillis();

	if (!forceRedraw) {
		// D5 first collects the changed areas, replacing any two that
		// overlap with their union, then redraws each
		// collected area from scratch. Pixels no sprite owns, like a
		// panorama an XCMD drew straight to the stage, get erased whenever
		// a merged area spans them. Trails sprites are drawn on top
		// afterwards and leave their old area alone. The D4 Windows
		// projector does the same, and so do the Mac D3 (L-Zone) and D2
		// (Warlock) projectors, so assume every version does.
		Common::Array<Common::Rect> areas;
		Common::Array<Channel *> trails;

		for (size_t i = 0; i < score->_channels.size(); i++) {
			Channel *chan = score->_channels[i];
			if (!chan->_needsDraw)
				continue;
			Common::Rect bbox = chan->getDrawnRect();

			debugC(7, kDebugImages, "Window::render(): drawing channel %d", (int)i);

			if (!keepsOldArea(chan))
				addMergedArea(areas, chan->_lastRenderedBbox);
			if (chan->isTrail() || chan->isVideoDirectToStage())
				trails.push_back(chan);
			else
				addMergedArea(areas, bbox);
			chan->_needsDraw = false;
			chan->_lastRenderedBbox = bbox;
			chan->_lastRenderedCastId = chan->_sprite->_castId;
			chan->_contentChanged = false;
			chan->_lastTrail = chan->isTrail();
			chan->_lastVideoKept = keepsVideo(chan);
		}

		for (auto &chan : score->_channels) {
			if (!chan->_visible || !chan->isActiveVideo() || !chan->_sprite->_cast)
				continue;
			for (auto &area : areas) {
				if (!area.intersects(chan->getBbox()))
					continue;
				if (((DigitalVideoCastMember *)chan->_sprite->_cast)->blankAtEnd())
					chan->replaceWidget(CastMemberID(), true);
				break;
			}
		}

		// The sprites drawn on top must not be in the areas as well: with
		// reverse ink, drawing twice draws nothing (T_UPDS01).
		for (auto &area : areas)
			renderRect(area, blitTo, nullptr, hiliteChannel, &trails);
		for (auto &chan : trails)
			renderChannel(chan, chan->getDrawnRect(), blitTo, chan == hiliteChannel);
	} else {
		// Everything is drawn again on the empty stage. Each sprite is drawn
		// once, or a trails sprite with reverse ink would undo itself.
		renderRect(blitTo->getBounds(), blitTo, nullptr, hiliteChannel);
		for (auto &chan : score->_channels) {
			chan->_needsDraw = false;
			chan->_lastRenderedBbox = chan->getDrawnRect();
			chan->_lastRenderedCastId = chan->_sprite->_castId;
			chan->_contentChanged = false;
			chan->_lastTrail = chan->isTrail();
			chan->_lastVideoKept = keepsVideo(chan);
		}
	}

	drawVideoWorksFieldFrame(blitTo);

	_videoControllers->render(blitTo, forceRedraw);

	Common::List<Common::Rect> &dirtyRects = _window->getDirtyRectList();

	if (forceRedraw) {
		_window->markAllDirty();
	} else {
		if (dirtyRects.size() == 0 && _currentMovie->_videoPlayback == false) {
			if (g_director->_debugDraw & kDebugDrawFrame) {
				drawFrameCounter(blitTo);
				_window->setContentDirty(true);
			}
			return false;
		}

		_window->mergeDirtyRects();
	}


#ifdef USE_IMGUI
	int selectedChannel = DT::getSelectedChannel();
	if (selectedChannel > 0)
		Window::drawChannelBox(_currentMovie, blitTo, selectedChannel);
#endif

	if (g_director->_debugDraw & kDebugDrawCast) {
		const Graphics::Font *font = FontMan.getFontByUsage(Graphics::FontManager::kConsoleFont);

		for (uint i = 0; i < _currentMovie->getScore()->_channels.size(); i++) {
			Channel *channel = _currentMovie->getScore()->_channels[i];
			if (!channel->isEmpty()) {
				Common::Rect bbox = channel->getBbox();
				blitTo->frameRect(bbox, g_director->_wm->_colorWhite);

				font->drawString(blitTo, Common::String::format("m: %d, l: %d, ch: %d, fr: %d", channel->_sprite->_castId.member, channel->_sprite->_castId.castLib, i, channel->_filmLoopFrame ? channel->_filmLoopFrame : channel->_movieTime), bbox.left + 3, bbox.top + 3, 128, g_director->_wm->_colorBlack);
				font->drawString(blitTo, Common::String::format("m: %d, l: %d, ch: %d, fr: %d", channel->_sprite->_castId.member, channel->_sprite->_castId.castLib, i, channel->_filmLoopFrame ? channel->_filmLoopFrame : channel->_movieTime), bbox.left + 2, bbox.top + 2, 128, g_director->_wm->_colorWhite);
			}
		}
	}

	if (g_director->_debugDraw & kDebugDrawFrame)
		drawFrameCounter(blitTo);

	debugC(7, kDebugImages, "Window::render(): Draw cycle finished in %d ms, %d dirty rects",  g_system->getMillis() - renderStartTime, dirtyRects.size());

	dirtyRects.clear();
	_window->setContentDirty(true);

	return true;
}

void Window::setStageColor(uint32 stageColor, bool forceReset) {
	if (stageColor != _stageColor || forceReset) {
		_stageColor = stageColor;
		reset();
		_window->markAllDirty();
	}
}

void Window::setTitleVisible(bool titleVisible) {
	_window->setTitleVisible(titleVisible);
	updateBorderType();
}

Graphics::ManagedSurface *Window::getSurface() {
	return _window->getSurface();
}

void Window::addDirtyRect(const Common::Rect &r) {
	_window->addDirtyRect(r);
}

void Window::resizeInner(int w, int h) {
	_window->resizeInner(w, h);
}

int Window::getId() {
	return _window->getId();
}

void Window::setDirty(bool dirty) {
	_window->setDirty(dirty);
}

void Window::disableBorder() {
	_window->disableBorder();
}

void Window::center(bool toCenter) {
	_window->center(toCenter);
}

Common::Point Window::getAbsolutePos() {
	return _window->getAbsolutePos();
}

void Window::setTitle(const Common::String &title) {
	_window->setTitle(title);
}

void Window::move(int x, int y) {
	_window->move(x, y);
}

Datum Window::getStageRect() {
	ensureMovieIsLoaded();

	Common::Rect rect = _window->getInnerDimensions();
	Datum d;
	d.type = RECT;
	d.u.farr = new FArray;
	d.u.farr->arr.push_back(rect.left);
	d.u.farr->arr.push_back(rect.top);
	d.u.farr->arr.push_back(rect.right);
	d.u.farr->arr.push_back(rect.bottom);

	return d;
}

void Window::setStageRect(Datum datum) {
	if (datum.type != RECT) {
		warning("Window::setStageRect(): bad argument passed to rect field");
		return;
	}

	// Unpack rect from datum
	Common::Rect rect = Common::Rect(datum.u.farr->arr[0].asInt(), datum.u.farr->arr[1].asInt(), datum.u.farr->arr[2].asInt(), datum.u.farr->arr[3].asInt());

	const Common::Rect old = _window->getInnerDimensions();
	_window->setInnerDimensions(rect);
	// A new size leaves the window without a picture
	_resetScreen = true;

	// D7 tells a window that Lingo moved, but not one that it only gave
	// another size (T_WEVT01)
	if (_vm->getVersion() >= 700 && !_isStage && (old.left != rect.left || old.top != rect.top))
		sendWindowEvent(kEventMoveWindow);
}

void Window::setModal(bool modal) {
	if (_isModal && !modal) {
		_wm->setLockedWidget(nullptr);
		_isModal = false;
	} else if (!_isModal && modal) {
		if (_window->isVisible())
			_wm->setLockedWidget(this->_window);
		_isModal = true;
	}
}

void Window::setFileName(Common::String filename) {
	setNextMovie(filename);
	ensureMovieIsLoaded();
}

void Window::reset() {
	Graphics::ManagedSurface *composeSurface = _window->getSurface();
	resizeInner(composeSurface->w, composeSurface->h);
	_window->setContentDirty(true);
	_resetScreen = true;
}

void Window::inkBlitFrom(Channel *channel, Common::Rect destRect, Graphics::ManagedSurface *blitTo) {
	Common::Rect srcRect = channel->isEnlargedByAntiAlias() ? channel->getDrawnRect() : channel->getBbox();
	destRect.clip(channel->getDrawnRect());
	Common::Rect maskRect;
	if (channel->getAlphaMaskRect(maskRect)) {
		destRect.clip(maskRect);
		if (destRect.isEmpty())
			return;
	}

	channel->matchTextColors();
	DirectorPlotData pd = channel->getPlotData();

	// TextEdit only erases the lines it draws. What is below the last one
	// stays, however tall the sprite is.
	if (channel->_widget && channel->_sprite->_cast && channel->_sprite->_cast->_type == kCastText &&
			((TextCastMember *)channel->_sprite->_cast)->takesSpriteSize()) {
		Common::Rect lines(srcRect);
		if (isButtonSprite(channel->_sprite->_spriteType)) {
			// The player draws the frame first, without what is around it
			DirectorPlotData frame = channel->getPlotData();
			if (frame.srf) {
				frame.destRect = destRect;
				frame.dst = blitTo;
				frame.ink = kInkTypeBackgndTrans;
				frame.maskColor = channel->getMaskColor();
				frame.inkBlitSurface(srcRect, nullptr);
			}
			if (channel->_sprite->_spriteType == kButtonSprite) {
				lines.grow(-2);
			} else {
				lines.left += 16;
			}
		}
		const int height = ((Graphics::MacText *)channel->_widget)->getTextHeight();
		const int inkHeight = ((Graphics::MacText *)channel->_widget)->getInkHeight();

		// An outline or a shadow can go below the last line, but nothing is
		// erased there
		const int belowBottom = MIN<int>(lines.bottom, lines.top + inkHeight);
		if (lines.isValidRect() && belowBottom > lines.top + height) {
			Common::Rect below(lines.left, lines.top + height, lines.right, belowBottom);
			below.clip(destRect);
			DirectorPlotData letters = channel->getPlotData();
			if (letters.srf && !below.isEmpty()) {
				letters.destRect = below;
				letters.dst = blitTo;
				letters.ink = kInkTypeBackgndTrans;
				letters.maskColor = channel->getMaskColor();
				letters.inkBlitSurface(srcRect, nullptr);
			}
		}

		lines.bottom = MIN<int>(lines.bottom, lines.top + height);
		if (!lines.isValidRect() || lines.isEmpty())
			return;
		destRect.clip(lines);
		if (destRect.isEmpty())
			return;
	}

	pd.destRect = destRect;
	pd.dst = blitTo;

	CastType castType = channel->_sprite->_cast ? channel->_sprite->_cast->_type : kCastTypeNull;

	uint32 renderStartTime = 0;
	if (debugChannelSet(8, kDebugImages)) {
		debugC(8, kDebugImages, "Window::inkBlitFrom(): updating %dx%d @ %d,%d -> %dx%d @ %d,%d, type: %s, cast: %s, ink: %d",
				srcRect.width(), srcRect.height(), srcRect.left, srcRect.top,
				destRect.width(), destRect.height(), destRect.left, destRect.top,
				castType2str(castType), channel->_sprite->_castId.asString().c_str(),
				channel->_sprite->_ink);
		renderStartTime = g_system->getMillis();
	}

	if (pd.ms) {
		pd.inkBlitShape(srcRect);
	} else if (pd.srf) {
		const Graphics::Surface *mask = channel->getMask();
		pd.maskColor = channel->getMaskColor();
		if (pd.fieldBoxMask) {
			pd.inkBlitField(srcRect);
		} else if (const int level = channel->getAntiAlias()) {
			// A member with more colours than the screen has is not
			// converted before the smoothing
			const Graphics::Surface *original = nullptr;
			const BitmapCastMember *bitmap = (const BitmapCastMember *)channel->_sprite->_cast;
			if (bitmap->_picture && bitmap->_picture->_surface.format.bytesPerPixel > 1 &&
					bitmap->_picture->_surface.w == pd.srf->w && bitmap->_picture->_surface.h == pd.srf->h)
				original = &bitmap->_picture->_surface;
			pd.inkBlitAntiAliased(srcRect, pd.ink == kInkTypeMatte ? mask : nullptr, original, level);
		} else {
			pd.inkBlitSurface(srcRect, mask);
		}

		// Director inverts the stage under a pressed button, so a sprite that
		// shows through a transparent button is inverted with it.
		if (channel->_widget && (castType == kCastButton || (castType == kCastText && isButtonSprite(channel->_sprite->_spriteType))))
			((Graphics::MacButton *)channel->_widget)->invertPressed(blitTo, destRect, Common::Point(srcRect.left, srcRect.top));

		// The insertion point of a field is inverted on the stage too, so it
		// shows with any ink, whatever the colors of the field are
		Common::Rect caret;
		if (channel->_widget && castType == kCastText && !isButtonSprite(channel->_sprite->_spriteType) &&
				((Graphics::MacText *)channel->_widget)->getVisibleCursorRect(caret)) {
			caret.translate(srcRect.left, srcRect.top);
			caret.clip(destRect);
			caret.clip(blitTo->getBounds());
			const uint32 flip = blitTo->format.bytesPerPixel == 1 ? 0xff : blitTo->format.ARGBToColor(0, 0xff, 0xff, 0xff);
			for (int y = caret.top; y < caret.bottom; y++)
				for (int x = caret.left; x < caret.right; x++)
					blitTo->setPixel(x, y, blitTo->getPixel(x, y) ^ flip);
		}
	} else {
		if (debugChannelSet(4, kDebugImages)) {
			warning("Window::inkBlitFrom(): No source surface: spriteType: %d (%s), castType: %d (%s), castId: %s",
				channel->_sprite->_spriteType, spriteType2str(channel->_sprite->_spriteType), castType, castType2str(castType),
				channel->_sprite->_castId.asString().c_str());
		}
	}

	if (debugChannelSet(8, kDebugImages)) {
		debugC(8, kDebugImages, "Window::inkBlitFrom(): Draw finished in %d ms",  g_system->getMillis() - renderStartTime);
	}
}

Common::Point Window::getMousePos() {
	if (Director::DT::isMouseInputIgnored() && _currentMovie) {
		return _currentMovie->_lastMousePos;
	}

	Common::Rect innerDims = _window->getInnerDimensions();
	return g_system->getEventManager()->getMousePos() - Common::Point(innerDims.left, innerDims.top);
}

void Window::setVisible(bool visible, bool silent) {
	// setting visible triggers movie load
	if (!_currentMovie && !silent)
		ensureMovieIsLoaded();

	// If a modal window is not visible, release the locks it holds.
	if (!visible && _isModal)
		setModal(false);

	const bool changed = visible != _window->isVisible();

	// D7 tells the windows everything at once, in its own order (T_WEVT01 to
	// T_WEVT03 in the D7 projector)
	if (_vm->getVersion() >= 700 && !_isStage) {
		setVisibleD7(visible, silent, changed);
		return;
	}

	// D5 tells the window's movie at once, before Lingo goes on: scripts often
	// forget the window right after closing it. D4 tells it neither
	// (T_WEVT01).
	if (changed && !silent && !_isStage && !_inOpenClose && _currentMovie && _vm->getVersion() >= 500) {
		_inOpenClose = true;
		sendEventNow(visible ? kEventOpenWindow : kEventCloseWindow);
		_inOpenClose = false;
	}

	_window->setVisible(visible);

	if (!visible) {
		// In D4 and D5 no other window becomes active instead. D6 activates
		// the frontmost one that is still open, unless that was moved to the
		// back, where the stage comes before it (T_WEVT01 and T_WEVT02 in
		// the D6 projector)
		if (!_isStage && _wm->getActiveWindow() == getId()) {
			_wm->deactivateWindow();
			if (_vm->getVersion() >= 600) {
				Window *next = _vm->getFrontWindow(this);
				if (next)
					_wm->setActiveWindow(next->getId());
			}
		}
		return;
	}

	// A window that was closed opens again where it was, behind the others,
	// and is only active if it's the frontmost (T_WEVT02 in the Windows D4
	// and D5 projectors)
	const bool inPlace = changed && _wasShown && !_isStage && _vm->getVersion() < 600 && _vm->getFrontWindow() != this;
	_wasShown = true;
	if (!inPlace) {
		_behindStage = false;
		_wm->setActiveWindow(getId());
	}
}

// Opening: the movie starts, the window that was active hears that it no
// longer is, then this one that it's active, moved (the first time) and open.
// Closing: an active window hears that it's inactive, the one behind it that
// it's active (unless that was moved to the back); then the window hears
// that it's inactive, active or not, and that it's closed. A window that is
// forgotten hears none of it. In D10 a movie that closes its own window, with
// no other window to activate, hears that it's active once more (T_WEVT03 in
// the D10 projector).
void Window::setVisibleD7(bool visible, bool silent, bool changed) {
	const bool tell = changed && !silent && !_inOpenClose && _currentMovie;

	if (visible) {
		const bool firstTime = !_wasShown;
		if (tell)
			startMovieNow();
		_window->setVisible(true);
		_wasShown = true;
		_behindStage = false;
		_wm->setActiveWindow(getId());
		if (tell) {
			_inOpenClose = true;
			if (firstTime)
				sendWindowEvent(kEventMoveWindow);
			sendEventNow(kEventOpenWindow);
			_inOpenClose = false;
		}
		return;
	}

	if (silent)
		_muteWindowEvents = true;
	if (_wm->getActiveWindow() == getId()) {
		_wm->deactivateWindow();
		Window *next = _vm->getFrontWindow(this);
		if (next && !silent)
			_wm->setActiveWindow(next->getId());
		else if (tell && _vm->getVersion() >= 1000 && _vm->getCurrentWindow() == this)
			sendWindowEvent(kEventActivateWindow);
	}
	if (tell) {
		_inOpenClose = true;
		sendWindowEvent(kEventDeactivateWindow);
		sendEventNow(kEventCloseWindow);
		_inOpenClose = false;
	}
	_window->setVisible(false);
	_muteWindowEvents = false;
}

void Window::moveToFront() {
	ensureMovieIsLoaded();

	// This opens a closed window too
	_behindStage = false;
	if (_window->isVisible())
		_wm->setActiveWindow(getId());
	else
		setVisible(true);
}

void Window::moveToBack() {
	if (_isStage)
		return;

	const bool wasActive = _wm->getActiveWindow() == getId();
	// D7 leaves the window active: none hears anything (T_WEVT01, T_WEVT02)
	_muteWindowEvents = _vm->getVersion() >= 700;
	_wm->moveWindowToBack(getId());
	_muteWindowEvents = false;
	_behindStage = true;
	if (_vm->getVersion() >= 700)
		return;
	if (!wasActive)
		return;

	Window *front = _vm->getFrontWindow();
	if (front && front != this && front->_window->isVisible())
		_wm->setActiveWindow(front->getId());
	else
		_wm->deactivateWindow();
}

void Window::ensureMovieIsLoaded() {
	if (!_currentMovie) {
		if (_fileName.empty()) {
			Common::String movieName = getName();
			setNextMovie(movieName);
		}
	} else if (_nextMovie.movie.empty()) { // The movie is loaded and no next movie to load
		return;
	}

	if (_nextMovie.movie.empty()) {
		warning("Window::ensureMovieIsLoaded(): No movie to load");
		return;
	}

	if (_currentMovie) {
		if (!_lingoState->callstack.empty())
			freezeLingoState();
		_currentMovie->getScore()->stopPlay();
	}

	loadNextMovie();

	if (_currentMovie->getScore()->_playState == kPlayNotStarted)
		step(); // we will load it here and move to kPlayLoaded state
}

bool Window::setNextMovie(Common::String &movieFilenameRaw) {
	_fileName = findMoviePath(movieFilenameRaw);

	bool fileExists = false;
	Common::File file;
	if (!_fileName.empty() && file.open(_fileName)) {
		fileExists = true;
		file.close();
	}

	debug(1, "Window::setNextMovie: '%s' -> '%s' -> '%s'", movieFilenameRaw.c_str(), convertPath(movieFilenameRaw).c_str(), _fileName.toString(Common::Path::kNativeSeparator).c_str());

	if (!fileExists) {
		warning("Movie %s does not exist", _fileName.toString(Common::Path::kNativeSeparator).c_str());
		_fileName.clear();
		return false;
	}

	_nextMovie.movie = _fileName.toString(g_director->_dirSeparator);

	return true;
}

void Window::updateBorderType() {
	if (_isStage) {
		_window->setBorderType(3);
	} else if (!_window->isTitleVisible()) {
		_window->setBorderType(2);
	} else {
		_window->setBorderType(MAX(0, MIN(_windowType, 16)));
	}

	// Types 0 and 8 can be resized, 8 and 12 have a zoom box (T_WSIZ in the
	// Win D4 and D5 projectors). D4 for Windows doesn't draw the grow box,
	// but the corner works.
	const bool framed = !_isStage && _window->isTitleVisible();
	const int type = _window->getBorderType();
	_window->setGrowBox(framed && (type == 0 || type == 8),
			g_director->getVersion() >= 500 || g_director->getPlatform() != Common::kPlatformWindows);
	_window->setZoomable(framed && (type == 8 || type == 12));
}

// Switch between the window's own rect and one that fills the screen. Only
// the window changes: the movie isn't scaled, and the drawRect stays.
void Window::zoom() {
	const bool zoomed = !_zoomedRect.isEmpty() && _window->getInnerDimensions() == _zoomedRect;
	const bool isD4 = _vm->getVersion() < 500;
	const bool isWindows = _vm->getPlatform() == Common::kPlatformWindows;

	// D4 tells the movie before it changes the window
	if (isD4) {
		const LEvent event = zoomed ? kEventZoomInWindow : kEventZoomOutWindow;
		if (_currentMovie && !g_lingo->isHandlerRunning())
			_currentMovie->processEvent(event, 0);
		else
			sendWindowEvent(event);
	}

	const Common::Rect inner = _window->getInnerDimensions();
	const Common::Rect outer = _window->getDimensions();
	Common::Rect target;
	if (zoomed) {
		target = _unzoomedRect;
		// D4 for Windows restores the size, but not the position
		if (isD4 && isWindows)
			target.moveTo(inner.left, inner.top);
	} else {
		target = _wm->getScreenBounds();
		Graphics::MacMenu *menu = _wm->getMenu();
		if (menu && menu->isVisible())
			target.top += menu->getDimensions().height();
		target.left += inner.left - outer.left;
		target.top += inner.top - outer.top;
		target.right -= outer.right - inner.right;
		target.bottom -= outer.bottom - inner.bottom;
		if (target.isEmpty() || !target.isValidRect())
			return;
		_unzoomedRect = inner;
		_zoomedRect = target;
	}

	_window->setInnerDimensions(target);
	_resetScreen = true;

	if (!isD4) {
		if (isWindows) {
			sendWindowEvent(kEventResizeWindow);
			sendWindowEvent(kEventMoveWindow);
		}
		// Windows has no event for going back to the old size
		if (!isWindows || !zoomed)
			sendWindowEvent(kEventZoomWindow);
	}
}

void Window::loadNewSharedCast(Cast *previousSharedCast) {
	if (g_director->getVersion() >= 500)
		return;

	Common::Path previousSharedCastPath;
	Common::Path newSharedCastPath = getSharedCastPath();
	if (previousSharedCast && previousSharedCast->getArchive()) {
		previousSharedCastPath = previousSharedCast->getArchive()->getPathName();
	}

	// Check if previous and new sharedCasts are the same
	if (!previousSharedCastPath.empty() && previousSharedCastPath == newSharedCastPath) {
		// Clear those previous widget pointers
		previousSharedCast->releaseCastMemberWidget();
		_currentMovie->_sharedCast = previousSharedCast;
		previousSharedCast->setMovie(_currentMovie);

		debugC(1, kDebugLoading, "Skipping loading already loaded shared cast, path: %s", previousSharedCastPath.toString(Common::Path::kNativeSeparator).c_str());
		return;
	}

	// Clean up the previous sharedCast
	if (previousSharedCast) {
		debug(0, "@@   Clearing shared cast '%s'", previousSharedCastPath.toString().c_str());

		g_director->_allSeenResFiles.erase(previousSharedCastPath);
		g_director->_allOpenResFiles.remove(previousSharedCastPath);
		delete previousSharedCast;
	} else {
		debug(0, "@@   No previous shared cast");
	}

	// Load the new sharedCast
	if (!newSharedCastPath.empty()) {
		_currentMovie->loadSharedCastsFrom(newSharedCastPath);
	}
}

bool Window::loadNextMovie() {
	_soundManager->changingMovie();
	// A window shares the stage's sound channels; its puppet sounds end
	// with its movie, like the stage's (D4 go movie resets puppets).
	if (getSoundManager() != _soundManager)
		getSoundManager()->forgetPuppets(this);
	_newMovieStarted = true;
	_newMovieFirstDraw = true;
	_currentPath = Common::firstPathComponents(_nextMovie.movie, g_director->_dirSeparator);

	Common::Path archivePath = Common::Path(_currentPath, g_director->_dirSeparator);
	archivePath.appendInPlace(Common::lastPathComponent(_nextMovie.movie, g_director->_dirSeparator));

	// Director 7 loads the movie again when a go names the one that is
	// playing: prepareMovie, beginSprite and startMovie are all sent again
	// (T_PREP02 in Director 7.0.2 for Windows). Not measured before D7.
	// The movies of a player's list share a file, so those are different ones.
	if (_currentMovie && g_director->getVersion() < 700 && !_movieListAdvanced && archivePath == _currentMovie->getArchive()->getPathName()) {
		debug(0, "Window::loadNextMovie: next movie '%s' is the same as current movie, skipping load", archivePath.toString(Common::Path::kNativeSeparator).c_str());

		// Jump to the correct frame
		_currentMovie->getScore()->_playState = kPlayStarted;
		_nextMovie.movie.clear();
		if (!_nextMovie.frameS.empty()) {
			_currentMovie->getScore()->setStartToLabel(_nextMovie.frameS);
			_nextMovie.frameS.clear();
		}

		if (_nextMovie.frameI != -1) {
			_currentMovie->getScore()->setCurrentFrame(_nextMovie.frameI);
			_nextMovie.frameI = -1;
		}
		return true;
	}

	_movieListAdvanced = false;

	Cast *previousSharedCast = nullptr;
	if (_currentMovie) {
		previousSharedCast = _currentMovie->getSharedCast();
		_currentMovie->_sharedCast = nullptr;
		if (previousSharedCast) {
			previousSharedCast->setMovie(nullptr);
		}
	}

	if (_currentMovie) {
		debug(0, "@@@@   Unloading movie '%s' in '%s'", utf8ToPrintable(_currentMovie->getMacName()).c_str(), _currentPath.c_str());

		_currentMovie->keepOpenCasts();

		delete _currentMovie;
		_currentMovie = nullptr;
	}

	Common::SharedPtr<Archive> mov = g_director->openArchive(archivePath);

	_nextMovie.movie.clear(); // Clearing it, so we will not attempt to load again

	if (!mov)
		return false;

	probeResources(mov.get());

	// Artificial delay for games that expect slow media, e.g. Spaceship Warlock
	if (g_director->_loadSlowdownFactor && !debugChannelSet(-1, kDebugFast)) {
		// Check that we're not cooling down from skipping a delay.
		if (g_system->getMillis() > g_director->_loadSlowdownCooldownTime) {
			uint32 delay = mov->getFileSize() * 1000 / g_director->_loadSlowdownFactor;
			debugC(5, kDebugLoading, "Slowing load of next movie by %d ms", delay);
			while (delay != 0) {
				uint32 dec = MIN((uint32)10, delay);
				// Skip delay if mouse is clicked
				if (g_director->processSysEvents(true, true)) {
					g_director->loadSlowdownCooloff();
					break;
				}
				g_director->_wm->replaceCursor(Graphics::kMacCursorWatch);
				g_director->draw();
				g_system->delayMillis(dec);
				delay -= dec;
			}
		}
		// If this movie switch is within the cooldown time,
		// don't add a delay. This is to allow for rapid navigation.
		// User input events will call loadSlowdownCooloff() and
		// extend the cooldown time.
	}

	_currentMovie = new Movie(this);
	_currentMovie->setArchive(mov);

	debug(0, "\n@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
	debug(0, "@@@@   Switching to movie '%s' in '%s'", utf8ToPrintable(_currentMovie->getMacName()).c_str(), _currentPath.c_str());
	debug(0, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");

	if (g_director->getVersion() < 500)
		loadNewSharedCast(previousSharedCast);

	return true;
}

bool Window::step() {
	// finish last movie
	if (_currentMovie && _currentMovie->getScore()->_playState == kPlayStopped) {
		// attempt to thaw the lingo play state, if required
		// For movie switches, we want to run it in the context of the new movie.
		if (_nextMovie.movie.empty() && getLingoPlayState())
			requeueLingoPlayState();
		debugC(5, kDebugEvents, "\n@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
		debugC(5, kDebugEvents, "@@@@   Finishing movie '%s' in '%s'", utf8ToPrintable(_currentMovie->getMacName()).c_str(), _currentPath.c_str());
		debugC(5, kDebugEvents, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");

		_currentMovie->getScore()->stopPlay();
		debugC(1, kDebugEvents, "Finished playback of movie '%s'", utf8ToPrintable(_currentMovie->getMacName()).c_str());

		if (_vm->getGameGID() == GID_TESTALL) {
			_nextMovie = getNextMovieFromQueue();
		}
		if (isPlayingMovieList() && _nextMovie.movie.empty() && !_vm->shouldQuit() && !nextMovieInList())
			return false;
		if (_isVideoWorksPlayer && _nextMovie.movie.empty() && !_vm->shouldQuit() && !chooseVideoWorksMovie())
			return false;
	}

	if (debugChannelSet(-1, kDebugFewFramesOnly) && g_director->_framesRan > kFewFamesMaxCounter)
		return false;

	// prepare next movie
	if (!_nextMovie.movie.empty()) {
		if (!loadNextMovie())
			return (_vm->getGameGID() == GID_TESTALL);

		g_lingo->resetLingo();
		if (_isStage)
			g_lingo->clearTimeoutObjects();
		g_director->_lastPalette = CastMemberID();
	}

	// play current movie
	if (_currentMovie) {
		switch (_currentMovie->getScore()->_playState) {
		case kPlayNotStarted:
			{
				debug(0, "\n@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
				debug(0, "@@@@   Loading movie '%s' in '%s'", utf8ToPrintable(_currentMovie->getMacName()).c_str(), _currentPath.c_str());
				debug(0, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");

				bool goodMovie = _currentMovie->loadArchive();
				// If we've just started, switch to the default palette
				if (g_director->_firstMovie)
					g_director->setPalette(_currentMovie->getCast()->_defaultPalette);

				// If we came in a loop, then skip as requested
				if (!_nextMovie.frameS.empty()) {
					_currentMovie->getScore()->setStartToLabel(_nextMovie.frameS);
					_nextMovie.frameS.clear();
				}

				if (_nextMovie.frameI != -1) {
					_currentMovie->getScore()->setCurrentFrame(_nextMovie.frameI);
					_nextMovie.frameI = -1;
				}

				if (debugChannelSet(-1, kDebugPauseOnLoad) ||
						(g_director->_firstMovie && debugChannelSet(-1, kDebugPaused))) {
					_currentMovie->getScore()->_playState = kPlayPausedAfterLoading;
					debug(0, "Window::step(): Putting score in paused state as requested");
					g_system->displayMessageOnOSD(Common::U32String("Paused"));

					g_director->_firstMovie = false;
					return true;
				}
				g_director->_firstMovie = false;

				if (!goodMovie)
					return false;

				_currentMovie->getScore()->_playState = kPlayLoaded;

				return true;
			}

		case kPlayLoaded:
			if (!debugChannelSet(-1, kDebugCompileOnly)) {
				// A pause told to a window whose movie hasn't started yet is
				// lost in D4 (T_MIAW04). Umezma tells its scenes to pause before
				// opening them, and never tells them to continue. D7 keeps
				// the pause, whenever it was told (T_MIAW04 in real D7).
				if (_vm->getVersion() < 700)
					_playbackPaused = false;

				debugC(1, kDebugEvents, "Starting playback of movie '%s'", _currentMovie->getMacName().c_str());

				if (_vm->getVersion() >= 600) {
					// We need to call this before behavior scripts are instantiated
					// or cast loaded
					_currentMovie->getScore()->_disableGoPlayUpdateStage = true;
					_currentMovie->processEvent(kEventPrepareMovie);
					_currentMovie->getScore()->_disableGoPlayUpdateStage = false;
				}

				_currentMovie->getScore()->startPlay();
				if (_startFrame != -1) {
					_currentMovie->getScore()->setCurrentFrame(_startFrame);
					_startFrame = -1;
				}
				g_debugger->movieHook();
			} else {
				return false;
			}
			// fall through
		case kPlayStarted:
			debugC(5, kDebugEvents, "\n@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
			debugC(5, kDebugEvents, "@@@@   Stepping movie '%s' in '%s'", utf8ToPrintable(_currentMovie->getMacName()).c_str(), _currentPath.c_str());
			debugC(5, kDebugEvents, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");
			_currentMovie->getScore()->step();
			return true;
		case kPlayPausedAfterLoading:
		case kPlayPaused:
			return true;
		default:
			return false;
		}
	}

	return false;
}

Common::Path Window::getSharedCastPath() {
	Common::Array<Common::String> namesToTry;
	if (_vm->getVersion() < 400) {
		if (!_sharedCastFilenameHint.empty()) {
			namesToTry.push_back(_sharedCastFilenameHint);
		} else if (g_director->getPlatform() == Common::kPlatformWindows) {
			namesToTry.push_back("SHARDCST.MMM");
		} else {
			namesToTry.push_back("Shared Cast");
		}
	} else if (_vm->getVersion() < 500) {
		namesToTry.push_back("Shared.dir");
		if (!_sharedCastFilenameHint.empty()) {
			namesToTry.push_back(_sharedCastFilenameHint);
		}
	}

	Common::Path result;
	for (uint i = 0; i < namesToTry.size(); i++) {
		debugC(2, kDebugPaths, "getSharedCastPath(): trying '%s'", namesToTry[i].c_str());
		result = findMoviePath(namesToTry[i], true, true, _currentPath);
		if (!result.empty()) {
			debugC(2, kDebugPaths, "getSharedCastPath(): found '%s'", result.toString().c_str());
			return result;
		}
	}

	return result;
}

void Window::freezeLingoState() {
	if (g_director->_lingoProfiler)
		g_director->_lingoProfiler->onFreeze();
	_frozenLingoStates.push_back(_lingoState);
	_lingoState = new LingoState;
	debugC(3, kDebugLingoExec, "Freezing Lingo state, depth %d", _frozenLingoStates.size());
}

void Window::thawLingoState() {
	if (_frozenLingoStates.empty()) {
		warning("Tried to thaw when there's no frozen state, ignoring");
		return;
	}
	if (!_lingoState->callstack.empty()) {
		warning("Can't thaw a Lingo state in mid-execution, ignoring");
		return;
	}
	if (g_director->_lingoProfiler)
		g_director->_lingoProfiler->onThaw();
	delete _lingoState;
	debugC(3, kDebugLingoExec, "Thawing Lingo state, depth %d", _frozenLingoStates.size());
	_lingoState = _frozenLingoStates.back();
	_frozenLingoStates.pop_back();
}

// When "play frame x" or "play frame movie" is called, something special happens.
// The current Lingo state is frozen, in a different buffer to the normal frozen states.
// That state is resumed if the Score play head reaches the end of the movie, or "play done"
// is called. At that point, the current Lingo execution state is obliterated, and the
// play state is introduced as the very first frozen state to process.

void Window::freezeLingoPlayState() {
	if (_lingoPlayState) {
		warning("FIXME: Just clobbered the play state");
		delete _lingoPlayState;
	}
	_lingoPlayState = _lingoState;
	_lingoState = new LingoState;
	debugC(3, kDebugLingoExec, "Freezing Lingo play state");
}

bool Window::requeueLingoPlayState() {
	if (!_lingoPlayState) {
		warning("Tried to requeue when there's no frozen play state, ignoring");
		return false;
	}
	_frozenLingoStates.insert_at(0, _lingoPlayState);
	_lingoPlayState = nullptr;
	return true;
}


void Window::moveLingoState(Window *target) {
	if (target == this)
		return;
	if (!target->_lingoState->callstack.empty())
		target->freezeLingoState();
	delete target->_lingoState;
	target->_lingoState = _lingoState;
	_lingoState = new LingoState();
}


// Check how many times enterFrame/stepMovie have been called recursively.
// When Lingo encounters a go() call, it freezes the execution state and starts
// processing the next frame. In the case of enterFrame/stepMovie, it is possible
// to keep recursing without reaching a point where the frozen contexts are finished.
// D4 and higher will only process recursive handlers to a depth of 2.
// e.g. in a movie:
// - frame 1 has an enterFrame handler that calls go(2)
// - frame 2 has an enterFrame handler that calls go(3)
// - frame 3 has an enterFrame handler that calls go(4)
// The third enterFrame handler will be eaten and not called.
// We can count the number of frozen states which started from enterFrame/stepMovie.
uint32 Window::frozenLingoRecursionCount() {
	uint32 count = 0;

	bool stepFrameCanRecurse = _vm->getVersion() < 500;

	for (int i = (int)_frozenLingoStates.size() - 1; i >= 0; i--) {
		LingoState *state = _frozenLingoStates[i];
		if (state->callstack.empty())
			continue;
		CFrame *frame = state->callstack.front();
		if (frame->sp.name->equalsIgnoreCase("enterFrame") ||
				frame->sp.name->equalsIgnoreCase("stepMovie") ||
				(!stepFrameCanRecurse && frame->sp.name->equalsIgnoreCase("stepFrame"))) {
			count++;
		} else {
			break;
		}
	}

	return count;
}

Common::String Window::formatWindowInfo() {
	Common::Rect dims = _window->getDimensions();
	Common::Rect innerDims = _window->getInnerDimensions();
	return Common::String::format(
			"name: \"%s\", movie: \"%s\", currentPath: \"%s\", dims: (%d,%d) %dx%d, innerDims: (%d, %d) %dx%d, visible: %d\n  %s",
			_name.c_str(), _currentMovie->getMacName().c_str(), _currentPath.c_str(),
			dims.left, dims.top, dims.width(), dims.height(),
			innerDims.left, innerDims.top, innerDims.width(), innerDims.height(),
			_window->isVisible(), _currentMovie->formatMovieInfo().c_str()
	);
}

} // End of namespace Director
