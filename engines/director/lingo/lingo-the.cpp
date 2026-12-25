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
#include "common/fs.h"
#include "common/platform.h"
#include "director/types.h"
#include "graphics/macgui/macbutton.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/cursor.h"
#include "director/channel.h"
#include "director/debugger.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/picture.h"
#include "director/sound.h"
#include "director/sprite.h"
#include "director/score.h"
#include "director/window.h"
#include "director/castmember/castmember.h"
#include "director/castmember/movie.h"
#include "director/castmember/digitalvideo.h"
#include "director/castmember/text.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-image.h"
#include "director/lingo/lingo-the.h"
#ifdef USE_RUFFLE
#include "director/lingo/xtras-cast/flash.h"
#endif
#include "director/debugger/debugtools.h"

namespace Director {

class Sprite;

TheEntity entities[] = {					//	hasId  ver.	isFunction
	{ kTheActiveWindow,		"activeWindow",		false, 500, false },//				D5 property
	{ kTheActorList,		"actorList",		false, 400, false },//			D4 p
	{ kTheAlertHook,		"alertHook",		false, 600, true },	//					D6 p
	{ kTheApplicationName,	"applicationName",	false, 800, true },	//							D8 f, undocumented
	{ kTheApplicationPath,	"applicationPath",	false, 600, true },	//					D6 f
	{ kTheBeepOn,			"beepOn",			false, 200, false },// D2 p
	{ kTheButtonStyle,		"buttonStyle",		false, 200, false },// D2 p
	{ kTheCast,				"cast",				true,  200, false },// D2
	{ kTheCastLibs,			"castLibs",			false, 500, false },//				D5 p
	{ kTheCastMembers,		"castmembers",		false, 300, false },//		D3
	{ kTheCenterStage,		"centerStage",		false, 200, false },// D2 p
	{ kTheCheckBoxAccess,	"checkBoxAccess",	false, 200, false },// D2 p
	{ kTheCheckBoxType,		"checkBoxType",		false, 200, false },// D2 p
	{ kTheChunk,			"chunk",			true,  300, false },//		D3
	{ kTheClickLoc,			"clickLoc",			false, 400, true },	// 			D4 function
	{ kTheClickOn,			"clickOn",			false, 200, true },	// D2 f
	{ kTheColorDepth,		"colorDepth",		false, 200, false },// D2 p
	{ kTheColorQD,			"colorQD",			false, 200, true },	// D2 f
	{ kTheCommandDown,		"commandDown",		false, 200, true },	// D2 f
	{ kTheControlDown,		"controlDown",		false, 200, true },	// D2 f
	{ kTheCpuHogTicks,		"cpuHogTicks",		false, 400, true },	//			D4 p, documented in D6
	{ kTheCurrentSpriteNum,	"currentSpriteNum",	false, 600, true },	//					D6 p
	{ kTheEnvironment,		"environment",		false, 700, true },	//							D7 f
	{ kTheSystemDate,		"systemDate",		false, 700, true },	//							D7 f
	{ kTheDate,				"date",				false, 300, true },	//		D3 f
	{ kTheDeskTopRectList,	"deskTopRectList",	false, 500, true },	//				D5 p
	{ kTheDigitalVideoTimeScale,"digitalVideoTimeScale",false, 500, false },//		D5 p
	{ kTheDoubleClick,		"doubleClick",		false, 200, true },	// D2 f
	{ kTheEmulateMultiButtonMouse,"emulateMultiButtonMouse",false, 500, false },//	D5 p
	{ kTheExitLock,			"exitLock",			false, 200, false },// D2 p
	{ kTheField,			"field",			true,  300, false },//		D3
	{ kTheFixStageSize,		"fixStageSize",		false, 200, false },// D2 p
	{ kTheFloatPrecision,	"floatPrecision",	false, 300, false },//		D3 p
	{ kTheFrame,			"frame",			false, 200, true },	// D2 f
	{ kTheFrameLabel,		"frameLabel",		false, 400, false },//			D4 p
	{ kTheFramePalette,		"framePalette",		false, 400, false },//			D4 p
	{ kTheFrameScript,		"frameScript",		false, 400, false },//			D4 p
	{ kTheFrameSound1,		"frameSound1",		false, 500, false },//				D5 p
	{ kTheFrameSound2,		"frameSound2",		false, 500, false },//				D5 p
	{ kTheFrameTempo,		"frameTempo",		false, 400, false },//			D4 p
	{ kTheFrameTransition,	"frameTransition",	false, 500, false },//				D5 p
	{ kTheFreeBlock,		"freeBlock",		false, 200, true },	// D2 f
	{ kTheFreeBytes,		"freeBytes",		false, 200, true },	// D2 f
	{ kTheFrontWindow,		"frontWindow",		false, 500, false },//				D5 p
	{ kTheFullColorPermit,	"fullColorPermit",	false, 200, false },// D2 p
	{ kTheIdleHandlerPeriod,"idleHandlerPeriod",false, 500, false },//				D5 p
	{ kTheIdleLoadMode,		"idleLoadMode",		false, 500, false },//				D5 p
	{ kTheIdleLoadPeriod,	"idleLoadPeriod",	false, 500, false },//				D5 p
	{ kTheIdleLoadTag,		"idleLoadTag",		false, 500, false },//				D5 p
	{ kTheIdleReadChunkSize,"idleReadChunkSize",false, 500, false },//				D5 p
	{ kTheImageDirect,		"imageDirect",		false, 200, false },// D2 p
	{ kTheItemDelimiter,	"itemDelimiter",	false, 400, false },//			D4 p
	{ kTheKey,				"key",				false, 200, true },	// D2 f
	{ kTheKeyboardFocusSprite, "keyboardFocusSprite", false, 700, false },//		D7 p
	{ kTheKeyCode,			"keyCode",			false, 200, true },	// D2 f
	{ kTheKeyDownScript,	"keyDownScript",	false, 200, false },// D2 p
	{ kTheKeyPressed,		"keyPressed",		false, 500, false },//				D5 p
	{ kTheKeyUpScript,		"keyUpScript",		false, 400, false },//			D4 p
	{ kTheLabelList,		"labelList",		false, 300, true },	//		D3 f
	{ kTheLastChannel,		"lastChannel",		false, 700, false },//						D7 p
	{ kTheLastClick,		"lastClick",		false, 200, true },	// D2 f
	{ kTheLastEvent,		"lastEvent",		false, 200, true },	// D2 f
	{ kTheLastFrame,		"lastFrame",		false, 400, false },//			D4 p
	{ kTheLastKey,			"lastKey",			false, 200, true },	// D2 f
	{ kTheLastRoll,			"lastRoll",			false, 200, true },	// D2 f
	{ kTheMachineType,		"machineType",		false, 200, true },	// D2 f
	{ kTheMaxInteger,		"maxInteger",		false, 300, true },	//		D3.1 f
	{ kTheMemorySize,		"memorySize",		false, 200, true },	// D2 f
	{ kTheMilliseconds,		"milliSeconds",		false, 800, true },	//						D8 f
	{ kTheMenu,				"menu",				true,  300, false },//		D3 p
	{ kTheMenuItem,			"menuitem",			true,  300, false },//		D3 p
	{ kTheMenuItems,		"menuitems",		false, 300, true },	//		D3 f
	{ kTheMouseCast,		"mouseCast",		false, 300, true },	//		D3 f
	{ kTheMouseChar,		"mouseChar",		false, 300, true },	//		D3 f
	{ kTheMouseDown,		"mouseDown",		false, 200, true },	// D2 f
	{ kTheMouseDownScript,  "mouseDownScript",	false, 200, false },// D2 p
	{ kTheMouseH,			"mouseH",			false, 200, true },	// D2 f
	{ kTheMouseItem,		"mouseItem",		false, 300, true },	//		D3 f
	{ kTheMouseLine,		"mouseLine",		false, 300, true },	//		D3 f
	{ kTheMouseMember,		"mouseMember",		false, 600, true },	//					D6 f
	{ kTheMouseUp,			"mouseUp",			false, 200, true },	// D2 f
	{ kTheMouseUpScript,  	"mouseUpScript",	false, 200, false },// D2 p
	{ kTheMouseV,			"mouseV",			false, 200, true },	// D2 f
	{ kTheMouseWord,		"mouseWord",		false, 300, true },	//		D3 f
	{ kTheMovie,			"movie",			false, 200, true },	// D2 f
	{ kTheMovieFileFreeSize,"movieFileFreeSize",false, 400, true },	//			D4 f
	{ kTheMovieFileSize,	"movieFileSize",	false, 400, true },	//			D4 f
	{ kTheMovieName,		"movieName",		false, 400, true },	//			D4 f
	{ kTheMoviePath,		"moviePath",		false, 400, true },	//			D4 f
	{ kTheMultiSound,		"multiSound",		false, 300, true },	//		D3.1 f
	{ kTheNetThrottleTicks,	"netThrottleTicks",	false, 600, true }, //					D6 f, documented in D7
	{ kTheOptionDown,		"optionDown",		false, 200, true },	// D2 f
	{ kTheOrganizationName,	"organizationName",	false, 500, false },//				D5 p, documented in D7

	{ kThePaletteMapping,		"paletteMapping",		false, 500, false },	//				D5 p
	{ kTheParamCount,		"paramCount",		false, 400, true },	//			D4 f
	{ kThePathName,			"pathName",			false, 200, true },	// D2 f
	{ kThePauseState,		"pauseState",		false, 200, true },	// D2 f
	{ kThePerFrameHook,		"perFrameHook",		false, 200, false },// D2 p
	{ kThePi,				"pi",				false, 400, true },	//			D4 f
	{ kThePlatform,			"platform",			false, 500, false },//				D5 p
	{ kThePreloadEventAbort,"preloadEventAbort",false, 400, false },//			D4 p
	{ kThePreLoadRAM,		"preLoadRAM",		false, 400, false },//			D4 p
	{ kTheProductName,		"productName",		false, 500, false },//				D5 p, undocumented
	{ kTheProductVersion,	"productVersion",	false, 500, false },//				D5 p, documented in D8
	{ kTheQuickTimePresent,	"quickTimePresent",	false, 300, true },	//		D3.1 f
	{ kTheRandomSeed,		"randomSeed",		false, 400, false },//			D4 p
	{ kTheResult,			"result",			false, 200, true },	// D2 f
	{ kTheRightMouseDown,	"rightMouseDown",	false, 500, true },	//				D5 f
	{ kTheRightMouseUp,		"rightMouseUp",		false, 500, true },	//				D5 f
	{ kTheRollOver,			"rollOver",			false, 500, true },	//				D5 f, undocumented
	{ kTheRomanLingo,		"romanLingo",		false, 300, false },//		D3.1 p
	{ kTheRunMode, 			"runMode",			false, 500, false },//				D5 f, documented in D6
	{ kTheSafePlayer,		"safePlayer",		false, 600, false },//					D6 p, documented in D7
	{ kTheScore,			"score",			false, 500, false },//				D5 p
	{ kTheScoreSelection,		"scoreSelection",			false, 500, false },//				D5 p
	{ kTheScummvmVersion,	"scummvmVersion",	false, 200, true }, // 					ScummVM only
	{ kTheSearchCurrentFolder,"searchCurrentFolder",false,400, true },//		D4 f
	{ kTheSearchPath,		"searchPath",		false, 400, true },	//			D4 f
	{ kTheSearchPaths,		"searchPaths",		false, 400, false },//			D4 p, documented in D5
	{ kTheSelection,		"selection",		false, 200, true },	// D2 f
	{ kTheSelEnd,			"selEnd",			false, 200, false },// D2 p
	{ kTheSelStart,			"selStart",			false, 200, false },// D2 p
	{ kTheSerialNumber,		"serialNumber",		false, 500, false },//				D5 p, documnted in D7
	{ kTheShiftDown,		"shiftDown",		false, 200, true },	// D2 f
	{ kTheSoundEnabled,		"soundEnabled",		false, 200, false },// D2 p
	{ kTheSoundDevice,		"soundDevice",		false, 700, false },//					D7 p
	{ kTheSoundEntity,		"sound",			true,  300, false },// 		D3 p
	{ kTheSoundKeepDevice,	"soundKeepDevice",	false, 600, false },//					D6 p, documented in D7
	{ kTheSoundLevel,		"soundLevel",		false, 200, false },// D2 p
	{ kTheSprite,			"sprite",			true,  200, false },// 			D4 p
	{ kTheStage,			"stage",			false, 400, false },//			D4 p
	{ kTheStageBottom,		"stageBottom",		false, 200, true },	// D2 f
	{ kTheStageColor,		"stageColor",		false, 300, false },//		D3 p
	{ kTheStageLeft,		"stageLeft",		false, 200, true },	// D2 f
	{ kTheStageRight,		"stageRight",		false, 200, true },	// D2 f
	{ kTheStageTop,			"stageTop",			false, 200, true },	// D2 f
	{ kTheStillDown,		"stillDown",		false, 200, true },	// D2 f
	{ kTheSwitchColorDepth,	"switchColorDepth",	false, 200, false },// D2 p
	{ kTheTicks,			"ticks",			false, 200, true },	// D2 f
	{ kTheTime,				"time",				false, 300, true },	// 		D3 f
	{ kTheTimeoutKeyDown,	"timeoutKeyDown",	false, 200, false },// D2 p
	{ kTheTimeoutLapsed,	"timeoutLapsed",	false, 200, false },// D2 p
	{ kTheTimeoutLength,	"timeoutLength",	false, 200, false },// D2 p
	{ kTheTimeoutList,		"timeoutList",		false, 800, false },//							D8 p
	{ kTheTimeoutMouse,		"timeoutMouse",		false, 200, false },// D2 p
	{ kTheTimeoutPlay,		"timeoutPlay",		false, 200, false },// D2 p
	{ kTheTimeoutScript,	"timeoutScript",	false, 200, false },// D2 p
	{ kTheTimer,			"timer",			false, 200, false },// D2 p
	{ kTheTrace,			"trace",			false, 400, false },//			D4 p
	{ kTheTraceLoad,		"traceLoad",		false, 400, false },//			D4 p
	{ kTheTraceLogFile,		"traceLogFile",		false, 400, false },//			D4 p
	{ kTheUpdateMovieEnabled,"updateMovieEnabled",false,400, false },//			D4 p
	{ kTheUpdateLock,			"updateLock",			false, 500, false },//				D5 p
	{ kTheUserName,			"userName",			false, 500, false },//				D5 p, documented in D7
	{ kTheVideoForWindowsPresent,"videoForWindowsPresent",false, 400, true },//	D4 f
	{ kTheWindow,			"window",			true,  400, false },//			D4
	{ kTheWindowList,		"windowList",		false, 400, false },//			D4 p
	{ kTheXtras,			"xtras",			false, 500, false },//				D5 p
	{ kTheMouseLoc,			"mouseLoc",			false, 600, true },	//				D6 f
	{ kTheNOEntity, nullptr, false, 0, false }
};

const TheEntityField fields[] = {
	{ kTheSprite,	"backColor",	kTheBackColor,	200 },// D2 p
	{ kTheSprite,	"bgColor",		kTheBgColor,	700 },//							D7 p
	{ kTheSprite,	"blend",		kTheBlend,		400 },//				D4 p
	{ kTheSprite,	"bottom",		kTheBottom,		200 },// D2 p
	{ kTheSprite,	"castNum",		kTheCastNum,	200 },// D2 p
	{ kTheSprite,	"castLibNum",	kTheCastLibNum,	500 },//					D5 p
	{ kTheSprite,	"color",		kTheColor,		700 },//							D7 p
	{ kTheSprite,	"constraint",	kTheConstraint, 200 },// D2 p
	{ kTheSprite,	"currentTime",	kTheCurrentTime,600 },//						D6 p
	{ kTheSprite,	"cursor",		kTheCursor,		200 },// D2 p
	{ kTheSprite,	"editableText", kTheEditableText,400 },//				D4 p
	{ kTheSprite,	"flipH",		kTheFlipH,		700 },// 							D7 p
	{ kTheSprite,	"flipV",		kTheFlipV,		700 },// 							D7 p
	{ kTheSprite,	"foreColor",	kTheForeColor,	200 },// D2 p
	{ kTheSprite,	"height",		kTheHeight,		200 },// D2 p
	{ kTheSprite,	"immediate",	kTheImmediate,	200 },// D2 p
	{ kTheSprite,	"ink",			kTheInk,		200 },// D2 p
	{ kTheSprite,	"left",			kTheLeft,		200 },// D2 p
	{ kTheSprite,	"lineSize",		kTheLineSize,	200 },// D2 p
	{ kTheSprite,	"loc",			kTheLoc,		400 },//				D4 p ???
	{ kTheSprite,	"locH",			kTheLocH,		200 },// D2 p
	{ kTheSprite,	"locV",			kTheLocV,		200 },// D2 p
	{ kTheSprite,	"locZ",			kTheLocZ,		700 },//						D7 p
	{ kTheSprite,	"member",		kTheMember,		500 },//					D5 p
	{ kTheSprite,	"memberNum",	kTheMemberNum,	500 },//					D5 p
	{ kTheSprite,	"moveableSprite",kTheMoveableSprite,400 },//			D4 p
	{ kTheSprite,	"mostRecentCuePoint",kTheMostRecentCuePoint,600 },//			D6 p
	{ kTheSprite,	"name",			kTheName,		600 },//						D6 p
	{ kTheSprite,	"pattern",		kThePattern,	200 },// D2 p
	{ kTheSprite,	"puppet",		kThePuppet,		200 },// D2 p
	{ kTheSprite,	"quad",			kTheQuad,		700 },//							D7 p
	{ kTheSprite,	"rect",			kTheRect,		400 },//				D4 p ???
	{ kTheSprite,	"right",		kTheRight,		200 },// D2 p
	{ kTheSprite,	"rotation",		kTheRotation,	700 },//						D7 p
	{ kTheSprite,	"scoreColor",	kTheScoreColor,	400 },//				D4 p
	{ kTheSprite,	"scriptInstanceList",kTheScriptInstanceList,600 },//			D6 p
	{ kTheSprite,	"scriptNum",	kTheScriptNum,	400 },//				D4 p
	{ kTheSprite,	"skew",			kTheSkew,		700 },//							D7 p
	{ kTheSprite,	"stretch",		kTheStretch,	200 },// D2 p
	{ kTheSprite,	"top",			kTheTop,		200 },// D2 p
	{ kTheSprite,	"trails",		kTheTrails,		300 },//		D3.1 p
	{ kTheSprite,	"tweened",		kTheTweened,	600 },//						D6 p
	{ kTheSprite,	"type",			kTheType,		200 },// D2 p
	{ kTheSprite,	"visibility",	kTheVisibility,	300 },//		D3.1 p
	{ kTheSprite,	"visible",		kTheVisible,	400 },//				D4 p
	{ kTheSprite,	"width",		kTheWidth,		200 },// D2 p

	// Cast library fields
	{ kTheCastLib,	"fileName",		kTheFileName,	500 },//					D5 p
	{ kTheCastLib,	"name",			kTheName,		500 },//					D5 p
	{ kTheCastLib,	"number",		kTheNumber,		500 },//					D5 p
	{ kTheCastLib,	"preLoadMode",	kThePreLoadMode,500 },//					D5 p
	{ kTheCastLib,	"selection",	kTheSelectionField,500 },//					D5 p

	// Common cast fields
	{ kTheCast,		"antiAlias",	kTheAntiAlias,	500 },//					D5 p (?), documented in D7
	{ kTheCast,		"backColor",	kTheBackColor,	400 },//				D4 p
	{ kTheCast,		"castLibNum",	kTheCastLibNum,	500 },// 					D5 p
	{ kTheCast,		"castType",		kTheCastType,	400 },//				D4 p
	{ kTheCast,		"cuePointNames",kTheCuePointNames,600 },//						D6 p
	{ kTheCast,		"cuePointTimes",kTheCuePointTimes,600 },//						D6 p
	{ kTheCast,		"filename",		kTheFileName,	400 },//				D4 p
	{ kTheCast,		"foreColor",	kTheForeColor,	400 },//				D4 p
	{ kTheCast,		"color",		kTheColor,		700 },//							D7 p
	{ kTheCast,		"height",		kTheHeight,		400 },//				D4 p
	{ kTheCast,		"loaded",		kTheLoaded,		400 },//				D4 p
	{ kTheCast,		"media",		kTheMedia,		500 },//					D5 p
	{ kTheCast,		"mediaReady",	kTheMediaReady,	600 },//						D6 p
	{ kTheCast,		"memberNum",	kTheMemberNum,	500 },//					D5 p
	{ kTheCast,		"modified",		kTheModified,	400 },//				D4 p
	{ kTheCast,		"name",			kTheName,		300 },//		D3 p
	{ kTheCast,		"number",		kTheNumber,		300 },//		D3 p
	{ kTheCast,		"rect",			kTheRect,		400 },//				D4 p
	{ kTheCast,		"purgePriority",kThePurgePriority,400 },//				D4 p // 0 Never purge, 1 Purge Last, 2 Purge next, 2 Purge normal
	{ kTheCast,		"scriptText",	kTheScriptText,	400 },//				D4 p
	{ kTheCast,		"size",			kTheSize,		300 },//		D3.1 p
	{ kTheCast,		"type",			kTheType,		500 },//					D5 p
	{ kTheCast,		"width",		kTheWidth,		400 },//				D4 p

	// Digital video fields
	{ kTheCast,		"center",		kTheCenter,		400 },//				D4 p
	{ kTheCast,		"controller",	kTheController,	300 },//		D3.1 p
	{ kTheCast,		"crop",			kTheCrop,		400 },//				D4 p
	{ kTheCast,		"digitalVideoType",kTheDigitalVideoType,500 },//			D5 p
	{ kTheCast,		"directToStage",kTheDirectToStage,300 },//		D3.1 p
	{ kTheCast,		"duration",		kTheDuration,	300 },//		D3.1 p
	{ kTheCast,		"frameRate",	kTheFrameRate,	400 },//				D4 p
	{ kTheCast,		"loop",			kTheLoop,		300 },//		D3.1 p
	{ kTheSprite,	"mRate",		kTheMovieRate,	600 },//					QuickTime 3 Xtra p
	{ kTheSprite,	"mTime",		kTheMovieTime,	600 },//					QuickTime 3 Xtra p
	{ kTheSprite,	"movieRate",	kTheMovieRate,	300 },//		D3.1 P
	{ kTheSprite,	"movieTime",	kTheMovieTime,	300 },//		D3.1 P
	{ kTheCast,		"pausedAtStart",kThePausedAtStart,400 },//				D4 p
	{ kTheCast,		"preLoad",		kThePreLoad,	300 },//		D3.1 p
	{ kTheCast,		"scale",		kTheScale,		700 },//							D7 p
	{ kTheCast,		"sound",		kTheSound,		300 },//		D3.1 p // 0-1 off-on
	{ kTheSprite,	"startTime",	kTheStartTime,	300 },//		D3.1 p
	{ kTheSprite,	"stopTime",		kTheStopTime,	300 },//		D3.1 p
	{ kTheCast,		"timeScale",	kTheTimeScale,	500 },//					D5 p
	{ kTheSprite,	"trackNextKeyTime",	kTheTrackNextKeyTime, 500 },//			D5 p
	{ kTheSprite,	"trackNextSampleTime",	kTheTrackNextSampleTime, 500 },//	D5 p
	{ kTheSprite,	"trackPreviousKeyTime",	kTheTrackPreviousKeyTime, 500 },//	D5 p
	{ kTheSprite,	"trackPreviousSampleTime",	kTheTrackPreviousKeyTime, 500 },//D5 p
	{ kTheSprite,	"trackText",	kTheTrackText, 500 },//						D5 p
	{ kTheCast,		"video",		kTheVideo,		400 },//				D4 p
	{ kTheSprite,	"volume",		kTheVolume,		300 },//		D3.1 p
	// track, scontains track type, seems to be unused
	// tracks, number of track, seems to be unused

	// Movie fields
	{ kTheCast,		"scriptsEnabled",	kTheScriptsEnabled,	500 },//			D5 p

	// Bitmap fields
	{ kTheCast,		"depth",		kTheDepth,		400 },//				D4 p
	{ kTheCast,		"regPoint",		kTheRegPoint,	400 },//				D4 p
	{ kTheCast,		"palette",		kThePalette,	400 },//				D4 p
	{ kTheCast,		"paletteRef",	kThePaletteRef,	500 },//				D4 p
	{ kTheCast,		"picture",		kThePicture,	300 },//		D3 p
	{ kTheCast,		"image",		kTheImage,		800 },//								D8 p
	{ kTheCast,		"useAlpha",		kTheUseAlpha,	700 },//							D7 p
	{ kTheCast,		"alphaThreshold",	kTheAlphaThreshold,	700 },//				D7 p

	// TextCastMember fields
	{ kTheCast,		"alignment",	kTheTextAlign,	500 },//					D5 p
	{ kTheCast,		"autoTab",		kTheAutoTab,	500 },//					D5 p
	{ kTheCast,		"border",		kTheBorder,		500 },//					D5 p
	{ kTheCast,		"boxDropShadow",kTheBoxDropShadow,	500 },//				D5 p
	{ kTheCast,		"boxType",		kTheBoxType,	500 },//					D5 p
	{ kTheCast,		"dropShadow",	kTheDropShadow,	500 },//					D5 p
	{ kTheCast,		"editable",		kTheEditable,	500 },//					D5 p
	{ kTheCast,		"font",			kTheTextFont,	500 },//					D5 p
	{ kTheCast,		"fontSize",		kTheTextSize,	500 },//					D5 p
	{ kTheCast,		"fontStyle",	kTheTextStyle,	500 },//					D5 p
	{ kTheCast,		"lineCount",	kTheLineCount,	500 },//					D5 p
	{ kTheCast,		"lineHeight",	kTheTextHeight,	500 },//					D5 p
	{ kTheCast,		"hilite",		kTheHilite,		200 },// D2 p
	{ kTheCast,		"margin",		kTheMargin,		500 },//					D5 p
	{ kTheCast,		"pageHeight",	kThePageHeight,	500 },//					D5 p
	{ kTheCast,		"text",			kTheText,		200 },// D2 p
	{ kTheCast,		"textAlign",	kTheTextAlign,	300 },//		D3 p
	{ kTheCast,		"textFont",		kTheTextFont,	300 },//		D3 p
	{ kTheCast,		"textHeight",	kTheTextHeight,	300 },//		D3 p
	{ kTheCast,		"textSize",		kTheTextSize,	300 },//		D3 p
	{ kTheCast,		"textStyle",	kTheTextStyle,	300 },//		D3 p
	{ kTheCast,		"scrollTop",	kTheScrollTop,  500 },//					D5 p
	{ kTheCast,		"wordWrap",		kTheWordWrap,	500 },//					D5 p

	// ButtonCastMember fields
	{ kTheCast,		"buttonType",	kTheButtonType,	500 },//					D5 p

	// ScriptCastMember fields
	{ kTheCast,		"scriptType",	kTheScriptType,	500 },//					D5 p

	// ShapeCastMember fields
	{ kTheCast,		"filled",		kTheFilled,		500 },//					D5 p
	{ kTheCast,		"lineDirection",kTheLineDirection,700 },//							D7 p
	{ kTheCast,		"lineSize",		kTheLineSize,	500 },//					D5 p
	{ kTheCast,		"pattern",		kThePattern,	500 },//					D5 p
	{ kTheCast,		"shapeType",	kTheShapeType,	500 },//					D5 p

	// SoundCastMember fields
	{ kTheCast,		"channelCount",	kTheChannelCount,500 },//					D5 p
	{ kTheCast,		"sampleRate",	kTheSampleRate,	500 },//					D5 p
	{ kTheCast,		"sampleSize",	kTheSampleSize,	500 },//					D5 p

	// TransitionCastMember fields
	{ kTheCast,		"changeArea",	kTheChangeArea,	500 },//					D5 p
	{ kTheCast,		"chunkSize",	kTheChunkSize,	500 },//					D5 p
	{ kTheCast,		"transitionType",kTheTransitionType,500 },//				D5 p

	// XtrasCastMember fields
	{ kTheCast,		"interface",	kTheInterface,	500 },//					D5 p
	{ kTheCast,		"mediaBusy",	kTheMediaBusy,	600 },//						D6 p

	// Behavior (me) fields
	{ kTheCast,		"spriteNum",	kTheSpriteNum,	600 },//						D6 p

	// Field fields
	{ kTheField,	"alignment",	kTheTextAlign,	500 },//					D5 p
	{ kTheField,	"font",			kTheTextFont,	500 },//					D5 p
	{ kTheField,	"fontSize",		kTheTextSize,	500 },//					D5 p
	{ kTheField,	"fontStyle",	kTheTextStyle,	500 },//					D5 p
	{ kTheField,	"foreColor",	kTheForeColor,	400 },//				D4 p
	{ kTheField,	"hilite",		kTheHilite,		200 },// D2 p
	{ kTheField,	"lineHeight",	kTheTextHeight,	500 },//					D5 p
	{ kTheField,	"name",			kTheName,		300 },//		D3 p
	{ kTheField,	"text",			kTheText,		200 },// D2 p
	{ kTheField,	"textAlign",	kTheTextAlign,	300 },//		D3 p
	{ kTheField,	"textFont",		kTheTextFont,	300 },//		D3 p
	{ kTheField,	"textHeight",	kTheTextHeight,	300 },//		D3 p
	{ kTheField,	"textSize",		kTheTextSize,	300 },//		D3 p
	{ kTheField,	"textStyle",	kTheTextStyle,	300 },//		D3 p

	// Chunk fields
	{ kTheChunk,	"font",			kTheTextFont,	500 },//					D5 p
	{ kTheChunk,	"fontSize",		kTheTextSize,	500 },//					D5 p
	{ kTheChunk,	"fontStyle",	kTheTextStyle,	500 },//					D5 p
	{ kTheChunk,	"foreColor",	kTheForeColor,	400 },//				D4 p
	{ kTheChunk,	"lineHeight",	kTheTextHeight,	500 },//					D5 p
	{ kTheChunk,	"textFont",		kTheTextFont,	300 },//		D3 p
	{ kTheChunk,	"textHeight",	kTheTextHeight,	300 },//		D3 p
	{ kTheChunk,	"textSize",		kTheTextSize,	300 },//		D3 p
	{ kTheChunk,	"textStyle",	kTheTextStyle,	300 },//		D3 p

	{ kTheWindow,	"drawRect",		kTheDrawRect,	400 },//				D4 p
	{ kTheWindow,	"image",		kTheImage,		800 },//								D8 p
	{ kTheWindow,	"fileName",		kTheFileName,	400 },//				D4 p
	{ kTheWindow,	"modal",		kTheModal,		400 },//				D4 p
	{ kTheWindow,	"rect",			kTheRect,		400 },//				D4 p
	{ kTheWindow,	"title",		kTheTitle,		400 },//				D4 p
	{ kTheWindow,	"titleVisible",	kTheTitleVisible,400 },//				D4 p
	{ kTheWindow,	"sourceRect",	kTheSourceRect,	400 },//				D4 p
	{ kTheWindow,	"visible",		kTheVisible,	400 },//				D4 p
	{ kTheWindow,	"windowType",	kTheWindowType,	400 },//				D4 p

	{ kTheMenuItem,	"checkmark",	kTheCheckMark,	300 },//		D3 p
	{ kTheMenuItem, "enabled",		kTheEnabled,	300 },//		D3 p
	{ kTheMenuItem, "name",			kTheName,		300 },//		D3 p
	{ kTheMenuItem, "script",		kTheScript,		300 },//		D3 p
	{ kTheMenuItems,"number",		kTheNumber,		300 },//		D3 p 			// number of menuitems of menu <xx>

	{ kTheMenu,		"name",			kTheName,		300 },//		D3 p

	{ kTheCastMembers,	"number",	kTheNumber,		300 },// 		D3 p

	{ kTheCastLibs,		"number",	kTheNumber,		500 },//					D5 p

	{ kTheDate,		"short",		kTheShort,		300 },//		D3 f
	{ kTheDate,		"long",			kTheLong,		300 },//		D3 f
	{ kTheDate,		"abbreviated",	kTheAbbr,		300 },//		D3 f
	{ kTheDate,		"abbrev",		kTheAbbr,		300 },//		D3 f
	{ kTheDate,		"abbr",			kTheAbbr,		300 },//		D3 f
	{ kTheTime,		"short",		kTheShort,		300 },//		D3 f
	{ kTheTime,		"long",			kTheLong,		300 },//		D3 f
	{ kTheTime,		"abbreviated",	kTheAbbr,		300 },//		D3 f
	{ kTheTime,		"abbrev",		kTheAbbr,		300 },//		D3 f
	{ kTheTime,		"abbr",			kTheAbbr,		300 },//		D3 f

	{ kTheSoundEntity,"volume",		kTheVolume,		300 },//		D3 p

	{ kTheNOEntity, nullptr, kTheNOField, 0 }
};

void Lingo::initTheEntities() {
	_objectEntityId = kTheObject;

	const TheEntity *e = entities;
	_entityNames.resize(kTheMaxTheEntityType);

	while (e->entity != kTheNOEntity) {
		if (e->version <= MAX<int>(_vm->getVersion(), 200)) {
			_theEntities[e->name] = e;

			_entityNames[e->entity] = e->name;
		}

		e++;
	}

	const TheEntityField *f = fields;
	_fieldNames.resize(kTheMaxTheFieldType);

	while (f->entity != kTheNOEntity) {
		if (f->version <= MAX<int>(_vm->getVersion(), 200)) {
			_theEntityFields[Common::String::format("%d%s", f->entity, f->name)] = f;

			_fieldNames[f->field] = f->name;
		}

		// Store all fields for kTheObject
		_theEntityFields[Common::String::format("%d%s", _objectEntityId, f->name)] = f;

		f++;
	}
}

void Lingo::cleanUpTheEntities() {
	_entityNames.clear();
	_fieldNames.clear();
}

const char *Lingo::entity2str(int id) {
	static char buf[20];

	if (id && id < kTheMaxTheEntityType && !_entityNames[id].empty())
		return _entityNames[id].c_str();

	snprintf(buf, 19, "#%d", id);

	return (const char *)buf;
}
const char *Lingo::field2str(int id) {
	static char buf[20];

	if (id && id < kTheMaxTheFieldType && !_fieldNames[id].empty())
		return _fieldNames[id].c_str();

	snprintf(buf, 19, "#%d", id);

	return (const char *)buf;
}

#define getTheEntitySTUB(entity) \
	warning("Lingo::getTheEntity(): Unprocessed getting entity %s", entity2str(entity));

Datum Lingo::getTheEntity(int entity, Datum &id, int field) {
	debugC(3, kDebugLingoThe, "Lingo::getTheEntity(%s, %s, %s)", entity2str(entity), id.asString(true).c_str(), field2str(field));
	debugC(3, kDebugLingoExec, "Lingo::getTheEntity(%s, %s, %s)", entity2str(entity), id.asString(true).c_str(), field2str(field));

	Datum d;
	Movie *movie = _vm->getCurrentMovie();

	if (!movie) {
		warning("Lingo::getTheEntity(): Movie is missing");
		d.type = VOID;

		return d;
	}

	g_debugger->entityReadHook(entity, field);

	LingoArchive *mainArchive = movie->getMainLingoArch();
	Score *score = movie->getScore();

	switch (entity) {
	case kTheActiveWindow:
		{
			Window *win = (Window *)g_director->_wm->getWindow(g_director->_wm->getActiveWindow());
			if (g_director->_wm->getActiveWindow() == -1)
				win = g_director->getStage();
			if (win) {
				d = Datum(win);
			} else {
				d.type = VOID;
			}
		}
		break;
	case kTheActorList:
		d = *g_director->getCurrentWindow()->_actorList;
		break;
	case kTheAlertHook:
		d = _alertHook;
		break;
	case kTheApplicationName:
	case kTheApplicationPath: {
		// The projector's file name, and the folder it is in with a
		// trailing separator
		const char sep = g_director->_dirSeparator;
		Common::String exe = g_director->getRawEXEName();
		size_t pos = exe.findLastOf(sep);
		if (entity == kTheApplicationName) {
			d = (pos == Common::String::npos) ? exe : exe.substr(pos + 1);
		} else {
			d = Common::String(g_director->getPlatform() == Common::kPlatformWindows ? "C:\\" : "@:");
			if (pos != Common::String::npos)
				*d.u.s += exe.substr(0, pos + 1);
		}
		break;
	}
	case kTheBeepOn:
		d = (int)movie->_isBeepOn;
		break;
	case kTheButtonStyle:
		d = (int)(g_director->_wm->_mode & Graphics::kWMModeButtonDialogStyle);
		break;
	case kTheCast:
		d = getTheCast(id, field);
		break;
	case kTheCastLibs: // D5
		d = getCastLibsNum();
		break;
	case kTheCastMembers:
		{
			uint16 castLibID = 0;
			if (g_director->getVersion() >= 500) {
				LB::b_castLib(1);
				castLibID = (uint16)g_lingo->pop().u.i;
				// "the number of members" without a castLib is compiled
				// with castLib 0 and counts the first cast (real 8.5)
				if (castLibID == 0)
					castLibID = DEFAULT_CAST_LIB;
			}
			d = getMembersNum(castLibID);
		}
		break;
	case kTheCenterStage:
		d = g_director->_centerStage;
		break;
	case kTheCheckBoxAccess:
		d = movie->_checkBoxAccess;
		break;
	case kTheCheckBoxType:
		d = movie->_checkBoxType;
		break;
	case kTheChunk:
		d = getTheChunk(id, field);
		break;
	case kTheClickLoc:
		d.u.farr = new FArray;

		if (movie->_linkedMember) {
			// A linked movie keeps no click position of its own: real
			// Director 8.5 gives the window origin in the linked movie's
			// coordinates (T_LNKM03)
			Common::Point pos = movie->_linkedMember->hostToLinked(movie->_lastClickPos);
			d.u.farr->arr.push_back(pos.x);
			d.u.farr->arr.push_back(pos.y);
		} else {
			d.u.farr->arr.push_back(movie->_lastClickPos.x);
			d.u.farr->arr.push_back(movie->_lastClickPos.y);
		}
		d.type = POINT;
		break;
	case kTheClickOn:
		// Even in D4, `the clickOn` uses the old "active" sprite instead of mouse sprite.
		d = (int)(movie->_parentMovie ? movie->_parentMovie : movie)->_lastClickedSpriteId;
		break;
	case kTheColorDepth:
		// bpp. 1, 2, 4, 8, 32
		d = _vm->_colorDepth;
		break;
	case kTheColorQD:
		d = 1;
		break;
	case kTheCommandDown:
		if (g_director->getPlatform() == Common::kPlatformWindows)
			d = (_vm->_keyFlags & Common::KBD_CTRL) ? 1 : 0;
		else
			d = (_vm->_keyFlags & Common::KBD_META) ? 1 : 0;
		break;
	case kTheControlDown:
		d = (_vm->_keyFlags & Common::KBD_CTRL) ? 1 : 0;
		break;
	case kTheCpuHogTicks:
		// Mac-onlym specifies how often Director yeilds to other applications.
		// Default is 20 ticks (1/3 second)
		d = 20;
		break;
	case kTheCurrentSpriteNum:
		d = (int)movie->_currentSpriteNum;
		break;
	case kTheDate:
		d = getTheDate(field);
		break;
	case kTheEnvironment:
		d = getTheEnvironment();
		break;
	case kTheSystemDate:
		d = getTheSystemDate();
		break;
	case kTheDeskTopRectList:
		d = getTheDeskTopRectList();
		break;
	case kTheDigitalVideoTimeScale:
		d = score->_currentDigitalVideoTimeScale;
		break;
	case kTheDoubleClick:
		// Always measured against the last two clicks.
		// 25 ticks seems to be the threshold for a double click.
		d = (movie->_lastClickTime - movie->_lastClickTime2) <= 25 ? 1 : 0;
		break;
	case kTheEmulateMultiButtonMouse:
		d = g_director->_emulateMultiButtonMouse ? 1 : 0;
		break;
	case kTheExitLock:
		d = g_lingo->_exitLock;
		break;
	case kTheField:
		d = getTheField(id, field);
		break;
	case kTheFixStageSize:
		d = (int)g_director->_fixStageSize;
		break;
	case kTheFloatPrecision:
		d = _floatPrecision;
		break;
	case kTheFrame:
		d = (int)score->getCurrentFrameNum();
		break;
	case kTheFrameLabel:
		d.type = STRING;
		d.u.s = new Common::String(score->getFrameLabel(score->getCurrentFrameNum()));
		break;
	case kTheFramePalette:
		if (score->_framePaletteHold != Score::kNotHeld)
			d = score->_heldFramePalette.toMultiplex();
		else
			d = score->getCurrentPalette().toMultiplex();
		break;
	case kTheFrameScript:
		d = score->_currentFrame->_mainChannels.actionId.toMultiplex();
		break;
	case kTheFrameSound1:
		d = score->_currentFrame->_mainChannels.sound1.toMultiplex();
		break;
	case kTheFrameSound2:
		d = score->_currentFrame->_mainChannels.sound2.toMultiplex();
		break;
	case kTheFrameTempo:
		d = score->_currentFrameRate;
		break;
	case kTheFrameTransition:
		d = score->_currentFrame->_mainChannels.trans.toMultiplex();
		break;
	case kTheFreeBlock:
	case kTheFreeBytes:
		{
			// Let's have 32 Mbytes, and what Lingo has unloaded on top of that,
			// so that movies showing the number see it change
			int freeBytes = 32 * 1024 * 1024;
			for (auto &cast : *movie->getCasts()) {
				if (!cast._value->_loadedCast)
					continue;
				for (auto &member : *cast._value->_loadedCast) {
					if (member._value && member._value->isUnloaded())
						freeBytes += member._value->getField(kTheSize).asInt();
				}
			}
			d = freeBytes;
		}
		break;
	case kTheFullColorPermit:
		d = 1;					// We always allow it in ScummVM
		break;
	case kTheImageDirect:
		d = 1;					// We always allow it in ScummVM
		break;
	case kTheItemDelimiter:
		{
			Common::U32String ch(g_lingo->_itemDelimiter);
			d.type = STRING;
			d.u.s = new Common::String(ch, Common::kUtf8);
		}
		break;
	case kTheKey:
		if (_vm->_key < 0x80) {
			d = Common::String::format("%c", (char)_vm->_key);
		} else {
			d = Common::String();
		}
		break;
	case kTheKeyboardFocusSprite:
		d = score->getKeyboardFocusSprite();
		break;
	case kTheKeyCode:
		d = _vm->_keyCode;
		break;
	case kTheKeyDownScript:
		d.type = STRING;
		if (mainArchive->primaryEventHandlers.contains(kEventKeyDown))
			d.u.s = new Common::String(mainArchive->primaryEventHandlers[kEventKeyDown]);
		else
			d.u.s = new Common::String();
		break;
	case kTheKeyPressed:
		{
			Common::U32String buf;
			// Empty until a key has been pressed
			if (_vm->_key)
				buf.insertChar(_vm->_key, 0);
			d = buf.encode();
		}
		break;
	case kTheKeyUpScript:
		d.type = STRING;
		if (mainArchive->primaryEventHandlers.contains(kEventKeyUp))
			d.u.s = new Common::String(mainArchive->primaryEventHandlers[kEventKeyUp]);
		else
			d.u.s = new Common::String();
		break;
	case kTheLabelList:
		d.type = STRING;
		d.u.s = score->getLabelList();
		break;
	case kTheLastClick:
		d = (int)(_vm->getMacTicks() - movie->_lastClickTime);
		break;
	case kTheLastEvent:
		d = (int)(_vm->getMacTicks() - movie->_lastEventTime);
		break;
	case kTheLastChannel:
		d = score->_numChannelsDisplayed;
		break;
	case kTheLastFrame:
		// getFramesNum() is one past the last frame
		d = (int)score->getFramesNum() - 1;
		break;
	case kTheLastKey:
		d = (int)(_vm->getMacTicks() - movie->_lastKeyTime);
		break;
	case kTheLastRoll:
		d = (int)(_vm->getMacTicks() - movie->_lastRollTime);
		break;
	case kTheMachineType:
		// These are actually coming from Gestalt machineType
		//
		// 1 - Macintosh 512Ke			D2
		// 2 - Macintosh Plus			D2
		// 3 - Macintosh SE				D2
		// 4 - Macintosh II				D2
		// 5 - Macintosh IIx			D2
		// 6 - Macintosh IIcx			D2
		// 7 - Macintosh SE/30			D2
		// 8 - Macintosh Portable		D2
		// 9 - Macintosh IIci			D2
		// 11 - Macintosh IIfx			D3
		// 15 - Macintosh Classic		D3
		// 16 - Macintosh IIsi			D3
		// 17 - Macintosh LC			D3
		// 18 - Macintosh Quadra 900	D3
		// 19 - PowerBook 170			D3
		// 20 - Macintosh Quadra 700	D3
		// 21 - Classic II				D3
		// 22 - PowerBook 100			D3
		// 23 - PowerBook 140			D3
		// 24 - Macintosh Quadra 950	D4
		// 25 - PowerBook Duo 210		D4
		// 27 - Macintosh LCIII			D4
		// 28 - Macintosh Centris 650	D4
		// 30 - PowerBook Duo 230		D4
		// 31 - PowerBook 180			D4
		// 32 - PowerBook 160			D4
		// 33 - Macintosh Quadra 800	D4
		// 35 - Macintosh LC II			D4
		// 42 - Macintosh IIvi			D4
		// 45 - Power Macintosh 7100/70	D5
		// 46 - Macintosh IIvx			D4
		// 47 - Macintosh Color Classic	D4
		// 48 - PowerBook 165c			D4
		// 50 - Macintosh Centris 610	D4
		// 52 - PowerBook 145			D4
		// 53 - PowerComputing 8100/100	D5
		// 70 - PowerBook 540C			D6 // "Director 6 Demystified" p.818
		// 73 - Power Macintosh 6100/60	D5
		// 76 - Macintosh Quadra 840av	D4
		// 256 - IBM PC-type machine	D3
		d = _vm->_machineType;
		break;
	case kTheMaxInteger:
		d = 2147483647; // (2^31)-1 [max 32bit signed integer]
		break;
	case kTheMemorySize:
		d = 32 * 1024 * 1024;	// Let's have 32 Mbytes
		break;
	case kTheMenu:
		if (!g_director->_wm->getMenu()) {
			warning("Lingo::getTheEntity(): Menu does not exist!");
			break;
		}

		d.type = STRING;
		Graphics::MacMenuItem *menuRef;
		menuRef = nullptr;

		if (id.u.menu->menuIdNum == -1) {
			menuRef = g_director->_wm->getMenu()->getMenuItem(*id.u.menu->menuIdStr);
		} else {
			menuRef = g_director->_wm->getMenu()->getMenuItem(id.u.menu->menuIdNum - 1);
		}
		d.u.s = new Common::String();
		*d.u.s = g_director->_wm->getMenu()->getName(menuRef);
		break;
	case kTheMenuItem:
		if (!g_director->_wm->getMenu()) {
			warning("Lingo::getTheEntity(): Menu does not exist!");
			break;
		}
		Graphics::MacMenuItem *menu, *menuItem;
		menu = nullptr, menuItem = nullptr;

		if (id.u.menu->menuIdNum == -1) {
			menu = g_director->_wm->getMenu()->getMenuItem(*id.u.menu->menuIdStr);
		} else {
			menu = g_director->_wm->getMenu()->getMenuItem(id.u.menu->menuIdNum - 1);
		}
		if (id.u.menu->menuItemIdNum == -1) {
			menuItem = g_director->_wm->getMenu()->getSubMenuItem(menu, *id.u.menu->menuItemIdStr);
		} else {
			menuItem = g_director->_wm->getMenu()->getSubMenuItem(menu, id.u.menu->menuItemIdNum - 1);
		}

		switch (field) {
		case kTheCheckMark:
			d = g_director->_wm->getMenuItemCheckMark(menuItem);
			break;
		case kTheEnabled:
			d = g_director->_wm->getMenuItemEnabled(menuItem);
			break;
		case kTheName:
			d.type = STRING;
			d.u.s = new Common::String;
			*(d.u.s) = g_director->_wm->getMenuItemName(menuItem);
			break;
		case kTheScript:
			d = Datum(_menuScripts.getValOrDefault(g_director->_wm->getMenuItemAction(menuItem)));
			break;
		default:
			warning("Lingo::getTheEntity(): Unprocessed setting field \"%s\" of entity %s", field2str(field), entity2str(entity));
			break;
		}
		break;
	case kTheMenuItems:
		d = getMenuItemsNum(id);
		break;
	case kTheMenus:
		d = getMenuNum();
		break;
	case kTheMouseCast:
		{
			// Real D4 (T_ROLL01) answers -1 over no sprite, honours the
			// matte, and still finds a sprite whose visible is off. Real D5
			// skips such a sprite (T_ROLL01 in D5-unit).
			Common::Point pos = g_director->getCurrentWindow()->getMousePos();
			uint16 spriteId = score->getSpriteIDFromPos(pos,
				g_director->getVersion() >= 400 && g_director->getVersion() < 500);
			if (spriteId) {
				// D5 gives the number the castNum of the sprite gives: a
				// member of another castLib is multiplexed, or keeps its old
				// shared cast number in a movie updated from D4 (T_ROLL01 in D5-unit)
				CastMemberID castId = score->getSpriteById(spriteId)->_castId;
				int legacy = g_director->getVersion() >= 500 ? movie->legacyMemberNumber(castId) : 0;
				d = legacy > 0 ? legacy : castId.toMultiplex();
			} else {
				d = -1;
			}
		}
		break;
	case kTheMouseChar:
		{
			// maybe a better handling is iterate channels and check the text sprite that enclose the cursor
			Common::Point pos = g_director->getCurrentWindow()->getMousePos();
			uint16 spriteId = score->getSpriteIDFromPos(pos);
			Channel *ch = score->getChannelById(spriteId);
			d = ch->getMouseChar(pos.x, pos.y);
		}
		break;
	case kTheMouseDown:
		if (Director::DT::isMouseInputIgnored()) {
			d = 0;
		} else {
			d = g_system->getEventManager()->getButtonState() & (1 << Common::MOUSE_BUTTON_LEFT | 1 << Common::MOUSE_BUTTON_RIGHT) ? 1 : 0;
		}
		break;
	case kTheMouseDownScript:
		d.type = STRING;
		if (mainArchive->primaryEventHandlers.contains(kEventMouseDown))
			d.u.s = new Common::String(mainArchive->primaryEventHandlers[kEventMouseDown]);
		else
			d.u.s = new Common::String();
		break;
	case kTheMouseH:
		d = movie->fromHostPoint(g_director->getCurrentWindow()->getMousePos()).x;
		break;
	case kTheMouseLoc:
		d = Datum(movie->fromHostPoint(g_director->getCurrentWindow()->getMousePos()));
		break;
	case kTheMouseItem:
		{
			Common::Point pos = g_director->getCurrentWindow()->getMousePos();
			uint16 spriteId = score->getSpriteIDFromPos(pos);
			Channel *ch = score->getChannelById(spriteId);
			d = ch->getMouseItem(pos.x, pos.y);
		}
		break;
	case kTheMouseLine:
		{
			Common::Point pos = g_director->getCurrentWindow()->getMousePos();
			uint16 spriteId = score->getSpriteIDFromPos(pos);
			Channel *ch = score->getChannelById(spriteId);
			d = ch->getMouseLine(pos.x, pos.y);
		}
		break;
	case kTheMouseMember:
		{
			Common::Point pos = g_director->getCurrentWindow()->getMousePos();
			uint16 spriteId = score->getSpriteIDFromPos(pos);
			if (spriteId) {
				// A member reference, as member() and the other member
				// properties take it (Mumin's language menu)
				d = Datum(score->getSpriteById(spriteId)->_castId);
			} else {
				d = getVoid();
			}
		}
		break;
	case kTheMouseUp:
		if (Director::DT::isMouseInputIgnored()) {
			d = 1;
		} else {
			d = g_system->getEventManager()->getButtonState() & (1 << Common::MOUSE_BUTTON_LEFT | 1 << Common::MOUSE_BUTTON_RIGHT) ? 0 : 1;
		}
		break;
	case kTheMouseUpScript:
		d.type = STRING;
		if (mainArchive->primaryEventHandlers.contains(kEventMouseUp))
			d.u.s = new Common::String(mainArchive->primaryEventHandlers[kEventMouseUp]);
		else
			d.u.s = new Common::String();
		break;
	case kTheMouseV:
		d = movie->fromHostPoint(g_director->getCurrentWindow()->getMousePos()).y;
		break;
	case kTheMouseWord:
		{
			// same issue as MouseChar, check MouseChar above
			Common::Point pos = g_director->getCurrentWindow()->getMousePos();
			uint16 spriteId = score->getSpriteIDFromPos(pos);
			Channel *ch = score->getChannelById(spriteId);
			d = ch->getMouseWord(pos.x, pos.y);
		}
		break;
	case kTheMovie:
	case kTheMovieName:
		d.type = STRING;
		d.u.s = new Common::String(movie->getMacName());
		break;
	case kTheMovieFileFreeSize:
		d = 0;	// Let's pretend the movie is compactified
		break;
	case kTheMovieFileSize:
		d = (int)movie->getArchive()->getFileSize();
		break;
	case kTheMoviePath:
	case kThePathName:
		d.type = STRING;
		d.u.s = new Common::String(_vm->getCurrentAbsolutePath());
		break;
	case kTheMultiSound:
		// We always support multiple sound channels!
		d = 1;
		break;
	case kTheNetThrottleTicks:
		// This is default in Mac Director.
		// Specifies the frequency of servicing to a network
		d = 15;
		break;
	case kTheOptionDown:
		d = (_vm->_keyFlags & Common::KBD_ALT) ? 1 : 0;
		break;
	case kTheOrganizationName:
		d = Common::String("ScummVM Team");
		break;
	case kTheParamCount:
		d = g_lingo->_state->callstack[g_lingo->_state->callstack.size() - 1]->paramCount;
		break;
	case kThePauseState:
		d = (int) g_director->getCurrentWindow()->_playbackPaused;
		break;
	case kThePerFrameHook:
		d = _perFrameHook;
		break;
	case kThePlatform:  // D5
		// ScummVM doesn't track different OS versions;
		// for now let's assume every game from D5 onwards was
		// x86-32 or PowerPC.
		if (g_director->getPlatform() == Common::kPlatformWindows) {
			if (g_director->getVersion() >= 500) {
				d = Datum("Windows,32");
			} else {
				d = Datum("Windows,16");
			}
		} else {
			// Macintosh or pippin
			if (g_director->getVersion() >= 500) {
				d = Datum("Macintosh,PowerPC");
			} else {
				d = Datum("Macintosh,68k");
			}
		}
		break;
	case kThePreloadEventAbort:
		d = g_lingo->_preLoadEventAbort;
		break;
	case kThePreLoadRAM:
		d = 0;		// We always have unlimited RAM
		break;
	case kThePi:
		d = M_PI;
		break;
	case kTheProductName:
		d = Common::String("Director");
		break;
	case kTheProductVersion:
		d = Common::String::format("%d.%d.%d",
				g_director->getVersion() / 100, (g_director->getVersion() / 10) % 10, g_director->getVersion() % 10);
		break;
	case kTheQuickTimePresent:
		// QuickTime is always present for ScummVM
		d = 1;
		break;
	case kTheRandomSeed:
		d = (int)g_director->_rnd.getSeed();
		break;
	case kTheResult:
		d = g_lingo->_theResult;
		break;
	case kTheRightMouseDown:
		if (Director::DT::isMouseInputIgnored()) {
			d = 0;
		} else {
			d = g_system->getEventManager()->getButtonState() & (1 << Common::MOUSE_BUTTON_RIGHT) ? 1 : 0;
		}
		break;
	case kTheRightMouseUp:
		if (Director::DT::isMouseInputIgnored()) {
			d = 1;
		} else {
			d = g_system->getEventManager()->getButtonState() & (1 << Common::MOUSE_BUTTON_RIGHT) ? 0 : 1;
		}
		break;
	case kTheRollOver:
		d = score->getSpriteIDFromPos(g_director->getCurrentWindow()->getMousePos());
		break;
	case kTheRomanLingo:
		d = g_lingo->_romanLingo;
		warning("BUILDBOT: the romanLingo is get, value is %d", g_lingo->_romanLingo);
		break;
	case kTheRunMode:
		if (ConfMan.hasKey("director_runMode"))
			d = Datum(ConfMan.get("director_runMode"));
		else {
			d = Datum("Projector");
		}
		break;
	case kTheScummvmVersion:
		d = _vm->getVersion();
		break;
	case kTheSearchCurrentFolder:
		d = (int)g_lingo->_searchCurrentFolder;
		break;
	case kTheSearchPath:
	case kTheSearchPaths:
		d = g_lingo->_searchPath;
		break;
	case kTheSelection:
		if (_vm->getVersion() >= 700) {
			int start, end;
			Common::U32String sel;
			score->getFieldSelection(start, end, &sel);
			d = Datum(Common::convertFromU32String(sel));
			break;
		}
		if (movie->_currentEditableTextChannel) {
			Channel *channel = score->_channels[movie->_currentEditableTextChannel];

			if (channel->_widget) {
				// Keep the returns inside the selection, as Director's
				// own carriage returns, so it compares equal to the
				// same span of the text (The Apartment's "Selecting
				// Text" test selects a sentence that crosses one).
				Graphics::MacText *text = (Graphics::MacText *)channel->_widget;
				bool tracking = text->isTrackingClick();
				Common::U32String sel = tracking ? text->getSelectionBeforeClick() : text->getSelection(false, true);
				for (uint i = 0; i < sel.size(); i++) {
					if (sel[i] == '\n')
						sel.setChar('\r', i);
				}
				d.type = STRING;
				d.u.s = new Common::String(Common::convertFromU32String(sel));
			}
		}
		break;
	case kTheSelEnd:
	case kTheSelStart:
		if (_vm->getVersion() >= 700) {
			int start, end;
			score->getFieldSelection(start, end);
			d = entity == kTheSelStart ? start : end;
			break;
		}
		if (movie->_currentEditableTextChannel) {
			Channel *channel = score->_channels[movie->_currentEditableTextChannel];

			if (channel->_widget) {
				Graphics::MacText *text = (Graphics::MacText *)channel->_widget;
				bool start = entity == kTheSelStart;
				if (text->isTrackingClick())
					d = (int)text->getSelectionIndexBeforeClick(start);
				else
					d = (int)text->getSelectionIndex(start);
			}
		}
		break;
	case kTheSerialNumber:
		d = Common::String("DRW600-01234-56789-01234");
		break;
	case kTheShiftDown:
		d = (_vm->_keyFlags & Common::KBD_SHIFT) ? 1 : 0;
		break;
	case kTheSoundEnabled:
		d = _vm->getCurrentWindow()->getSoundManager()->getSoundEnabled();
		break;
	case kTheSoundEntity:
		{
			switch (field) {
			case kTheVolume:
				d = _vm->getCurrentWindow()->getSoundManager()->getChannelVolume(id.asInt());
				break;
			default:
				warning("Lingo::getTheEntity(): Unprocessed getting field \"%s\" of entity %s", field2str(field), entity2str(entity));
				break;
			}
		}
		break;
	case kTheSoundDevice:
		d = _vm->getCurrentWindow()->getSoundManager()->usesMacroMix() ? Common::String("MacroMix") : _soundDevice;
		break;
	case kTheSoundKeepDevice:
		// System property; for Windows only, prevents the sound driver from unloading
		// and reloading each time a sound needs to play. The default value is TRUE.
		d = 1;
		break;
	case kTheSoundLevel:
		d = _vm->getCurrentWindow()->getSoundManager()->getSoundLevel();
		break;
	case kTheSprite:
		d = getTheSprite(id, field);
		break;
	case kTheStage:
		d = _vm->getStage();
		break;
	case kTheStageBottom:
		d = _vm->getStage()->_window->getInnerDimensions().bottom;
		break;
	case kTheStageColor:
		d = (int)g_director->reverseTransformColor(g_director->getCurrentWindow()->getStageColor());
		break;
	case kTheStageLeft:
		d = _vm->getStage()->_window->getInnerDimensions().left;
		break;
	case kTheStageRight:
		d = _vm->getStage()->_window->getInnerDimensions().right;
		break;
	case kTheStageTop:
		d = _vm->getStage()->_window->getInnerDimensions().top;
		break;
	case kTheStillDown:
		if (Director::DT::isMouseInputIgnored()) {
			d = 0;
		} else {
			// The original calls the StillDown trap, which looks at the
			// event queue right now: a pending release makes it false.
			// Read the events first, or a loop on the stillDown (The
			// Apartment's Pattern Viewer) only sees the release when Lingo
			// gets round to processing events.
			_vm->processSysEvents();
			d = _vm->_wm->_mouseDown;
		}
		break;
	case kTheSwitchColorDepth:
		getTheEntitySTUB(kTheSwitchColorDepth);
		break;
	case kTheTicks:
		d = (int)_vm->getMacTicks();
		break;
	case kTheMilliseconds:
		// The same baseline as the ticks
		d = (int)(g_system->getMillis() - _vm->_tickBaseline * 1000LL / 60);
		break;
	case kTheTime:
		d = getTheTime(field);
		break;
	case kTheTimeoutKeyDown:
		d= movie->_timeOutKeyDown;
		break;
	case kTheTimeoutLapsed:
		d = (int)(_vm->getMacTicks() - movie->_lastTimeOut);
		break;
	case kTheTimeoutLength:
		d = (int)movie->_timeOutLength;
		break;
	case kTheTimeoutList:
		d.type = ARRAY;
		d.u.farr = new FArray;
		for (auto &it : _timeoutObjects)
			d.u.farr->arr.push_back(it);
		break;
	case kTheTimeoutMouse:
		d = movie->_timeOutMouse;
		break;
	case kTheTimeoutPlay:
		d = movie->_timeOutPlay;
		break;
	case kTheTimeoutScript:
		d.type = STRING;
		if (mainArchive->primaryEventHandlers.contains(kEventTimeout))
			d.u.s = new Common::String(mainArchive->primaryEventHandlers[kEventTimeout]);
		else
			d.u.s = new Common::String();
		break;
	case kTheTimer:
		d = (int)(_vm->getMacTicks() - movie->_lastTimerReset);
		break;
	case kTheTrace:
		d = (int) g_lingo->_trace;
		break;
	case kTheTraceLoad:
		d = g_lingo->_traceLoad;
		break;
	case kTheTraceLogFile:
		d.type = STRING;
		d.u.s = new Common::String(g_director->_traceLogFile.toString(Common::Path::kNativeSeparator));
		break;
	case kTheUpdateLock:
		d = (int)g_director->getCurrentWindow()->_updateLock;
		break;
	case kTheUpdateMovieEnabled:
		d = g_lingo->_updateMovieEnabled;
		break;
	case kTheUserName:
		d = Common::String("ScummVM");
		break;
	case kTheVideoForWindowsPresent:
		// Video For Windows is always present for ScummVM
		d = 1;
		break;
	case kTheWindow:
		g_lingo->push(id);
		LB::b_window(1);
		d = g_lingo->pop().u.obj->getField(field);
		break;
	case kTheWindowList:
		d = g_lingo->_windowList;
		break;
	case kTheXtras: // D5
		d = getXtrasNum();
		break;
	default:
		warning("Lingo::getTheEntity(): Unprocessed getting field \"%s\" of entity %s", field2str(field), entity2str(entity));
		break;
	}

	return d;
}

#define setTheEntitySTUB(entity) \
	warning("Lingo::setTheEntity(): Unprocessed setting entity %s", entity2str(entity));

#define setTheEntityReadOnly(entity) \
	warning("Lingo::setTheEntity: Attempt to set read-only entity %s", entity2str(entity));

void Lingo::setTheEntity(int entity, Datum &id, int field, Datum &d) {
	debugC(3, kDebugLingoThe, "Lingo::setTheEntity(%s, %s, %s, %s)", entity2str(entity), id.asString(true).c_str(), field2str(field), d.asString(true).c_str());
	debugC(3, kDebugLingoExec, "Lingo::setTheEntity(%s, %s, %s, %s)", entity2str(entity), id.asString(true).c_str(), field2str(field), d.asString(true).c_str());

	Movie *movie = _vm->getCurrentMovie();
	Score *score = movie->getScore();

	switch (entity) {
	case kTheActorList:
		if (d.type == ARRAY)
			*g_director->getCurrentWindow()->_actorList = d;
		else
			warning("Lingo::setTheEntity(): the actorList needs a list, got %s", d.type2str());
		break;
	case kTheAlertHook:
		_alertHook = d;
		break;
	case kTheBeepOn:
		movie->_isBeepOn = (bool)d.u.i;
		break;
	case kTheButtonStyle:
		if (d.asInt())
			g_director->_wm->_mode = g_director->_wmMode | Graphics::kWMModeButtonDialogStyle;
		else
			g_director->_wm->_mode = g_director->_wmMode;
		break;
	case kTheCast:
		setTheCast(id, field, d);
		break;
	case kTheCenterStage:
		g_director->_centerStage = d.asInt();
		break;
	case kTheCheckBoxAccess:
		movie->_checkBoxAccess = d.asInt();
		break;
	case kTheCheckBoxType:
		movie->_checkBoxType = d.asInt();
		break;
	case kTheChunk:
		setTheChunk(id, field, d);
		break;
	case kTheColorDepth:
		_vm->_colorDepth = d.asInt();

		// bpp. 1, 2, 4, 8, 32
		warning("STUB: Lingo::setTheEntity(): Set color depth to %d", _vm->_colorDepth);
		break;
	case kTheCpuHogTicks:
		// We do not need to do anything special to yield to other applications
		// so, ignore this setting
		break;
	case kTheDigitalVideoTimeScale:
		score->_currentDigitalVideoTimeScale = d.asInt();
		break;
	case kTheExitLock:
		g_lingo->_exitLock = bool(d.asInt());
		break;
	case kTheEmulateMultiButtonMouse:
		g_director->_emulateMultiButtonMouse = (bool)d.asInt();
		break;
	case kTheFixStageSize:
		g_director->_fixStageSize = (bool)d.u.i;
		if (d.u.i) {
			g_director->_fixStageRect = movie->_movieRect;
		}
		break;
	case kTheField:
		setTheField(id, field, d);
		break;
	case kTheFloatPrecision:
		_floatPrecision = d.asInt();
		_floatPrecision = MAX(0, MIN(_floatPrecision, 19)); // 0 to 19
		_floatPrecisionFormat = Common::String::format("%%.%df", _floatPrecision);
		break;
	case kTheFrameLabel:
		// TODO: All of these frame properties are settable during a score recording session in D5+
		setTheEntityReadOnly(kTheFrameLabel);
		break;
	case kTheFramePalette:
		setTheEntityReadOnly(kTheFramePalette);
		break;
	case kTheFrameScript:
		setTheEntityReadOnly(kTheFrameScript);
		break;
	case kTheFrameSound1:
		setTheEntityReadOnly(kTheFrameSound1);
		break;
	case kTheFrameSound2:
		setTheEntityReadOnly(kTheFrameSound2);
		break;
	case kTheFrameTempo:
		setTheEntityReadOnly(kTheFrameTempo);
		break;
	case kTheFrameTransition:
		setTheEntityReadOnly(kTheFrameTransition);
		break;
	case kTheFullColorPermit:
		// No op in ScummVM. We always allow it
		break;
	case kTheImageDirect:
		// No op in ScummVM. We always allow it
		break;
	case kTheKeyboardFocusSprite:
		score->setKeyboardFocusSprite(d.asInt());
		break;
	case kTheItemDelimiter:
		if (d.asString().size() == 0)
			g_lingo->_itemDelimiter = 0;
		else
			g_lingo->_itemDelimiter = d.asString().decode(Common::kUtf8)[0];
		break;
	case kTheKeyDownScript:
		movie->setPrimaryEventHandler(kEventKeyDown, d.asString());
		break;
	case kTheKeyUpScript:
		movie->setPrimaryEventHandler(kEventKeyUp, d.asString());
		break;
	case kTheMenu:
		setTheEntitySTUB(kTheMenu);
		break;
	case kTheMenuItem:
		Graphics::MacMenuItem *menu, *menuItem;
		menu = nullptr, menuItem = nullptr;

		if (!g_director->_wm->getMenu()) {
			warning("Lingo::setTheEntity(): Menu does not exist!");
			break;
		}

		if (id.u.menu->menuIdNum == -1) {
			menu = g_director->_wm->getMenu()->getMenuItem(*id.u.menu->menuIdStr);
		} else {
			menu = g_director->_wm->getMenu()->getMenuItem(id.u.menu->menuIdNum - 1);
		}

		if (id.u.menu->menuItemIdNum == -1) {
			menuItem = g_director->_wm->getMenu()->getSubMenuItem(menu, *id.u.menu->menuItemIdStr);
		} else {
			menuItem = g_director->_wm->getMenu()->getSubMenuItem(menu, id.u.menu->menuItemIdNum - 1);
		}

		if (!menuItem) {
			warning("Wrong menuItem!");
			break;
		}
		switch (field) {
		case kTheCheckMark:
			g_director->_wm->setMenuItemCheckMark(menuItem, d.asInt());
			break;
		case kTheEnabled:
			g_director->_wm->setMenuItemEnabled(menuItem, d.asInt());
			break;
		case kTheName:
			g_director->_wm->setMenuItemName(menuItem, d.asString());
			break;
		case kTheScript:
		{
			LingoArchive *mainArchive = movie->getMainLingoArch();
			int commandId = 100;
			while (mainArchive->getScriptContext(kEventScript, commandId))
				commandId++;
			mainArchive->replaceCode(d.asString(), kEventScript, commandId);
			_menuScripts[commandId] = d.asString();

			g_director->_wm->setMenuItemAction(menuItem, commandId);
		}
		break;
		default:
			warning("Lingo::setTheEntity(): Unprocessed setting field \"%s\" of entity %s", field2str(field), entity2str(entity));
			break;
		}
		break;
	case kTheMouseDownScript:
		movie->setPrimaryEventHandler(kEventMouseDown, d.asString());
		break;
	case kTheMouseUpScript:
		movie->setPrimaryEventHandler(kEventMouseUp, d.asString());
		break;
	case kTheNetThrottleTicks:
		// No op, we always smooth on network operations
		break;
	case kThePerFrameHook:
		_perFrameHook = d;
		break;
	case kThePlatform:
		setTheEntityReadOnly(kThePlatform);
		break;
	case kThePreloadEventAbort:
		g_lingo->_preLoadEventAbort = bool(d.asInt());
		break;
	case kThePreLoadRAM:
		// We always have the unlimited RAM, ignore
		break;
	case kTheRandomSeed:
		g_director->_rnd.setSeed(d.asInt());
		break;
	case kTheRomanLingo:
		g_lingo->_romanLingo = bool(d.asInt());

		// Catching when we set to Japanese
		if (!g_lingo->_romanLingo) {
			warning("BUILDBOT: the romanLingo is set to %d", g_lingo->_romanLingo);
			setTheEntitySTUB(kTheRomanLingo);
		}
		break;
	case kTheScummvmVersion:
		// Allow director version change: used for testing version differences via the lingo tests.
		_vm->setVersion(d.asInt());
		break;
	case kTheSearchCurrentFolder:
		// We always search the current folder
		g_lingo->_searchCurrentFolder = d.asInt() != 0;
		break;
	case kTheSearchPath:
	case kTheSearchPaths:
		g_lingo->_searchPath = d;
		break;
	case kTheSelEnd:
		movie->_selEnd = d.asInt();
		if (_vm->getVersion() >= 700) {
			int start, end;
			if (score->getFieldSelection(start, end))
				score->setFieldSelection(MIN(start, d.asInt()), d.asInt());
			break;
		}
		if (movie->_currentEditableTextChannel != 0) {
			Channel *channel = score->getChannelById(movie->_currentEditableTextChannel);

			if (channel->_widget)
				(((Graphics::MacText *)channel->_widget)->setSelection(d.asInt(), false));
		}
		break;
	case kTheSelStart:
		movie->_selStart = d.asInt();
		if (_vm->getVersion() >= 700) {
			int start, end;
			// A start behind the end moves the end
			if (score->getFieldSelection(start, end))
				score->setFieldSelection(d.asInt(), MAX(end, d.asInt()));
			break;
		}
		if (movie->_currentEditableTextChannel != 0) {
			Channel *channel = score->getChannelById(movie->_currentEditableTextChannel);

			if (channel->_widget)
				(((Graphics::MacText *)channel->_widget)->setSelection(d.asInt(), true));
		}
		break;
	case kTheSoundEnabled:
		_vm->getCurrentWindow()->getSoundManager()->setSoundEnabled((bool)d.asInt());
		break;
	case kTheSoundEntity:
		{
			switch (field) {
			case kTheVolume:
				{
					_vm->getCurrentWindow()->getSoundManager()->setChannelVolume(id.asInt(), MAX(0, MIN(d.asInt(), 255)));
				}
				break;
			default:
				warning("Lingo::setTheEntity(): Unprocessed getting field \"%s\" of entity %s", field2str(field), entity2str(entity));
				break;
			}
		}
		break;
	case kTheSoundDevice:
		// Ignored: ScummVM has one fixed output with no switchable backend,
		// as in Director when the requested device is unavailable.
		break;
	case kTheSoundKeepDevice:
		// We do not need to unload the sound driver, so just ignore this.
		break;
	case kTheSoundLevel:
		// The computer's volume, separate from the volume of each sound
		// channel: VinceWorld's slider sets it, then reads it back
		_vm->getCurrentWindow()->getSoundManager()->setSoundLevel(d.asInt());
		break;
	case kTheSprite:
		setTheSprite(id, field, d);
		break;
	case kTheStage:
		setTheEntitySTUB(kTheStage);
		break;
	case kTheStageColor:
		// The stageColor is a palette index kept in a byte, so a larger
		// value wraps around, as sprite colors do: D4 reads 300 back as 44.
		g_director->getCurrentWindow()->setStageColor(g_director->transformColor(d.asInt() & 0xff));

		// Redraw the stage
		score->updateSprites(kRenderForceUpdate);
		g_director->getCurrentWindow()->render();
		break;
	case kTheSwitchColorDepth:
		setTheEntitySTUB(kTheSwitchColorDepth);
		break;
	case kTheTimeoutKeyDown:
		movie->_timeOutKeyDown = d.asInt();
		break;
	case kTheTimeoutLapsed:
		// The D3.1 interactivity interactivity manual p312 says timeoutLapsed can't be set,
		// but it is lying. D2 and D3 Mac will let you set it, and games like ybr1 use it.
		// See D4 dictionary p296.
		if ((d.type == INT || d.type == FLOAT)) {
			movie->_lastTimeOut = (int)g_director->getMacTicks() - d.asInt();
		}
		if (d.type != INT) {
			warning("Lingo::setTheEntity() : Wrong DatumType %d for setting of Lingo Property timeOutLapsed", d.type);
		}
		break;
	case kTheTimeoutLength:
		movie->_timeOutLength = d.asInt();
		break;
	case kTheTimeoutList:
		// "the timeoutList = []" ends all timeout objects
		if (d.type == ARRAY) {
			_timeoutObjects.clear();
			for (auto &it : d.u.farr->arr) {
				if (it.type == OBJECT)
					_timeoutObjects.push_back(it);
			}
		}
		break;
	case kTheTimeoutMouse:
		movie->_timeOutMouse = d.asInt();
		break;
	case kTheTimeoutPlay:
		movie->_timeOutPlay = d.asInt();
		break;
	case kTheTimeoutScript:
		movie->setPrimaryEventHandler(kEventTimeout, d.asString());
		break;
	case kTheTimer:
		// so value of the timer would be d.asInt()
		movie->_lastTimerReset = _vm->getMacTicks() - d.asInt();
		break;
	case kTheTrace:
		g_lingo->_trace = (bool) d.asInt();
		break;
	case kTheTraceLoad:
		g_lingo->_traceLoad = d.asInt();
		break;
	case kTheTraceLogFile:
	{
		if (d.asString().size()) {
			Common::Path logPath = ConfMan.getPath("path").appendComponent(d.asString());
			Common::FSNode out(logPath);
			if (!out.exists())
				out.createWriteStream(false);
			if (out.isWritable())
				g_director->_traceLogFile = logPath;
			else
				warning("traceLogFile '%s' is not writeable", logPath.toString(Common::Path::kNativeSeparator).c_str());
		} else {
			g_director->_traceLogFile.clear();
		}
	}
		break;
	case kTheUpdateLock:
		{
			// In the D5 projector, locking only sets a flag
			// that makes every stage draw a no-op. Unlocking clears it and
			// updates the whole stage at once, playing the transition of a
			// frame entered while locked.
			Window *window = g_director->getCurrentWindow();
			bool lock = bool(d.asInt());
			if (window->_updateLock && !lock) {
				window->_updateLock = false;
				if (movie) {
					movie->getScore()->updateWidgets(movie->_videoPlayback);
					movie->getScore()->renderUnlockedStage();
				}
			}
			window->_updateLock = lock;
		}
		break;
	case kTheUpdateMovieEnabled:
		g_lingo->_updateMovieEnabled = bool(d.asInt());
		break;
	case kTheWindow:
		g_lingo->push(id);
		LB::b_window(1);
		g_lingo->pop().u.obj->setField(field, d);
		break;
	case kTheWindowList:
		if (d.type == ARRAY) {
			g_lingo->_windowList = d;
		} else {
			warning("Lingo::setTheEntity(): kTheWindowList must be a list");
		}
		break;
	default:
		warning("Lingo::setTheEntity(): Unprocessed setting field \"%s\" of entity %s", field2str(field), entity2str(entity));
	}
	g_debugger->entityWriteHook(entity, field);
}

int Lingo::getMenuNum() {
	if (!g_director->_wm->getMenu()) {
		warning("Lingo::getMenuNum(): Menu does not exist!");
		return 0;
	}

	return g_director->_wm->getMenu()->numberOfMenus();
}

int Lingo::getCastLibsNum() {
	return _vm->getCurrentMovie()->getCasts()->size();
}

int Lingo::getMembersNum(uint16 castLibID) {
	Movie *movie = _vm->getCurrentMovie();
	Cast *cast = movie->getCast(CastMemberID(0, castLibID));
	if (cast) {
		return MAX(cast->getCastMaxID(), (movie->_sharedCast ? movie->_sharedCast->getCastMaxID() : 0));
	}
	return 0;
}

int Lingo::getXtrasNum() {
	if (_openXtraObjects.size() < _openXtras.size()) {
		warning("Lingo::getXtrasNum(): Mismatch between openXtras (%d) and openXtraObjects (%d)!", _openXtras.size(), _openXtraObjects.size());
	}

	return _openXtras.size();
}

int Lingo::getMenuItemsNum(Datum &d) {
	if (d.type != MENUREF) {
		warning("Datum of wrong type: Expected MENUREF, got '%d'", d.type);
		return 0;
	}

	Graphics::MacMenuItem *menu = nullptr;

	if (!g_director->_wm->getMenu()) {
		warning("Lingo::getMenuItemsNum(): Menu does not exist!");
		return 0;
	}

	if (d.u.menu->menuIdNum == -1) {
		menu = g_director->_wm->getMenu()->getMenuItem(*d.u.menu->menuIdStr);
	} else {
		menu = g_director->_wm->getMenu()->getMenuItem(d.u.menu->menuIdNum - 1);
	}
	return g_director->_wm->getMenu()->numberOfMenuItems(menu);
}

Datum Lingo::getTheSprite(Datum &id1, int field) {
	Datum d;
	int id = 0;
	Score *score = _vm->getCurrentMovie()->getScore();

	if (!score) {
		warning("Lingo::getTheSprite(): The sprite %d field \"%s\" setting over non-active score", id, field2str(field));
		return d;
	}

	if ((id1.type == SPRITEREF) || (id1.type == INT)) {
		id = id1.u.i;
	} else if (id1.type == FLOAT) {
		// D4 to D6 truncate a float sprite number, D7 rounds it (T_LING07).
		// Eastern Mind computes it from a string ("3" - 1 is 2.0) to hide
		// the part not chosen in R_SYSTEM.
		id = _vm->getVersion() >= 700 ? (int)round(id1.u.f) : (int)id1.u.f;
	} else {
		warning("Lingo::getTheSprite(): Unknown the sprite id type: %s", id1.type2str());
		return d;
	}

	Channel *channel = score->getChannelById(id);
	if (!channel)
		return d;

	Sprite *sprite = channel->_sprite;
	if (!sprite)
		return d;


	switch (field) {
	case kTheBackColor:
		// T_SCOL01 (real D7): an RGB colour reads as its nearest palette index
		if ((sprite->_colorcode & kColorCodeBackRGB) && g_director->getVersion() >= 700)
			d = ColorRef((byte)sprite->_backColorIndex, sprite->_bgColorG, sprite->_bgColorB).getPaletteIndex();
		else
			d = (int)sprite->_backColorIndex;
		break;
	case kTheBlend:
		d = ((255 - sprite->_blendAmount) * 100 + 127) / 255;	// D4: byte 64 reads 75
		break;
	case kTheBottom:
		d = channel->getLingoBbox().bottom;
		break;
	case kTheMember:
		d = sprite->getLingoCastId();
		break;
	case kTheCastNum:
		if (g_director->getVersion() >= 500) {
			// For the castNum, D5 will multiplex the castLib ID into the result.
			// the memberNum will just give you the member ID.
			// A movie updated from D4 keeps its old shared cast numbers (T_LEGN02).
			CastMemberID castId = sprite->getLingoCastId();
			int legacy = _vm->getCurrentMovie()->legacyMemberNumber(castId);
			d = legacy > 0 ? legacy : castId.toMultiplex();
		} else {
			d = sprite->getLingoCastId().member;
		}
		break;
	case kTheCastLibNum:
		d = sprite->getLingoCastId().castLib;
		break;
	case kTheMemberNum:
		d = sprite->getLingoCastId().member;
		break;
	case kTheConstraint:
		d = (int)channel->_constraint;
		break;
	case kTheCursor:
		d = channel->_cursor._cursorResId;
		// D7 answers -1 for a cursor set to a list of members; D4 to D6
		// answer 0 (T_LING09 in the D7 projector)
		if (g_director->getVersion() >= 700 && channel->_cursorFromList)
			d = -1;
		break;
	case kTheEditableText:
		d = sprite->_editable;
		break;
	case kTheFlipH: // D7
		d = (sprite->_thickness & kTFlipH) ? 1 : 0;
		break;
	case kTheFlipV: // D7
		d = (sprite->_thickness & kTFlipV) ? 1 : 0;
		break;
	case kTheForeColor:
		if ((sprite->_colorcode & kColorCodeForeRGB) && g_director->getVersion() >= 700)
			d = ColorRef((byte)sprite->_foreColorIndex, sprite->_fgColorG, sprite->_fgColorB).getPaletteIndex();
		else
			d = (int)sprite->_foreColorIndex;
		break;
	case kTheColor: // D7
		if (sprite->_colorcode & kColorCodeForeRGB)
			d = ColorRef((byte)sprite->_foreColorIndex, sprite->_fgColorG, sprite->_fgColorB);
		else
			d = ColorRef((int)sprite->_foreColorIndex);
		break;
	case kTheBgColor: // D7
		if (sprite->_colorcode & kColorCodeBackRGB)
			d = ColorRef((byte)sprite->_backColorIndex, sprite->_bgColorG, sprite->_bgColorB);
		else
			d = ColorRef((int)sprite->_backColorIndex);
		break;
	case kTheHeight:
		d = channel->getHeight();
		// Director 7 reports the height of the field's own box, unless
		// the field adjusts to fit, and the width from the score
		if (g_director->getVersion() >= 700 && sprite->_cast && sprite->_cast->_type == kCastText) {
			TextCastMember *text = (TextCastMember *)sprite->_cast;
			if (text->_textType != kTextTypeAdjustToFit)
				d = text->_initialRect.height() + 2 * text->_borderSize + 2 * text->_gutterSize + text->_boxShadow;
		}
		break;
	case kTheImmediate:
		d = sprite->_immediate;
		break;
	case kTheInk:
		d = sprite->_ink;
		break;
	case kTheLeft:
		d = channel->getLingoBbox().left;
		break;
	case kTheLineSize:
		d = (sprite->_thickness & kTThickness) - 1;
		break;
	case kTheLoc:
		{
			Common::Point position = channel->getPosition();
			d.type = POINT;
			d.u.farr = new FArray;
			d.u.farr->arr.push_back(position.x);
			d.u.farr->arr.push_back(position.y);
		}
		break;
	case kTheLocH:
		d = channel->getPosition().x;
		break;
	case kTheLocV:
		d = channel->getPosition().y;
		break;
	case kTheLocZ:
		d = sprite->_locZSet ? sprite->_locZ : id;
		break;
	case kTheMostRecentCuePoint:
		warning("STUB: the mostRecentCuePoint");
		d = 0;
		break;
	case kTheMoveableSprite:
		d = sprite->_moveable;
		break;
	case kTheMovieRate:
		// make sure the movieRate is up to date
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo)
			((DigitalVideoCastMember *)sprite->_cast)->isModified();
		// real director will try and snap this to an integer if possible;
		// Director 7 always returns a float
		if (g_director->getVersion() < 700 && ABS(channel->_movieRate - round(channel->_movieRate)) < 0.000001) {
			d = Datum((int)round(channel->_movieRate));
		} else if (channel->_movieRate == 0.0 && sprite->_cast && sprite->_cast->_type == kCastDigitalVideo &&
				((DigitalVideoCastMember *)sprite->_cast)->isStopTimeUnseen()) {
			// A D7 movie that was past the stopTime it got reads 1 until
			// the stage is next updated (T_DVID51 in Director 7.0.2)
			d = Datum(1.0);
		} else if (channel->_movieRate == 0.0 && sprite->_cast && sprite->_cast->_type == kCastDigitalVideo &&
				((DigitalVideoCastMember *)sprite->_cast)->isStartPending()) {
			// D7 reads 1 for a video that a new fileName starts with the
			// next update of the stage; D4 reads 0 until then (T_DVID08)
			d = Datum(1.0);
		} else {
			d = Datum(channel->_movieRate);
		}
		if (debugChannelSet(-1, kDebugEndVideo))
			d = Datum(0);
		break;
	case kTheMovieTime:
		d = channel->_movieTime;
		break;
	case kTheCurrentTime: // D6, in milliseconds
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo) {
			d = (int)((DigitalVideoCastMember *)sprite->_cast)->getSpriteTimeMillis();
		} else {
			warning("STUB: Lingo::getTheSprite(): the currentTime of sprite %d, which is not a video", id);
			d = 0;
		}
		break;
	case kThePattern:
		d = sprite->getPattern();
		break;
	case kThePuppet:
		d = sprite->_puppet;
		break;
	case kTheRotation: // D7
		d = sprite->_angleRot / 100.0;
		break;
	case kTheSkew: // D7
		d = sprite->_angleSkew / 100.0;
		break;
	case kTheQuad:
		{
			d.type = ARRAY;
			d.u.farr = new FArray;
			Common::Rect bbox = channel->getBbox();
			const int corners[4][2] = {
				{ bbox.left, bbox.top }, { bbox.right, bbox.top },
				{ bbox.right, bbox.bottom }, { bbox.left, bbox.bottom }
			};
			double quad[4][2];
			const bool warped = sprite->getQuad(quad);
			for (int i = 0; i < 4; i++) {
				Datum p;
				p.type = POINT;
				p.u.farr = new FArray;
				if (warped) {
					p.u.farr->arr.push_back(Datum(quad[i][0]));
					p.u.farr->arr.push_back(Datum(quad[i][1]));
				} else {
					p.u.farr->arr.push_back(Datum(corners[i][0]));
					p.u.farr->arr.push_back(Datum(corners[i][1]));
				}
				d.u.farr->arr.push_back(p);
			}
		}
		break;
	case kTheRect:
		// let compiler to optimize this
		{
			Common::Rect bbox = channel->getLingoBbox();
			d.type = RECT;
			d.u.farr = new FArray;
			d.u.farr->arr.push_back(bbox.left);
			d.u.farr->arr.push_back(bbox.top);
			d.u.farr->arr.push_back(bbox.right);
			d.u.farr->arr.push_back(bbox.bottom);
		}
		break;
	case kTheRight:
		d = channel->getLingoBbox().right;
		break;
	case kTheScoreColor:
		//Check the last 3 bits of the _colorcode byte as value lies in 0 to 5
		d = (int)(sprite->_colorcode & 0x7);
		break;
	case kTheScriptInstanceList:
		// The live list: add() on it attaches a behavior to the sprite
		d = channel->_scriptInstanceList;
		d.u.farr->_spriteNum = id;
		break;
	case kTheScriptNum:
		if (g_director->getVersion() >= 600) {
			if (sprite->_behaviors.size() > 0)
				d = sprite->_behaviors[0].memberID.toMultiplex();	// Return the first script in the list
			else
				d = 0;
		} else {
			d = sprite->_scriptId.member;
		}
		break;
	case kTheSpriteNum:
		warning("STUB: Getting the spriteNum");
		d = 0;
		break;
	case kTheStartTime:
		d = channel->_startTime;
		break;
	case kTheStopTime:
		d = channel->_stopTime;
		break;
	case kTheStretch:
		d = (sprite->_stretch ? 1 : 0);
		break;
	case kTheTop:
		d = channel->getLingoBbox().top;
		break;
	case kTheTrails:
		d = (sprite->_trails ? 1 : 0);
		break;
	case kTheType:
		d = sprite->_spriteType;
		break;
	case kTheTweened:	// D6
		d = (sprite->_thickness & kTTweened) ? 1 : 0;
		break;
	case kTheVisibility:
	case kTheVisible:
		d = (channel->_visible ? 1 : 0);
		break;
	case kTheVolume:
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo)
			d = ((DigitalVideoCastMember *)sprite->_cast)->getVolume();
		else
			d = sprite->_volume;
		break;
	case kTheWidth:
		d = channel->getWidth();
		break;
	default:
		warning("Lingo::getTheSprite(): Unprocessed getting field \"%s\" of sprite", field2str(field));
		d.type = VOID;
	}

	return d;
}

