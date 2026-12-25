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

#include "common/algorithm.h"
#include "common/system.h"

#include "graphics/managed_surface.h"
#include "graphics/primitives.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/window.h"

namespace Director {

enum TransitionAlgo {
	kTransAlgoBlinds,
	kTransAlgoBoxy,
	kTransAlgoStrips,
	kTransAlgoCenterOut,
	kTransAlgoChecker,
	kTransAlgoCover,
	kTransAlgoDissolve,
	kTransAlgoEdgesIn,
	kTransAlgoPush,
	kTransAlgoRandomLines,
	kTransAlgoReveal,
	kTransAlgoWipe,
	kTransAlgoZoom
};

enum TransitionDirection {
	kTransDirNone,
	kTransDirHorizontal,
	kTransDirVertical,
	kTransDirBoth,
	kTransDirStepsH,
	kTransDirStepsV,
	kTransDirCheckers,
	kTransDirBlindsV,
	kTransDirBlindsH,
	kTransDirDissolve
};

enum {
	kNumStrips = 16,
	kNumChecks = 16,
	kNumBlinds = 12
};

#define TRANS(t,a,d) {t,#t,a,d}
#define TSTEP_FRAC 1024

// cap transition framerate to 60fps
#define MAX_STEPS(duration) ((duration)*60/1000)

struct {
	TransitionType type;
	const char *name;
	TransitionAlgo algo;
	TransitionDirection dir;
} static const transProps[] = {
	TRANS(kTransNone, 					kTransAlgoWipe,		kTransDirNone),
	TRANS(kTransWipeRight, 				kTransAlgoWipe,		kTransDirHorizontal),
	TRANS(kTransWipeLeft,				kTransAlgoWipe,		kTransDirHorizontal),
	TRANS(kTransWipeDown,				kTransAlgoWipe,		kTransDirVertical),
	TRANS(kTransWipeUp,					kTransAlgoWipe,		kTransDirVertical),
	TRANS(kTransCenterOutHorizontal, 	kTransAlgoCenterOut,kTransDirHorizontal),	// 5
	TRANS(kTransEdgesInHorizontal, 		kTransAlgoEdgesIn,	kTransDirHorizontal),
	TRANS(kTransCenterOutVertical,		kTransAlgoCenterOut,kTransDirVertical),
	TRANS(kTransEdgesInVertical,		kTransAlgoEdgesIn,	kTransDirVertical),
	TRANS(kTransCenterOutSquare,		kTransAlgoCenterOut,kTransDirBoth),
	TRANS(kTransEdgesInSquare,			kTransAlgoEdgesIn,	kTransDirBoth),			// 10
	TRANS(kTransPushLeft,				kTransAlgoPush,		kTransDirHorizontal),
	TRANS(kTransPushRight,				kTransAlgoPush,		kTransDirHorizontal),
	TRANS(kTransPushDown,				kTransAlgoPush,		kTransDirVertical),
	TRANS(kTransPushUp,					kTransAlgoPush,		kTransDirVertical),
	TRANS(kTransRevealUp,				kTransAlgoReveal,	kTransDirVertical),		// 15
	TRANS(kTransRevealUpRight,			kTransAlgoReveal,	kTransDirBoth),
	TRANS(kTransRevealRight,			kTransAlgoReveal,	kTransDirHorizontal),
	TRANS(kTransRevealDownRight,		kTransAlgoReveal,	kTransDirBoth),
	TRANS(kTransRevealDown,				kTransAlgoReveal,	kTransDirVertical),
	TRANS(kTransRevealDownLeft,			kTransAlgoReveal,	kTransDirBoth),			// 20
	TRANS(kTransRevealLeft,				kTransAlgoReveal,	kTransDirHorizontal),
	TRANS(kTransRevealUpLeft,			kTransAlgoReveal,	kTransDirBoth),
	TRANS(kTransDissolvePixelsFast,		kTransAlgoDissolve,	kTransDirDissolve),
	TRANS(kTransDissolveBoxyRects,		kTransAlgoDissolve,	kTransDirDissolve),
	TRANS(kTransDissolveBoxySquares,	kTransAlgoDissolve,	kTransDirDissolve),			// 25
	TRANS(kTransDissolvePatterns,		kTransAlgoDissolve,	kTransDirDissolve),
	TRANS(kTransRandomRows,				kTransAlgoDissolve,	kTransDirDissolve),
	TRANS(kTransRandomColumns,			kTransAlgoDissolve,	kTransDirDissolve),
	TRANS(kTransCoverDown,				kTransAlgoCover,	kTransDirVertical),
	TRANS(kTransCoverDownLeft,			kTransAlgoCover,	kTransDirBoth),			// 30
	TRANS(kTransCoverDownRight,			kTransAlgoCover,	kTransDirBoth),
	TRANS(kTransCoverLeft,				kTransAlgoCover,	kTransDirHorizontal),
	TRANS(kTransCoverRight,				kTransAlgoCover,	kTransDirHorizontal),
	TRANS(kTransCoverUp,				kTransAlgoCover,	kTransDirVertical),
	TRANS(kTransCoverUpLeft,			kTransAlgoCover,	kTransDirBoth),			// 35
	TRANS(kTransCoverUpRight,			kTransAlgoCover,	kTransDirBoth),
	TRANS(kTransVenetianBlind,			kTransAlgoBlinds,	kTransDirBlindsH),
	TRANS(kTransCheckerboard,			kTransAlgoChecker,	kTransDirCheckers),
	TRANS(kTransStripsBottomBuildLeft, 	kTransAlgoStrips,	kTransDirStepsV),
	TRANS(kTransStripsBottomBuildRight,	kTransAlgoStrips,	kTransDirStepsV),		// 40
	TRANS(kTransStripsLeftBuildDown, 	kTransAlgoStrips,	kTransDirStepsH),
	TRANS(kTransStripsLeftBuildUp,		kTransAlgoStrips,	kTransDirStepsH),
	TRANS(kTransStripsRightBuildDown,	kTransAlgoStrips,	kTransDirStepsH),
	TRANS(kTransStripsRightBuildUp,		kTransAlgoStrips,	kTransDirStepsH),
	TRANS(kTransStripsTopBuildLeft,		kTransAlgoStrips,	kTransDirStepsV),		// 45
	TRANS(kTransStripsTopBuildRight,	kTransAlgoStrips,	kTransDirStepsV),
	TRANS(kTransZoomOpen,				kTransAlgoZoom,		kTransDirBoth),
	TRANS(kTransZoomClose,				kTransAlgoZoom,		kTransDirBoth),
	TRANS(kTransVerticalBinds,			kTransAlgoBlinds,	kTransDirBlindsV),
	TRANS(kTransDissolveBitsFast,		kTransAlgoDissolve,	kTransDirDissolve),			// 50
	TRANS(kTransDissolvePixels,			kTransAlgoDissolve,	kTransDirDissolve),
	TRANS(kTransDissolveBits,			kTransAlgoDissolve,	kTransDirDissolve)
};

void Window::exitTransition(TransParams &t, Graphics::ManagedSurface *nextFrame, Common::Rect clipRect) {
	Graphics::ManagedSurface *composeSurface = _window->getSurface();
	composeSurface->blitFrom(*nextFrame, clipRect, Common::Point(clipRect.left, clipRect.top));
	stepTransition(t, t.steps);
}

// Waits until the given step, counted from 1, is over. The original schedules the
// steps from the start of the transition, so slow steps don't make it longer.
void Window::waitForTransitionStep(TransParams &t, uint step) {
	uint32 due = t.startTime + step * t.duration / t.steps;
	int diff = MAX<int>(0, (int)(due - g_system->getMillis()));
	debugC(6, kDebugImages, "Window::waitForTransitionStep(): delaying for %d", diff);
	g_director->delayMillis(diff);
}

void Window::stepTransition(TransParams &t, int step) {
	_window->setDirty(true);

	if (t.sourcePal != t.targetPal) {
		for (int i = 0; i < 768; i++) {
			t.tempPal[i] = lerpByte(
				(i < t.sourcePalLength * 3 ? t.sourcePal[i] : 0),
				(i < t.targetPalLength * 3 ? t.targetPal[i] : 0),
				step, t.steps);
		}
		g_director->setPalette(t.tempPal, 256);
	}
	g_director->draw();
}

// Director doesn't handle input while a transition plays. The D5 projector
// (checked in Svea Rike) only peeks at the event queue: once 250 ms of the
// transition have passed, and every 250 ms after that, it ends the transition
// early if a keyDown is pending while the exitLock is off. A mouseDown only
// counts while the menu bar is shown, but a projector hides it during
// playback (the Win32 Safecracker projector does the same with SetMenu), so
// a click never ends a transition on either platform.
// Every event, mouseUp included, stays queued and reaches Lingo afterwards.
// That includes a key typed while Lingo ran before the transition: ScummVM
// has already taken it from the queue for Lingo, so it is tracked by
// _keyHeldByLingo instead. In the D5 projector, such a key ends the
// transition at the first check.
// The input that stays queued for Lingo while a transition plays
bool Window::isQueuedInputEvent(const Common::Event &event) {
	return Common::isMouseEvent(event) || event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_KEYUP;
}

bool Window::checkTransitionAbort(TransParams &t) {
	Common::Array<Common::Event> held;
	Common::Event event;
	bool quit = false;

	while (_vm->pollModalEvent(event, quit)) {
		if (event.type == Common::EVENT_KEYDOWN && !g_lingo->_exitLock)
			t.abortPending = true;

		if (isQueuedInputEvent(event))
			held.push_back(event);
		else
			_vm->getMacWindowManager()->processEvent(event);
	}

	if (_vm->_keyHeldByLingo && !g_lingo->_exitLock)
		t.abortPending = true;

	// Hand the held events back in order; pollEvent returns them before new ones
	for (auto &e : held)
		_vm->_injectedEvents.push_back(e);

	if (quit)
		return true;

	uint32 elapsed = g_system->getMillis() - t.startTime;
	if (elapsed <= t.nextAbortCheck)
		return false;
	t.nextAbortCheck = elapsed + 250;

	return t.abortPending;
}

// The Windows versions of Director 3 and 4 share their dissolve code
static bool isWinD3D4() {
	return g_director->getPlatform() == Common::kPlatformWindows &&
		g_director->getVersion() >= 300 && g_director->getVersion() < 500;
}

void Window::playTransition(uint frame, RenderMode mode, uint16 transDuration, uint8 transArea, uint8 transChunkSize, TransitionType transType, CastMemberID paletteId) {
	// Play a transition and return the number of subframes rendered
	TransParams t;

	if (transType < 1 || transType > ARRAYSIZE(transProps) - 1) {
		warning("playTransition(): transType is not in [1..%d]: %d", ARRAYSIZE(transProps) - 1, transType);
		return;
	}

	t.type = transType;
	// The projector waits until step k is due at k * duration / steps, so a
	// duration of 0 draws every step at once (D4 Score_renderTransitionOrSprites,
	// D5 FUN_1009ab58). Eastern Mind's W_TONNEL dissolves have duration 0.
	t.duration = transDuration;
	t.frame = frame;
	t.chunkSize = MAX<uint>(1, transChunkSize);
	t.area = MAX<uint>(0, transArea);

	debugC(2, kDebugImages, "Window::playTransition(): Playing transition %d", t.type);

	// If we requested fast transitions, speed everything up
	if (debugChannelSet(-1, kDebugFast))
		t.duration = MIN<uint16>(250, t.duration);

	// Copy palette information
	t.sourcePal = g_director->getPalette();
	t.sourcePalLength = g_director->getPaletteColorCount();
	t.targetPal = g_director->getPalette();
	t.targetPalLength = g_director->getPaletteColorCount();

	// A puppet palette overrides the score's palette channel until puppetPalette 0, so a
	// transition must not fade to the frame's palette while one is set.
	Score *score = g_director->getCurrentMovie()->getScore();
	if (!paletteId.isNull() && !score->_puppetPalette) {
		PaletteV4 *target = g_director->getPalette(paletteId);
		if (target) {
			t.targetPal = target->palette;
			t.targetPalLength = target->length;
		}
	}

	// Cache a copy of the frame before the transition.
	Graphics::ManagedSurface *composeSurface = _window->getSurface();
	Graphics::ManagedSurface currentFrame(Graphics::ManagedSurface(composeSurface->w, composeSurface->h, g_director->_pixelformat));
	currentFrame.copyFrom(*composeSurface);

	// If a transition is being played, render the frame after the transition.
	Graphics::ManagedSurface nextFrame(Graphics::ManagedSurface(composeSurface->w, composeSurface->h, g_director->_pixelformat));

	// The next frame is drawn before the transition has changed the palette
	bool paletteChange = t.sourcePal != t.targetPal;
	if (paletteChange)
		g_director->setLookupPalette(t.targetPal, t.targetPalLength);

	Common::Rect clipRect;
	Common::Rect innerDims = _window->getInnerDimensions();
	if (t.area) {
		// Changed area transition
		score->updateSprites(mode);

		clipRect = score->getChannelDirtyRectBounds();

		// With nothing changed, the transition covers the whole stage and still
		// takes its full duration (checked in Win D4)
		if (clipRect.isEmpty())
			clipRect = Common::Rect(innerDims.width(), innerDims.height());

		// Some transitions depend upon an even clipRect size. The cell size of the
		// Windows dissolves depends on the exact one.
		if (!isWinD3D4() || transProps[t.type].algo != kTransAlgoDissolve) {
			if (clipRect.width() % 2 == 1)
				clipRect.right += 1;

			if (clipRect.height() % 2 == 1)
				clipRect.bottom += 1;
		}

		clipRect.clip(Common::Rect(innerDims.width(), innerDims.height()));

		render(true, &nextFrame);
	} else {
		// Full stage transition
		score->updateSprites(mode);
		render(true, &nextFrame);

		clipRect = innerDims;
		clipRect.moveTo(0, 0);
	}

	if (paletteChange)
		g_director->resetLookupPalette();

	Common::Rect rfrom, rto;

	initTransParams(t, clipRect);

	Graphics::ManagedSurface *blitFrom;
	bool fullredraw = false;

	uint32 transStartTime = g_system->getMillis();

	debugC(2, kDebugImages, "Window::playTransition(): type: %d, duration: %d, area: %d, chunkSize: %d, steps: %d, stepDuration: %d, xStepSize: %d, yStepSize: %d, stripSize: %d, clipRect: %d %d %d %d", t.type, t.duration, t.area, t.chunkSize, t.steps, t.stepDuration, t.xStepSize, t.yStepSize, t.stripSize, clipRect.left, clipRect.top, clipRect.right, clipRect.bottom);

	switch (transProps[t.type].algo) {
	case kTransAlgoDissolve:
		if (t.type == kTransDissolvePatterns)
			dissolvePatternsTrans(t, clipRect, &nextFrame);
		else
			dissolveTrans(t, clipRect, &nextFrame);
		debugC(2, kDebugImages, "Window::playTransition(): Transition %d finished in %d ms", t.type, g_system->getMillis() - transStartTime);
		return;

	case kTransAlgoChecker:
	case kTransAlgoStrips:
	case kTransAlgoBlinds:
		transMultiPass(t, clipRect, &nextFrame);
		debugC(2, kDebugImages, "Window::playTransition(): Transition %d finished in %d ms", t.type, g_system->getMillis() - transStartTime);
		return;

	case kTransAlgoZoom:
		transZoom(t, clipRect, &currentFrame, &nextFrame);
		debugC(2, kDebugImages, "Window::playTransition(): Transition %d finished in %d ms", t.type, g_system->getMillis() - transStartTime);
		return;

	case kTransAlgoCenterOut:
	case kTransAlgoCover:
	case kTransAlgoWipe:
		blitFrom = &nextFrame;
		break;

 	case kTransAlgoEdgesIn:
	case kTransAlgoReveal:
	case kTransAlgoPush:
		blitFrom = &currentFrame;
		fullredraw = true;
		break;

	default:
		blitFrom = &nextFrame;
		break;
	}

	uint w = clipRect.width();
	uint h = clipRect.height();
	if (w == 0 || h == 0) {
		warning("Window::playTransition(): zero-sized clip rect, aborting");
		return;
	}

	for (uint16 i = 1; i < t.steps + 1; i++) {
		bool stop = false;
		rto = clipRect;
		rfrom = clipRect;

		if (transProps[t.type].algo == kTransAlgoReveal ||
 				transProps[t.type].algo == kTransAlgoEdgesIn) {
			composeSurface->copyRectToSurface(nextFrame, clipRect.left, clipRect.top, clipRect);
		}

		switch (t.type) {
		case kTransWipeRight:								// 1
			rto.setWidth(MAX((int16)0, (int16)(t.xStepSize * i / TSTEP_FRAC)));
			rfrom = rto;
			break;

		case kTransWipeLeft:								// 2
			rto.setWidth(MAX((int16)0, (int16)(t.xStepSize * i / TSTEP_FRAC)));
			rto.translate(w - t.xStepSize * i / TSTEP_FRAC, 0);
			rfrom = rto;
			debugC(5, kDebugImages, "WipeLeft: %d %d %d %d", rto.left, rto.top, rto.right, rto.bottom);
			break;

		case kTransWipeDown:								// 3
			rto.setHeight(MAX((int16)0, (int16)(t.yStepSize * i / TSTEP_FRAC)));
			rfrom = rto;
			break;

		case kTransWipeUp:									// 4
			rto.setHeight(MAX((int16)0, (int16)(t.yStepSize * i / TSTEP_FRAC)));
			rto.translate(0, h - t.yStepSize * i / TSTEP_FRAC);
			rfrom = rto;
			break;

		case kTransCenterOutHorizontal:						// 5
			{
				int x = (t.xStepSize * i / TSTEP_FRAC);
				rto.setWidth(MAX((int16)0, (int16)(x * 2)));
				rto.translate(w / 2 - x, 0);
				rfrom = rto;
			}
			break;

		case kTransEdgesInHorizontal:						// 6
			rto.setWidth(MAX((int16)0, (int16)(w - t.xStepSize * i * 2 / TSTEP_FRAC)));
			rto.translate(t.xStepSize * i / TSTEP_FRAC, 0);
			rfrom = rto;
			break;

		case kTransCenterOutVertical:						// 7
			{
				int y = (t.yStepSize * i / TSTEP_FRAC);
				rto.setHeight(MAX((int16)0, (int16)(y * 2)));
				rto.translate(0, h / 2 - y);
				rfrom = rto;
			}
			break;

		case kTransEdgesInVertical:							// 8
			rto.setHeight(MAX((int16)0, (int16)(h - t.yStepSize * i * 2 / TSTEP_FRAC)));
			rto.translate(0, t.yStepSize * i / TSTEP_FRAC);
			rfrom = rto;
			break;

		case kTransCenterOutSquare: 						// 9
			{
				int y = t.yStepSize * i / TSTEP_FRAC;
				rto.setHeight(MAX((int16)0, (int16)(y * 2)));
				int x = t.xStepSize * i / TSTEP_FRAC;
				rto.setWidth(MAX((int16)0, (int16)(x * 2)));
				rto.translate(w / 2 - x, h / 2 - y);
				rfrom = rto;
			}
			break;

		case kTransEdgesInSquare:							// 10
			rto.setHeight(MAX((int16)0, (int16)(h - t.yStepSize * i * 2 / TSTEP_FRAC)));
			rto.setWidth(MAX((int16)0, (int16)(w - t.xStepSize * i * 2 / TSTEP_FRAC)));
			rto.moveTo(t.xStepSize * i / TSTEP_FRAC, t.yStepSize * i / TSTEP_FRAC);
			rfrom = rto;
			break;

		case kTransPushLeft:								// 11
			rto.translate(w - t.xStepSize * i / TSTEP_FRAC, 0);
			rfrom.right -= w - clipRect.findIntersectingRect(rto).width();
			rto.clip(clipRect);
			composeSurface->blitFrom(nextFrame, rfrom, Common::Point(rto.left, rto.top));

			rfrom.translate(t.xStepSize * i / TSTEP_FRAC, 0);
			rfrom.setWidth(MAX((int16)0, (int16)(w - t.xStepSize * i / TSTEP_FRAC)));
			rto.moveTo(clipRect.left, clipRect.top);
			break;

		case kTransPushRight:								// 12
			rfrom.translate(w - t.xStepSize * i / TSTEP_FRAC, 0);
			rfrom.setWidth(MAX((int16)0, (int16)(t.xStepSize * i / TSTEP_FRAC)));
			composeSurface->blitFrom(nextFrame, rfrom, Common::Point(rto.left, rto.top));

			rto.setWidth(MAX((int16)0, (int16)(w - t.xStepSize * i / TSTEP_FRAC)));
			rto.translate(t.xStepSize * i / TSTEP_FRAC, 0);
			rfrom.moveTo(clipRect.left, clipRect.top);
			rfrom.setWidth(MAX((int16)0, (int16)(w - t.xStepSize * i / TSTEP_FRAC)));
			break;

		case kTransPushDown:								// 13
			rfrom.translate(0, h - t.yStepSize * i / TSTEP_FRAC);
			rfrom.setHeight(MAX((int16)0, (int16)(t.yStepSize * i / TSTEP_FRAC)));
			composeSurface->blitFrom(nextFrame, rfrom, Common::Point(rto.left, rto.top));

			rto.setHeight(MAX((int16)0, (int16)(h - t.yStepSize * i / TSTEP_FRAC)));
			rto.translate(0, t.yStepSize * i / TSTEP_FRAC);
			rfrom.moveTo(clipRect.left, clipRect.top);
			rfrom.setHeight(MAX((int16)0, (int16)(h - t.yStepSize * i / TSTEP_FRAC)));
			break;

		case kTransPushUp:									// 14
			rto.translate(0, h - t.yStepSize * i / TSTEP_FRAC);
			rfrom.bottom -= h - clipRect.findIntersectingRect(rto).height();
			rto.clip(clipRect);
			composeSurface->blitFrom(nextFrame, rfrom, Common::Point(rto.left, rto.top));

			rfrom.translate(0, t.yStepSize * i / TSTEP_FRAC);
			rfrom.setHeight(MAX((int16)0, (int16)(h - t.yStepSize * i / TSTEP_FRAC)));
			rto.moveTo(clipRect.left, clipRect.top);
			break;

		case kTransRevealUp:								// 15
			rto.translate(0, -t.yStepSize * i / TSTEP_FRAC);
			rfrom.top += h - clipRect.findIntersectingRect(rto).height();
			rto.clip(clipRect);
			break;

		case kTransRevealUpRight:							// 16
			rto.translate(t.xStepSize * i / TSTEP_FRAC, -t.yStepSize * i / TSTEP_FRAC);
			rfrom.top += h - clipRect.findIntersectingRect(rto).height();
			rfrom.right -= w - clipRect.findIntersectingRect(rto).width();
			rto.clip(clipRect);
			break;

		case kTransRevealRight:								// 17
			rto.translate(t.xStepSize * i / TSTEP_FRAC, 0);
			rfrom.right -= w - clipRect.findIntersectingRect(rto).width();
			rto.clip(clipRect);
			break;

		case kTransRevealDownRight:							// 18
			rto.translate(t.xStepSize * i / TSTEP_FRAC, t.yStepSize * i / TSTEP_FRAC);
			rfrom.bottom -= h - clipRect.findIntersectingRect(rto).height();
			rfrom.right -= w - clipRect.findIntersectingRect(rto).width();
			rto.clip(clipRect);
			break;

		case kTransRevealDown:								// 19
			rto.translate(0, t.yStepSize * i / TSTEP_FRAC);
			rfrom.bottom -= h - clipRect.findIntersectingRect(rto).height();
			rto.clip(clipRect);
			break;

		case kTransRevealDownLeft:							// 20
			rto.translate(-t.xStepSize * i / TSTEP_FRAC, t.yStepSize * i / TSTEP_FRAC);
			rfrom.bottom -= h - clipRect.findIntersectingRect(rto).height();
			rfrom.left += w - clipRect.findIntersectingRect(rto).width();
			rto.clip(clipRect);
			break;

		case kTransRevealLeft:								// 21
			rto.translate(-t.xStepSize * i / TSTEP_FRAC, 0);
			rfrom.left += w - clipRect.findIntersectingRect(rto).width();
			rto.clip(clipRect);
			break;

		case kTransRevealUpLeft:							// 22
			rto.moveTo(-t.xStepSize * i / TSTEP_FRAC, -t.yStepSize * i / TSTEP_FRAC);
			rfrom.top += h - clipRect.findIntersectingRect(rto).height();
			rfrom.left += w - clipRect.findIntersectingRect(rto).width();
			rto.clip(clipRect);
			break;

		case kTransDissolvePixelsFast:						// 23
		case kTransDissolveBoxyRects:						// 24
		case kTransDissolveBoxySquares:						// 25
		case kTransDissolvePatterns:						// 26
		case kTransRandomRows:								// 27
		case kTransRandomColumns:							// 28
			// Dissolve
			break;

		case kTransCoverDown:								// 29
			rto.setHeight(h);
			rto.translate(0, -h + t.yStepSize * i / TSTEP_FRAC);
			rfrom.top += h - clipRect.findIntersectingRect(rto).height();
			rto.clip(clipRect);
			break;

		case kTransCoverDownLeft:							// 30
			rto.translate(w - t.xStepSize * i / TSTEP_FRAC, -h + t.yStepSize * i / TSTEP_FRAC);
			rfrom.top += h - clipRect.findIntersectingRect(rto).height();
			rfrom.right -= w - clipRect.findIntersectingRect(rto).width();
			rto.clip(clipRect);
			break;

		case kTransCoverDownRight:							// 31
			rto.translate(-w + t.xStepSize * i / TSTEP_FRAC, -h + t.yStepSize * i / TSTEP_FRAC);
			rfrom.top += h - clipRect.findIntersectingRect(rto).height();
			rfrom.left += w - clipRect.findIntersectingRect(rto).width();
			rto.clip(clipRect);
			break;

		case kTransCoverLeft:								// 32
			rto.translate(w - t.xStepSize * i / TSTEP_FRAC, 0);
			rfrom.right -= w - clipRect.findIntersectingRect(rto).width();
			rto.clip(clipRect);
			break;

		case kTransCoverRight:								// 33
			rto.translate(-w + t.xStepSize * i / TSTEP_FRAC, 0);
			rfrom.left += w - clipRect.findIntersectingRect(rto).width();
			rto.clip(clipRect);
			break;

		case kTransCoverUp:									// 34
			rto.translate(0, h - t.yStepSize * i / TSTEP_FRAC);
			rfrom.bottom -= h - clipRect.findIntersectingRect(rto).height();
			rto.clip(clipRect);
			break;

		case kTransCoverUpLeft:								// 35
			rto.translate(w - t.xStepSize * i / TSTEP_FRAC, h - t.yStepSize * i / TSTEP_FRAC);
			rfrom.bottom -= h - clipRect.findIntersectingRect(rto).height();
			rfrom.right -= w - clipRect.findIntersectingRect(rto).width();
			rto.clip(clipRect);
			break;

		case kTransCoverUpRight:							// 36
			rto.translate(-w + t.xStepSize * i / TSTEP_FRAC, h - t.yStepSize * i / TSTEP_FRAC);
			rfrom.bottom -= h - clipRect.findIntersectingRect(rto).height();
			rfrom.right -= w - clipRect.findIntersectingRect(rto).width();
			rto.clip(clipRect);
			break;

		case kTransVenetianBlind:							// 37
		case kTransCheckerboard:							// 38
		case kTransStripsBottomBuildLeft:					// 39
		case kTransStripsBottomBuildRight:					// 40
		case kTransStripsLeftBuildDown:						// 41
		case kTransStripsLeftBuildUp:						// 42
		case kTransStripsRightBuildDown:					// 43
		case kTransStripsRightBuildUp:						// 44
		case kTransStripsTopBuildLeft:						// 45
		case kTransStripsTopBuildRight:						// 46
			// Multipass
			break;

		case kTransZoomOpen:								// 47
		case kTransZoomClose:								// 48
			// Zoom
			break;

		case kTransVerticalBinds:							// 49
			// Multipass
			break;

		case kTransDissolveBitsFast:						// 50
		case kTransDissolvePixels:							// 51
		case kTransDissolveBits:							// 52
			// Dissolve
			break;

		default:
			warning("Window::playTransition(): Unhandled transition type %s %d %d", transProps[t.type].name, t.duration, t.chunkSize);
			// fallthrough

		case kTransNone:
			stop = true;
			break;
		}

		if (stop)
			break;

		composeSurface->blitFrom(*blitFrom, rfrom, Common::Point(rto.left, rto.top));

		if (checkTransitionAbort(t)) {
			exitTransition(t, &nextFrame, clipRect);
			break;
		}

		if (fullredraw) {
			stepTransition(t, i);
		} else {
			rto.clip(clipRect);

			if (rto.height() > 0 && rto.width() > 0)
				stepTransition(t, i);
		}

		waitForTransitionStep(t, i);

		g_lingo->executePerFrameHook(t.frame, i, false);
	}

	debugC(2, kDebugImages, "Window::playTransition(): Transition %d finished in %d ms", t.type, g_system->getMillis() - transStartTime);
}

static int getLog2(int n) {
	int res;

	for (res = 0; n != 0; res++)
		n >>= 1;

	return res;
}

static uint32 randomSeed[33] = {
	0x00000000UL,
	0x00000000UL, 0x00000003UL, 0x00000006UL, 0x0000000cUL,
	0x00000014UL, 0x00000030UL, 0x00000060UL, 0x000000b8UL,
	0x00000110UL, 0x00000240UL, 0x00000500UL, 0x00000ca0UL,
	0x00001b00UL, 0x00003500UL, 0x00006000UL, 0x0000b400UL,
	0x00012000UL, 0x00020400UL, 0x00072000UL, 0x00090000UL,
	0x00140000UL, 0x00300000UL, 0x00420000UL, 0x00d80000UL,
	0x01200000UL, 0x03880000UL, 0x07200000UL, 0x09000000UL,
	0x14000000UL, 0x32800000UL, 0x48000000UL, 0xa3000000UL
};

template<typename T>
static void blendPixelBits(Graphics::ManagedSurface *dst, const Graphics::ManagedSurface *src, int x, int y, T mask) {
	T *d = (T *)dst->getBasePtr(x, y);
	const T *s = (const T *)src->getBasePtr(x, y);

	*d = (*d & ~mask) | (*s & mask);
}

// Copy one cell of the dissolve grid. A negative xStepSize is the number of cells
// per pixel, and pixmask holds the bits of each of them.
static void dissolveCell(Graphics::ManagedSurface *dst, const Graphics::ManagedSurface *src, const Common::Rect &clipRect,
		uint x, uint y, int xStepSize, int yStepSize, const byte *pixmask) {
	if (xStepSize >= 1) {
		x *= xStepSize;
		y *= yStepSize;

		if (x >= (uint)clipRect.width() || y >= (uint)clipRect.height())
			return;

		Common::Rect r(xStepSize, yStepSize);
		r.moveTo(clipRect.left + x, clipRect.top + y);
		r.clip(clipRect);

		if (!r.isEmpty())
			dst->copyRectToSurface(*src, r.left, r.top, r);
		return;
	}

	byte mask = pixmask[x % -xStepSize];
	x = clipRect.left + x / -xStepSize;
	y += clipRect.top;

	// In high and true color, the mask applies to every byte of the pixel
	switch (dst->format.bytesPerPixel) {
	case 1:
		blendPixelBits<byte>(dst, src, x, y, mask);
		break;
	case 2:
		blendPixelBits<uint16>(dst, src, x, y, mask * 0x0101);
		break;
	default:
		blendPixelBits<uint32>(dst, src, x, y, mask * 0x01010101U);
		break;
	}
}

static uint bitLength(uint n) {
	uint bits = 0;

	for (; n; n >>= 1)
		bits++;
	return bits;
}

// Dissolves as in Director 3 and 4 for Windows. These always copy whole cells of at
// least one pixel, and larger ones in large areas.
void Window::dissolveTransWin(TransParams &t, Common::Rect &clipRect, Graphics::ManagedSurface *nextFrame) {
	uint w = clipRect.width();
	uint h = clipRect.height();
	uint cellW = t.chunkSize;
	uint cellH = t.chunkSize;

	if (clipRect.isEmpty())
		return;

	switch (t.type) {
	case kTransDissolveBoxyRects:
		if (w < h)
			cellH = h / MAX<uint>(w / t.chunkSize, 1);
		else
			cellW = w / MAX<uint>(h / t.chunkSize, 1);
		break;

	case kTransDissolveBoxySquares:
		break;

	case kTransRandomRows:
		cellW = w;
		break;

	case kTransRandomColumns:
		cellH = h;
		break;

	default:
		// Pixels and bits
		if (t.type == kTransDissolveBitsFast || t.type == kTransDissolveBits)
			cellW /= MAX<uint>(g_director->_colorDepth, 1);

		if (w * h >= 0x10000)
			cellW = MAX<uint>(cellW, 3);
		else if (w * h >= 0x1000)
			cellW = MAX<uint>(cellW, 2);
		else
			cellW = MAX<uint>(cellW, 1);

		// Less than two quarters of a second
		if (t.duration < 500)
			cellW *= 2;

		cellH = cellW;
		break;
	}

	uint cols = (w + cellW - 1) / cellW;
	uint rows = (h + cellH - 1) / cellH;
	uint colBits = bitLength(cols - 1);
	uint rowBits = bitLength(rows - 1);
	uint32 seed = randomSeed[MAX<uint>(colBits + rowBits, 2)];
	uint32 rnd = 1;
	uint x = 0, y = 0;

	// Every step copies as many cells as the shorter side has. Director 3 joins steps
	// until each takes at least 55 ms. Director 4 doesn't, but steps that fall within
	// the same tick can't be told apart, so only draw the screen once for those.
	uint winSteps = MAX(cols, rows);
	uint cellsPerStep = MIN(cols, rows);
	uint minStepTime = g_director->getVersion() < 400 ? 55 : 17;
	t.steps = CLIP<uint>(MAX<uint>(t.duration, 250) / minStepTime, 1, winSteps);

	uint winStep = 0;
	for (int i = 0; i < t.steps; i++) {
		for (uint winStepEnd = winSteps * (i + 1) / t.steps; winStep < winStepEnd; winStep++) {
			for (uint cell = 0; cell < cellsPerStep; cell++) {
				dissolveCell(_window->getSurface(), nextFrame, clipRect, x, y, cellW, cellH, nullptr);

				// The column comes from the low bits, the row from the high ones
				do {
					rnd = (rnd & 1) ? (rnd >> 1) ^ seed : rnd >> 1;
					x = rnd & ((1 << colBits) - 1);
					y = (rnd >> colBits) & ((1 << rowBits) - 1);
				} while (x >= cols || y >= rows);
			}
		}

		stepTransition(t, i);

		g_lingo->executePerFrameHook(t.frame, i + 1, false);

		if (checkTransitionAbort(t)) {
			exitTransition(t, nextFrame, clipRect);
			break;
		}

		waitForTransitionStep(t, i + 1);
	}
}

void Window::dissolveTrans(TransParams &t, Common::Rect &clipRect, Graphics::ManagedSurface *nextFrame) {
	if (isWinD3D4()) {
		dissolveTransWin(t, clipRect, nextFrame);
		return;
	}

	Graphics::ManagedSurface *composeSurface = _window->getSurface();
	uint w = clipRect.width();
	uint h = clipRect.height();
	uint realw = w, realh = h;
	bool singleCells = false;
	byte pixmask[8];
	memset(pixmask, 0, 8);

	// This method treats xStepSize and yStepSize as pixel values, without TSTEP_FRAC.
	t.xStepSize = 1;
	t.yStepSize = 1;

	switch (t.type) {
	case kTransDissolvePixelsFast:
	case kTransDissolvePixels:
		singleCells = true;
		break;

	case kTransDissolveBitsFast:
	case kTransDissolveBits:
		singleCells = true;
		{
			// The cells are 1 to 32 bits of screen memory wide, so their size in pixels depends
			// on the depth of the screen. Movies can change that on the Mac (OVWD 104 in Director
			// 3.0). BOB switches to black and white, where even the smallest cell is a whole pixel.
			uint depth = 8;
			if (g_director->getPlatform() == Common::kPlatformMacintosh &&
					(g_director->_colorDepth == 1 || g_director->_colorDepth == 2 || g_director->_colorDepth == 4))
				depth = g_director->_colorDepth;

			uint cellBits = 1;
			while (cellBits < 32 && cellBits * 2 <= (uint)t.chunkSize)
				cellBits *= 2;

			if (cellBits >= depth) {
				t.xStepSize = cellBits / depth;
				w = (w + t.xStepSize - 1) / t.xStepSize;
			} else {
				uint cellsPerPixel = depth / cellBits;
				w *= cellsPerPixel;
				t.xStepSize = -(int)cellsPerPixel;

				// Repeat the mask of a shallow pixel over the whole byte
				uint repeat = 0xff / ((1 << depth) - 1);
				for (uint i = 0; i < cellsPerPixel; i++)
					pixmask[i] = (((1 << cellBits) - 1) << (i * cellBits)) * repeat;
			}
		}
		break;

	case kTransRandomRows:
		t.xStepSize = realw;
		t.yStepSize = t.chunkSize;
		w = 1;
		h = (h + t.chunkSize - 1) / t.chunkSize;
		break;

	case kTransRandomColumns:
		t.xStepSize = t.chunkSize;
		t.yStepSize = realh;
		w = (w + t.chunkSize - 1) / t.chunkSize;
		h = 1;
		break;

	case kTransDissolveBoxySquares:
		t.xStepSize = t.chunkSize;
		t.yStepSize = t.chunkSize;
		w = (w + t.chunkSize - 1) / t.chunkSize;
		h = (h + t.chunkSize - 1) / t.chunkSize;
		break;

	case kTransDissolveBoxyRects:
		if (w > h) {
			t.xStepSize = MAX(w * t.chunkSize / h, (uint)1);
			t.yStepSize = t.chunkSize;
		} else {
			t.xStepSize = t.chunkSize;
			t.yStepSize = MAX(h * t.chunkSize / w, (uint)1);
		}

		w = (w + t.xStepSize - 1) / t.xStepSize;
		h = (h + t.yStepSize - 1) / t.yStepSize;
		break;

	default:
		break;
	}

	// Director 3 and 4 on the Mac (OVWD 104) take the column from the low bits of the
	// random number and the row from the high bits, and number the bits of a byte from the
	// left. The other dissolves use different code there.
	bool macOrder = singleCells && w > 1 && h > 1 && g_director->getPlatform() == Common::kPlatformMacintosh &&
		g_director->getVersion() >= 300 && g_director->getVersion() < 500;

	if (macOrder && t.xStepSize < 0)
		Common::reverse(pixmask, pixmask - t.xStepSize);

	int vBits = getLog2(macOrder ? w - 1 : w);
	int hBits = getLog2(macOrder ? h - 1 : h);
	uint32 rnd, seed;

	if (hBits <= 0 || vBits <= 0)
		return;

	rnd = seed = randomSeed[hBits + vBits];

	// Calculate steps
	uint32 pixPerStepInit = 1;
	int bitSteps = (1 << (hBits + vBits)) - 1;

	while (bitSteps > 64) {
		pixPerStepInit <<= 1;
		bitSteps >>= 1;
	}
	bitSteps++;

	int bitIndex = -1;
	for (int i = 0; i < t.steps; i++) {
		int bitEndIndex = (bitSteps - 1) * (i + 1) / t.steps;

		while (bitIndex < bitEndIndex) {
			bitIndex++;
			uint32 pixPerStep = pixPerStepInit;
			do {
				uint32 x, y;

				if (macOrder) {
					x = rnd & ((1L << vBits) - 1);
					y = rnd >> vBits;
				} else {
					x = (rnd - 1) >> hBits;
					y = (rnd - 1) & ((1L << hBits) - 1);
				}

				if (x < w && y < h)
					dissolveCell(composeSurface, nextFrame, clipRect, x, y, t.xStepSize, t.yStepSize, pixmask);

				rnd = (rnd & 1) ? (rnd >> 1) ^ seed : rnd >> 1;

				if (pixPerStep > 0) {
					if (--pixPerStep == 0) {
						break;
					}
				}
			} while (rnd != seed);
		}

		// The random number is never 0, so the first cell comes last
		if (macOrder && i == t.steps - 1)
			dissolveCell(composeSurface, nextFrame, clipRect, 0, 0, t.xStepSize, t.yStepSize, pixmask);

		stepTransition(t, i);

		g_lingo->executePerFrameHook(t.frame, i + 1, false);

		if (checkTransitionAbort(t)) {
			exitTransition(t, nextFrame, clipRect);
			break;
		}

		waitForTransitionStep(t, i + 1);
	}
}

static byte dissolvePatterns[][8] = {
	{ 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },
	{ 0x80, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00 },
	{ 0x88, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00 },
	{ 0x88, 0x00, 0x00, 0x00, 0x88, 0x00, 0x00, 0x00 },
	{ 0x88, 0x00, 0x20, 0x00, 0x88, 0x00, 0x00, 0x00 },
	{ 0x88, 0x00, 0x20, 0x00, 0x88, 0x00, 0x02, 0x00 },
	{ 0x88, 0x00, 0x22, 0x00, 0x88, 0x00, 0x02, 0x00 },
	{ 0x88, 0x00, 0x22, 0x00, 0x88, 0x00, 0x22, 0x00 },
	{ 0xa8, 0x00, 0x22, 0x00, 0x88, 0x00, 0x22, 0x00 },
	{ 0xa8, 0x00, 0x22, 0x00, 0x8a, 0x00, 0x22, 0x00 },
	{ 0xaa, 0x00, 0x22, 0x00, 0x8a, 0x00, 0x22, 0x00 },
	{ 0xaa, 0x00, 0x22, 0x00, 0xaa, 0x00, 0x22, 0x00 },
	{ 0xaa, 0x00, 0xa2, 0x00, 0xaa, 0x00, 0x22, 0x00 },
	{ 0xaa, 0x00, 0xa2, 0x00, 0xaa, 0x00, 0x2a, 0x00 },
	{ 0xaa, 0x00, 0xaa, 0x00, 0xaa, 0x00, 0x2a, 0x00 },
	{ 0xaa, 0x00, 0xaa, 0x00, 0xaa, 0x00, 0xaa, 0x00 },
	{ 0xaa, 0x40, 0xaa, 0x00, 0xaa, 0x00, 0xaa, 0x00 },
	{ 0xaa, 0x40, 0xaa, 0x00, 0xaa, 0x04, 0xaa, 0x00 },
	{ 0xaa, 0x44, 0xaa, 0x00, 0xaa, 0x04, 0xaa, 0x00 },
	{ 0xaa, 0x44, 0xaa, 0x00, 0xaa, 0x44, 0xaa, 0x00 },
	{ 0xaa, 0x44, 0xaa, 0x10, 0xaa, 0x44, 0xaa, 0x00 },
	{ 0xaa, 0x44, 0xaa, 0x10, 0xaa, 0x44, 0xaa, 0x01 },
	{ 0xaa, 0x44, 0xaa, 0x11, 0xaa, 0x44, 0xaa, 0x01 },
	{ 0xaa, 0x44, 0xaa, 0x11, 0xaa, 0x44, 0xaa, 0x11 },
	{ 0xaa, 0x54, 0xaa, 0x11, 0xaa, 0x44, 0xaa, 0x11 },
	{ 0xaa, 0x54, 0xaa, 0x11, 0xaa, 0x45, 0xaa, 0x11 },
	{ 0xaa, 0x55, 0xaa, 0x11, 0xaa, 0x45, 0xaa, 0x11 },
	{ 0xaa, 0x55, 0xaa, 0x11, 0xaa, 0x55, 0xaa, 0x11 },
	{ 0xaa, 0x55, 0xaa, 0x51, 0xaa, 0x55, 0xaa, 0x11 },
	{ 0xaa, 0x55, 0xaa, 0x51, 0xaa, 0x55, 0xaa, 0x15 },
	{ 0xaa, 0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa, 0x15 },
	{ 0xaa, 0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa, 0x55 },
	{ 0xea, 0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa, 0x55 },
	{ 0xea, 0x55, 0xaa, 0x55, 0xae, 0x55, 0xaa, 0x55 },
	{ 0xee, 0x55, 0xaa, 0x55, 0xae, 0x55, 0xaa, 0x55 },
	{ 0xee, 0x55, 0xaa, 0x55, 0xee, 0x55, 0xaa, 0x55 },
	{ 0xee, 0x55, 0xba, 0x55, 0xee, 0x55, 0xaa, 0x55 },
	{ 0xee, 0x55, 0xba, 0x55, 0xee, 0x55, 0xab, 0x55 },
	{ 0xee, 0x55, 0xbb, 0x55, 0xee, 0x55, 0xab, 0x55 },
	{ 0xee, 0x55, 0xbb, 0x55, 0xee, 0x55, 0xbb, 0x55 },
	{ 0xfe, 0x55, 0xbb, 0x55, 0xee, 0x55, 0xbb, 0x55 },
	{ 0xfe, 0x55, 0xbb, 0x55, 0xef, 0x55, 0xbb, 0x55 },
	{ 0xff, 0x55, 0xbb, 0x55, 0xef, 0x55, 0xbb, 0x55 },
	{ 0xff, 0x55, 0xbb, 0x55, 0xff, 0x55, 0xbb, 0x55 },
	{ 0xff, 0x55, 0xfb, 0x55, 0xff, 0x55, 0xbb, 0x55 },
	{ 0xff, 0x55, 0xfb, 0x55, 0xff, 0x55, 0xbf, 0x55 },
	{ 0xff, 0x55, 0xff, 0x55, 0xff, 0x55, 0xbf, 0x55 },
	{ 0xff, 0x55, 0xff, 0x55, 0xff, 0x55, 0xff, 0x55 },
	{ 0xff, 0xd5, 0xff, 0x55, 0xff, 0x55, 0xff, 0x55 },
	{ 0xff, 0xd5, 0xff, 0x55, 0xff, 0x5d, 0xff, 0x55 },
	{ 0xff, 0xdd, 0xff, 0x55, 0xff, 0x5d, 0xff, 0x55 },
	{ 0xff, 0xdd, 0xff, 0x55, 0xff, 0xdd, 0xff, 0x55 },
	{ 0xff, 0xdd, 0xff, 0x75, 0xff, 0xdd, 0xff, 0x55 },
	{ 0xff, 0xdd, 0xff, 0x75, 0xff, 0xdd, 0xff, 0x57 },
	{ 0xff, 0xdd, 0xff, 0x77, 0xff, 0xdd, 0xff, 0x57 },
	{ 0xff, 0xdd, 0xff, 0x77, 0xff, 0xdd, 0xff, 0x77 },
	{ 0xff, 0xfd, 0xff, 0x77, 0xff, 0xdd, 0xff, 0x77 },
	{ 0xff, 0xfd, 0xff, 0x77, 0xff, 0xdf, 0xff, 0x77 },
	{ 0xff, 0xff, 0xff, 0x77, 0xff, 0xdf, 0xff, 0x77 },
	{ 0xff, 0xff, 0xff, 0x77, 0xff, 0xff, 0xff, 0x77 },
	{ 0xff, 0xff, 0xff, 0xf7, 0xff, 0xff, 0xff, 0x77 },
	{ 0xff, 0xff, 0xff, 0xf7, 0xff, 0xff, 0xff, 0x7f },
	{ 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x7f },
	{ 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff }
};

// Director 3 and 4 for Windows. The last step copies the whole picture.
static const byte dissolvePatternsWin[][8] = {
	{ 0x88, 0x00, 0x00, 0x00, 0x88, 0x00, 0x00, 0x00 },
	{ 0x88, 0x00, 0x22, 0x00, 0x88, 0x00, 0x22, 0x00 },
	{ 0xaa, 0x00, 0xaa, 0x00, 0xaa, 0x00, 0xaa, 0x00 },
	{ 0xaa, 0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa, 0x55 },
	{ 0xff, 0x55, 0xff, 0x55, 0xff, 0x55, 0xff, 0x55 },
	{ 0xff, 0xdd, 0xff, 0xdd, 0xff, 0xdd, 0xff, 0xdd },
	{ 0xff, 0xff, 0xff, 0xdd, 0xff, 0xff, 0xff, 0xdd },
	{ 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff }
};

void Window::dissolvePatternsTrans(TransParams &t, Common::Rect &clipRect, Graphics::ManagedSurface *nextFrame) {
	Graphics::ManagedSurface *composeSurface = _window->getSurface();
	int patternSteps = 64;
	bool winPatterns = isWinD3D4();

	if (winPatterns)
		t.steps = ARRAYSIZE(dissolvePatternsWin);

	for (int i = 0; i < t.steps; i++) {
		int patternIndex = (patternSteps - 1) * (i + 1) / t.steps;
		for (int y = clipRect.top; y < clipRect.bottom; y++) {
			byte pat = winPatterns ? dissolvePatternsWin[i][y % 8] : dissolvePatterns[patternIndex][y % 8];
			if (g_director->_pixelformat.bytesPerPixel == 1) {

				byte *dst = (byte *)composeSurface->getBasePtr(clipRect.left, y);
				byte *src = (byte *)nextFrame->getBasePtr(clipRect.left, y);

				for (int x = clipRect.left; x < clipRect.right;) {
					byte mask = 0x80;
					for (int b = 0; b < 8 && x < clipRect.right; b++, x++) {
						if (pat & mask)
							*dst = *src;

						dst++;
						src++;
						mask >>= 1;
					}
				}
			} else if (g_director->_pixelformat.bytesPerPixel == 2) {
				uint16 *dst = (uint16 *)composeSurface->getBasePtr(clipRect.left, y);
				uint16 *src = (uint16 *)nextFrame->getBasePtr(clipRect.left, y);

				for (int x = clipRect.left; x < clipRect.right;) {
					byte mask = 0x80;
					for (int b = 0; b < 8 && x < clipRect.right; b++, x++) {
						if (pat & mask)
							*dst = *src;
						dst++;
						src++;
						mask >>= 1;
					}
				}
			} else {
				uint32 *dst = (uint32 *)composeSurface->getBasePtr(clipRect.left, y);
				uint32 *src = (uint32 *)nextFrame->getBasePtr(clipRect.left, y);

				for (int x = clipRect.left; x < clipRect.right;) {
					byte mask = 0x80;
					for (int b = 0; b < 8 && x < clipRect.right; b++, x++) {
						if (pat & mask)
							*dst = *src;

						dst++;
						src++;
						mask >>= 1;
					}
				}
			}
		}

		stepTransition(t, i);

		g_lingo->executePerFrameHook(t.frame, i + 1, false);

		if (checkTransitionAbort(t)) {
			exitTransition(t, nextFrame, clipRect);
			break;
		}

		waitForTransitionStep(t, i + 1);
	}
}

void Window::transMultiPass(TransParams &t, Common::Rect &clipRect, Graphics::ManagedSurface *nextFrame) {
	Graphics::ManagedSurface *composeSurface = _window->getSurface();
	Common::Rect rto;
	uint w = clipRect.width();
	uint h = clipRect.height();
	bool flag = false;

	Common::Array<Common::Rect> rects;
	rects.reserve(128);

	for (uint16 i = 0; i < t.steps; i++) {

		bool stop = false;
		rto = clipRect;

		switch (t.type) {
		case kTransVenetianBlind:							// 37
			rto.setHeight(t.yStepSize * (i + 1));
			for (int r = 0; r < kNumBlinds; r++) {
				rto.moveTo(0, r * t.stripSize);
				rects.push_back(rto);
			}
			break;

		case kTransCheckerboard:							// 38
			rto.setWidth(t.stripSize);
			rto.setHeight((i % ((t.steps + 1) / 2)) * t.chunkSize);

			flag = i + i > t.steps;

			for (int y = 0; y < t.yStepSize; y++) {
				for (int x = 0; x < t.xStepSize; x++) {
					if ((x & 2) ^ (y & 2) ^ (int)flag) {
						rto.moveTo(x * t.stripSize, y * t.stripSize);
						rects.push_back(rto);
					}
				}
			}
			break;

		case kTransStripsBottomBuildLeft:					// 39
			for (int r = 0; r < kNumStrips; r++) {
				int len = t.yStepSize * i - (kNumStrips - r - 1) * t.stripSize;
				if (len > 0) {
					rto.setHeight(len);
					rto.setWidth(t.xStepSize);
					rto.moveTo(t.xStepSize * r, h - len);
					rects.push_back(rto);
				}
			}
			break;

		case kTransStripsBottomBuildRight:					// 40
			for (int r = 0; r < kNumStrips; r++) {
				int len = t.yStepSize * i - r * t.stripSize;
				if (len > 0) {
					rto.setHeight(len);
					rto.setWidth(t.xStepSize);
					rto.moveTo(t.xStepSize * r, h - len);
					rects.push_back(rto);
				}
			}
			break;

		case kTransStripsLeftBuildDown:						// 41
			for (int r = 0; r < kNumStrips; r++) {
				int len = t.xStepSize * i - r * t.stripSize;
				if (len > 0) {
					rto.setWidth(len);
					rto.setHeight(t.yStepSize);
					rto.moveTo(0, t.yStepSize * r);
					rects.push_back(rto);
				}
			}
			break;

		case kTransStripsLeftBuildUp:						// 42
			for (int r = 0; r < kNumStrips; r++) {
				int len = t.xStepSize * i - (kNumStrips - r - 1) * t.stripSize;
				if (len > 0) {
					rto.setWidth(len);
					rto.setHeight(t.yStepSize);
					rto.moveTo(0, t.yStepSize * r);
					rects.push_back(rto);
				}
			}
			break;

		case kTransStripsRightBuildDown:					// 43
			for (int r = 0; r < kNumStrips; r++) {
				int len = t.xStepSize * i - r * t.stripSize;
				if (len > 0) {
					rto.setWidth(len);
					rto.setHeight(t.yStepSize);
					rto.moveTo(w - len, t.yStepSize * r);
					rects.push_back(rto);
				}
			}
			break;

		case kTransStripsRightBuildUp:						// 44
			for (int r = 0; r < kNumStrips; r++) {
				int len = t.xStepSize * i - (kNumStrips - r - 1) * t.stripSize;
				if (len > 0) {
					rto.setWidth(len);
					rto.setHeight(t.yStepSize);
					rto.moveTo(w - len, t.yStepSize * r);
					rects.push_back(rto);
				}
			}
			break;

		case kTransStripsTopBuildLeft:						// 45
			for (int r = 0; r < kNumStrips; r++) {
				int len = t.yStepSize * i - (kNumStrips - r - 1) * t.stripSize;
				if (len > 0) {
					rto.setHeight(len);
					rto.setWidth(t.xStepSize);
					rto.moveTo(t.xStepSize * r, 0);
					rects.push_back(rto);
				}
			}
			break;

		case kTransStripsTopBuildRight:						// 46
			for (int r = 0; r < kNumStrips; r++) {
				int len = t.yStepSize * i - r * t.stripSize;
				if (len > 0) {
					rto.setHeight(len);
					rto.setWidth(t.xStepSize);
					rto.moveTo(t.xStepSize * r, 0);
					rects.push_back(rto);
				}
			}
			break;

		case kTransVerticalBinds:							// 49
			rto.setWidth(t.xStepSize * (i + 1));
			for (int r = 0; r < kNumBlinds; r++) {
				rto.moveTo(r * t.stripSize, 0);
				rects.push_back(rto);
			}
			break;

		default:
			warning("Window::transMultiPass(): Unhandled transition type %s %d %d", transProps[t.type].name, t.duration, t.chunkSize);
			stop = true;
			break;
		}

		if (stop)
			break;

		for (uint r = 0; r < rects.size(); r++) {
			rto = rects[r];
			rto.translate(clipRect.left, clipRect.top);
			rto.clip(clipRect);

			if (rto.height() > 0 && rto.width() > 0) {
				composeSurface->blitFrom(*nextFrame, rto, Common::Point(rto.left, rto.top));
			}
		}
		stepTransition(t, i);
		rects.clear();

		g_lingo->executePerFrameHook(t.frame, i, false);

		waitForTransitionStep(t, i + 1);

		if (checkTransitionAbort(t)) {
			exitTransition(t, nextFrame, clipRect);
			break;
		}

	}
}

void Window::transZoom(TransParams &t, Common::Rect &clipRect, Graphics::ManagedSurface *currentFrame, Graphics::ManagedSurface *nextFrame) {
	Graphics::ManagedSurface *composeSurface = _window->getSurface();
	const int w = clipRect.width();
	const int h = clipRect.height();

	// A wave of three inverted frames: each step draws the next one and takes
	// the third-last away. The last three steps only take frames away, and
	// there are never fewer than six steps (as in Director 5 for Mac).
	const int numFrames = t.steps >> 1;
	t.xStepSize <<= 1;
	t.yStepSize <<= 1;
	t.steps = numFrames ? MAX(numFrames + 3, 6) : 0;
	if (t.steps)
		t.stepDuration = t.duration / t.steps;

	DirectorPlotData pd(g_director, kLineTopBottomSprite, kInkTypeReverse, 0, _wm->_colorWhite, _wm->_colorBlack);
	pd.destRect = clipRect;
	pd.dst = composeSurface;

	Graphics::Primitives *primitives = g_director->getInkPrimitives();

	for (int i = 1; i <= (int)t.steps; i++) {

		// FIXME: figure out the bounding box of the drawn bits
		composeSurface->copyRectToSurface(*currentFrame, clipRect.left, clipRect.top, clipRect);

		for (int k = MAX(i - 2, 1); k <= MIN(i, numFrames); k++) {
			const int dx = t.xStepSize * k / TSTEP_FRAC;
			const int dy = t.yStepSize * k / TSTEP_FRAC;
			Common::Rect r;

			if (t.type == kTransZoomOpen) {
				r = Common::Rect(MIN(dx * 2, w), MIN(dy * 2, h));
				r.moveTo(clipRect.left + MAX(w / 2 - dx, 0), clipRect.top + MAX(h / 2 - dy, 0));
			} else {
				r = Common::Rect(MAX(w - dx * 2, 0), MAX(h - dy * 2, 0));
				r.moveTo(clipRect.left + dx, clipRect.top + dy);
			}
			if (r.isEmpty())
				continue;

			// Like FrameRect, inside the rectangle and each pixel only once:
			// a corner that's inverted twice is gone
			const int right = r.right - 1, bottom = r.bottom - 1;
			primitives->drawLine(r.left, r.top, right, r.top, _wm->_colorBlack, &pd);
			if (bottom > r.top)
				primitives->drawLine(r.left, bottom, right, bottom, _wm->_colorBlack, &pd);
			if (bottom - 1 > r.top) {
				primitives->drawLine(r.left, r.top + 1, r.left, bottom - 1, _wm->_colorBlack, &pd);
				if (right > r.left)
					primitives->drawLine(right, r.top + 1, right, bottom - 1, _wm->_colorBlack, &pd);
			}
		}

		if (checkTransitionAbort(t)) {
			exitTransition(t, nextFrame, clipRect);
			break;
		}

		stepTransition(t, i);

		waitForTransitionStep(t, i);

		g_lingo->executePerFrameHook(t.frame, i, false);
	}

	render(true, composeSurface);
	_window->setDirty(true);
	g_director->draw();
}

void Window::initTransParams(TransParams &t, Common::Rect &clipRect) {
	// The first abort check comes 250 ms in (see checkTransitionAbort())
	t.startTime = g_system->getMillis();
	t.nextAbortCheck = 250;
	t.abortPending = false;

	int w = clipRect.width();
	int h = clipRect.height();
	int m = MIN(w, h);
	TransitionAlgo a = transProps[t.type].algo;

	if (a == kTransAlgoCenterOut || a == kTransAlgoEdgesIn || a == kTransAlgoZoom) {
		w = (w + 1) >> 1;	// round up
		h = (h + 1) >> 1;
	}

	// If we requested fast transitions, speed everything up
	// Ensure the chunksize isn't larger than the amount of pixels.
	if (debugChannelSet(-1, kDebugFast))
		t.chunkSize = MIN((uint) m, t.chunkSize*16);

	// Short transitions still get a quarter second's worth of steps
	uint maxSteps = MAX_STEPS(MAX<uint>(250, t.duration));

	switch (transProps[t.type].dir) {
	case kTransDirHorizontal:
		t.steps = MIN(MAX(w / t.chunkSize, (uint)1), maxSteps);
		// Round up, so that the last step covers the whole distance
		t.xStepSize = (w * TSTEP_FRAC + t.steps - 1) / t.steps;
		break;

	case kTransDirVertical:
		t.steps = MIN(MAX(h / t.chunkSize, (uint)1), maxSteps);
		t.yStepSize = (h * TSTEP_FRAC + t.steps - 1) / t.steps;
		break;

	case kTransDirBoth:
		t.steps = MIN(MAX(m / t.chunkSize, (uint)1), maxSteps);

		t.xStepSize = (w * TSTEP_FRAC + t.steps - 1) / t.steps;
		t.yStepSize = (h * TSTEP_FRAC + t.steps - 1) / t.steps;
		break;

	// Multipass algorithms, using pixel sizing
	case kTransDirStepsH:
		{
			uint minChunkSize = (w - 1)/((maxSteps/2) - 1);
			t.xStepSize = MAX(t.chunkSize, minChunkSize);
			t.yStepSize = (h + kNumStrips - 1) / kNumStrips;
			t.stripSize = (w + kNumStrips - 1) / kNumStrips;
			t.steps = ((w + t.xStepSize - 1) / t.xStepSize) * 2;
		}
		break;

	case kTransDirStepsV:
		{
			uint minChunkSize = (h - 1)/((maxSteps/2) - 1);
			t.xStepSize = (w + kNumStrips - 1) / kNumStrips;
			t.yStepSize = MAX(t.chunkSize, minChunkSize);
			t.stripSize = (h + kNumStrips - 1) / kNumStrips;
			t.steps = ((h + t.yStepSize - 1) / t.yStepSize) * 2;
		}
		break;

	case kTransDirCheckers:
		if (w > h)
			t.stripSize = (w + kNumStrips - 1) / kNumStrips;
		else
			t.stripSize = (h + kNumStrips - 1) / kNumStrips;

		t.steps = ((t.stripSize + t.chunkSize - 1) / t.chunkSize) * 2 + 2;
		t.xStepSize = (w + t.stripSize - 1) / t.stripSize;		// number of checkers
		t.yStepSize = (h + t.stripSize - 1) / t.stripSize;		// number of checkers
		break;

	case kTransDirBlindsV:
		t.xStepSize = t.chunkSize;
		t.stripSize = (w + kNumBlinds - 1) / kNumBlinds;
		t.steps = (t.stripSize + t.xStepSize - 1) / t.xStepSize;
		break;

	case kTransDirBlindsH:
		t.yStepSize = t.chunkSize;
		t.stripSize = (h + kNumBlinds - 1) / kNumBlinds;
		t.steps = (t.stripSize + t.yStepSize - 1) / t.yStepSize;
		break;

	case kTransDirDissolve:
		t.steps = MIN<int>(MAX_STEPS(MAX<uint>(250, t.duration)), 64);
		break;

	default:
		t.steps = 1;
	}

	if (debugChannelSet(-1, kDebugFast))
		t.steps = 1;

	t.stepDuration = t.duration / t.steps;
}

} // End of namespace Director
