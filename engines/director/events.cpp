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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/keyboard.h"
#include "common/system.h"
#include "common/translation.h"

#include "audio/mixer.h"

#include "gui/message.h"

#include "graphics/macgui/macwindowmanager.h"
#include "graphics/macgui/mactext.h"

#include "director/director.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/channel.h"
#include "director/sprite.h"
#include "director/videocontroller.h"
#include "director/window.h"
#include "director/util.h"
#include "director/castmember/castmember.h"
#include "director/castmember/text.h"
#include "director/debugger/debugtools.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/xtras-cast/flash.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/xtras/k/keybuff.h"

namespace Director {

int DirectorEngine::getMacTicks() { return (int)(g_system->getMillis() * 60 / 1000.) - _tickBaseline; }

bool DirectorEngine::pollEvent(Common::Event &event) {
	// used by UnitTest XObject
	if (!_injectedEvents.empty()) {
		event = _injectedEvents.remove_at(0);
		return true;
	}
	if (!_postedEvents.empty() && (int32)(g_system->getMillis() - _postedEvents[0].due) >= 0) {
		event = _postedEvents.remove_at(0).event;
		return true;
	}
	bool result = g_system->getEventManager()->pollEvent(event);
	// A modal loop of the window manager may have taken the event
	if (!result && !_quitSeen && shouldQuit()) {
		event = Common::Event();
		event.type = Common::EVENT_QUIT;
		result = true;
	}
	// Returning to the launcher ends the game in the same way
	if (result && event.type == Common::EVENT_RETURN_TO_LAUNCHER)
		event.type = Common::EVENT_QUIT;
	if (result && event.type == Common::EVENT_QUIT)
		_quitSeen = true;
	if (result) {
		if (event.type == Common::EVENT_KEYDOWN)
			_heldKeys[event.kbd.keycode] = true;
		else if (event.type == Common::EVENT_KEYUP)
			_heldKeys.erase(event.kbd.keycode);
		else if (event.type == Common::EVENT_FOCUS_LOST)
			_heldKeys.clear(); // The release may go to another window
	}
	return result;
}

void DirectorEngine::postEvent(const Common::Event &event, uint32 delay) {
	PostedEvent posted;
	posted.due = g_system->getMillis() + delay;
	posted.event = event;
	// Keep the queue in delivery order; equal times stay in posting order
	uint i = _postedEvents.size();
	while (i > 0 && (int32)(_postedEvents[i - 1].due - posted.due) > 0)
		i--;
	_postedEvents.insert_at(i, posted);
}

bool DirectorEngine::processSysEvents(bool captureClick, bool skipWindowManager) {
	debugC(9, kDebugEvents, "\n@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
	debugC(9, kDebugEvents, "@@@@   Processing events");
	debugC(9, kDebugEvents, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");

	Common::Event event;
	while (pollEvent(event)) {
		if (Director::DT::isMouseInputIgnored()) {
			if (Common::isMouseEvent(event)) {
				if (event.type == Common::EVENT_LBUTTONDOWN) {
					Window *window = g_director->getCurrentWindow();
					Score *score = window->getCurrentMovie()->getScore();
					uint16 spriteId = 0;

					if (g_director->getVersion() < 400)
						spriteId = score->getActiveSpriteIDFromPos(event.mouse);
					else
						spriteId = score->getMouseSpriteIDFromPos(event.mouse);

					Director::DT::setSelectedChannel(spriteId);
					window->render(true);
				}
				continue;
			}
		}

		if (skipWindowManager || !_wm->processEvent(event)) {
			// We only want to handle these events if the event
			// wasn't handled by the window manager.
			switch (event.type) {
			case Common::EVENT_MOUSEMOVE:
				if (_cursorWindow) {
					// The cursor is no longer in a window.
					// Set it to the default arrow cursor.
					_wm->replaceCursor(Graphics::kMacCursorArrow);
					_cursorWindow = nullptr;
				}
				break;
			default:
				break;
			}
		}

		// We want to handle these events regardless.
		switch (event.type) {
		case Common::EVENT_QUIT:
			processEventQUIT();
			if (captureClick)
				return true;
			break;
		case Common::EVENT_LBUTTONDOWN:
		case Common::EVENT_RBUTTONDOWN:
		case Common::EVENT_KEYDOWN:
			if (captureClick)
				return true;
			break;
		default:
			break;
		}
	}

	return false;
}

void DirectorEngine::processEventQUIT() {
	if (g_lingo->_exitLock) {
		Common::U32String message = _("The game prevents quitting at this moment. Are you sure you want to quit anyway?");
		GUI::MessageDialog dialog(message, _("Yes"), _("No"));

		// Clear the quit event, which would close the dialog
		Common::EventManager *eventMan = g_system->getEventManager();
		bool toLauncher = eventMan->shouldReturnToLauncher();
		eventMan->resetQuit();
		eventMan->resetReturnToLauncher();
		_mixer->pauseAll(true);

		int result = runModalDialog(dialog);
		if (result == GUI::kMessageOK) {
			_stage->getCurrentMovie()->getScore()->_playState = kPlayStopped;
			if (toLauncher) {
				// The user has already confirmed this
				ConfMan.setBool("confirm_exit", false, Common::ConfigManager::kTransientDomain);
				Common::Event event;
				event.type = Common::EVENT_RETURN_TO_LAUNCHER;
				eventMan->pushEvent(event);
				while (!eventMan->shouldReturnToLauncher() && eventMan->pollEvent(event))
					;
			}
		} else {
			_quitSeen = false;
		}
		_mixer->pauseAll(false);
	} else {
		_stage->getCurrentMovie()->getScore()->_playState = kPlayStopped;
	}
}

// Until D6, the mouse button going down in an editable field starts a loop
// that follows the mouse until the release (T_SEL01 in D4-unit, D5-unit and
// D6-unit). The movies stand still meanwhile, once the mouseDown handlers are
// done, and Lingo sees the old selection until the loop ends. In D7 the
// field gets the release like any other sprite (T_SEL01 in D7-unit); if the
// movies wait there too was not checked.
bool DirectorEngine::isTrackingFieldClick() const {
	if (getVersion() >= 700)
		return false;
	Graphics::MacWidget *widget = _wm->getActiveWidget();
	return widget && widget->isEditable() && widget->isTrackingClick();
}

bool DirectorEngine::pollModalEvent(Common::Event &event, bool &quit) {
	if (!pollEvent(event))
		return false;
	if (event.type != Common::EVENT_QUIT)
		return true;
	processEventQUIT();
	quit = true;
	return false;
}

bool Window::processSysEvent(Common::Event &event) {
	bool flag = false;

	// A shaped window (dmm_window Xtra) does not get clicks outside its
	// shape; on Windows they go to whatever lies behind it
	if ((event.type == Common::EVENT_LBUTTONDOWN || event.type == Common::EVENT_RBUTTONDOWN) &&
			_window->hasShape() && !_window->isInShape(event.mouse.x, event.mouse.y))
		return true;

	if (g_lingo) {
		Window *prev = g_director->getCurrentWindow();
		prev->incRefCount();
		g_director->setCurrentWindow(this);
		g_lingo->switchStateFromWindow();

		if (_currentMovie && _currentMovie->processSysEvent(event))
			flag = true;

		g_director->setCurrentWindow(prev);
		prev->decRefCount();
		g_lingo->switchStateFromWindow();
	}

	return flag;
}

void Movie::dragSprite(Common::Point mouse) {
	Common::Point pos = _draggingSpriteOffset + mouse;
	// The edges follow at the next frame or updateStage
	_currentDraggedChannel->keepLingoBbox();
	_currentDraggedChannel->setPosition(pos.x, pos.y, true);
	_currentDraggedChannel->setDirty();
}

void Movie::applyPendingDrag() {
	if (_hasPendingDrag && _currentDraggedChannel && _currentDraggedChannel->_sprite->_moveable)
		dragSprite(_pendingDragMouse);
	_hasPendingDrag = false;
}

// Up to D5, the highlight of a pressed sprite isn't part of the picture of
// the stage. Pressing the sprite inverts its area on the screen, and so do
// moving off it, moving back and releasing the button. Anything that redraws
// the area in between, like a transition or a change to the sprite, draws it
// without the highlight, and the next inversion then leaves the sprite
// inverted until it is redrawn again. Measured in Win D4 (T_HILT02) and
// Win D5 (T_HILT03). D6 and later aren't checked.
static bool hiliteInvertsScreen() {
	return g_director->getVersion() < 600;
}

void Movie::setHiliteChannel(uint16 channelId) {
	if (channelId == _currentHiliteChannelId)
		return;

	const uint16 changed[] = { _currentHiliteChannelId, channelId };
	for (uint16 id : changed) {
		if (!id || id >= _score->_channels.size())
			continue;
		if (hiliteInvertsScreen()) {
			_window->invertHilite(_score->_channels[id]);
		} else {
			_window->setDirty(true);
			_score->_channels[id]->setDirty();
		}
	}
	_currentHiliteChannelId = channelId;
}

// Bitmaps and shapes are highlighted here, other cast members by their widget
void Movie::trackHilite(const Common::Point &pos, uint16 spriteId) {
	uint16 channelId = _currentHiliteChannelId;

	// If we are moving out of bounds, then we don't hilite it anymore
	if (channelId && (channelId >= _score->_channels.size() || _score->_channels[channelId]->isMouseIn(pos) != kCollisionYes))
		channelId = 0;

	// For the list style button, we still have a chance to trigger events through the button.
	const Graphics::MacWindowManager *wm = g_director->_wm;
	if (!(wm->_mode & Graphics::kWMModeButtonDialogStyle) && wm->_mouseDown && wm->_hilitingWidget) {
		if (spriteId > 0 && _score->_channels[spriteId]->_sprite->shouldHilite())
			channelId = spriteId;
	}

	setHiliteChannel(channelId);
}

// A sprite can also move under a mouse that stays where it is
void Movie::trackHiliteAfterDraw() {
	if (!hiliteInvertsScreen() || _isEmbedded || !g_director->_wm->_mouseDown || !g_director->_wm->_hilitingWidget)
		return;

	const Common::Point pos = _window->getMousePos();
	trackHilite(pos, g_director->getVersion() < 400 ? _score->getActiveSpriteIDFromPos(pos) : _score->getMouseSpriteIDFromPos(pos));
}

bool Movie::processSysEvent(Common::Event &event) {
	// When in GUI message box is being shown, movie may record clicking on the message box as a movie event
	// Make sure that these events (mouseUp, mouseDown) are not recorded in the movie
	if (_inGuiMessageBox) {
		return false;
	}

	if (!_isEmbedded && _window->getVideoControllers()->processEvent(event))
		return true;

	Score *sc = getScore();
	if (sc->getCurrentFrameNum() > sc->getFramesNum()) {
		warning("Movie::processSysEvent: request to access frame %d of %d", sc->getCurrentFrameNum(), sc->getFramesNum());
		return false;
	}
	uint16 spriteId = 0;
	bool result = true;

	if (event.mouse != Common::Point(-1, -1)) {
		if (g_director->getVersion() < 400)
			spriteId = _score->getActiveSpriteIDFromPos(event.mouse);
		else
			spriteId = _score->getMouseSpriteIDFromPos(event.mouse);

		// D7 picks the rollover sprite separately from the click target
		// (Bad Milk: the carousel turns from mouseWithin on a full-stage
		// sprite that takes no clicks)
		if (g_director->getVersion() >= 700)
			_currentHoveredSpriteId = _score->getRolloverSpriteIDFromPos(event.mouse);
		else
			_currentHoveredSpriteId = spriteId;
		_lastMousePos = event.mouse;
	}

	Common::Point pos;

#ifdef USE_RUFFLE
	Flash::processMouseEvent(sc, event);
	Flash::processKeyEvent(sc, event);
#endif

	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		pos = event.mouse;

		_lastEventTime = g_director->getMacTicks();
		_lastRollTime =	 _lastEventTime;

		if (_vm->getCursorWindow() != _window) {
			// Cursor just entered this window. Force a cursor update.
			_vm->setCursorWindow(_window);
			sc->renderCursor(pos, true);
		} else {
			sc->renderCursor(pos);
		}

		trackHilite(pos, spriteId);

		if (_currentDraggedChannel) {
			if (_currentDraggedChannel->_sprite->_moveable) {
				// Director 6 and 7 leave the sprite where it is while a
				// handler runs, so a frame the handler goes to is drawn
				// first (real D6: T_SPRT25, moved during a handler)
				_hasPendingDrag = _vm->getVersion() >= 600 && _lingo->isHandlerRunning();
				_pendingDragMouse = event.mouse;
				if (!_hasPendingDrag)
					dragSprite(event.mouse);
			} else {
				_currentDraggedChannel = nullptr;
			}
		}

		// TODO: In the original, these events are generated only
		// along with the kEventIdle event which depends on the idleHandlerPeriod property
		if (g_director->getVersion() >= 500) {

			// In D5, these events are only generated if a mouse button is pressed
			if (g_director->getVersion() < 600)
				if (g_system->getEventManager()->getButtonState() == 0)
					return true;

			uint16 enteredId = g_director->getVersion() >= 700 ? _currentHoveredSpriteId : spriteId;
			if (enteredId > 0) {
				if (enteredId != _lastEnteredChannelId) {
					if (_lastEnteredChannelId) {
						processEvent(kEventMouseLeave, _lastEnteredChannelId);
					}

					_lastEnteredChannelId = enteredId;
					processEvent(kEventMouseEnter, enteredId);
				}
			} else {
				if (_lastEnteredChannelId) {
					processEvent(kEventMouseLeave, _lastEnteredChannelId);
					_lastEnteredChannelId = 0;
				}
			}
		}
		return result;

	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_RBUTTONDOWN:
		pos = event.mouse;
		if (sc->_waitForClick) {
			// The click ends a wait for a click. D4 for Mac takes it out
			// of the event queue; the D5, D6 and D7 event dispatchers end
			// the wait and then handle the mouseDown as usual.
			sc->_waitForClick = false;
			sc->renderCursor(pos, true);
			if (g_director->getVersion() < 500)
				return result;
		}

		{
			if (g_director->getVersion() >= 600) {
				if (_lastClickedSpriteId && _lastClickedSpriteId != spriteId) {
					processInputEvent(kEventMouseUpOutSide, _lastClickedSpriteId, pos);
				}
			}

			// FIXME: Check if these are tracked with the right mouse button
			_lastEventTime = g_director->getMacTicks();
			_lastClickTime2 = _lastClickTime;
			_lastClickTime = _lastEventTime;
			_lastClickPos = pos;
			if (_timeOutMouse)
				_lastTimeOut = _lastEventTime;

			_mouseDownInField = _vm->isTrackingFieldClick();
			_holdOldSelection = false;
			if (g_director->getVersion() >= 700) {
				Graphics::MacWidget *widget = _vm->_wm->getActiveWidget();
				_clickedField = widget && widget->isEditable() && widget->isTrackingClick();
			}

			LEvent ev = kEventMouseDown;
			// In D5 and up, right mouse clicks don't trigger the mouseDown handler.
			// They are caught by the rightMouseDown handler only.
			if ((g_director->getVersion() >= 500) && event.type == Common::EVENT_RBUTTONDOWN)
				ev = kEventRightMouseDown;

			if (g_director->getVersion() >= 500 && event.type == Common::EVENT_LBUTTONDOWN && _vm->_emulateMultiButtonMouse) {
				if (g_director->getPlatform() == Common::kPlatformMacintosh) {
					// On Mac, when the mouse button and Control key are pressed
					// at the same time, this simulates right button click
					if (_vm->_keyFlags & Common::KBD_CTRL) {
						ev = kEventRightMouseDown;
					}
				}
			}

			debugC(3, kDebugEvents, "Movie::processSysEvent(): Button Down @(%d, %d), movie '%s'", pos.x, pos.y, _macName.c_str());
			result = processInputEvent(ev, 0, pos);

			// D5 has special behavior here
			if (g_director->getVersion() >= 500 && g_director->getVersion() < 600) {
				if (_lastClickedSpriteId)
					processInputEvent(kEventMouseEnter, _lastClickedSpriteId, pos);
			}
		}

		return result;

	case Common::EVENT_LBUTTONUP:
	case Common::EVENT_RBUTTONUP:
		{
			pos = event.mouse;

			debugC(3, kDebugEvents, "Movie::processSysEvent(): Button Up @(%d, %d), movie '%s'", pos.x, pos.y, _macName.c_str());

			LEvent ev = kEventMouseUp;
			// In D5 and up, right mouse clicks don't trigger the mouseUp handler.
			// They are caught by the rightMouseUp handler only.
			if ((g_director->getVersion() >= 500) && event.type == Common::EVENT_RBUTTONUP)
				ev = kEventRightMouseUp;

			if (g_director->getVersion() >= 500 && event.type == Common::EVENT_LBUTTONUP && _vm->_emulateMultiButtonMouse) {
				if (g_director->getPlatform() == Common::kPlatformMacintosh) {
					// On Mac, when the mouse button and Control key are pressed
					// at the same time, this simulates right button click
					if (_vm->_keyFlags & Common::KBD_CTRL) {
						ev = kEventRightMouseUp;
					}
				}
			}

			// D7 sends hyperlinkClicked to the behaviours of a text sprite
			// when the click lands on a link
			if (g_director->getVersion() >= 700 && ev == kEventMouseUp && _currentHoveredSpriteId) {
				Channel *channel = sc->getChannelById(_currentHoveredSpriteId);
				Common::String link = (channel && channel->_sprite && channel->_sprite->_cast) ?
					channel->_sprite->_cast->getHyperlinkAt(channel, pos) : Common::String();
				if (!link.empty()) {
					Common::Array<Datum> args;
					args.push_back(Datum(link));
					debugC(1, kDebugEvents, "Movie::processSysEvent(): hyperlinkClicked \"%s\" to sprite %d", link.c_str(), _currentHoveredSpriteId);
					LB::sendSpriteMessage(_currentHoveredSpriteId, "hyperlinkClicked", args);
				}
			}

			// In D7, Lingo sees the old selection until the mouseUp handlers
			// are done (T_SEL01 in D7-unit)
			_holdOldSelection = _clickedField;
			_clickedField = false;

			result = processInputEvent(ev, 0, pos);
			if (_inputEventQueue.empty())
				_holdOldSelection = false;

			// The drag ends once the dragged sprite got its mouseUp
			applyPendingDrag();
			_currentDraggedChannel = nullptr;

			// D5 has special behavior here
			if (g_director->getVersion() >= 500 && g_director->getVersion() < 600) {
				if (spriteId)
					processInputEvent(kEventMouseLeave, spriteId, pos);
			}

			sc->renderCursor(pos);
		}
		return result;

	case Common::EVENT_KEYDOWN:
		if (event.kbd.keycode == Common::KEYCODE_LSHIFT || event.kbd.keycode == Common::KEYCODE_RSHIFT ||
			event.kbd.keycode == Common::KEYCODE_LCTRL || event.kbd.keycode == Common::KEYCODE_RCTRL ||
			event.kbd.keycode == Common::KEYCODE_LALT || event.kbd.keycode == Common::KEYCODE_RALT ||
			event.kbd.keycode == Common::KEYCODE_LSUPER || event.kbd.keycode == Common::KEYCODE_RSUPER) {
			// modifier keys don't trigger a KEYDOWN event, and leave
			// "the key" and "the keyCode" alone
			_vm->_keyFlags = event.kbd.flags;
			return true;
		}

		if (KeyBuffXtra::handleKeyDown(event.kbd))
			return true;

		_vm->_keyCode = _vm->_KeyCodes.contains(event.kbd.keycode) ? _vm->_KeyCodes[event.kbd.keycode] : 0;
		_vm->_key = event.kbd.ascii;
		// While most non-letter keys don't affect "the keyPress", there
		// are some that do and (sadly) we have to account for that.
		switch (event.kbd.keycode) {
		case Common::KEYCODE_LEFT:
			_vm->_key = 28;
			break;
		case Common::KEYCODE_RIGHT:
			_vm->_key = 29;
			break;
		case Common::KEYCODE_UP:
			_vm->_key = 30;
			break;
		case Common::KEYCODE_DOWN:
			_vm->_key = 31;
			break;
		default:
			break;
		}
		_vm->_keyFlags = event.kbd.flags;

		debugC(1, kDebugEvents, "Movie::processEvent(): movie '%s', keycode: %d", _macName.c_str(), _vm->_keyCode);

		// D4+ end a wait for a click on a key too. D4 for Mac takes the
		// key out of the event queue; D5 and later still send it to Lingo
		// (T_KEYW01).
		if (sc->_waitForClick && sc->keyEndsClickWait()) {
			sc->_waitForClick = false;
			sc->renderCursor(_window->getMousePos(), true);
			if (g_director->getVersion() < 500)
				return true;
		}

		_lastEventTime = g_director->getMacTicks();
		_lastKeyTime = _lastEventTime;
		if (_timeOutKeyDown)
			_lastTimeOut = _lastEventTime;

		if (_lingo->isHandlerRunning() || _lingo->_currentInputEvent.type != VOIDSYM)
			_vm->_keyHeldByLingo = true;

		{
			uint16 widgetSpriteId = sc->getSpriteIDOfActiveWidget();
			result = processInputEvent(kEventKeyDown, widgetSpriteId);

			// The key goes on to the field only if the keyDown scripts
			// passed it. A full "limit to field size" field drops it.
			if (result && g_director->getVersion() >= 700 && event.kbd.keycode == Common::KEYCODE_TAB) {
				sc->focusNextField();
				result = false;
			} else if (result && widgetSpriteId) {
				Channel *channel = sc->getChannelById(widgetSpriteId);
				if (channel && channel->dropsTypedKey(event.kbd))
					result = false;
			}
		}
		g_director->loadSlowdownCooloff();
		return result;

	case Common::EVENT_KEYUP:
		result = processInputEvent(kEventKeyUp, sc->getSpriteIDOfActiveWidget());
		_vm->_keyFlags = event.kbd.flags;
		return result;

	default:
		break;
	}

	return false;
}

bool Window::processWMEvent(Graphics::WindowClick click, Common::Event &event) {
	bool flag = false;
	switch (click) {
	case Graphics::kBorderCloseButton:
		if (_currentMovie && event.type == Common::EVENT_LBUTTONUP) {
			// From D5 on, hiding the window sends closeWindow
			if (_vm->getVersion() < 500)
				sendEventNow(kEventCloseWindow, !g_lingo->isHandlerRunning());
			setVisible(false);

			flag = true;
		}
		break;

	case Graphics::kBorderActivate:
		sendWindowEvent(kEventActivateWindow);
		flag = true;
		break;

	case Graphics::kBorderDeactivate:
		// Also sent to a window that was just closed
		sendWindowEvent(kEventDeactivateWindow, true);
		flag = true;
		break;

	case Graphics::kBorderDragged:
		// The release itself arrives as a separate event
		sendWindowEvent(kEventMoveWindow);
		return true;

	case Graphics::kBorderResized:
		// D4 has no resizeWindow
		sendWindowEvent(_vm->getVersion() >= 500 ? kEventResizeWindow : kEventMoveWindow);
		return true;

	case Graphics::kBorderResizeButton:
		// Resizing throws away the window's picture
		if (event.type == Common::EVENT_MOUSEMOVE)
			_resetScreen = true;
		break;

	case Graphics::kBorderMaximizeButton:
		if (event.type == Common::EVENT_LBUTTONUP) {
			zoom();
			return true;
		}
		break;
	default:
		break;
	}

	// Mouse positions come relative to the outer window rect, but the stage
	// of a window with a border starts inside it
	if (Common::isMouseEvent(event)) {
		const Common::Rect &outer = _window->getDimensions();
		const Common::Rect &inner = _window->getInnerDimensions();
		event.mouse.x += outer.left - inner.left;
		event.mouse.y += outer.top - inner.top;
	}

	flag |= processSysEvent(event);
	return flag;
}

void Window::sendWindowEvent(LEvent event, bool evenIfHidden) {
	// Built-in window events introduced in D4.
	// Could fire if lower-version has a similarly named event.
	if (_vm->getVersion() < 400)
		return;

	if (_muteWindowEvents)
		return;

	// D7 tells a window at once that it's active, inactive or moved, also in
	// the middle of the handler that caused it (T_WEVT01 to T_WEVT03 in the
	// D7 projector). A movie that hasn't started hears nothing.
	if (_vm->getVersion() >= 700 && !_isStage &&
			(event == kEventActivateWindow || event == kEventDeactivateWindow || event == kEventMoveWindow)) {
		if (_currentMovie && (_window->isVisible() || evenIfHidden) &&
				_currentMovie->getScore()->_playState == kPlayStarted)
			sendEventNow(event, !g_lingo->isHandlerRunning());
		return;
	}

	if (_currentMovie && (_window->isVisible() || evenIfHidden) && !_isStage) {
		// We cannot call processEvent here directly because it might
		// be called from within another event processing (like 'on startMovie'	)
		// which would mess up the Lingo state.
		_vm->queueWindowEvent(this, event);
	}
}

// Runs Lingo of this window in the middle of a handler of another window.
// The Lingo gets a state of its own: a "tell" or a call back into the window
// of the handler that opened or closed this one would freeze that handler if
// its state stayed in the window (T_WEVT03).
class OwnLingoState {
public:
	OwnLingoState(Window *window, bool isInputEvent) : _window(window) {
		_prevWindow = g_director->getCurrentWindow();
		_prevWindow->incRefCount();
		_window->incRefCount();

		_prevState = _prevWindow->_lingoState;
		_prevPassEvent = g_lingo->_passEvent;
		_prevGoDoesntFreeze = g_lingo->_goDoesntFreeze;
		_prevWindow->_lingoState = new LingoState;
		// A "go" in an event sent by Lingo waits for the handler to end
		g_lingo->_goDoesntFreeze = !isInputEvent;

		g_director->setCurrentWindow(_window);
		g_lingo->switchStateFromWindow();
	}

	~OwnLingoState() {
		delete _prevWindow->_lingoState;
		_prevWindow->_lingoState = _prevState;
		g_lingo->_passEvent = _prevPassEvent;
		g_lingo->_goDoesntFreeze = _prevGoDoesntFreeze;
		g_director->setCurrentWindow(_prevWindow);
		g_lingo->switchStateFromWindow();

		_prevWindow->decRefCount();
		_window->decRefCount();
	}

private:
	Window *_window;
	Window *_prevWindow;
	LingoState *_prevState;
	bool _prevPassEvent;
	bool _prevGoDoesntFreeze;
};

// Run the window's handler for an event before returning, also in the middle
// of a handler of another window
void Window::sendEventNow(LEvent event, bool isInputEvent) {
	if (!_currentMovie)
		return;

	Common::Queue<LingoEvent> queue;
	_currentMovie->queueEvent(queue, event);

	OwnLingoState state(this, isInputEvent);
	g_lingo->processEvents(queue, isInputEvent);
}

// Start a loaded movie before returning: D7 runs the startMovie handler of a
// window's movie when the window opens, before the window hears that it's
// active and open (T_WEVT02, T_WEVT03)
void Window::startMovieNow() {
	if (!_currentMovie || _currentMovie->getScore()->_playState != kPlayLoaded)
		return;
	if (debugChannelSet(-1, kDebugCompileOnly))
		return;

	OwnLingoState state(this, false);
	// A pause told to the window before its movie started stays (T_MIAW04
	// in real D7)
	_currentMovie->getScore()->_disableGoPlayUpdateStage = true;
	_currentMovie->processEvent(kEventPrepareMovie);
	_currentMovie->getScore()->_disableGoPlayUpdateStage = false;
	_currentMovie->getScore()->startPlay();
	if (_startFrame != -1) {
		_currentMovie->getScore()->setCurrentFrame(_startFrame);
		_startFrame = -1;
	}
}

// Stop the movie before returning: D7 runs the stopMovie handler of a
// window's movie when the window is forgotten (T_WEVT02)
void Window::stopMovieNow() {
	if (!_currentMovie || _currentMovie->getScore()->_playState != kPlayStarted)
		return;

	OwnLingoState state(this, false);
	_currentMovie->getScore()->stopPlay();
}


} // End of namespace Director