void Lingo::setTheSprite(Datum &id1, int field, Datum &d) {
	Movie *movie = _vm->getCurrentMovie();
	Score *score = movie->getScore();
	int id = 0;

	if (!score) {
		warning("Lingo::setTheSprite(): The sprite %d field \"%s\" setting over non-active score", id, field2str(field));
		return;
	}

	if ((id1.type == SPRITEREF) || (id1.type == INT)) {
		id = id1.u.i;
	} else if (id1.type == FLOAT) {
		// D4 to D6 truncate a float sprite number, D7 rounds it (T_LING07).
		// Eastern Mind computes it from a string ("3" - 1 is 2.0) to hide
		// the part not chosen in R_SYSTEM.
		id = _vm->getVersion() >= 700 ? (int)round(id1.u.f) : (int)id1.u.f;
	} else {
		warning("Lingo::setTheSprite(): Unknown the sprite id type: %s", id1.type2str());
		return;
	}

	Channel *channel = score->getChannelById(id);
	if (!channel)
		return;

	Sprite *sprite = channel->_sprite;
	if (!sprite)
		return;

	if (!sprite->_enabled)
		sprite->_enabled = true;

	switch (field) {
	case kTheBackColor:
		{
			// A palette index replaces an RGB colour from the score
			bool wasRGB = sprite->_colorcode & kColorCodeBackRGB;
			sprite->_colorcode &= ~kColorCodeBackRGB;
			if (sprite->setBackColor(d.asInt()) || wasRGB) {
				channel->setDirty();

				// Based on Director in a Nutshell, page 15
				sprite->setAutoPuppet(kAPBackColor, true);
			}
		}
		break;
	case kTheBlend:
		{
			// Convert from (0, 100) range to (0xff, 0x00)
			int blend = (100 - CLIP(d.asInt(), 0, 100)) * 255 / 100;
			if (blend != sprite->_blendAmount) {
				sprite->_blendAmount = blend;
				channel->setDirty();
			}

			// 100 is opaque; 0 is fully transparent, not "no blend" (Bad
			// Milk hides its stage-sized mouse detection sprite with blend 0)
			if (d.asInt() >= 100)
				sprite->_thickness &= ~kTHasBlend;
			else
				sprite->_thickness |= kTHasBlend;

			// Based on Director in a Nutshell, page 15
			sprite->setAutoPuppet(kAPBlend, true);
			sprite->setAutoPuppet(kAPThickness, true);
		}
		break;
	case kTheMember:
		{
			CastMemberID targetMember = d.asMemberID();

			if (targetMember != sprite->_castId) {
				channel->keepLingoBbox();
				channel->setCast(targetMember);
				channel->setAutoType();
				// Ensure the new sprite, whether larger or smaller, appears correctly on the screen
			}
		}
		break;
	case kTheCastNum:
	case kTheCastLibNum:
	case kTheMemberNum:
		{
			CastMemberID castId = d.asMemberID();
			if (field == kTheMemberNum) {
				// If the number is multiplexed with a castLib 2 or higher, the castLib will be used.
				// Otherwise the existing castLib will be preserved.
				// An empty channel has none, so it gets the first one (Robinson Crusoe's bookmark).
				// In D7, neither has a channel with only a castLib. Checked in D7 for Windows (T_SPRT41).
				if (castId.castLib == 1 && sprite->_castId.castLib != 0 &&
						(sprite->_castId.member != 0 || g_director->getVersion() < 700)) {
					castId = CastMemberID(castId.member, sprite->_castId.castLib);
				}
			} else if (field == kTheCastLibNum) {
				castId = CastMemberID(sprite->_castId.member, d.asInt());
			}
			if (sprite->isQDShape()) {
				// The member of a shape is its pattern
				channel->setCast(CastMemberID(0, castId.castLib));
				if (field != kTheCastLibNum)
					sprite->_pattern = castId.member;
				channel->setDirty();
				break;
			}

			CastMember *castMember = movie->getCastMember(castId);

			if (castMember && castMember->_type == kCastDigitalVideo) {
				if (((DigitalVideoCastMember *)castMember)->loadVideoFromCast()) {
					((DigitalVideoCastMember *)castMember)->setChannel(channel);
					((DigitalVideoCastMember *)castMember)->startVideo();
					// b_updateStage needs to have _videoPlayback set to render video
					// in the regular case Score::updateSprites sets it.
					// However Score::updateSprites is not in the current code path.
					movie->_videoPlayback = true;
				}
			}

			// Since Digital Video dimensions get clarified after loading,
			// we enforce them here
			if (castId != sprite->_castId || (castMember && castMember->_type == kCastDigitalVideo)) {
				if (castId != sprite->_castId)
					channel->keepLingoBbox();
				channel->setCast(castId);
			}
			channel->setAutoType();
		}
		break;
	case kTheConstraint:
		{
			int channelId = -1;
			if (d.type == CASTREF) {
				// Reference: CastMember ID
				// Find the first channel that uses this cast.
				CastMemberID memberID = *d.u.cast;
				for (uint i = 0; i < score->_channels.size(); i++) {
					if (score->_channels[i]->_sprite->_castId == memberID) {
						channelId = i;
						break;
					}
				}
			} else {
				channelId = d.asInt();
			}
			if (channelId != -1 && channelId != (int)channel->_constraint) {
				channel->_constraint = d.u.i;
				channel->setDirty();
			}
		}
		break;
	case kTheCursor:
		if (d.type == INT) {
			channel->_cursor.readFromResource(d);
		} else {
			channel->_cursor.readFromCast(d);
		}
		channel->_cursorFromList = (d.type == ARRAY);
		score->_cursorDirty = true;
		break;
	case kTheEditableText:
		channel->_sprite->_editable = d.asInt();
		if (_vm->getVersion() >= 700)
			channel->_sprite->setAutoPuppet(kAPEditable, true);
		if (d.asInt())
			score->focusField(id, true);
		else
			score->unfocusSprite(id);
		break;
	case kTheFlipH: // D7
		channel->setTransform(sprite->_angleRot, sprite->_angleSkew, (sprite->_thickness & kTFlipV) | (d.asInt() ? kTFlipH : 0));
		sprite->setAutoPuppet(kAPThickness, true);
		break;
	case kTheFlipV: // D7
		channel->setTransform(sprite->_angleRot, sprite->_angleSkew, (sprite->_thickness & kTFlipH) | (d.asInt() ? kTFlipV : 0));
		sprite->setAutoPuppet(kAPThickness, true);
		break;
	case kTheColor: // D7: the foreColor as an rgb or paletteIndex
	case kTheBgColor:
		// T_SCOL01 (real D7): a number is a script error
		if (d.type != COLORREF) {
			g_lingo->lingoError("Color expected");
			break;
		}
		if (d.u.color->isRGB) {
			bool fore = field == kTheColor;
			uint32 &r = fore ? sprite->_foreColorIndex : sprite->_backColorIndex;
			byte &g = fore ? sprite->_fgColorG : sprite->_bgColorG;
			byte &b = fore ? sprite->_fgColorB : sprite->_bgColorB;
			byte code = fore ? kColorCodeForeRGB : kColorCodeBackRGB;
			if (!(sprite->_colorcode & code) || r != d.u.color->r || g != d.u.color->g || b != d.u.color->b)
				channel->setDirty();
			sprite->_colorcode |= code;
			r = d.u.color->r;
			g = d.u.color->g;
			b = d.u.color->b;
			sprite->setAutoPuppet(fore ? kAPForeColor : kAPBackColor, true);
			break;
		}
		{
			int index = d.u.color->getPaletteIndex();
			bool fore = field == kTheColor;
			byte code = fore ? kColorCodeForeRGB : kColorCodeBackRGB;
			bool wasRGB = sprite->_colorcode & code;
			sprite->_colorcode &= ~code;
			if ((fore ? sprite->setForeColor(index) : sprite->setBackColor(index)) || wasRGB)
				channel->setDirty();
			sprite->setAutoPuppet(fore ? kAPForeColor : kAPBackColor, true);
		}
		break;
	case kTheForeColor:
		{
			// A palette index replaces an RGB colour from the score
			bool wasRGB = sprite->_colorcode & kColorCodeForeRGB;
			sprite->_colorcode &= ~kColorCodeForeRGB;
			if (sprite->setForeColor(d.asInt()) || wasRGB) {
				channel->setDirty();
			}

			// Based on Director in a Nutshell, page 15
			sprite->setAutoPuppet(kAPForeColor, true);
		}
		break;
	case kTheHeight:
		sprite->_hasQuad = false;
		if (d.asInt() != channel->getHeight() || !sprite->_stretch) {
			channel->setHeight(d.asInt());
		}

		// Based on Director in a Nutshell, page 15
		sprite->setAutoPuppet(kAPHeight, true);

		break;
	case kTheImmediate:
		sprite->_immediate = (bool)d.asInt();
		break;
	case kTheInk:
		if (d.asInt() != sprite->_ink) {
			channel->keepLingoBbox();
			sprite->_ink = static_cast<InkType>(d.asInt());
			channel->setDirty();
		}

		// Based on Director in a Nutshell, page 15
		sprite->setAutoPuppet(kAPInk, true);

		break;
	case kTheLineSize:
		sprite->_thickness = (sprite->_thickness & ~kTThickness) | ((d.asInt() + 1) & kTThickness);
		channel->setDirty();

		sprite->setAutoPuppet(kAPThickness, true);
		break;
	case kTheLoc:
		if (channel->getPosition() != d.asPoint()) {
			channel->setNeedsDraw();
		}
		channel->keepLingoBbox();
		channel->setPosition(d.asPoint().x, d.asPoint().y);
		break;
	case kTheLocH:
		if (d.asInt() != channel->getPosition().x) {
			channel->keepLingoBbox();
			channel->setPosition(d.asInt(), channel->getPosition().y);
			channel->setNeedsDraw();
		}

		// Based on Director in a Nutshell, page 15
		sprite->setAutoPuppet(kAPLocH, true);

		break;
	case kTheLocZ:
		if (!sprite->_locZSet || sprite->_locZ != d.asInt()) {
			sprite->_locZSet = true;
			sprite->_locZ = d.asInt();
			// Redrawing its area repaints the overlapping sprites in the new order
			channel->setNeedsDraw();
		}
		sprite->setAutoPuppet(kAPLocZ, true);
		break;
	case kTheLocV:
		if (d.asInt() != channel->getPosition().y) {
			channel->keepLingoBbox();
			channel->setPosition(channel->getPosition().x, d.asInt());
			channel->setNeedsDraw();
		}

		// Based on Director in a Nutshell, page 15
		sprite->setAutoPuppet(kAPLocV, true);

		break;
	case kTheMoveableSprite:
		sprite->_moveable = (bool)d.asInt();

		// Based on Director in a Nutshell, page 15
		sprite->setAutoPuppet(kAPMoveable, true);

		break;
	case kTheMovieRate:
		channel->_movieRate = d.asFloat();
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo) {
			((DigitalVideoCastMember *)sprite->_cast)->setChannel(channel);
			((DigitalVideoCastMember *)sprite->_cast)->setMovieRate(channel->_movieRate);
		} else
			warning("Setting movieTime for non-digital video");
		break;
	case kTheMovieTime:
		// While a video is paused, the new time can be read back once the
		// stage has been drawn. Checked in D4, D5 and D6 for Windows (T_DVID13).
		if (g_director->getVersion() < 400 || g_director->getVersion() >= 700 || channel->_movieRate != 0.0)
			channel->_movieTime = d.asInt();
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo) {
			((DigitalVideoCastMember *)sprite->_cast)->setChannel(channel);
			((DigitalVideoCastMember *)sprite->_cast)->setMovieTime(d.asInt());
		} else
			warning("Setting movieTime for non-digital video");
		break;
	case kTheCurrentTime: // D6, in milliseconds
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo) {
			((DigitalVideoCastMember *)sprite->_cast)->setChannel(channel);
			((DigitalVideoCastMember *)sprite->_cast)->seekToMillis(MAX(0, d.asInt()));
		} else {
			warning("STUB: Lingo::setTheSprite(): the currentTime of sprite %d, which is not a video", id);
		}
		break;
	case kThePattern:
		if (d.asInt() != sprite->getPattern()) {
			sprite->setPattern(d.asInt());
			channel->setDirty();
		}
		break;
	case kThePuppet:
		sprite->_puppet = (bool)d.asInt();
		if (!d.asInt()) {
			// TODO: Properly reset sprite properties after puppet disabled.
			sprite->_moveable = false;
		}
		break;
	case kTheQuad:
		{
			float q[4][2];
			bool valid = d.type == ARRAY && d.u.farr->arr.size() == 4;
			for (int i = 0; valid && i < 4; i++) {
				Datum &p = d.u.farr->arr[i];
				if ((p.type != POINT && p.type != ARRAY) || p.u.farr->arr.size() < 2) {
					valid = false;
					break;
				}
				q[i][0] = (float)p.u.farr->arr[0].asFloat();
				q[i][1] = (float)p.u.farr->arr[1].asFloat();
			}
			if (!valid) {
				g_lingo->lingoError("Lingo::setTheSprite(): quad needs a list of four points, got %s", d.asString(true).c_str());
				break;
			}
			channel->setQuad(q);
			channel->setDirty();
		}
		break;
	case kTheRotation: // D7
		channel->setTransform((int32)(d.asFloat() * 100.0), sprite->_angleSkew, sprite->_thickness & kTFlip);
		sprite->setAutoPuppet(kAPRotation, true);
		break;
	case kTheSkew: // D7
		channel->setTransform(sprite->_angleRot, (int32)(d.asFloat() * 100.0), sprite->_thickness & kTFlip);
		sprite->setAutoPuppet(kAPSkew, true);
		break;
	case kTheRect:
		sprite->_hasQuad = false;
		if (d.type == RECT || (d.type == ARRAY && d.u.farr->arr.size() >= 4)) {
			channel->setBbox(
				d.u.farr->arr[0].asInt(), d.u.farr->arr[1].asInt(),
				d.u.farr->arr[2].asInt(), d.u.farr->arr[3].asInt()
			);
			channel->setDirty();
		}

		// Based on Director in a Nutshell, page 15
		sprite->setAutoPuppet(kAPRect, true);

		break;
	case kTheBottom:
	case kTheLeft:
	case kTheRight:
	case kTheTop:
		// Before D7, setting an edge leaves the sprite as it is
		if (g_director->getVersion() >= 700) {
			// Like setting the rect, this drops a quad
			sprite->_hasQuad = false;
			// The other three edges are those last drawn
			Common::Rect bbox = channel->getLingoBbox();
			if (field == kTheBottom)
				bbox.bottom = d.asInt();
			else if (field == kTheLeft)
				bbox.left = d.asInt();
			else if (field == kTheRight)
				bbox.right = d.asInt();
			else
				bbox.top = d.asInt();

			channel->setBbox(bbox.left, bbox.top, bbox.right, bbox.bottom);
			channel->setDirty();

			sprite->setAutoPuppet(kAPRect, true);
		}
		break;
	case kTheScriptInstanceList:
		if (d.type == ARRAY) {
			// Copy first: d may be this sprite's own list
			Common::Array<Datum> instances = d.u.farr->arr;
			channel->scriptInstances() = instances;
			channel->_scriptInstanceList.u.farr->_spriteNum = id;
			LB::scriptInstanceListChanged(channel->_scriptInstanceList);
		} else {
			g_lingo->lingoError("Lingo::setTheSprite(): scriptInstanceList must be a list, not %s", d.type2str());
		}
		break;
	case kTheStartTime:
		channel->_startTime = d.asInt();
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo) {
			((DigitalVideoCastMember *)sprite->_cast)->setChannel(channel);
			((DigitalVideoCastMember *)sprite->_cast)->setStartTime(channel->_startTime);
		} else
			warning("Setting startTime for non-digital video");
		break;
	case kTheStopTime:
		channel->_stopTime = d.asInt();
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo) {
			((DigitalVideoCastMember *)sprite->_cast)->setChannel(channel);
			((DigitalVideoCastMember *)sprite->_cast)->setStopTime(channel->_stopTime);
		} else
			warning("Setting stopTime for non-digital video");
		break;
	case kTheStretch:
		channel->setStretch(d.asInt() != 0);
		break;
	case kTheTrails:
		sprite->_trails = (d.asInt() ? true : false);
		break;
	case kTheType:
		// In D5 and D6, a sprite of type 16 takes only the types 0 and 16.
		// One that was set to 0 takes the shape types (T_SPRT27), but a
		// bitmap set to 0 and then to 1 stays hidden (T_UPDS01 in real D5
		// and D6).
		if (g_director->getVersion() >= 500 && g_director->getVersion() < 700 &&
				((sprite->_spriteType == kCastMemberSprite && d.asInt() != kInactiveSprite && d.asInt() != kCastMemberSprite) ||
				 (sprite->_spriteType == kInactiveSprite && d.asInt() == kBitmapSprite)))
			break;

		if (d.asInt() != sprite->_spriteType) {
			bool wasShape = sprite->isQDShape();
			sprite->_spriteType = static_cast<SpriteType>(d.asInt());
			if (!wasShape && sprite->isQDShape()) {
				// A shape has a pattern where other sprites have a member
				CastMemberID member = sprite->_castId;
				channel->setCast(CastMemberID(0, member.castLib));
				sprite->_pattern = member.member;
			} else if (wasShape && !sprite->isQDShape() && sprite->_pattern) {
				// and the pattern is the member again
				channel->setCast(CastMemberID(sprite->_pattern, sprite->_castId.castLib ? sprite->_castId.castLib : DEFAULT_CAST_LIB));
				sprite->_pattern = 0;
			}
			channel->setDirty();
		}
		break;
	case kTheTweened: // D6
		sprite->_thickness = (sprite->_thickness & ~kTTweened) | ((d.asInt() ? kTTweened : 0));
		channel->setDirty();

		sprite->setAutoPuppet(kAPThickness, true);

		warning("STUB: Sprite tweened was set to %d", d.asInt());
		break;
	case kTheVisibility:
	case kTheVisible:
		if ((bool)d.asInt() != channel->_visible) {
			if (!d.asInt())
				score->unfocusSprite(id);
			channel->_visible = (bool)d.asInt();
			channel->setNeedsDraw();
		}
		break;
	case kTheVolume:
		if (sprite->_cast && sprite->_cast->_type == kCastDigitalVideo)
			((DigitalVideoCastMember *)sprite->_cast)->setVolume(d.asInt());
		sprite->_volume = CLIP(d.asInt(), 0, 255);
		break;
	case kTheWidth:
		sprite->_hasQuad = false;
		if (d.asInt() != channel->getWidth() || !sprite->_stretch) {
			channel->setWidth(d.asInt());
		}

		// Based on Director in a Nutshell, page 15
		sprite->setAutoPuppet(kAPWidth, true);

		break;
	default:
		warning("Lingo::setTheSprite(): Unprocessed setting field \"%s\" of sprite", field2str(field));
	}

}

