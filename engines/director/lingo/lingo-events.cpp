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
#include "director/debugger.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-object.h"
#include "director/cast.h"
#include "director/castmember/castmember.h"
#include "director/channel.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/castmember/movie.h"
#include "director/types.h"
#include "director/window.h"

namespace Director {

struct EventHandlerType {
	LEvent handler;
	const char *name;
} static const eventHandlerDescs[] = {
	{ kEventPrepareMovie,		"prepareMovie" },		//					D6
	{ kEventStartMovie,			"startMovie" },			//		D3
	{ kEventStepMovie,			"stepMovie" },			//		D3
	{ kEventStopMovie,			"stopMovie" },			//		D3

	{ kEventBeginSprite,		"beginSprite" },		//					D6
	{ kEventEndSprite,			"endSprite" },			//					D6

	{ kEventEnterFrame,			"enterFrame" },			//			D4
	{ kEventPrepareFrame,		"prepareFrame" },		//					D6
	{ kEventIdle,				"idle" },				//		D3
	{ kEventStepFrame,			"stepFrame"},			//				D5
	{ kEventExitFrame,			"exitFrame" },			//			D4

	{ kEventActivateWindow,		"activateWindow" },		//			D4
	{ kEventDeactivateWindow,	"deactivateWindow" },	//			D4
	{ kEventMoveWindow,			"moveWindow" },			//			D4
	{ kEventResizeWindow,		"resizeWindow" },		//				D5
	{ kEventOpenWindow,			"openWindow" },			//			D4, never sent before D5
	{ kEventCloseWindow,		"closeWindow" },		//			D4
	{ kEventZoomWindow,			"zoomWindow" },			//				D5
	{ kEventZoomInWindow,		"zoomInWindow" },		//			D4 only
	{ kEventZoomOutWindow,		"zoomOutWindow" },		//			D4 only

	{ kEventKeyUp,				"keyUp" },				//			D4
	{ kEventKeyDown,			"keyDown" },			// D2 w		D4 (as when from D2)
	{ kEventMouseUp,			"mouseUp" },			// D2 w	D3
	{ kEventMouseDown,			"mouseDown" },			// D2 w	D3
	{ kEventRightMouseDown,		"rightMouseDown" },		//				D5
	{ kEventRightMouseUp,		"rightMouseUp" },		//				D5
	{ kEventMouseEnter,			"mouseEnter" },			//					D6, present in D5
	{ kEventMouseLeave,			"mouseLeave" },			//					D6, present in D5
	{ kEventMouseUpOutSide,		"mouseUpOutSide" },		// 					D6
	{ kEventMouseWithin,		"mouseWithin" },		//					D6, present in D5

	{ kEventTimeout,			"timeout" },			// D2 as when
	{ kEventCuePassed,			"cuePassed" },			//					D6

	{ kEventStartUp,			"startUp" },

	{ kEventGetBehaviorDescription,	"getBehaviorDescription" }, //			D6
	{ kEventGetPropertyDescriptionList,	"getPropertyDescriptionList" }, //	D6
	{ kEventRunPropertyDialog,	"runPropertyDialog" },	 //					D6

	{ kEventGeneric,			"scummvm_generic" },

	{ kEventNone, nullptr }
};

void Lingo::initEventHandlerTypes() {
	for (const EventHandlerType *t = &eventHandlerDescs[0]; t->handler != kEventNone; ++t) {
		_eventHandlerTypeIds[t->name] = t->handler;
		_eventHandlerTypes[t->handler] = t->name;
	}
	_eventHandlerTypes[kEventNone] = 0;
}

ScriptType Lingo::event2script(LEvent ev) {
	if (_vm->getVersion() < 400) {
		switch (ev) {
		//case kEventStartMovie: // We are precompiling it now
		//	return kMovieScript;
		case kEventExitFrame:
			return kScoreScript;
		default:
			return kNoneScript;
		}
	}

	return kNoneScript;
}

void Movie::setPrimaryEventHandler(LEvent event, const Common::String &code) {
	debugC(3, kDebugLingoExec, "setting primary event handler (%s)", _lingo->_eventHandlerTypes[event]);
	LingoArchive *mainArchive = getMainLingoArch();
	mainArchive->primaryEventHandlers[event] = code;
	mainArchive->replaceCode(code, kEventScript, event);
}

void Movie::resolveScriptEvent(LingoEvent &event) {
	// Resolve the script details of an event.
	// This must be done at execution time, as it relies on
	// e.g. the current frame, the current arrangement of sprites...
	uint16 spriteId = 0;
	if (event.mousePos != Common::Point(-1, -1)) {
		// Fetch the sprite underneath the mouse cursor.

		// D3 doesn't have both mouse up and down.
		// But we still want to know if the mouse is down for press effects.
		// Since we don't have mouse up and down before D3, then we use ActiveSprite
		if (g_director->getVersion() < 400)
			spriteId = _score->getActiveSpriteIDFromPos(event.mousePos);
		else
			spriteId = _score->getMouseSpriteIDFromPos(event.mousePos);

		debugC(3, kDebugEvents, "Movie::resolveScriptEvent(%s): id: %d sourceType: %s, handlerType: %s, pos: [%d, %d], spriteId: %d",
			leventType2str(event.event), event.eventId, scriptType2str(event.scriptType),
			eventHandlerSourceType2str(event.eventHandlerSourceType), event.mousePos.x, event.mousePos.y, spriteId);

		if (_vm->getVersion() >= 700 && event.eventHandlerSourceType != kPrimaryHandler) {
			// Director 7 sets the clickOn once per click, whatever the
			// handlers do to the sprites
		} else if (_vm->getVersion() < 400 && event.event == kEventMouseDown && event.eventHandlerSourceType != kPrimaryHandler) {
			// Before D4 the press sets the clickOn once as well (D3 for Mac,
			// 0x1a8e6; VideoWorks II Touring Engine 3.8, 0x132f8), so a jump
			// in the sprite script does not change it
		} else if (event.event == kEventMouseDown || event.event == kEventRightMouseDown) {
			_lastClickedSpriteId = spriteId; // the clickOn
		} else 	if (event.event == kEventMouseUp || event.event == kEventRightMouseUp) {
			// Do not override when clicked on Score, or when the mouseUp
			// goes to the pressed sprite (T_MUPT04). Before D4, an immediate
			// sprite ends the click at the press (D3 for Mac, 0x1a8e6).
			if (spriteId && !(_mouseUpDuringDown && !_mouseDownWent) &&
					!(g_director->getVersion() < 400 && _currentMouseDownSpriteImmediate))
				_lastClickedSpriteId = spriteId;
		}

	}
	// Very occasionally, we want to specify an event with a channel ID
	// rather than infer it from the position. Allow it to override.
	if (event.channelId == 0) {
		event.channelId = spriteId;
	}
	bool pressedMember = false;
	// Real D6 and D7 handle clicks as D4 and D5 do (T_MUPT01-04 in D6-unit and
	// D7-unit)
	const bool isD4orLater = _vm->getVersion() >= 400;
	if (isD4orLater &&
			(event.eventHandlerSourceType == kSpriteHandler || event.eventHandlerSourceType == kCastHandler)) {
		// A mouseDown that the mouseDownScript keeps with dontPassEvent leaves
		// the mouseUp to the frame and movie scripts in D4 and D5 (T_MUPT03). The text
		// box in Gus' Sing, Play & Paint is closed that way, and a cast script
		// must not see the release.
		if (event.event == kEventMouseUp && _mouseDownKept)
			return;
		// The sprite and the member of a mouseDown are those at the press in
		// D4 and D5, whatever the mouseDownScript and the sprite script do to them
		// (T_MUPT03). In D4 and D5 they also get the mouseUp, wherever the
		// mouse is, if the button is released while the mouseDown handler
		// still runs, such as in a "repeat while the stillDown" loop
		// (T_MUPT04). The "grab" button of the crane in Gus Goes to
		// Cyberopolis changes its own member to one without a script that way.
		if ((event.event == kEventMouseDown || (event.event == kEventMouseUp && _mouseUpDuringDown && !_mouseDownWent)) &&
				_mouseDownFrame == _score->getCurrentFrameNum()) {
			event.channelId = _currentMouseDownChannelId;
			// In D7 the sprite's member of the moment gets both (T_MUPT03,
			// T_MUPT04 in D7-unit)
			pressedMember = _vm->getVersion() < 700;
		}
	}

	// mouseDown/mouseUp events will have one of each of the source types queued.
	// run these steps at the very beginning (i.e. before the first source type).
	if (event.eventHandlerSourceType == kPrimaryHandler) {
		if ((event.event == kEventMouseDown) || (event.event == kEventRightMouseDown)) {
			_mouseDownKept = false;
			_mouseDownWent = false;
			_mouseDownFrame = _score->getCurrentFrameNum();
			if (!event.channelId && _isBeepOn) {
				g_lingo->func_beep(1);
			}

			if (event.channelId > 0) {
				if (_score->_channels[event.channelId]->_sprite->shouldHilite()) {
					setHiliteChannel(event.channelId);
					g_director->_wm->_hilitingWidget = true;
				}

				CastMember *cast = getCastMember(_score->_channels[event.channelId]->_sprite->_castId);
				if (cast && cast->_type == kCastButton)
					_mouseDownWasInButton = true;

				if (_score->_channels[event.channelId]->_sprite->_moveable) {
					_draggingSpriteOffset = _score->_channels[event.channelId]->getPosition() - event.mousePos;
					_currentDraggedChannel = _score->_channels[event.channelId];
				}

				// In the case of clicking the mouse, it is possible for a mouseDown action to
				// change the cast member underneath. on mouseUp should always load the cast
				// script for the original cast member, not the new one.
				_currentMouseDownCastID = _score->_channels[event.channelId]->_sprite->_castId;
				_currentMouseDownChannelId = event.channelId;
				_currentMouseDownSpriteScriptID = _score->_channels[event.channelId]->_sprite->_scriptId;
				_currentMouseDownSpriteImmediate = _score->_channels[event.channelId]->_sprite->_immediate;
			} else {
				_currentHiliteChannelId = 0;
				_mouseDownWasInButton = false;
				_draggingSpriteOffset = Common::Point(0, 0);
				_currentDraggedChannel = nullptr;
				_currentMouseDownCastID = CastMemberID();
				_currentMouseDownChannelId = 0;
				_currentMouseDownSpriteScriptID = CastMemberID();
				_currentMouseDownSpriteImmediate = false;
			}

		} else if ((event.event == kEventMouseUp) || (event.event == kEventRightMouseUp)) {
			setHiliteChannel(0);
			g_director->_wm->_hilitingWidget = false;

			// If this is a button cast member, and the last mouse down event was in a button
			// (any button), flip this button's hilite flag.
			// Now you might think, "Wait, we don't flip this flag in the mouseDown event.
			// And why any button??? This doesn't make any sense."
			// No, it doesn't make sense, but it's what Director does.
			if (_mouseDownWasInButton && event.channelId) {
				CastMember *cast = getCastMember(_score->_channels[event.channelId]->_sprite->_castId);
				if (cast && cast->_type == kCastButton)
					cast->_hilite = !cast->_hilite;
			}
			_mouseDownWasInButton = false;
			g_director->loadSlowdownCooloff();
		}
	}

	switch (event.eventHandlerSourceType) {
	case kPrimaryHandler:
		// Run the primary event handler.
		// Note that this isn't a "real" cast member ID, it's just the enum
		// of the type of event, so it can be crammed into the script context
		// index. kEventScript is a script type reserved for the primary event
		// handlers (e.g. the mouseDownScript, the mouseUpScript), so there will
		// be no collision with script cast members like ScoreScripts.
		{
			CastMemberID scriptId(event.event, DEFAULT_CAST_LIB);
			if (getScriptContext(kEventScript, scriptId)) {
				event.event = kEventGeneric;
				event.scriptType = kEventScript;
				event.scriptId = scriptId;
			}
		}
		break;
	/* When the mouseDown or mouseUp occurs over a sprite, the message
	 * goes first to the sprite script, then to the script of the cast
	 * member, to the frame script and finally to the movie scripts.
	 *
	 * When the mouseDown or mouseUp doesn't occur over a sprite, the
	 * message goes to the frame script and then to the movie script.
	 *
	 * When more than one movie script [...]
	 * [D4 docs] */
	case kSpriteHandler:
		{
			if (!event.channelId)
				return;

			CastMemberID scriptId;
			bool immediate = false;
			Common::String initializerParams;
			// Before D4, mouseUp goes to the mouseDown sprite; from D4 on it goes
			// to the sprite under the mouse at release, unless the button is released
			// while the mouseDown handler still runs (see T_MUPT04 in D4-unit).
			if (((event.event == kEventMouseUp) || (event.event == kEventRightMouseUp)) && _vm->getVersion() < 400) {
				scriptId = _currentMouseDownSpriteScriptID;
				immediate = _currentMouseDownSpriteImmediate;
			} else if (((event.event == kEventKeyDown) || (event.event == kEventKeyUp)) && _vm->getVersion() < 400) {
				scriptId = _currentKeyDownSpriteScriptID;
				immediate = _currentKeyDownSpriteImmediate;
			} else {
				// clickOn must reflect the release sprite so drop-target scripts
				// can identify the channel
				if ((event.event == kEventMouseUp || event.event == kEventRightMouseUp) && event.channelId)
					_lastClickedSpriteId = event.channelId;

				Frame *currentFrame = _score->_currentFrame;
				assert(currentFrame != nullptr);
				Sprite *sprite = _score->getSpriteById(event.channelId);
				if (!sprite)
					return;

				if (_vm->getVersion() >= 600) {
					if (event.behaviorIndex >= 0) {
						if (event.behaviorIndex >= (int)sprite->_behaviors.size()) {
							// An instance Lingo added to the scriptInstanceList
							// has no score behavior entry. It may have been
							// removed since the event was queued.
							if (event.behaviorIndex >= (int)_score->_channels[event.channelId]->scriptInstances().size()) {
								debugC(3, kDebugEvents, "Movie::resolveScriptEvent: script instance %d of channel %d is gone", event.behaviorIndex, event.channelId);
								return;
							}
						} else {
							scriptId = sprite->_behaviors[event.behaviorIndex].memberID;
							initializerParams = sprite->_behaviors[event.behaviorIndex].initializerParams;
						}
					} else {
						return;
					}
				} else {
					if (!sprite->_scriptId.member) {
						return;
					}

					scriptId = sprite->_scriptId;
				}

				immediate = sprite->_immediate;
			}

			if (_vm->getVersion() >= 600) {
				event.scriptType = kScoreScript;
				event.scriptId = scriptId;
				if (event.behaviorIndex >= 0 && event.behaviorIndex < (int)_score->_channels[event.channelId]->scriptInstances().size())
					event.scriptInstance = _score->_channels[event.channelId]->scriptInstances()[event.behaviorIndex].u.obj;
				else
					warning("resolveScriptEvent: behaviorIndex %d out of range", event.behaviorIndex);
				return;
			}

			// Sprite (score) script
			ScriptContext *script = getScriptContext(kScoreScript, scriptId);
			if (script) {
				if (script->_eventHandlers.contains(event.event)) {
					// D4-style event handler
					event.scriptType = kScoreScript;
					event.scriptId = scriptId;
				} else if (script->_eventHandlers.contains(kEventGeneric)) {
					// D3-style sprite script, not contained in a handler
					// If sprite is immediate, its script is run on mouseDown, otherwise on mouseUp
					if ((event.event == kEventMouseDown && immediate) || (event.event == kEventMouseUp && !immediate)) {
						event.event = kEventGeneric;
						event.scriptType = kScoreScript;
						event.scriptId = scriptId;
					}
					return;
				}
			}
		}
		break;
	case kCastHandler:
		{
			// Cast script
			// A strange quirk; if we're in a mouseDown event, Director 5 and 6 test
			// at runtime to find out whatever is under the mouse and use that.
			// If we're in a mouseUp event, Director will use whatever was
			// discovered -at the very beginning- of the mouseDown event chain.
			// (D5 does that only if the button is released while the mouseDown
			// handler still runs, see above.)
			// This means e.g. the cast member can be swapped out from underneath in
			// the mouseDown sprite script and the event passed down, which
			// will mean the old cast member cast script does not get a mouseDown
			// call, but it -does- get a mouseUp call.
			// A bit unhinged, but we have a test that proves Director does this,
			// so we have to do it too.
			//
			// mouseEnter and mouseLeave events should also defer to the value of channelId.
			CastMemberID targetCast = _currentMouseDownCastID;
			// D2-3 handle an immediate click at mouseDown with either the
			// sprite script or the cast member's mouseUp handler, never both
			// (L-Zone Sprite_trackMouseUp 0x1abe4). The sprite script has
			// already run at mouseDown, so the mouseUp ends here. In The
			// Apartment's Pattern Viewer, the arrow's cast script went to
			// the next marker after each step.
			if (event.event == kEventMouseUp && _vm->getVersion() < 400 &&
					_currentMouseDownSpriteImmediate && _currentMouseDownSpriteScriptID.member) {
				ScriptContext *spriteScript = getScriptContext(kScoreScript, _currentMouseDownSpriteScriptID);
				if (spriteScript && spriteScript->_eventHandlers.contains(kEventGeneric))
					return;
			}
			if ((event.event == kEventKeyUp) || (event.event == kEventKeyDown))
				targetCast = _currentKeyDownCastID;
			// D4 to D7 take the member under the mouse at mouseUp as well
			// (T_MUPT03, T_MUPT04). When a mouseDown handler went to another frame, D4
			// keeps the one that was pressed (T_EVNT06, T_EVNT08).
			bool currentMember = (_vm->getVersion() >= 700 ||
					(_vm->getVersion() >= 400 && !_mouseDownWent)) &&
				(event.event == kEventMouseUp || event.event == kEventRightMouseUp);
			if ((event.event == kEventMouseDown) || (event.event == kEventRightMouseDown) ||
				(event.event == kEventMouseEnter) || (event.event == kEventMouseLeave) || currentMember) {
				if (!event.channelId)
					return;
				if (!pressedMember) {
					Sprite *sprite = _score->getSpriteById(event.channelId);
					targetCast = sprite->_castId;
				}
			}

			ScriptContext *script = getScriptContext(kCastScript, targetCast);
			if (script && script->_eventHandlers.contains(event.event)) {
				event.scriptType = kCastScript;
				event.scriptId = targetCast;
			}
		}
		break;
	case kFrameHandler:
		{
			/* [in D4] the enterFrame, exitFrame, idle and timeout messages
			 * are sent to a frame script and then a movie script.	If the
			 * current frame has no frame script when the event occurs, the
			 * message goes to movie scripts.
			 * [p.81 of D4 docs]
			 */

			if (_score->_currentFrame == nullptr)
				return;

			if (_vm->getVersion() >= 600) {
				if (_score->_scriptChannelScriptInstance.type == OBJECT &&
						_score->_scriptChannelScriptInstance.u.obj->getMethod(_lingo->_eventHandlerTypes[event.event]).type != VOIDSYM) {
					event.scriptType = kScoreScript;
					event.scriptId = CastMemberID(); // No ID for the script channel script
					event.scriptInstance = _score->_scriptChannelScriptInstance.u.obj;
				} else if (event.event == kEventExitFrame && _score->_scriptChannelScriptInstance.type == OBJECT) {
					// A converted older movie can still have a frame script
					// of statements outside any handler; it runs at exitFrame
					AbstractObject *instance = _score->_scriptChannelScriptInstance.u.obj;
					if (instance->getMethod(_lingo->_eventHandlerTypes[kEventGeneric]).type != VOIDSYM &&
							instance->getMethod(_lingo->_eventHandlerTypes[kEventEnterFrame]).type == VOIDSYM) {
						event.event = kEventGeneric;
						event.scriptType = kScoreScript;
						event.scriptId = CastMemberID();
						event.scriptInstance = instance;
					}
				}
				return;
			}

			// Pre D6
			CastMemberID scriptId = _score->_currentFrame->_mainChannels.actionId;
			if (!scriptId.member)
				return;

			ScriptContext *script = getScriptContext(kScoreScript, scriptId);
			if (!script)
				return;

			if (script->_eventHandlers.contains(event.event)) {
				event.scriptType = kScoreScript;
				event.scriptId = scriptId;
				return;
			}

			// Scopeless statements (ie one lined lingo commands) are executed at exitFrame
			// A score script can have both scopeless and scoped lingo. (eg. porting from D3.1 to D4)
			// In the event of both being specified in the ScoreScript, the scopeless handler is ignored.

			if (event.event == kEventExitFrame && script->_eventHandlers.contains(kEventGeneric) &&
				!(script->_eventHandlers.contains(kEventExitFrame) || script->_eventHandlers.contains(kEventEnterFrame))) {
				event.event = kEventGeneric;
				event.scriptType = kScoreScript;
				event.scriptId = scriptId;
			}
		}
		break;
	case kMovieHandler:
		{
			/* If more than one movie script handles the same message, Lingo
			 * searches the movie scripts according to their order in the cast
			 * window [p.81 of D4 docs]
			 */

			// FIXME: shared cast movie scripts could come before main movie ones
			// Movie scripts are fixed, so it's fine to look them up in advance.
			for (auto &cast : _casts) {
				LingoArchive *archive = cast._value->_lingoArchive;
				for (auto &it : archive->scriptContexts[kMovieScript]) {
					if (it._value->_eventHandlers.contains(event.event)) {
						event.scriptType = kMovieScript;
						event.scriptId = CastMemberID(it._key, cast._key);
						return;
					}
				}
			}
			LingoArchive *sharedArchive = getSharedLingoArch();
			if (sharedArchive) {
				for (auto &it : sharedArchive->scriptContexts[kMovieScript]) {
					if (it._value->_eventHandlers.contains(event.event)) {
						event.scriptType = kMovieScript;
						event.scriptId = CastMemberID(it._key, DEFAULT_CAST_LIB);
						return;
					}
				}
			}
		}
		break;
	default:
		break;
	}
}

void Movie::queueEvent(Common::Queue<LingoEvent> &queue, LEvent event, int targetId, Common::Point pos) {
	if (_vm->_lingoDisabled)
		return;

	if (_nextEventId < 0)
		_nextEventId = 0;
	_nextEventId++;
	int eventId = _nextEventId;

	int oldQueueSize = queue.size();

	uint16 channelId = 0;
	uint16 pointedSpriteId = 0;

	// In D6+ there are multiple behavors per sprite, find the sprite.
	// prepareFrame is broadcast per channel, so for it targetId 0 means
	// "no sprite" rather than "whatever is under the mouse".
	if (g_director->getVersion() >= 600) {
		if (targetId != 0) {
			pointedSpriteId = targetId;
		} else if (event != kEventPrepareFrame && event != kEventEnterFrame && event != kEventExitFrame) {
			pointedSpriteId = _score->getMouseSpriteIDFromPos(pos);
		}
	}

	/* When an event occurs the message [...] is first sent to a
	 * primary event handler: [... if exists it is executed] and the
	 * event is passed on to other objects unless you explicitly stop
	 * the message by including the dontPassEvent command in the script
	 * [D4 docs page 77]
	 */
	/* N.B.: No primary event handlers for events other than
	 * keyup, keydown, mouseup, mousedown, timeout
	 * [see: www.columbia.edu/itc/visualarts/r4110/s2001/handouts
	 * /03_03_Event_Hierarchy.pdf]
	 */
	// From D4 on, the whole click on an immediate sprite is handled at mouseDown, and
	// the release then sends nothing, not even to the mouseUpScript or to
	// the sprite under the mouse (T_MUPT01 in D4-unit to D7-unit). In The Apartment's
	// Gravity Ball, dropping the ball over the Back button went back.
	if (event == kEventMouseUp && _vm->getVersion() >= 400 &&
			_currentMouseDownSpriteImmediate)
		return;

	// VideoWorks II follows a click until the release and does the action of the
	// sprite, and only then gets to "when mouseUp" (Touring Engine 3.8, 0x13586
	// and 0x070b2; version 2.2, 0x038d4 and 0x03894). In the Macintosh Portable
	// tour, the arrows remove that action before they go to another page.
	const bool isVideoWorks = _movieArchive && _movieArchive->isVideoWorks();

	switch (event) {
	case kEventMouseDown:
	case kEventMouseUp:
	case kEventRightMouseDown:
	case kEventRightMouseUp:
	case kEventKeyUp:
	case kEventKeyDown:
	case kEventTimeout:
		{
			if (event == kEventMouseUp && isVideoWorks)
				break;

			// Queue a call to the the primary event handler.
			// As per above, by default this will pass through to any subsequent handlers,
			// unless the script calls "dontPassEvent".
			queue.push(LingoEvent(event, eventId, kPrimaryHandler, true, pos));

			// Key up and key down events can be sent to the channel with an active widget
			if ((event == kEventKeyUp) || (event == kEventKeyDown)) {
				channelId = targetId;
			}
		}
		break;
	case kEventMenuCallback:
		{
			CastMemberID scriptID = CastMemberID(targetId, DEFAULT_CAST_LIB);
			// The items of a VideoWorks II menu do what this movie has for them
			if (targetId > kVideoWorksMenuScript && _movieArchive && _movieArchive->isVideoWorks() && !getScriptContext(kEventScript, scriptID)) {
				const Common::String action = _movieArchive->getVideoWorksMenuAction(targetId - kVideoWorksMenuScript);
				if (!action.empty())
					getMainLingoArch()->replaceCode(action.decode(Common::kMacRoman), kEventScript, targetId);
			}
			if (getScriptContext(kEventScript, scriptID)) {
				queue.push(LingoEvent(kEventGeneric, eventId, kEventScript, true, scriptID, pos));
			}
		}
		break;
	// For mouseEnter/mouseLeave events, we want to specify exactly what sprite channel to resolve to.
	case kEventMouseEnter:
	case kEventMouseLeave:
	case kEventPrepareFrame:
	case kEventBeginSprite:
	case kEventEndSprite:
	case kEventMouseUpOutSide:	// D6+
	case kEventMouseWithin:		// D6+
		if (targetId != 0) {
			channelId = targetId;
		}
		break;
	default:
		break;
	}

	if (_vm->getVersion() < 400) {
		// In D2-3, specific objects handle each event, with no passing
		switch(event) {
		case kEventMouseUp:
			// A press in the active field only selects text (3.8, 0x13264)
			if (isVideoWorks && _mouseDownInField) {
				_mouseDownInField = false;
				queue.push(LingoEvent(event, eventId, kPrimaryHandler, true, pos));
				break;
			}
			if (_vm->getVersion() >= 300) {
				uint16 spriteId = _score->getMouseSpriteIDFromPos(pos);
				Sprite *sprite = _score->getSpriteById(spriteId);
				if (sprite && sprite->_immediate)
					break;
			}
			// fall through
		case kEventMouseDown:
			if (_vm->getVersion() >= 300) {
				uint16 spriteId = _score->getMouseSpriteIDFromPos(pos);
				Sprite *sprite = _score->getSpriteById(spriteId);
				if (sprite && sprite->_immediate) {
					queue.push(LingoEvent(kEventMouseDown, eventId, kSpriteHandler, false, pos));
					queue.push(LingoEvent(kEventMouseDown, eventId, kCastHandler, false, pos));
					_nextEventId++;
					int mouseUpEventId = _nextEventId;
					queue.push(LingoEvent(kEventMouseUp, mouseUpEventId, kSpriteHandler, false, pos));
					queue.push(LingoEvent(kEventMouseUp, mouseUpEventId, kCastHandler, false, pos));
					break;
				}
			}
			queue.push(LingoEvent(event, eventId, kSpriteHandler, false, pos));
			queue.push(LingoEvent(event, eventId, kCastHandler, false, pos));
			// An event of its own, since the sprite does not pass it on
			if (event == kEventMouseUp && isVideoWorks)
				queue.push(LingoEvent(event, ++_nextEventId, kPrimaryHandler, true, pos));
			break;

		case kEventExitFrame:
			queue.push(LingoEvent(event, eventId, kFrameHandler, false, pos));
			break;

		case kEventIdle:
		case kEventStartUp:
		case kEventStartMovie:
		case kEventStepMovie:
		case kEventStopMovie:
			queue.push(LingoEvent(event, eventId, kMovieHandler, false, pos));
			break;

		// no-op; only handled by the primary event handler above
		// empty case avoids them generating logs from the default
		// unhandled event case below.
		case kEventKeyUp:
		case kEventKeyDown:
		case kEventTimeout:
		case kEventMenuCallback:
			break;

		default:
			warning("registerEvent: Unhandled event %s", _lingo->_eventHandlerTypes[event]);
		}
	} else {
		/* In D4+, queue any objects that responds to this event, in order of precedence.
		 *   (Sprite -> Cast Member -> Frame -> Movie)
		 * Once one of these objects handles the event, any event handlers queued
		 * for the same event will be ignored unless the pass command was called.
		 */

		uint16 spriteId = _score->getMouseSpriteIDFromPos(pos);
		Sprite *sprite = _score->getSpriteById(spriteId);

		// D4 and D5 send the release of a press made in another movie (one
		// whose mouseDown went to another movie) only to the frame and
		// movie scripts, never to the sprite under the mouse (T_MUPT02 in
		// D4-unit and D5-unit). In MediaBand, the bus in the playroom starts the
		// Macaroni Man trailer at mouseDown, and the trailer's full-screen
		// sprite skips it on mouseUp.
		if (event == kEventMouseDown) {
			_mouseDownInMovie = true;
			// The release can be queued before this press is handled
			_currentMouseDownSpriteImmediate = sprite && sprite->_immediate;
			_mouseDownPending = _vm->getVersion() >= 400 && !_currentMouseDownSpriteImmediate;
			_mouseUpDuringDown = false;
		} else if (event == kEventMouseUp) {
			_mouseUpDuringDown = _mouseDownPending;
			// D6 and D7 send that release to the behaviors of the pressed
			// sprite too (T_MUPT04 in D6-unit and D7-unit)
			if (_vm->getVersion() >= 600 && targetId == 0 &&
					_mouseUpDuringDown && !_mouseDownWent && _currentMouseDownChannelId &&
					_mouseDownFrame == _score->getCurrentFrameNum())
				pointedSpriteId = _currentMouseDownChannelId;
		}
		//
		// The same goes for the release of a press in an editable field, in D4
		// to D6 (T_SEL01). In D7 the field gets it, so _mouseDownInField is
		// never set there (T_SEL01 in D7-unit).
		if (event == kEventMouseUp &&
				(!_mouseDownInMovie || _mouseDownInField)) {
			_mouseDownInField = false;
			queue.push(LingoEvent(event, eventId, kFrameHandler, false, pos));
			queue.push(LingoEvent(event, eventId, kMovieHandler, false, pos));
			return;
		}

		switch (event) {
		case kEventKeyUp:
		case kEventKeyDown:
		case kEventMouseUp:
			// A release over an immediate sprite goes to it as usual (T_MUPT01)
			if (sprite && sprite->_immediate && event != kEventMouseUp) {
				break;
			}
			// fall through
		case kEventMouseDown:
			if (event == kEventMouseDown && sprite && sprite->_immediate) {
				// D6+ sprites hold behaviors, each one gets the event
				// (T_MUPT01, T_HILT01 in D6-unit)
				auto pushSpriteHandlers = [&](LEvent ev, int id) {
					Channel *channel = _vm->getVersion() >= 600 ? _score->getChannelById(spriteId) : nullptr;
					if (!channel) {
						queue.push(LingoEvent(ev, id, kSpriteHandler, false, pos, spriteId));
						return;
					}
					for (uint i = 0; i < channel->scriptInstances().size(); i++) {
						bool passThrough = (i != channel->scriptInstances().size() - 1);
						queue.push(LingoEvent(ev, id, kSpriteHandler, passThrough, pos, spriteId, i));
					}
				};
				pushSpriteHandlers(kEventMouseDown, eventId);
				queue.push(LingoEvent(kEventMouseDown, eventId, kCastHandler, false, pos, spriteId));
				_nextEventId++;
				int mouseUpEventId = _nextEventId;
				// The mouseUpScript runs at the press as well (T_MUPT01)
				queue.push(LingoEvent(kEventMouseUp, mouseUpEventId, kPrimaryHandler, true, pos));
				pushSpriteHandlers(kEventMouseUp, mouseUpEventId);
				queue.push(LingoEvent(kEventMouseUp, mouseUpEventId, kCastHandler, false, pos, spriteId));
				break;
			}
			// fall through
		case kEventRightMouseUp:
		case kEventRightMouseDown:
		case kEventBeginSprite:
		case kEventEndSprite:
		case kEventMouseEnter:
		case kEventMouseLeave:
		case kEventPrepareFrame:	// D6+
		case kEventMouseUpOutSide:	// D6+
		case kEventMouseWithin:		// D6+
			if (_vm->getVersion() >= 600) {
				if (pointedSpriteId != 0) {
					Channel *channel = _score->getChannelById(pointedSpriteId);

					// Generate event for each behavior, and pass through for all but the last one.
					// This is to allow multiple behaviors on a single sprite to each have a
					// chance to handle the event.
					for (uint i = 0; i < channel->scriptInstances().size(); i++) {
						bool passThrough = (i != channel->scriptInstances().size() - 1);
						queue.push(LingoEvent(event, eventId, kSpriteHandler, passThrough, pos, pointedSpriteId, i));
					}

					if (event == kEventBeginSprite || event == kEventEndSprite || event == kEventMouseUpOutSide
							|| event == kEventPrepareFrame) {
						// These events do not go any further than the sprite behaviors
						break;
					}
				} else {
					// We have no sprite under the mouse, no SpriteHandler to queue.
				}
			} else {
				queue.push(LingoEvent(event, eventId, kSpriteHandler, false, pos, channelId));
			}
			queue.push(LingoEvent(event, eventId, kCastHandler, false, pos, channelId));

			// With an active field, a key the field's own scripts pass goes
			// straight into the field, and the frame and movie scripts never
			// see it (D4 to D6 Mac projectors, 0x41c22 in D4). BackPacker has
			// a movie script keyDown that doesn't pass the key on.
			if (event == kEventKeyDown && targetId != 0)
				break;
			// fall through

		case kEventIdle:
		case kEventEnterFrame:
		case kEventExitFrame:
		case kEventTimeout:
		case kEventCuePassed:		// D6
			// D6+ broadcasts enterFrame and exitFrame: each sprite's
			// behaviors get them, then the frame and movie scripts.
			if (_vm->getVersion() >= 600 && pointedSpriteId != 0 &&
					(event == kEventEnterFrame || event == kEventExitFrame)) {
				Channel *channel = _score->getChannelById(pointedSpriteId);
				for (uint i = 0; channel && i < channel->scriptInstances().size(); i++) {
					bool passThrough = (i != channel->scriptInstances().size() - 1);
					queue.push(LingoEvent(event, eventId, kSpriteHandler, passThrough, pos, pointedSpriteId, i));
				}
				break;
			}
			queue.push(LingoEvent(event, eventId, kFrameHandler, false, pos, channelId));
			// fall through

		case kEventStartUp:
		case kEventStartMovie:
		case kEventStepMovie:
		case kEventStopMovie:

		case kEventPrepareMovie:		// D6

		case kEventActivateWindow:		// D4
		case kEventDeactivateWindow:	// D4
		case kEventMoveWindow:  		// D4
		case kEventResizeWindow:  		// D5
		case kEventOpenWindow:  		// D4
		case kEventCloseWindow:  		// D4
		case kEventZoomWindow:  		// D5
		case kEventZoomInWindow:  		// D4
		case kEventZoomOutWindow:  		// D4
			queue.push(LingoEvent(event, eventId, kMovieHandler, false, pos, channelId));
			break;

		// Already queued as an event script above
		case kEventMenuCallback:
			break;

		default:
			warning("registerEvent: Unhandled event %s", _lingo->_eventHandlerTypes[event]);
		}
	}

	if (oldQueueSize == queue.size()) {
		debugC(9, kDebugEvents, "Lingo::queueEvent(%s): no event handler", _lingo->_eventHandlerTypes[event]);
	}
}

bool Movie::clickedSpriteIsGone() {
	// D8.5 no longer sends the second mouseUp (T_EVNT35)
	if (_vm->getVersion() < 700 || _vm->getVersion() >= 850 || !_currentMouseDownChannelId)
		return false;

	Sprite *sprite = _score->getSpriteById(_currentMouseDownChannelId);
	return !sprite || (!sprite->_castId.member && !sprite->isQDShape());
}

void Movie::queueInputEvent(LEvent event, int targetId, Common::Point pos) {
	// D6+ look for the sprite under the mouse and its behaviors when the
	// event is sent, which can be frames after the click
	if (_vm->getVersion() >= 600 && targetId == 0 &&
			(event == kEventMouseDown || event == kEventMouseUp ||
			 event == kEventRightMouseDown || event == kEventRightMouseUp)) {
		_inputEventQueue.push(LingoEvent(event, 0, kUnresolvedHandler, true, pos));
		return;
	}

	if (event == kEventKeyDown || event == kEventKeyUp) {
		// The event can wait while a handler runs, and more keys can come
		// in meanwhile. "the key" has to be that of the event being sent.
		// For a keyUp that is the last key pressed before it, which is not
		// always the one released (measured in D4 and D5 for Windows).
		Common::Queue<LingoEvent> queue;
		for (queueEvent(queue, event, targetId, pos); !queue.empty(); queue.pop()) {
			LingoEvent &el = queue.front();
			el.key = _vm->_key;
			el.keyCode = _vm->_keyCode;
			_inputEventQueue.push(el);
		}
		return;
	}

	queueEvent(_inputEventQueue, event, targetId, pos);
}

// Whether a mouse click or a key is waiting in the input queue, not yet
// sent to Lingo. As in Director's wait for a click, only the press counts (D3
// 0x35dfc in the Mac player of L-Zone), and not what is left to do of the event
// that is being handled. In BioFlix, a button goes to a frame with such a wait.
bool Movie::hasQueuedClickOrKey(bool clicks, bool keys) const {
	Common::Queue<LingoEvent> queue = _inputEventQueue;
	for (; !queue.empty(); queue.pop()) {
		if (queue.front().eventId == _sentInputEventId)
			continue;
		LEvent event = queue.front().event;
		if ((clicks && event == kEventMouseDown) || (keys && event == kEventKeyDown))
			return true;
	}
	return false;
}

// Drop the queued mouse and key events a Toolbox FlushEvents call with
// this event mask would remove. Clicks and keys that came in while Lingo
// was running wait here, where the original left them in the OS queue.
void Movie::flushInputEvents(uint16 eventMask) {
	Common::Queue<LingoEvent> kept;
	for (; !_inputEventQueue.empty(); _inputEventQueue.pop()) {
		const LingoEvent &ev = _inputEventQueue.front();
		uint16 bit = 0;
		switch (ev.event) {
		case kEventMouseDown:
		case kEventRightMouseDown:
			bit = 1 << 1;	// mDownMask
			break;
		case kEventMouseUp:
		case kEventRightMouseUp:
			bit = 1 << 2;	// mUpMask
			break;
		case kEventKeyDown:
			bit = (1 << 3) | (1 << 5);	// keyDownMask, autoKeyMask
			break;
		case kEventKeyUp:
			bit = 1 << 4;	// keyUpMask
			break;
		default:
			break;
		}
		if (bit & eventMask)
			debugC(3, kDebugEvents, "Movie::flushInputEvents(): dropping %s", leventType2str(ev.event));
		else
			kept.push(ev);
	}
	_inputEventQueue = kept;
}

// Drop all mouse clicks Lingo has not handled yet: those in the queue and those
// still to be read from the system
void Movie::flushClicks() {
	Common::Array<Common::Event> kept;
	Common::Event event;
	bool quit = false;
	bool pressDropped = false;

	flushInputEvents((1 << 1) | (1 << 2));

	while (_vm->pollModalEvent(event, quit)) {
		switch (event.type) {
		case Common::EVENT_LBUTTONDOWN:
		case Common::EVENT_RBUTTONDOWN:
			debugC(3, kDebugEvents, "Movie::flushClicks(): dropping a press");
			pressDropped = true;
			break;
		case Common::EVENT_LBUTTONUP:
		case Common::EVENT_RBUTTONUP:
			// The release of a press from before still has to end a drag
			if (!pressDropped) {
				_dropMouseUp = true;
				kept.push_back(event);
			}
			pressDropped = false;
			break;
		default:
			kept.push_back(event);
			break;
		}
	}

	// The button is still down. Before D4 a click is followed from its press
	// (D3 for Mac, 0x1a8e6), so the release alone does nothing. In BioFlix, the
	// click that ends a wait would press the button that comes back under it.
	if (pressDropped && _vm->getVersion() < 400)
		_dropMouseUp = true;

	for (auto &it : kept)
		_vm->_injectedEvents.push_back(it);
}

bool Movie::processInputEvent(LEvent event, int targetId, Common::Point pos) {
	bool busy = _lingo->isHandlerRunning() || (_lingo->_currentInputEvent.type != VOIDSYM);

	// Route a mouse event on a movie cast member into its linked movie so that
	// movie's own scripts handle it. This movie gets nothing of it then: its
	// movie script sees no mouseUp (T_LNKM02 in real Director 8.5).
	if (event >= kEventMouseUp && event <= kEventMouseWithin) {
		// The linked movie gets the click also when its sprite has no script
		// of its own in this movie
		uint16 ids[2] = { _score->getMouseSpriteIDFromPos(pos), _score->getSpriteIDFromPos(pos) };
		for (int i = 0; i < 2; i++) {
			Channel *ch = ids[i] ? _score->getChannelById(ids[i]) : nullptr;
			if (ch && ch->_sprite->_cast && ch->_sprite->_cast->_type == kCastMovie) {
				// the clickOn is that of this movie, also in the linked
				// one: 0 for a sprite without scripts
				if (event == kEventMouseDown || event == kEventRightMouseDown)
					_lastClickedSpriteId = ch->scriptInstances().size() || ch->_sprite->_scriptId.member ? ids[i] : 0;
				if (((MovieCastMember *)ch->_sprite->_cast)->routeInputEvent(event, pos, ch->getBbox(), busy))
					return true;
				break;
			}
		}
	}

	queueInputEvent(event, targetId, pos);
	if (busy) {
		// We're in the middle of executing something else, queue input event for later
		return true;
	}
	// Try and process input events now. A click on an inactive window
	// activates it first.
	_vm->processWindowEvents();
	_vm->setCurrentWindow(this->getWindow());
	_lingo->processEvents(_inputEventQueue, true);
	return _lingo->_passEvent;
}


void Movie::processEvent(LEvent event, int targetId) {
	if (_vm->getVersion() >= 600 && targetId == 0 &&
			(event == kEventEnterFrame || event == kEventExitFrame)) {
		broadcastEvent(event);
		return;
	}

	Common::Queue<LingoEvent> queue;
	queueEvent(queue, event, targetId);
	runEventQueue(queue);
}

// An event for the frame script alone
void Movie::processFrameScriptEvent(LEvent event) {
	if (_nextEventId < 0)
		_nextEventId = 0;
	Common::Queue<LingoEvent> queue;
	queue.push(LingoEvent(event, ++_nextEventId, kFrameHandler, false, Common::Point(-1, -1)));
	runEventQueue(queue);
}

void Movie::runEventQueue(Common::Queue<LingoEvent> &queue) {
	// Hold a reference across the dispatch: setCurrentWindow() below drops the
	// one the engine held, and the handlers we are about to run can close the
	// window we mean to go back to.
	Window *savedWindow = _vm->getCurrentWindow();
	if (savedWindow)
		savedWindow->incRefCount();
	_vm->setCurrentWindow(this->getWindow());
	_lingo->processEvents(queue, false);
	if (savedWindow) {
		_vm->setCurrentWindow(savedWindow);
		savedWindow->decRefCount();
	}
}

void Movie::broadcastEvent(LEvent event) {
	Common::Queue<LingoEvent> queue;

	// Instances that Lingo added to an empty channel get the event too, but
	// only up to the last channel with a member (T_SPIL01)
	uint last = _score->_channels.size();
	while (last > 1) {
		Channel *channel = _score->_channels[last - 1];
		if (channel && channel->_sprite && (channel->_sprite->_castId.member || channel->_sprite->_behaviors.size()))
			break;
		last--;
	}

	for (uint i = 1; i < last; i++) {
		if (_score->_channels[i] && _score->_channels[i]->_sprite && _score->_channels[i]->scriptInstances().size()) {
			queueEvent(queue, event, i);
		}
	}

	// Each sprite is an independent recipient; the frame and movie scripts get
	// the event exactly once, after every behavior.
	queueEvent(queue, event, 0);

	// Restore the current window after dispatching, holding a reference across
	// it for the same reason as in processEvent() above.
	Window *savedWindow = _vm->getCurrentWindow();
	if (savedWindow)
		savedWindow->incRefCount();
	_vm->setCurrentWindow(this->getWindow());
	_lingo->processEvents(queue, false);
	if (savedWindow) {
		_vm->setCurrentWindow(savedWindow);
		savedWindow->decRefCount();
	}
}

void Lingo::processEvents(Common::Queue<LingoEvent> &queue, bool isInputEvent) {
	if (isInputEvent && _currentInputEvent.type != VOIDSYM) {
		// only one input event should be in flight at a time.
		return;
	}
	Movie *movie = _vm->getCurrentMovie();
	Score *sc = movie->getScore();

	// A handler can start events of its own, such as beginSprite for the
	// sprites a 'set the rect' brings in. Their chain must not change
	// whether the event of the running handler passes on to the next
	// behavior (Bad Milk nav.dxr: most panels lost all but their first
	// beginSprite, and with it their FlyLogic ancestor).
	bool nested = !_state->callstack.empty();
	bool savedPassEvent = _passEvent;

	bool behavioursCompleted = false;
	// The event that a behavior had a handler for
	int behaviorEventId = 0;
	// The event and sprite of a behavior whose handler went to another frame
	int goEventId = 0;
	int goChannelId = 0;

	// The handlers of an event that was queued unresolved
	Common::Queue<LingoEvent> chain;

	while (!chain.empty() || !queue.empty()) {
		LingoEvent el = chain.empty() ? queue.pop() : chain.pop();

		// A release that D6+ queued unresolved has to be seen while the
		// press is still pending (T_MUPT04 in D6-unit)
		if (isInputEvent && el.event != kEventMouseDown && el.eventHandlerSourceType != kUnresolvedHandler)
			movie->_mouseDownPending = false;

		if (sc->_playState == kPlayStopped && el.event != kEventStopMovie)
			continue;

		if (el.eventHandlerSourceType == kUnresolvedHandler) {
			movie->queueEvent(chain, el.event, 0, el.mousePos);
			// Director 7 sends mouseUp a second time when the channel
			// that was clicked has no sprite any more, e.g. after the
			// mouseDown handler went to another frame
			if (el.event == kEventMouseUp && movie->clickedSpriteIsGone())
				movie->queueEvent(chain, el.event, 0, el.mousePos);
			continue;
		}

		// fetch the sprite ID, script ID to call, etc if not present.
		// A D3-style sprite script turns the mouse event into a generic one.
		LEvent inputEvent = el.event;
		movie->resolveScriptEvent(el);

		// if this is the first event in the handler chain,
		// ignore _passEvent for the first time
		if (el.eventHandlerSourceType == kPrimaryHandler) {
			_passEvent = true;
		}

		if (el.scriptType == kNoneScript) {
			debugC(9, kDebugEvents, "Lingo::processEvents: no matching script for event (%s, %s, %s, %d), continuing",
				_eventHandlerTypes[el.event], scriptType2str(el.scriptType), el.scriptId.asString().c_str(), el.channelId
			);
			continue;
		}

		// In Director 7 a go in the handler of a behavior ends the event
		// for the behaviors of the sprite that come after it
		if (goEventId && el.eventHandlerSourceType == kSpriteHandler &&
				el.eventId == goEventId && el.channelId == goChannelId)
			continue;

		// In Director 7 a behavior without a handler for the event does
		// not stop it: a click on a sprite that only handles mouseDown
		// sends the mouseUp on to the frame and movie scripts. The last
		// behavior still ends an event that an earlier one handled.
		if (_vm->getVersion() >= 700 && el.scriptType == kScoreScript && el.scriptInstance) {
			if (el.scriptInstance->getMethod(_eventHandlerTypes[el.event]).type != VOIDSYM)
				behaviorEventId = el.eventId;
			else if (el.passByDefault || behaviorEventId != el.eventId) {
				_passEvent = true;
				continue;
			}
		}

		int lastEventId = movie->_lastEventId.getValOrDefault(el.event, 0);
		if (lastEventId && lastEventId == el.eventId && !_passEvent) {
			debugC(5, kDebugEvents, "Lingo::processEvents: swallowed event (%s, %s, %s, %d) because _passEvent was false",
				_eventHandlerTypes[el.event], scriptType2str(el.scriptType), el.scriptId.asString().c_str(), el.channelId
			);
			continue;
		}

		_passEvent = el.passByDefault;

		debugC(5, kDebugEvents, "Lingo::processEvents: starting event script (%s, %s, %s, %d)",
			_eventHandlerTypes[el.event], scriptType2str(el.scriptType), el.scriptId.asString().c_str(), el.channelId
		);
		if (el.key >= 0) {
			_vm->_key = el.key;
			_vm->_keyCode = el.keyCode;
		}
		if (isInputEvent)
			movie->_sentInputEventId = el.eventId;
		bool completed = processEvent(el.event, el.scriptType, el.scriptId, el.channelId, el.scriptInstance);
		movie->_lastEventId[el.event] = el.eventId;
		if (inputEvent == kEventMouseDown && el.eventHandlerSourceType == kPrimaryHandler)
			movie->_mouseDownKept = !_passEvent;
		if (inputEvent == kEventMouseDown && !completed)
			movie->_mouseDownWent = true;
		// Record it under the mouse event too, so the cast script, which
		// does not pass the event on in D2-3, is swallowed after it.
		if (inputEvent != el.event)
			movie->_lastEventId[inputEvent] = el.eventId;

		if (_vm->getVersion() >= 600) {
			// Reset it for further event processing
			g_director->getCurrentMovie()->_currentSpriteNum = 0;

			// We need to execute all behaviours before deciding if we pass
			// through or not
			if (!completed && _vm->getVersion() >= 700 && el.scriptType == kScoreScript &&
					el.eventHandlerSourceType == kSpriteHandler) {
				goEventId = el.eventId;
				goChannelId = el.channelId;
			}

			if (el.scriptType == kScoreScript && el.passByDefault == true) {
				behavioursCompleted |= completed;
				completed = true;
			} else {
				completed |= behavioursCompleted;
			}
		}

		if (isInputEvent && !completed) {
			debugC(5, kDebugEvents, "Lingo::processEvents: context frozen on an input event, stopping");
			LingoState *state = g_director->getCurrentWindow()->getLastFrozenLingoState();
			if (state && !state->callstack.empty()) {
				_currentInputEvent = state->callstack.front()->sp;
			}
			break;
		}

	}

	if (isInputEvent && queue.empty() && chain.empty() && _currentInputEvent.type == VOIDSYM)
		movie->_mouseDownPending = false;

	// Keep the handlers that are left for when the frozen one is done
	if (!chain.empty()) {
		while (!queue.empty())
			chain.push(queue.pop());
		queue = chain;
	}

	if (nested)
		_passEvent = savedPassEvent;
}

bool Lingo::processEvent(LEvent event, ScriptType st, CastMemberID scriptId, int channelId, AbstractObject *obj) {
	if (!_eventHandlerTypes.contains(event))
		error("processEvent: Unknown event %d", event);

	if (g_director->getVersion() >= 600 && st == kScoreScript && obj) {
		if (obj->getMethod(_eventHandlerTypes[event]).type != VOIDSYM) {
			LingoState *state = _state;
			int prevChannelId = state->currentChannelId;
			ScriptType prevScriptType = state->currentScriptType;
			state->currentChannelId = channelId;
			state->currentScriptType = st;

			g_director->getCurrentMovie()->_currentSpriteNum = channelId;
			// The event may come in the middle of another handler: stop when this one returns
			int depth = state->callstack.size();
			push(Datum(obj));
			int objArgs = 1;
			if (event == kEventCuePassed) {
				for (auto &arg : _cuePassedArgs)
					push(arg);
				objArgs += _cuePassedArgs.size();
			}
			LC::call(_eventHandlerTypes[event], objArgs, false);
			bool res = execute(depth);

			if (_state == state) {
				state->currentChannelId = prevChannelId;
				state->currentScriptType = prevScriptType;
			}
			return res;
		} else {
			return true;
		}
	}

	ScriptContext *script = g_director->getCurrentMovie()->getScriptContext(st, scriptId);
	int nargs = 0;

	if (script && script->_eventHandlers.contains(event)) {
		LingoState *state = _state;
		int prevChannelId = state->currentChannelId;
		ScriptType prevScriptType = state->currentScriptType;
		state->currentChannelId = channelId;
		state->currentScriptType = st;

		debugC(1, kDebugEvents, "Lingo::processEvent(%s, %s, %s): executing event handler", _eventHandlerTypes[event], scriptType2str(st), scriptId.asString().c_str());
		g_debugger->eventHook(event);

		// Normally event handlers are called with no arguments, however RolloverToolkit expects
		// the first argument to be the sprite number.
		if ((event == kEventMouseEnter && script->_eventHandlers[event].name->equalsIgnoreCase("startRollover")) ||
			(event == kEventMouseLeave && script->_eventHandlers[event].name->equalsIgnoreCase("endRollover"))) {
			push(Datum(channelId));
			nargs = 1;
		}
		if (event == kEventCuePassed) {
			for (auto &arg : _cuePassedArgs)
				push(arg);
			nargs = _cuePassedArgs.size();
		}

		// The event may come in the middle of another handler, such as one that
		// closes a window: stop when this one returns
		int depth = state->callstack.size();
		LC::call(script->_eventHandlers[event], nargs, false);
		bool res = execute(depth);

		if (_state == state) {
			state->currentChannelId = prevChannelId;
			state->currentScriptType = prevScriptType;
		}
		return res;
	} else {
		debugC(9, kDebugEvents, "Lingo::processEvent(%s, %s, %s): no handler", _eventHandlerTypes[event], scriptType2str(st), scriptId.asString().c_str());
	}
	return true;
}

/***********************
 * Script Instances
 ***********************/

// The frame script gets beginSprite and endSprite too, before the sprites
// do and with the currentSpriteNum at 0. The movie scripts never get them
// (T_BEGN01 in D7-unit; not measured in Director 6).
void Score::sendScriptChannelEvent(LEvent event) {
	// a go in the endSprite handler ends the same span again
	if (_scriptChannelScriptInstance.type != OBJECT || _inScriptChannelEvent)
		return;

	bool prevDis = _disableGoPlayUpdateStage;
	bool prevSending = _sendingBeginOrPrepare;
	_disableGoPlayUpdateStage = true;
	if (event == kEventBeginSprite)
		_sendingBeginOrPrepare = true;
	_inScriptChannelEvent = true;
	_movie->processFrameScriptEvent(event);
	_inScriptChannelEvent = false;
	_disableGoPlayUpdateStage = prevDis;
	_sendingBeginOrPrepare = prevSending;
}

void Score::killScriptInstances(int frameNum) {
	if (_version < kFileVer600) // No-op for early Directors
		return;

	// A script channel without a span (see createScriptInstances()) keeps
	// its instance until a frame with another script is loaded
	if (_currentFrame->_mainChannels.scriptSpriteInfo.startFrame > 0 &&
	    (frameNum < _currentFrame->_mainChannels.scriptSpriteInfo.startFrame ||
	    frameNum > _currentFrame->_mainChannels.scriptSpriteInfo.endFrame)) {
		if (_scriptChannelScriptInstance.type == OBJECT) {
			sendScriptChannelEvent(kEventEndSprite);
			_scriptChannelScriptInstance = Datum();
			debugC(1, kDebugLingoExec, "Score::killScriptInstances(): Killed script instances for script channel. frame %d [%d-%d]",
				frameNum,
				_currentFrame->_mainChannels.scriptSpriteInfo.startFrame,
				_currentFrame->_mainChannels.scriptSpriteInfo.endFrame);
		}
	}

	// D6/D7 release the auto-puppet of a channel (the fields Lingo set)
	// when its sprite span ends, so the next span is drawn from the score
	// again (D6 FUN_100732d0, D7 DIRAPI FUN_68049129). Bad Milk's intro
	// centers the splash video, and the next span shows the breakfast one.
	for (int i = 0; i < (int)_channels.size(); i++) {
		Channel *channel = _channels[i];
		Sprite *sprite = channel->_sprite;

		if (!sprite || sprite->_puppet || !sprite->_autoPuppet || channel->_startFrame <= 0)
			continue;

		if (frameNum < channel->_startFrame || frameNum > channel->_endFrame) {
			debugC(1, kDebugLingoExec, "Score::killScriptInstances(): Released auto-puppet of channel %d. frame %d [%d-%d]",
					i + 1, frameNum, channel->_startFrame, channel->_endFrame);
			sprite->_autoPuppet = kAPNone;
		}
	}

	for (int i = 0; i < (int)_channels.size(); i++) {
		Channel *channel = _channels[i];

		if (channel->scriptInstances().size() == 0)
			continue;

		// Without a span in the score, the instances Lingo added stay, on a
		// puppet or not (T_SPIL01)
		if (channel->_startFrame <= 0)
			continue;

		if (frameNum < channel->_startFrame || frameNum > channel->_endFrame) {
			bool prevDis = _disableGoPlayUpdateStage;
			_disableGoPlayUpdateStage = true;
			_movie->processEvent(kEventEndSprite, i);
			_disableGoPlayUpdateStage = prevDis;

			channel->scriptInstances().clear();
			channel->_scriptsTakeMouse = false;
			channel->_sprite->_behaviors.clear();
			debugC(1, kDebugLingoExec, "Score::killScriptInstances(): Killed script instances for channel %d. frame %d [%d-%d]",
					i + 1, frameNum, channel->_startFrame, channel->_endFrame);

			channel->_startFrame = channel->_endFrame = -1;
		}
	}
}

Datum Score::createScriptInstance(BehaviorElement *behavior, int spriteNum) {
	// Instantiate the behavior
	ScriptContext *scr = _movie->getScriptContext(kScoreScript, behavior->memberID);

	// Some movies have behaviors with missing scripts
	if (scr == nullptr) {
		debugC(7, kDebugLingoExec, "Score::createScriptInstance(): Missing script for behavior %s", behavior->toString().c_str());
		return Datum();
	}

	Datum instance(scr->clone());
	ScriptContext *ctx = static_cast<ScriptContext *>(instance.u.obj);
	if (spriteNum) {
		ctx->_spriteNum = spriteNum;
		// "property spriteNum" is filled in by Director
		for (auto &name : ctx->getPropertyNames()) {
			if (name.equalsIgnoreCase("spriteNum")) {
				ctx->setProp(name, Datum(spriteNum));
				break;
			}
		}
	}

	// A "new" handler of the script runs once the spriteNum is there, and what
	// it returns is ignored: the buttons of Grand Prix 2006 return nothing.
	// Checked against D8.5, routine 6800b714 in Dirapi.dll.
	if (ctx->_functionHandlers.contains("new")) {
		int newDepth = g_lingo->_state->callstack.size();
		uint prevSpriteNum = _movie->_currentSpriteNum;
		_movie->_currentSpriteNum = spriteNum;
		g_lingo->push(instance);
		LC::call(ctx->getMethod("new"), 1, false);
		g_lingo->execute(newDepth);
		_movie->_currentSpriteNum = prevSpriteNum;
	}

	debugC(1, kDebugLingoExec, "   Instantiated behavior %s", behavior->toString().c_str());

	// No initializer, we are done
	if (behavior->initializerIndex == 0)
		return instance;

	// Evaluate the params
	// A behavior may be created while a handler runs (a go from Lingo):
	// stop when value() returns, or the rest of that handler runs here and
	// takes the result off the stack
	int depth = g_lingo->_state->callstack.size();
	g_lingo->push(behavior->initializerParams);
	LB::b_value(1);
	g_lingo->execute(depth);

	if (debugChannelSet(5, kDebugLingoExec)) {
		g_lingo->printStack("  Parsed behavior parameters: ", 0);
	}

	if (g_lingo->_state->stack.size() == 0) {
		warning("Score::createScriptInstance(): Could not evaluate initializer params '%s' for behavior %s",
			behavior->initializerParams.c_str(), behavior->toString().c_str());
		return instance;
	}

	Datum proplist = _lingo->pop();

	if (proplist.type != PARRAY) {
		warning("Score::createScriptInstance(): Initializer params '%s' for behavior %s gave %s, not a property list",
			behavior->initializerParams.c_str(), behavior->toString().c_str(), proplist.asString(true).c_str());
		return instance;
	}

	debugC(2, kDebugLingoExec, "   Setting %d properties", proplist.u.parr->arr.size());

	for (uint k = 0; k < proplist.u.parr->arr.size(); k++) {
		Datum key = proplist.u.parr->arr[k].p;
		Datum val = proplist.u.parr->arr[k].v;

		instance.u.obj->setProp(key.asString(), val);
	}

	return instance;
}


void Score::createScriptInstances(int frameNum) {
	if (_version < kFileVer600) // No-op for early Directors
		return;

	MainChannels &mainChannels = _currentFrame->_mainChannels;
	if (mainChannels.scriptSpriteInfo.startFrame <= 0) {
		// Some D6 movies, likely converted from D5, have frame scripts
		// with no span in the sprite details (Loranga KARAOKE.DXR, whose
		// song choice loops in the frame script of frame 11). Director
		// still runs the frame's script member.
		if (mainChannels.actionId.member == 0) {
			sendScriptChannelEvent(kEventEndSprite);
			_scriptChannelScriptInstance = Datum();
			_scriptChannelScriptMember = CastMemberID();
		} else if (_scriptChannelScriptInstance.type != OBJECT || _scriptChannelScriptMember != mainChannels.actionId) {
			debugC(1, kDebugLingoExec, "Score::createScriptInstances(): Creating script instance for spanless script channel, %s",
				mainChannels.actionId.asString().c_str());
			sendScriptChannelEvent(kEventEndSprite);
			BehaviorElement behavior;
			behavior.memberID = mainChannels.actionId;
			_scriptChannelScriptInstance = createScriptInstance(&behavior);
			_scriptChannelScriptMember = mainChannels.actionId;
			sendScriptChannelEvent(kEventBeginSprite);
		}
	} else if (frameNum >= mainChannels.scriptSpriteInfo.startFrame &&
	    frameNum <= mainChannels.scriptSpriteInfo.endFrame) {

		// We have no instantiated script, or one left by a spanless frame
		if (_scriptChannelScriptInstance.type != OBJECT || !_scriptChannelScriptMember.isNull()) {
			sendScriptChannelEvent(kEventEndSprite);
			_scriptChannelScriptInstance = Datum();
			_scriptChannelScriptMember = CastMemberID();
			if (mainChannels.behaviors.size() > 0) {
				debugC(1, kDebugLingoExec, "Score::createScriptInstances(): Creating script instances for script channel, frames [%d-%d]",
					mainChannels.scriptSpriteInfo.startFrame,
					mainChannels.scriptSpriteInfo.endFrame);
				_scriptChannelScriptInstance = createScriptInstance(&mainChannels.behaviors[0]);
				sendScriptChannelEvent(kEventBeginSprite);
			}
		}
	}

	for (int i = 0; i < (int)_channels.size(); i++) {
		Channel *channel = _channels[i];
		Sprite *sprite = channel->_sprite;

		// The frame does not belong to the range
		if (frameNum < channel->_startFrame || frameNum > channel->_endFrame)
			continue;

		// We create scriptInstance only for new sprites
		if (channel->scriptInstances().size() != 0)
			continue;

		// No behaviors, nothing to do
		if (sprite->_behaviors.size() == 0)
			continue;

		debugC(1, kDebugLingoExec, "Score::createScriptInstances(): Creating script instances for channel %d, %d behaviors, frames [%d-%d]",
			i + 1, sprite->_behaviors.size(), channel->_startFrame, channel->_endFrame);

		for (uint j = 0; j < sprite->_behaviors.size(); j++) {
			Datum instance = createScriptInstance(&sprite->_behaviors[j], i);

			if (instance.type != OBJECT) {
				if (!instance.isVoid())
					warning("Score::createScriptInstances(): Could not instantiate behavior %s", sprite->_behaviors[j].toString().c_str());

				continue;
			}

			channel->scriptInstances().push_back(instance);
		}

		// D7 sets up the sprites of a frame channel by channel: the ones
		// above that start here have no drawn rect yet
		Common::Array<Channel *> undrawn;
		if (_version >= kFileVer700) {
			for (int j = i + 1; j < (int)_channels.size(); j++) {
				Channel *other = _channels[j];
				if (other->_startFrame == frameNum && other->_sprite->_castId.member && !other->_hasLingoBbox) {
					other->_lingoBbox = Common::Rect();
					other->_hasLingoBbox = true;
					undrawn.push_back(other);
				}
			}
		}

		bool prevDis = _disableGoPlayUpdateStage;
		bool prevSending = _sendingBeginOrPrepare;
		_disableGoPlayUpdateStage = true;
		_sendingBeginOrPrepare = true;
		_movie->processEvent(kEventBeginSprite, i);
		_disableGoPlayUpdateStage = prevDis;
		_sendingBeginOrPrepare = prevSending;

		for (auto &other : undrawn)
			other->_hasLingoBbox = false;
	}
}

} // End of namespace Director