Datum Lingo::getTheCast(Datum &id1, int field) {
	Datum d;

	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::getTheCast(): No movie loaded");
		return d;
	}

	CastMemberID id = id1.asMemberID();

	CastMember *member = movie->getCastMember(id);
	if (!member) {
		if (field == kTheLoaded) {
			d = 0;
		} else if (field == kTheNumber) {
			// D8 gives an empty slot its number; a name that is not found
			// is still -1 (T_LEGN01)
			d = (_vm->getVersion() >= 800 && id.member > 0) ? id.toMultiplex() : -1;
		} else if (id.member <= getMembersNum(id.castLib)) {
			// If a cast member with the ID doesn't exist,
			// but the ID isn't greater than the biggest cast member ID,
			// Lingo will not crash, and instead return a VOID.
			return d;
		} else {
			g_lingo->lingoError("Lingo::getTheCast(): CastMember %s not found", id1.asString().c_str());
		}
		return d;
	}

	if (field == kTheMedia) {
		// every time "the media" is invoked, a new copy is made.
		member->load();
		d = Datum(member->duplicate(nullptr, 0));
		return d;
	}

	if (!member->hasField(field)) {
		warning("Lingo::getTheCast(): %s has no property '%s'", id.asString().c_str(), field2str(field));
		return d;
	}

	d = member->getField(field);

	return d;
}

void Lingo::setTheCast(Datum &id1, int field, Datum &d) {
	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::setTheCast(): No movie loaded");
		return;
	}

	CastMemberID id = id1.asMemberID();
	CastMember *member = movie->getCastMember(id);

	if (!member) {
		// D4 ignores the scriptText of an empty slot, D5 stops the handler
		// with "Script error: Error" (T_SCRT01 in D4-unit and D5-unit)
		if (field == kTheScriptText && _vm->getVersion() >= 500 && _vm->getVersion() < 600) {
			g_lingo->lingoError("Lingo::setTheCast(): cannot set the scriptText of empty %s", id.asString().c_str());
			return;
		}
		if (id.member >= 1 && id.member <= movie->getMaxCastID()) {
			debugC(1, kDebugLingoExec,
				  "Lingo::setTheCast(): %s not found, ignoring (empty slot within cast bounds)",
				  id.asString().c_str());
			return;
		}
		g_lingo->lingoError("Lingo::setTheCast(): %s not found", id.asString().c_str());
		return;
	}

	if (field == kTheMedia) {
		if (d.type != MEDIA) {
			warning("Lingo::setTheCast(): setting the media with a non-MEDIA object, ignoring");
			return;
		}
		CastMember *replacement = (CastMember *)d.u.obj;
		Cast *cast = movie->getCast(id);
		cast->duplicateCastMember(replacement, nullptr, id.member);
		Score *score = movie->getScore();
		score->refreshPointersForCastMemberID(id);
		movie->markModified(id);
		return;
	}

	if (!member->hasField(field)) {
		warning("Lingo::setTheCast(): %s has no property '%s'", id.asString().c_str(), field2str(field));
		return;
	}

#ifdef USE_RUFFLE
	if (field == kTheFileName) {
		if (CastMember *flash = Flash::replaceForFile(movie->getCast(id), id.member, member, d.asString())) {
			member = flash;
			movie->getScore()->refreshPointersForCastMemberID(id);
		}
	}
#endif

	member->setField(field, d);
	movie->markModified(id);
}

Datum Lingo::getTheCastLib(Datum &id1, int field) {
	Datum d;
	if (id1.type != CASTLIBREF) {
		warning("Lingo::getTheCastLib(): Expected CASTLIBREF, not %s", id1.type2str());
		return d;
	}

	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::getTheCast(): No movie loaded");
		return d;
	}
	Cast *cast = movie->getCast(CastMemberID(0, id1.u.i));
	if (!cast) {
		g_lingo->lingoError("Lingo::getTheCastLib(): Cast lib %s not found", id1.asString().c_str());
		return d;
	}

	switch (field) {
	case kTheFileName:
		// The cast archive may not be attached yet, e.g. when Lingo runs
		// before the movie finished loading.
		if (cast->getArchive())
			d = cast->getArchive()->getPathName().toString(g_director->_dirSeparator);
		else
			d = Common::String();
		break;
	case kTheName:
		d = cast->getCastName();
		break;
	case kTheNumber:
		d = cast->_castLibID;
		break;
	case kThePreLoadMode:
		warning("STUB: Lingo::getTheCastLib(): preLoadMode not implemented");
		break;
	case kTheSelectionField:
		warning("STUB: Lingo::getTheCastLib(): selection not implemented");
		d.type = ARRAY;
		d.u.farr = new FArray();
		d.u.farr->arr.push_back(1);
		d.u.farr->arr.push_back(1);
		break;
	default:
		break;
	}

	return d;
}

void Lingo::setTheCastLib(Datum &id1, int field, Datum &d) {
	if (id1.type != CASTLIBREF) {
		warning("Lingo::setTheCastLib(): Expected CASTLIBREF, not %s", id1.type2str());
		return;
	}
	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::setTheCastLib(): No movie loaded");
		return;
	}
	Cast *cast = movie->getCast(CastMemberID(0, id1.u.i));
	if (!cast) {
		g_lingo->lingoError("Lingo::setTheCastLib(): Cast lib %s not found", id1.asString().c_str());
		return;
	}

	switch (field) {
	case kTheFileName:
		{
			Common::Path castPath = findCastPath(d.asString());
			movie->loadCastLibFrom(id1.u.i, castPath);
			// Director marks the movie as changed when a cast library is relinked
			movie->_isModified = true;
		}
		break;
	case kTheName:
		movie->setCastLibName(d.asString(), id1.u.i);
		movie->_isModified = true;
		break;
	case kTheNumber:
		warning("Lingo::setTheCastLib(): number is read-only");
		break;
	case kThePreLoadMode:
		warning("STUB: Lingo::setTheCastLib(): preLoadMode not implemented");
		break;
	case kTheSelectionField:
		warning("STUB: Lingo::setTheCastLib(): selection not implemented");
		break;
	default:
		warning("STUB: Lingo::setTheCastLib(): unknown property %d", field);
		break;
	}
}


Datum Lingo::getTheField(Datum &id1, int field) {
	Datum d;

	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::getTheField(): No movie loaded");
		return d;
	}

	// A script and a field may share a name, so only look for fields. Unlike
	// a field reference (resolveFieldMember()), this doesn't fall back to
	// other members; not checked against the original.
	CastMemberID id = id1.asMemberID(kCastText);

	CastMember *member = movie->getCastMember(id);
	if (!member) {
		if (field == kTheLoaded) {
			d = 0;
		} else {
			g_lingo->lingoError("Lingo::getTheField(): %s not found", id.asString().c_str());
		}
		return d;
	}
	if (member->_type != kCastText) {
		g_lingo->lingoError("Lingo::getTheField(): %s is not a field", id.asString().c_str());
		return d;
	}

	if (!member->hasField(field)) {
		warning("Lingo::getTheField(): %s has no property '%s'", id.asString().c_str(), field2str(field));
		return d;
	}

	d = member->getField(field);

	return d;
}

void Lingo::setTheField(Datum &id1, int field, Datum &d) {
	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::setTheField(): No movie loaded");
		return;
	}

	// A script and a field may share a name, so only look for fields. Unlike
	// a field reference (resolveFieldMember()), this doesn't fall back to
	// other members; not checked against the original.
	CastMemberID id = id1.asMemberID(kCastText);

	CastMember *member = movie->getCastMember(id);
	if (!member) {
		g_lingo->lingoError("Lingo::setTheField(): %s not found", id.asString().c_str());
		return;
	}
	if (member->_type != kCastText) {
		g_lingo->lingoError("Lingo::setTheField(): %s is not a field", id.asString().c_str());
		return;
	}

	if (!member->hasField(field)) {
		warning("Lingo::setTheField(): %s has no property '%s'", id.asString().c_str(), field2str(field));
		return;
	}

	member->setField(field, d);
	movie->markModified(id);
}

Datum Lingo::getTheChunk(Datum &chunk, int field) {
	Datum d;

	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::getTheChunk(): No movie loaded");
		return d;
	}

	if (chunk.type != CHUNKREF) {
		warning("BUILDBOT: Lingo::getTheChunk(): bad chunk ref type: %s", chunk.type2str());
		return d;
	}

	int start, end;
	start = chunk.u.cref->start;
	end = chunk.u.cref->end;
	Datum src = chunk.u.cref->source;
	while (src.type == CHUNKREF) {
		start += src.u.cref->start;
		end += src.u.cref->start;
		src = src.u.cref->source;
	}
	if (!src.isCastRef()) {
		warning("BUILDBOT: Lingo::getTheChunk(): bad chunk ref field type: %s", src.type2str());
		return d;
	}

	CastMemberID memberID = *src.u.cast;
	CastMember *member = movie->getCastMember(memberID);
	if (!member) {
		g_lingo->lingoError("Lingo::getTheChunk(): %s not found", memberID.asString().c_str());
		return d;
	}
	if (member->_type != kCastText && !member->hasChunkField(field)) {
		g_lingo->lingoError("Lingo::getTheChunk(): %s is not a field", memberID.asString().c_str());
		return d;
	}

	if (!member->hasChunkField(field)) {
		warning("Lingo::getTheChunk(): %s has no chunk property '%s'", memberID.asString().c_str(), field2str(field));
		return d;
	}

	d = member->getChunkField(field, start, end);

	return d;
}

void Lingo::setTheChunk(Datum &chunk, int field, Datum &d) {
	Movie *movie = _vm->getCurrentMovie();
	if (!movie) {
		warning("Lingo::setTheChunk(): No movie loaded");
		return;
	}

	if (chunk.type != CHUNKREF) {
		warning("BUILDBOT: Lingo::setTheChunk(): bad chunk ref type: %s", chunk.type2str());
		return;
	}

	int start, end;
	start = chunk.u.cref->start;
	end = chunk.u.cref->end;
	Datum src = chunk.u.cref->source;
	while (src.type == CHUNKREF) {
		start += src.u.cref->start;
		end += src.u.cref->start;
		src = src.u.cref->source;
	}
	if (!src.isCastRef()) {
		warning("BUILDBOT: Lingo::setTheChunk(): bad chunk ref field type: %s", src.type2str());
		return;
	}

	CastMemberID memberID = *src.u.cast;
	CastMember *member = movie->getCastMember(memberID);
	if (!member) {
		g_lingo->lingoError("Lingo::setTheChunk(): %s not found", memberID.asString().c_str());
		return;
	}
	if (member->_type != kCastText && !member->hasChunkField(field)) {
		g_lingo->lingoError("Lingo::setTheChunk(): %s is not a field", memberID.asString().c_str());
		return;
	}

	if (!member->hasChunkField(field)) {
		warning("Lingo::setTheChunk(): %s has no chunk property '%s'", memberID.asString().c_str(), field2str(field));
		return;
	}

	member->setChunkField(field, start, end, d);
}

// The Xtra member shown by a sprite: asset Xtras add sprite properties.
// From D6 on, QuickTime members are the "QuickTime 3" asset Xtra, loaded
// as digital video, so their member properties work on sprites too
// (Bad Milk's intro waits for "the duration of sprite 1").
static CastMember *spriteXtraMember(const Datum &sprite) {
	Movie *movie = g_director->getCurrentMovie();
	Channel *channel = movie ? movie->getScore()->getChannelById(sprite.u.i) : nullptr;
	if (!channel || !channel->_sprite)
		return nullptr;
	CastMember *member = movie->getCastMember(channel->_sprite->_castId);
	if (!member)
		return nullptr;
	if (member->_type == kCastXtra)
		return member;
	if (member->_type == kCastDigitalVideo && g_director->getVersion() >= 600)
		return member;
	return nullptr;
}

// The behaviour a property of a sprite belongs to: the first one attached
// that has it, itself or through its ancestor. The sprite's own properties go
// before these, and the other behaviours don't see a change (measured in
// Director 8.5).
static AbstractObject *spriteBehaviorWithProp(const Datum &sprite, const Common::String &propName) {
	if (g_director->getVersion() < 700)
		return nullptr;
	Movie *movie = g_director->getCurrentMovie();
	Channel *channel = movie ? movie->getScore()->getChannelById(sprite.u.i) : nullptr;
	if (!channel)
		return nullptr;
	for (auto &it : channel->scriptInstances()) {
		if (it.type == OBJECT && !it.u.obj->isDisposed() && it.u.obj->hasProp(propName))
			return it.u.obj;
	}
	return nullptr;
}

static int getChunkFieldByName(const Common::String &propName) {
	static const struct {
		const char *name;
		int field;
	} fields[] = {
		{ "color", kTheColor }, { "foreColor", kTheForeColor },
		{ "font", kTheTextFont }, { "fontSize", kTheTextSize }, { "fontStyle", kTheTextStyle },
		{ "textFont", kTheTextFont }, { "textSize", kTheTextSize }, { "textStyle", kTheTextStyle },
	};
	for (auto &f : fields)
		if (propName.equalsIgnoreCase(f.name))
			return f.field;
	return kTheNOField;
}

void Lingo::getObjectProp(Datum &obj, Common::String &propName) {
	Datum d;
	// "the string of" any value is what string() makes of it, script instances
	// and points included (measured in Director 8.5)
	if (_vm->getVersion() >= 800 && propName.equalsIgnoreCase("string") &&
			((obj.type == OBJECT && !obj.u.obj->hasProp(propName)) ||
			 obj.type == POINT || obj.type == RECT || obj.type == COLORREF)) {
		push(obj);
		LC::call(_builtinFuncs["string"], 1, true);
		return;
	}
	if (obj.type == OBJECT) {
		if (obj.u.obj->hasProp(propName)) {
			d = obj.u.obj->getProp(propName);
		} else if ((obj.u.obj->getObjType() & kXtraObj) && propName.equalsIgnoreCase("name")) {
			// Every Xtra has a name (The Jolly Post Office looks for "xtranet")
			d = Datum(obj.u.obj->getName());
			for (uint i = 0; i < _openXtraObjects.size() && i < _openXtras.size(); i++) {
				if (_openXtraObjects[i].type == OBJECT && _openXtraObjects[i].u.obj == obj.u.obj)
					d = Datum(_openXtras[i]);
			}
		} else {
			g_lingo->lingoError("Lingo::getObjectProp: Object <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		}
		g_lingo->push(d);
		g_debugger->propReadHook(propName);
		return;
	} else if (obj.type == PARRAY) {
		int index = LC::compareArrays(LC::eqData, obj, propName, true).u.i;
		if (index > 0) {
			d = obj.u.parr->arr[index - 1].v;
		} else if (propName.equalsIgnoreCase("count")) {
			// A property of that name goes first (measured in Director MX 2004)
			d = Datum((int)obj.u.parr->arr.size());
		}
		g_lingo->push(d);
		g_debugger->propReadHook(propName);
		return;
	} else if (obj.type == POINT) {
		if (propName.equalsIgnoreCase("locH")) {
			d = obj.u.farr->arr[0];
		} else if (propName.equalsIgnoreCase("locV")) {
			d = obj.u.farr->arr[1];
		} else {
			g_lingo->lingoError("Lingo::getObjectProp: Point <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		}
		g_lingo->push(d);
		g_debugger->propReadHook(propName);
		return;
	} else if (obj.type == RECT) {
		if (propName.equalsIgnoreCase("left")) {
			d = obj.u.farr->arr[0];
		} else if (propName.equalsIgnoreCase("top")) {
			d = obj.u.farr->arr[1];
		} else if (propName.equalsIgnoreCase("right")) {
			d = obj.u.farr->arr[2];
		} else if (propName.equalsIgnoreCase("bottom")) {
			d = obj.u.farr->arr[3];
		} else if (propName.equalsIgnoreCase("width")) {
			d = obj.u.farr->arr[2].asInt() - obj.u.farr->arr[0].asInt();
		} else if (propName.equalsIgnoreCase("height")) {
			d = obj.u.farr->arr[3].asInt() - obj.u.farr->arr[1].asInt();
		} else {
			g_lingo->lingoError("Lingo::getObjectProp: Rect <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		}
		g_lingo->push(d);
		g_debugger->propReadHook(propName);
		return;
	} else if (obj.type == PICTUREREF && _vm->getVersion() >= 800) {
		// Image objects
		LingoImage image(obj);
		if (!image.isValid() || !image.getProp(propName, d))
			g_lingo->lingoError("Lingo::getObjectProp: Image <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		g_lingo->push(d);
		g_debugger->propReadHook(propName);
		return;
	} else if (obj.type == COLORREF) {
		byte r, g, b;
		obj.u.color->getRGB(r, g, b);
		if (propName.equalsIgnoreCase("red")) {
			d = r;
		} else if (propName.equalsIgnoreCase("green")) {
			d = g;
		} else if (propName.equalsIgnoreCase("blue")) {
			d = b;
		} else if (propName.equalsIgnoreCase("paletteIndex")) {
			d = obj.u.color->getPaletteIndex();
		} else if (propName.equalsIgnoreCase("colorType")) {
			d = Datum(Common::String(obj.u.color->isRGB ? "rgb" : "paletteIndex"));
			d.type = SYMBOL;
		} else if (propName.equalsIgnoreCase("ilk")) {
			d = Datum(Common::String("color"));
			d.type = SYMBOL;
		} else {
			g_lingo->lingoError("Lingo::getObjectProp: Color <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		}
		g_lingo->push(d);
		g_debugger->propReadHook(propName);
		return;
	} else if (obj.type == CASTREF) {
		Movie *movie = _vm->getCurrentMovie();
		if (!movie) {
			g_lingo->lingoError("Lingo::getObjectProp(): No movie loaded");
			g_lingo->push(d);
			return;
		}

		CastMemberID id = *obj.u.cast;
		CastMember *member = movie->getCastMember(id);
		if (!member) {
			// No matching cast member. Many of the fields are accessible
			// to indicate the cast member is empty, however the
			// rest will throw a Lingo error.
			Common::String key = Common::String::format("%d%s", kTheCast, propName.c_str());
			bool emptyAllowed = false;
			if (_theEntityFields.contains(key)) {
				emptyAllowed = true;
				switch (_theEntityFields[key]->field) {
				case kTheCastType:
				case kTheType:
					d = Datum("empty");
					d.type = SYMBOL;
					break;
				case kTheFileName:
				case kTheScriptText:
					d = Datum("");
					break;
				case kTheHeight:
				case kTheLoaded:
				case kTheModified:
				case kThePurgePriority:
				case kTheWidth:
				case kTheCenter:
				case kTheFrameRate:
				case kThePausedAtStart:
				case kThePreLoad:
				case kTheDepth:
				case kThePalette:
					d = Datum(0);
					break;
				case kTheCrop:
				case kTheVideo:
					d = Datum(1);
					break;
				case kTheRect:
					d = Datum(Common::Rect(0, 0, 0, 0));
					break;
				case kTheRegPoint:
					d = Datum(Common::Point(0, 0));
					break;
				case kTheNumber:
					if (g_director->getVersion() >= 500) {
						d = Datum(id.toMultiplex());
					} else {
						d = Datum(id.member);
					}
					break;
				default:
					emptyAllowed = false;
					break;
				}
			}

			if (id.member <= getMembersNum(id.castLib)) {
				// Cast member ID is within range (i.e. less than max)
				// In real Director, accessing -any- of the properties will
				// be allowed, but return garbage.
				warning("Lingo::getObjectProp(): %s not found, but within cast ID range", id.asString().c_str());
			} else if (!emptyAllowed) {
				// Cast member ID is out of range, throw a Lingo error
				g_lingo->lingoError("Lingo::getObjectProp(): %s not found and out of cast ID range", id.asString().c_str());
			}

			g_lingo->push(d);
			return;
		}

		if (propName.equals("media")) {
			// every time "the media" is invoked, a new copy is made.
			member->load();
			d = Datum(member->duplicate(nullptr, 0));
			g_lingo->push(d);
			return;
		}

		if (member->hasProp(propName)) {
			d = member->getProp(propName);
		} else {
			g_lingo->lingoError("Lingo::getObjectProp(): %s has no property '%s'", id.asString().c_str(), propName.c_str());
		}
		g_lingo->push(d);
		return;
	} else if (obj.type == CASTLIBREF) {
		Common::String key = Common::String::format("%d%s", kTheCastLib, propName.c_str());
		if (_theEntityFields.contains(key)) {
			d = getTheCastLib(obj, _theEntityFields[key]->field);
		}
		g_lingo->push(d);
		return;
	} else if (obj.type == SPRITEREF) {
		Common::String key = Common::String::format("%d%s", kTheSprite, propName.c_str());
		CastMember *spriteMember = spriteXtraMember(obj);
		Channel *spriteChannel = spriteMember ? _vm->getCurrentMovie()->getScore()->getChannelById(obj.u.i) : nullptr;
		if (_theEntityFields.contains(key)) {
			d = getTheSprite(obj, _theEntityFields[key]->field);
		} else if (spriteMember && spriteMember->getSpriteProp(spriteChannel, propName, d)) {
			// A property of the sprite's Xtra instance
		} else if (spriteMember && spriteMember->hasProp(propName)) {
			// A sprite property of an asset Xtra (Egypt's mmDithFileName)
			d = spriteMember->getProp(propName);
		} else if (AbstractObject *behavior = spriteBehaviorWithProp(obj, propName)) {
			d = behavior->getProp(propName);
			g_debugger->propReadHook(propName);
		} else if (propName.equalsIgnoreCase("frame")) {
			// Flash sprite frame. Flash is not played, so report the
			// member's last frame as reached.
			Channel *channel = _vm->getCurrentMovie()->getScore()->getChannelById(obj.u.i);
			CastMember *member = channel && channel->_sprite ? _vm->getCurrentMovie()->getCastMember(channel->_sprite->_castId) : nullptr;
			if (member && member->_type == kCastXtra && member->hasProp("frameCount"))
				d = member->getProp("frameCount");
			else
				d = Datum(0);
		}
		g_lingo->push(d);
		return;
	} else if (obj.type == CHUNKREF) {
		// member("x").char[1..3].foreColor
		int field = getChunkFieldByName(propName);
		if (field != kTheNOField) {
			d = getTheChunk(obj, field);
			g_lingo->push(d);
			return;
		}
	}

	if (_builtinFuncs.contains(propName) && _builtinFuncs[propName].nargs == 1) {
		push(obj);
		LC::call(_builtinFuncs[propName], 1, true);
		return;
	}
	g_lingo->lingoError("Lingo::getObjectProp: Invalid object: %s", obj.asString(true).c_str());
	g_lingo->push(d);
}

void Lingo::setObjectProp(Datum &obj, Common::String &propName, Datum &val) {
	if (obj.type == OBJECT) {
		if (obj.u.obj->hasProp(propName)) {
			obj.u.obj->setProp(propName, val);
			g_debugger->propWriteHook(propName);
		} else {
			g_lingo->lingoError("Lingo::setObjectProp: Object <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		}
	} else if (obj.type == PARRAY) {
		int index = LC::compareArrays(LC::eqData, obj, propName, true).u.i;
		if (index > 0) {
			obj.u.parr->arr[index - 1].v = val;
		} else {
			PCell cell = PCell(propName, val);
			obj.u.parr->arr.push_back(cell);
		}
		g_debugger->propWriteHook(propName);
	} else if (obj.type == COLORREF) {
		// Setting a component turns a palette colour into an RGB one
		ColorRef &color = *obj.u.color;
		byte r, g, b;
		color.getRGB(r, g, b);
		if (propName.equalsIgnoreCase("red")) {
			color.setRGB(CLIP(val.asInt(), 0, 255), g, b);
		} else if (propName.equalsIgnoreCase("green")) {
			color.setRGB(r, CLIP(val.asInt(), 0, 255), b);
		} else if (propName.equalsIgnoreCase("blue")) {
			color.setRGB(r, g, CLIP(val.asInt(), 0, 255));
		} else if (propName.equalsIgnoreCase("paletteIndex")) {
			color.setPaletteIndex(CLIP(val.asInt(), 0, 255));
		} else if (propName.equalsIgnoreCase("colorType")) {
			Common::String colorType = val.asString();
			if (colorType.equalsIgnoreCase("rgb"))
				color.setRGB(r, g, b);
			else if (colorType.equalsIgnoreCase("paletteIndex"))
				color.setPaletteIndex(color.getPaletteIndex());
			else
				g_lingo->lingoError("Lingo::setObjectProp: Invalid colorType #%s", colorType.c_str());
		} else {
			g_lingo->lingoError("Lingo::setObjectProp: Color <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		}
		g_debugger->propWriteHook(propName);
		return;
	} else if (obj.type == PICTUREREF && _vm->getVersion() >= 800) {
		LingoImage image(obj);
		if (!image.isValid() || !image.setProp(propName, val))
			g_lingo->lingoError("Lingo::setObjectProp: Image <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		g_debugger->propWriteHook(propName);
		return;
	} else if (obj.type == POINT) {
		if (propName.equalsIgnoreCase("locH")) {
			obj.u.farr->arr[0] = val.asInt();
		} else if (propName.equalsIgnoreCase("locV")) {
			obj.u.farr->arr[1] = val.asInt();
		} else {
			g_lingo->lingoError("Lingo::setObjectProp: Point <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		}
		g_debugger->propWriteHook(propName);
		return;
	} else if (obj.type == RECT) {
		if (propName.equalsIgnoreCase("left")) {
			obj.u.farr->arr[0] = val.asInt();
		} else if (propName.equalsIgnoreCase("top")) {
			obj.u.farr->arr[1] = val.asInt();
		} else if (propName.equalsIgnoreCase("right")) {
			obj.u.farr->arr[2] = val.asInt();
		} else if (propName.equalsIgnoreCase("bottom")) {
			obj.u.farr->arr[3] = val.asInt();
		} else if (propName.equalsIgnoreCase("width")) {
			obj.u.farr->arr[2] = obj.u.farr->arr[0].asInt() + val.asInt();
		} else if (propName.equalsIgnoreCase("height")) {
			obj.u.farr->arr[3] = obj.u.farr->arr[1].asInt() + val.asInt();
		} else {
			g_lingo->lingoError("Lingo::setObjectProp: Rect <%s> has no property '%s'", obj.asString(true).c_str(), propName.c_str());
		}
		g_debugger->propWriteHook(propName);
		return;
	} else if (obj.type == CASTREF) {
		Movie *movie = _vm->getCurrentMovie();
		if (!movie) {
			g_lingo->lingoError("Lingo::setObjectProp(): No movie loaded");
			return;
		}

		CastMemberID id = *obj.u.cast;
		CastMember *member = movie->getCastMember(id);
		if (!member) {
			Common::String key = Common::String::format("%d%s", kTheCast, propName.c_str());
			bool emptyAllowed = false;
			if (_theEntityFields.contains(key)) {
				switch (_theEntityFields[key]->field) {
				case kTheScriptText:
					// D4 ignores it, D5 stops the handler with "Script error:
					// Error" (T_SCRT01 in D4-unit and D5-unit)
					emptyAllowed = _vm->getVersion() < 500 || _vm->getVersion() >= 600;
					break;
				case kTheFileName:
				case kTheLoaded:
				case kThePurgePriority:
				case kTheCenter:
				case kTheFrameRate:
				case kThePausedAtStart:
				case kThePreLoad:
				case kThePalette:
				case kTheCrop:
				case kTheRegPoint:
					emptyAllowed = true;
					break;
				default:
					break;
				}
			}

			if (emptyAllowed) {
				return;
			}
			g_lingo->lingoError("Lingo::setObjectProp(): %s not found", id.asString().c_str());
			return;
		}

		if (propName.equals("media")) {
			if (val.type != MEDIA) {
				warning("Lingo::setObjectProp(): setting the media with a non-MEDIA object, ignoring");
				return;
			}
			CastMember *replacement = (CastMember *)val.u.obj;
			Cast *cast = movie->getCast(id);
			cast->duplicateCastMember(replacement, nullptr, id.member);
			Score *score = movie->getScore();
			score->refreshPointersForCastMemberID(id);
			movie->markModified(id);
			return;
		}

#ifdef USE_RUFFLE
		if (propName.equalsIgnoreCase("fileName")) {
			if (CastMember *flash = Flash::replaceForFile(movie->getCast(id), id.member, member, val.asString())) {
				member = flash;
				movie->getScore()->refreshPointersForCastMemberID(id);
			}
		}
#endif

		if (member->hasProp(propName)) {
			member->setProp(propName, val);
			movie->markModified(id);
		} else {
			g_lingo->lingoError("Lingo::setObjectProp(): %s has no property '%s'", id.asString().c_str(), propName.c_str());
		}
	} else if (obj.type == CASTLIBREF) {
		Common::String key = Common::String::format("%d%s", kTheCastLib, propName.c_str());
		if (_theEntityFields.contains(key)) {
			setTheCastLib(obj, _theEntityFields[key]->field, val);
		}
	} else if (obj.type == SPRITEREF) {
		Common::String key = Common::String::format("%d%s", kTheSprite, propName.c_str());
		CastMember *spriteMember = spriteXtraMember(obj);
		Channel *spriteChannel = spriteMember ? _vm->getCurrentMovie()->getScore()->getChannelById(obj.u.i) : nullptr;
		if (_theEntityFields.contains(key)) {
			setTheSprite(obj, _theEntityFields[key]->field, val);
		} else if (spriteMember && spriteMember->setSpriteProp(spriteChannel, propName, val)) {
			// A property of the sprite's Xtra instance
		} else if (spriteMember && spriteMember->hasProp(propName)) {
			spriteMember->setProp(propName, val);
		} else if (AbstractObject *behavior = spriteBehaviorWithProp(obj, propName)) {
			behavior->setProp(propName, val);
			g_debugger->propWriteHook(propName);
		} else {
			g_lingo->lingoError("Lingo::setObjectProp(): sprite has no property '%s'", propName.c_str());
		}
	} else if (obj.type == CHUNKREF && getChunkFieldByName(propName) != kTheNOField) {
		setTheChunk(obj, getChunkFieldByName(propName), val);
	} else {
		g_lingo->lingoError("Lingo::setObjectProp: Invalid object: %s", obj.asString(true).c_str());
	}
}

static const char *mfull[] = {
	"January", "February", "March", "April", "May", "June",
	"July", "August", "September", "October", "November", "December"
};

static const char *wday[] = {
	"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
};

static void addListProp(Datum &list, const char *name, const Datum &value) {
	Datum prop{Common::String(name)};
	prop.type = SYMBOL;
	list.u.parr->arr.push_back(PCell(prop, value));
}

static Datum makeSymbol(const char *name) {
	Datum d{Common::String(name)};
	d.type = SYMBOL;
	return d;
}

Datum Lingo::getTheEnvironment() {
	Datum noId;
	Datum d;
	d.type = PARRAY;
	d.u.parr = new PArray;

	addListProp(d, "platform", getTheEntity(kThePlatform, noId, kTheNOField));
	addListProp(d, "runMode", getTheEntity(kTheRunMode, noId, kTheNOField));
	addListProp(d, "colorDepth", getTheEntity(kTheColorDepth, noId, kTheNOField));
	addListProp(d, "internetConnected", makeSymbol("offline"));
	addListProp(d, "uiLanguage", Datum(Common::String("English")));
	addListProp(d, "osLanguage", Datum(Common::String("English")));
	addListProp(d, "productBuildVersion", getTheEntity(kTheProductVersion, noId, kTheNOField));
	if (_vm->getVersion() >= 1000)
		addListProp(d, "osVersion", Datum(Common::String(_vm->getPlatform() == Common::kPlatformWindows ? "Windows XP,5,1,148,2,Service Pack 3" : "Macintosh OS 10.4.11")));
	return d;
}

// The original gives a date value. We have none, so this is a property list
// with the same properties: reading them works, calculating with dates doesn't.
Datum Lingo::getTheSystemDate() {
	TimeDate t;
	g_system->getTimeAndDate(t);

	if (g_director->_forceDate.tm_year != -1) {
		t.tm_year = g_director->_forceDate.tm_year;
		t.tm_mon = g_director->_forceDate.tm_mon;
		t.tm_mday = g_director->_forceDate.tm_mday;
	}

	Datum d;
	d.type = PARRAY;
	d.u.parr = new PArray;

	addListProp(d, "year", Datum(t.tm_year + 1900));
	addListProp(d, "month", Datum(t.tm_mon + 1));
	addListProp(d, "day", Datum(t.tm_mday));
	addListProp(d, "seconds", Datum(t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec));
	return d;
}

Datum Lingo::getTheDate(int field) {
	TimeDate t;
	g_system->getTimeAndDate(t);

	if (g_director->_forceDate.tm_year != -1) {
		// Override date portion
		t.tm_year = g_director->_forceDate.tm_year;
		t.tm_mon = g_director->_forceDate.tm_mon;
		t.tm_wday = g_director->_forceDate.tm_wday;
		t.tm_mday = g_director->_forceDate.tm_mday;
	}

	Common::String s;

	Datum d;
	d.type = STRING;

	const char *m = mfull[t.tm_mon];
	const char *w = wday[t.tm_wday];

	switch (field) {
	case kTheAbbr:	// "Sat, Sep 7, 1991"
		s = Common::String::format("%c%c%c, %c%c%c %d, %d", w[0], w[1], w[2], m[0], m[1], m[2], t.tm_mday, t.tm_year + 1900);
		break;

	case kTheLong:	// "Saturday, September 7, 1991"
		s = Common::String::format("%s, %s %d, %d", w, m, t.tm_mday, t.tm_year + 1900);
		break;

	default:		// "9/7/91"
		s = Common::String::format("%d/%d/%02d", t.tm_mon + 1, t.tm_mday, t.tm_year % 100);
		break;
	}

	d.u.s = new Common::String(s);

	return d;
}

Datum Lingo::getTheTime(int field) {
	TimeDate t;
	g_system->getTimeAndDate(t);

	Common::String s;

	Datum d;
	d.type = STRING;

	// A 12-hour clock: the hour after midnight and noon is 12, not 0
	// (real D4 under Windows says "12:07 AM" and "12:07 PM")
	int hour = (t.tm_hour + 11) % 12 + 1;

	switch (field) {
	case kTheLong:
		s = Common::String::format("%d:%02d:%02d %s", hour, t.tm_min, t.tm_sec, t.tm_hour < 12 ? "AM" : "PM");
		break;

	default:
		s = Common::String::format("%d:%02d %s", hour, t.tm_min, t.tm_hour < 12 ? "AM" : "PM");
		break;
	}

	d.u.s = new Common::String(s);

	return d;
}

Datum Lingo::getTheDeskTopRectList() {
	// Returns dimensions of each monitor. Without the desktop the
	// screen shrinks to the stage, so report the desktop size the game
	// runs in (640x480 for GF_640x480), not the screen surface.
	Datum monitorSize;
	monitorSize.type = RECT;
	monitorSize.u.farr = new FArray;
	monitorSize.u.farr->arr.push_back(0);
	monitorSize.u.farr->arr.push_back(0);
	monitorSize.u.farr->arr.push_back(g_director->_wmWidth);
	monitorSize.u.farr->arr.push_back(g_director->_wmHeight);

	Datum d;
	d.type = ARRAY;
	d.u.farr = new FArray;
	d.u.farr->arr.push_back(monitorSize);

	return d;
}

} // End of namespace Director
