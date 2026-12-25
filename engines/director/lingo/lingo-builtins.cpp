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

#include "common/system.h"
#include "common/translation.h"

#include "director/types.h"
#include "gui/message.h"

#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/debugger.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/picture.h"
#include "director/score.h"
#include "director/sound.h"
#include "director/sprite.h"
#include "director/stxt.h"
#include "director/util.h"
#include "director/videoworks-window.h"
#include "director/window.h"
#include "director/castmember/castmember.h"
#include "director/castmember/bitmap.h"
#ifdef USE_RUFFLE
#include "director/lingo/xtras-cast/flash.h"
#endif
#include "director/castmember/digitalvideo.h"
#include "director/castmember/palette.h"
#include "director/castmember/sound.h"
#include "director/castmember/text.h"
#include "director/castmember/transition.h"
#include "director/lingo/xtras-cast/mmbigimg.h"
#include "director/lingo/xtras-cast/textxtra.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-image.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-codegen.h"
#include "director/lingo/lingo-utils.h"

#include "image/pict.h"

namespace Director {

static const BuiltinProto builtins[] = {
	// Math
	{ "abs",			LB::b_abs,			1, 1, 200, FBLTIN },	// D2 function
	{ "atan",			LB::b_atan,			1, 1, 400, FBLTIN },	//			D4 f
	{ "bitAnd",			LB::b_bitAnd,		2, 2, 800, FBLTIN },	//						D8 f
	{ "bitNot",			LB::b_bitNot,		1, 1, 800, FBLTIN },	//						D8 f
	{ "bitOr",			LB::b_bitOr,		2, 2, 800, FBLTIN },	//						D8 f
	{ "bitXor",			LB::b_bitXor,		2, 2, 800, FBLTIN },	//						D8 f
	{ "cos",			LB::b_cos,			1, 1, 400, FBLTIN },	//			D4 f
	{ "exp",			LB::b_exp,			1, 1, 400, FBLTIN },	//			D4 f
	{ "float",			LB::b_float,		1, 1, 400, FBLTIN },	//			D4 f
	{ "integer",		LB::b_integer,		1, 1, 300, FBLTIN },	//		D3 f
	{ "log",			LB::b_log,			1, 1, 400, FBLTIN },	//			D4 f
	{ "pi",				LB::b_pi,			0, 0, 400, FBLTIN },	//			D4 f
	{ "power",			LB::b_power,		2, 2, 400, FBLTIN },	//			D4 f
	{ "random",			LB::b_random,		1, 1, 200, FBLTIN },	// D2 f
	{ "sin",			LB::b_sin,			1, 1, 400, FBLTIN },	//			D4 f
	{ "sqrt",			LB::b_sqrt,			1, 1, 200, FBLTIN },	// D2 f
	{ "tan",			LB::b_tan,			1, 1, 400, FBLTIN },	//			D4 f
	{ "void",			LB::b_void,			0, 0, 600, FBLTIN },	// 					D6 f
	// String
	{ "chars",			LB::b_chars,		3, 3, 200, FBLTIN },	// D2 f
	{ "charToNum",		LB::b_charToNum,	1, 1, 200, FBLTIN },	// D2 f
	{ "length",			LB::b_length,		1, 1, 200, FBLTIN },	// D2 f
	{ "numToChar",		LB::b_numToChar,	1, 1, 200, FBLTIN },	// D2 f
	{ "offset",			LB::b_offset,		2, 3, 200, FBLTIN },	// D2 f
	{ "string",			LB::b_string,		1, 1, 200, FBLTIN },	// D2 f
	{ "value",		 	LB::b_value,		1, 1, 200, FBLTIN },	// D2 f
	// Lists
	{ "add",			LB::b_add,			2, 2, 400, HBLTIN_LIST },	//			D4 handler
	{ "addAt",			LB::b_addAt,		3, 3, 400, HBLTIN_LIST },	//			D4 h
	{ "addProp",		LB::b_addProp,		3, 3, 400, HBLTIN_LIST },	//			D4 h
	{ "append",			LB::b_append,		2, 2, 400, HBLTIN_LIST },	//			D4 h
	{ "count",			LB::b_count,		1, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "deleteAll",		LB::b_deleteAll,	1, 1, 700, HBLTIN_LIST },	//					D7 h
	{ "deleteAt",		LB::b_deleteAt,		2, 2, 400, HBLTIN_LIST },	//			D4 h
	{ "deleteOne",		LB::b_deleteOne,	2, 2, 400, HBLTIN_LIST },	//			D4 h, documented in D5
	{ "deleteProp",		LB::b_deleteProp,	2, 2, 400, HBLTIN_LIST },	//			D4 h
	{ "duplicate",		LB::b_duplicateList,1, 2, 500, FBLTIN_LIST },	//				D5 f
	{ "findPos",		LB::b_findPos,		2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "findPosNear",	LB::b_findPosNear,	2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "getaProp",		LB::b_getaProp,		2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "getAt",			LB::b_getAt,		2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "getLast",		LB::b_getLast,		1, 1, 400, FBLTIN_LIST },	//			D4 f
	{ "getOne",			LB::b_getOne,		2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "getPos",			LB::b_getPos,		2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "getProp",		LB::b_getProp,		2, 4, 400, FBLTIN_LIST },	//			D4 f
	{ "getPropAt",		LB::b_getPropAt,	2, 2, 400, FBLTIN_LIST },	//			D4 f
	{ "copyPixels",		LB::b_copyPixels,	4, 5, 800, HBLTIN_LIST },	//						D8 fc
	{ "createMask",		LB::b_createMask,	1, 1, 800, FBLTIN_LIST },	//						D8 f
	{ "createMatte",	LB::b_createMatte,	1, 2, 800, FBLTIN_LIST },	//						D8 f
	{ "extractAlpha",	LB::b_extractAlpha,	1, 1, 800, FBLTIN_LIST },	//						D8 f
	{ "floodFill",		LB::b_floodFill,	3, 5, 800, HBLTIN_LIST },	//						D8 fc
	{ "trimWhiteSpace",	LB::b_trimWhiteSpace,	1, 1, 800, FBLTIN_LIST },	//					D8 f
	{ "image",			LB::b_image,		3, 5, 800, FBLTIN_LIST },	//						D8 f
	{ "setAlpha",		LB::b_setAlpha,		2, 2, 800, HBLTIN_LIST },	//						D8 fc
	{ "setPixel",		LB::b_setPixel,		3, 5, 800, HBLTIN_LIST },	//						D8 fc
	{ "crop",			LB::b_cropImage,	2, 5, 800, FBLTIN_LIST },	//						D8 f
	{ "draw",			LB::b_drawImage,	2, 7, 800, HBLTIN_LIST },	//						D8 fc
	{ "fill",			LB::b_fillImage,	2, 7, 800, HBLTIN_LIST },	//						D8 fc
	{ "getPixel",		LB::b_getPixel,		2, 4, 800, FBLTIN },		//						D8 f
	{ "handler",			LB::b_handler,		2, 2, 700, FBLTIN },		//					D7 f
	{ "handlers",		LB::b_handlers,		1, 1, 700, FBLTIN },		//					D7 f
	{ "getPropRef",		LB::b_getPropRef,	3, 4, 700, FBLTIN_LIST },	//					D7 (dot syntax)
	{ "list",			LB::b_list,			-1,0, 400, FBLTIN_LIST },	//			D4 f
	{ "listP",			LB::b_listP,		1, 1, 400, FBLTIN_LIST },	//			D4 f
	{ "max",			LB::b_max,			-1,0, 400, FBLTIN_LIST },	//			D4 f
	{ "min",			LB::b_min,			-1,0, 400, FBLTIN_LIST },	//			D4 f
	{ "setaProp",		LB::b_setaProp,		3, 3, 400, HBLTIN_LIST },	//			D4 h
	{ "setAt",			LB::b_setAt,		3, 3, 400, HBLTIN_LIST },	//			D4 h
	{ "setProp",		LB::b_setProp,		3, 4, 400, HBLTIN_LIST },	//			D4 h
	{ "sort",			LB::b_sort,			1, 1, 400, HBLTIN_LIST },	//			D4 h
	// Files
	{ "closeDA",	 	LB::b_closeDA, 		0, 0, 200, CBLTIN },	// D2 c
	{ "closeResFile",	LB::b_closeResFile,	0, 1, 200, CBLTIN },	// D2 c
	{ "closeXlib",		LB::b_closeXlib,	0, 1, 200, CBLTIN },	// D2 c
	{ "quickTimeVersion",	LB::b_quickTimeVersion,		0, 0, 600, FBLTIN },	//				D6 f, from the QT3 Xtra
	{ "getNthFileNameInFolder",LB::b_getNthFileNameInFolder,2,2,400,FBLTIN }, //D4 f
	{ "open",			LB::b_open,			1, 2, 200, CBLTIN },	// D2 c
	{ "openDA",	 		LB::b_openDA, 		1, 1, 200, CBLTIN },	// D2 c
	{ "openResFile",	LB::b_openResFile,	1, 1, 200, CBLTIN },	// D2 c
	{ "openXlib",		LB::b_openXlib,		1, 1, 200, CBLTIN },	// D2 c
	{ "save",			LB::b_save,			1, 2, 500, CBLTIN },	//				D5 c
	{ "saveMovie",		LB::b_saveMovie,	0, 1, 400, CBLTIN },	//			D4 c
	{ "setCallBack",	LB::b_setCallBack,	2, 2, 200, CBLTIN },	// D2 c
	{ "showResFile",	LB::b_showResFile,	0, 1, 200, CBLTIN },	// D2 c
	{ "showXlib",		LB::b_showXlib,		0, 1, 200, CBLTIN },	// D2 c
	{ "xFactoryList",	LB::b_xFactoryList,	1, 1, 300, FBLTIN },	//		D3 f
	{ "xtra",			LB::b_xtra,			1, 1, 500, FBLTIN },	//				D5 f
	// Control
	{ "abort",			LB::b_abort,		0, 0, 400, CBLTIN },	//			D4 c
	{ "cancelIdleLoad",	LB::b_cancelIdleLoad,1,1, 500, CBLTIN },	//				D5 c
	{ "call",			LB::b_call,			-1,0, 600, HBLTIN },	// 					D6 c (also usable as function)
	{ "callAncestor",	LB::b_callAncestor,	-1,0, 600, CBLTIN },	// 					D6 c
	{ "continue",		LB::b_continue,		0, 0, 200, CBLTIN },	// D2 c
	{ "dontPassEvent",	LB::b_dontPassEvent,0, 0, 200, CBLTIN },	// D2 c
	{ "delay",	 		LB::b_delay,		1, 1, 200, CBLTIN },	// D2 c
	{ "delete",			LB::b_delete,		1, 1, 800, CBLTIN },	//								D8 c
	{ "do",		 		LB::b_do,			1, 1, 200, CBLTIN },	// D2 c
	{ "finishIdleLoad",	LB::b_finishIdleLoad,1,1, 500, CBLTIN },	//				D5 c
	{ "go",		 		LB::b_go,			1, 2, 200, CBLTIN },	// D2 c
	{ "halt",	 		LB::b_halt,			0, 0, 400, CBLTIN },	//			D4 c
	{ "idleLoadDone",	LB::b_idleLoadDone,	1, 1, 500, FBLTIN },	//				D5 f
	{ "nothing",		LB::b_nothing,		0, 0, 200, CBLTIN },	// D2 c
	{ "pass",			LB::b_pass,			0, 0, 400, CBLTIN },	//			D4 c
	{ "pause",			LB::b_pause,		0, 0, 200, CBLTIN },	// D2 c
	{ "play",			LB::b_play,			0, 2, 200, CBLTIN },	// D2 c
	{ "rewind",			LB::b_rewind,		1, 1, 600, CBLTIN },	// D6 c, Flash sprites
	{ "playAccel",		LB::b_playAccel,	-1,0, 200, CBLTIN },	// D2
		// play done												// D2
	{ "preLoad",		LB::b_preLoad,		-1,0, 300, CBLTIN },	//		D3.1 c
	{ "preLoadCast",	LB::b_preLoadCast,	-1,0, 300, CBLTIN },	//		D3.1 c
	{ "preLoadMember",	LB::b_preLoadCast,	-1,0, 500, CBLTIN },	//				D5 c
	{ "preLoadMovie",	LB::b_preLoadMovie,	1, 1, 500, CBLTIN },	//				D5 c
	{ "quit",			LB::b_quit,			0, 0, 200, CBLTIN },	// D2 c
	{ "restart",		LB::b_restart,		0, 0, 200, CBLTIN },	// D2 c
	{ "return",			LB::b_return,		0, 1, 200, CBLTIN },	// D2 f
	{ "send",			LB::b_call,			-1,0, 400, HBLTIN },	//			D4 c, undocumented (also usable as function)
	{ "sendAncestor",	LB::b_callAncestor,	-1,0, 400, CBLTIN },	//			D4 c, undocumented
	{ "shutDown",		LB::b_shutDown,		0, 0, 200, CBLTIN },	// D2 c
	{ "startTimer",		LB::b_startTimer,	0, 0, 200, CBLTIN },	// D2 c
	{ "stopEvent",		LB::b_stopEvent,	0, 0, 600, CBLTIN },	//						D6 c
		// when keyDown												// D2
		// when mouseDown											// D2
		// when mouseUp												// D2
		// when timeOut												// D2
	// Types
	{ "factory",		LB::b_factory,		1, 1, 300, FBLTIN },	//		D3
	{ "floatP",			LB::b_floatP,		1, 1, 300, FBLTIN },	//		D3
	{ "ilk",	 		LB::b_ilk,			1, 2, 400, FBLTIN },	//			D4 f
	{ "integerp",		LB::b_integerp,		1, 1, 200, FBLTIN },	// D2 f
	{ "objectp",		LB::b_objectp,		1, 1, 200, FBLTIN },	// D2 f
	{ "pictureP",		LB::b_pictureP,		1, 1, 400, FBLTIN },	//			D4 f
	{ "pointInHyperlink", LB::b_pointInHyperlink, 2, 2, 700, FBLTIN },	//	D7 f
	{ "stringp",		LB::b_stringp,		1, 1, 200, FBLTIN },	// D2 f
	{ "symbolp",		LB::b_symbolp,		1, 1, 200, FBLTIN },	// D2 f
	{ "symbol",		LB::b_symbol,		1, 1, 600, FBLTIN },	//							D6 f
	{ "voidP",			LB::b_voidP,		1, 1, 400, FBLTIN },	//			D4 f
	// Misc
	{ "alert",	 		LB::b_alert,		1, 1, 200, CBLTIN },	// D2 c
	{ "clearGlobals",	LB::b_clearGlobals,	0, 0, 300, CBLTIN },	//		D3.1 c
	{ "cursor",	 		LB::b_cursor,		1, 1, 200, CBLTIN },	// D2 c
	{ "framesToHMS",	LB::b_framesToHMS,	4, 4, 300, FBLTIN },	//		D3 f
	{ "HMStoFrames",	LB::b_HMStoFrames,	4, 4, 300, FBLTIN },	//		D3 f
	{ "param",	 		LB::b_param,		1, 1, 400, FBLTIN },	//			D4 f
	{ "printFrom",	 	LB::b_printFrom,	-1,0, 200, CBLTIN },	// D2 c
	{ "put",			LB::b_put,			-1,0, 200, CBLTIN },	// D2
		// set														// D2
	{ "setPref",		LB::b_setPref,		2, 2, 600, CBLTIN },	// 					D6 c
	{ "showGlobals",	LB::b_showGlobals,	0, 0, 200, CBLTIN },	// D2 c
	{ "showLocals",		LB::b_showLocals,	0, 0, 200, CBLTIN },	// D2 c
	// Score
	{ "constrainH",		LB::b_constrainH,	2, 2, 200, FBLTIN },	// D2 f
	{ "constrainV",		LB::b_constrainV,	2, 2, 200, FBLTIN },	// D2 f
	{ "copyToClipBoard",LB::b_copyToClipBoard,1,1,400, CBLTIN }, 	//			D4 c
	{ "duplicate",		LB::b_duplicate,	1, 2, 400, CBLTIN },	//			D4 c
	{ "editableText",	LB::b_editableText,	0, 0, 200, CBLTIN },	// D2
	{ "erase",			LB::b_erase,		1, 1, 400, CBLTIN },	//			D4 c
	{ "findEmpty",		LB::b_findEmpty,	1, 1, 400, FBLTIN },	//			D4 f
		// go															// D2
	{ "importFileInto",	LB::b_importFileInto,2,2, 400, CBLTIN },	//			D4 c
	{ "installMenu",	LB::b_installMenu,	1, 1, 200, CBLTIN },	// D2 c
	{ "label",			LB::b_label,		1, 1, 200, FBLTIN },	// D2 f
	{ "marker",			LB::b_marker,		1, 1, 200, FBLTIN },	// D2 f
	{ "move",			LB::b_move,			1, 2, 400, CBLTIN },	//			D4 c
	{ "new",			LB::b_new,			1, 2, 500, FBLTIN },	//				D5 f
	{ "moveableSprite",	LB::b_moveableSprite,0, 0, 200, CBLTIN },	// D2, FIXME: the field in D4+
	{ "pasteClipBoardInto",LB::b_pasteClipBoardInto,1,1,400,CBLTIN },//			D4 c
	{ "puppetPalette",	LB::b_puppetPalette, -1,0, 200, CBLTIN },	// D2 c
	{ "puppetSound",	LB::b_puppetSound,	-1,0, 200, CBLTIN },	// D2 c
	{ "puppetSprite",	LB::b_puppetSprite,	-1,0, 200, CBLTIN },	// D2 c
	{ "puppetTempo",	LB::b_puppetTempo,	1, 1, 200, CBLTIN },	// D2 c
	{ "puppetTransition",LB::b_puppetTransition,-1,0,200, CBLTIN },	// D2 c
	{ "ramNeeded",		LB::b_ramNeeded,	2, 2, 300, FBLTIN },	//		D3.1 f
	{ "rollOver",		LB::b_rollOver,		0, 1, 200, FBLTIN },	// D2 f
	{ "sendAllSprites",	LB::b_sendAllSprites,-1,0,600, HBLTIN },	// 					D6 c (also usable as function)
	{ "sendSprite",		LB::b_sendSprite,	-1,0, 600, HBLTIN },	// 					D6 c (also usable as function)
	{ "setContents",	LB::b_setContents,	2, 2, 700, CBLTIN },	//						D7 c (put into member)
	{ "setContentsAfter",LB::b_setContentsAfter,2,2,700, CBLTIN },	//						D7 c (put after member)
	{ "setContentsBefore",LB::b_setContentsBefore,2,2,700,CBLTIN },	//						D7 c (put before member)
	{ "spriteBox",		LB::b_spriteBox,	5, 5, 200, CBLTIN },	// D2 c
	{ "unLoad",			LB::b_unLoad,		0, 2, 300, CBLTIN },	//		D3.1 c
	{ "unLoadCast",		LB::b_unLoadCast,	0, 2, 300, CBLTIN },	//		D3.1 c
	{ "unLoadMember",	LB::b_unLoadCast,	0, 2, 500, CBLTIN },	//				D5 c
	{ "unLoadMovie",	LB::b_unLoadMovie,	1, 1, 500, CBLTIN },	//				D5 c
	{ "updateStage",	LB::b_updateStage,	0, 0, 200, CBLTIN },	// D2 c
	{ "videoWorksWindow", LB::b_videoWorksWindow, -1,0, 200, CBLTIN },	// not in Director, for converted VideoWorks II movies
	{ "zoomBox",		LB::b_zoomBox,		-1,0, 200, CBLTIN },	// D2 c
	{"immediateSprite", LB::b_immediateSprite,-1,0,200,CBLTIN },	// D2 c
	// Score recording
	{ "clearFrame",		LB::b_clearFrame,	0, 0, 500, CBLTIN },	//				D5 c
	{ "deleteFrame",	LB::b_deleteFrame,	0, 0, 500, CBLTIN },	//				D5 c
	{ "duplicateFrame",	LB::b_duplicateFrame,0,0, 500, CBLTIN },	//				D5 c
	{ "insertFrame",	LB::b_insertFrame,	0, 0, 500, CBLTIN },	//				D5 c
	{ "updateFrame",	LB::b_updateFrame,	0, 0, 500, CBLTIN },	//				D5 c
	// Color
	{ "color",			LB::b_color,		2, 4, 700, FBLTIN },	//							D7 f
	{ "paletteIndex",	LB::b_paletteIndex,	1, 1, 700, FBLTIN },	//							D7 f
	{ "rgb",			LB::b_rgb,			1, 3, 700, FBLTIN },	//							D7 f
	// Point
	{ "point",			LB::b_point,		2, 2, 400, FBLTIN },	//			D4 f
	// Rect
	{ "inflate",        LB::b_inflate,      2, 3, 400, FBLTIN },    //			D4 f
	{ "inside",			LB::b_inside,		2, 2, 400, FBLTIN },	//			D4 f
	{ "intersect",		LB::b_intersect,	2, 2, 400, FBLTIN },	//			D4 f
	{ "map",			LB::b_map,			3, 3, 400, FBLTIN },	//			D4 f
	{ "rect",			LB::b_rect,			2, 4, 400, FBLTIN },	//			D4 f
	{ "union",			LB::b_union,		2, 2, 400, FBLTIN },	//			D4 f
	// Sound
	{ "beep",	 		LB::b_beep,			0, 1, 200, CBLTIN },	// D2
	{ "isPastCuePoint",LB::b_isPastCuePoint,2, 2, 600, FBLTIN },	// 					D6 f
	{ "mci",	 		LB::b_mci,			1, 1, 300, CBLTIN },	//		D3.1 c
	{ "mciwait",		LB::b_mciwait,		1, 1, 300, CBLTIN },	//		D3.1 c
	{ "keyPressed",		LB::b_keyPressed,	0, 1, 700, FBLTIN },	//							D7 f
	{ "timeout",		LB::b_timeout,		0, 1, 800, FBLTIN },	//							D8 f
	{ "sound",			LB::b_sound,		1, 3, 300, HBLTIN },	//		D3 c, D7 f
	{ "soundBusy",		LB::b_soundBusy,	1, 1, 300, FBLTIN },	//		D3 f
	// Constants
	{ "backspace",		LB::b_backspace,	0, 0, 200, KBLTIN },	// D2 konstant
	{ "empty",			LB::b_empty,		0, 0, 200, KBLTIN },	// D2 k
	{ "enter",			LB::b_enter,		0, 0, 200, KBLTIN },	// D2 k
	{ "false",			LB::b_false,		0, 0, 200, KBLTIN },	// D2 k
	{ "quote",			LB::b_quote,		0, 0, 200, KBLTIN },	// D2 k
	{ "space",			LB::b_space,		0, 0, 700, KBLTIN },	//						D7 k
	{ "return",			LB::b_returnconst,	0, 0, 200, KBLTIN },	// D2 k
	{ "tab",			LB::b_tab,			0, 0, 200, KBLTIN },	// D2 k
	{ "true",			LB::b_true,			0, 0, 200, KBLTIN },	// D2 k
	{ "version",		LB::b_version,		0, 0, 300, KBLTIN },	//		D3 k
	// References
	{ "cast",			LB::b_member,			1, 2, 400, FBLTIN },	//			D4 f
	{ "castLib",		LB::b_castLib,		1, 1, 500, FBLTIN },	//				D5 f
	{ "member",			LB::b_member,		1, 2, 500, FBLTIN },	//				D5 f
	{ "script",			LB::b_script,		1, 2, 400, FBLTIN },	//			D4 f
	{ "sprite",			LB::b_sprite,		1, 1, 500, FBLTIN },	//				D5 f
	{ "window",			LB::b_window,		1, 1, 400, FBLTIN },	//			D4 f
	{ "windowPresent",	LB::b_windowPresent,1, 1, 500, FBLTIN },	//				D5 f
	// Field operations
	{ "charPosToLoc",	LB::b_charPosToLoc, 2, 2, 500, FBLTIN },	//				D5 f
	{ "lineHeight",		LB::b_lineHeight,   2, 2, 500, FBLTIN },	//				D5 f
	{ "linePosToLocV",	LB::b_linePosToLocV,2, 2, 500, FBLTIN },	//				D5 f
	{ "locToCharPos",	LB::b_locToCharPos, 2, 2, 500, FBLTIN },	//				D5 f
	{ "locVToLinePos",	LB::b_locVToLinePos,2, 2, 500, FBLTIN },	//				D5 f
	{ "scrollByLine",	LB::b_scrollByLine, 2, 2, 500, CBLTIN },	//				D5 c
	{ "scrollByPage",	LB::b_scrollByPage, 2, 2, 500, CBLTIN },	//				D5 c
	// Chunk operations
	{ "numberOfChars",	LB::b_numberofchars,1, 1, 300, FBLTIN },	//			D3 f
	{ "numberOfItems",	LB::b_numberofitems,1, 1, 300, FBLTIN },	//			D3 f
	{ "numberOfLines",	LB::b_numberoflines,1, 1, 300, FBLTIN },	//			D3 f
	{ "numberOfWords",	LB::b_numberofwords,1, 1, 300, FBLTIN },	//			D3 f
	// Digital video operations
	{ "trackCount",		LB::b_trackCount,	1, 1, 500, FBLTIN },	//				D5 f
	{ "trackStartTime",	LB::b_trackStartTime,2, 2, 500, FBLTIN },	//				D5 f
	{ "trackStopTime",	LB::b_trackStopTime,2, 2, 500, FBLTIN },	//				D5 f
	{ "trackType",		LB::b_trackType,	2, 2, 500, FBLTIN },	//				D5 f
	{ "trackEnabled",	LB::b_trackEnabled,	2, 2, 500, FBLTIN },	//				D5 f
	{ "setTrackEnabled",LB::b_setTrackEnabled,	3, 3, 500, CBLTIN },	//				D5 f

	// Save session
	{ "beginRecording", LB::b_beginRecording,0, 1, 500, CBLTIN },	//				D5 c
	{ "endRecording",	LB::b_endRecording,	 0, 0, 500, CBLTIN },	//				D5 c

	// Shockwave
	{ "externalParamCount", LB::b_externalParamCount, 0, 0, 600, FBLTIN }, //			D6 f
	{ "externalParamName",  LB::b_externalParamName, 1, 1, 600, FBLTIN },  // 			D6 f
	{ "externalParamValue", LB::b_externalParamValue, 1, 1, 600, FBLTIN },  // 			D6 f
	{ "frameReady", LB::b_frameReady, 0, 2, 600, FBLTIN }, 			//					D6 f
	{ "getPref", LB::b_getPref, 1, 1, 600, FBLTIN }, 				//					D6 f

	// ScummVM Asserts: Used for testing ScummVM's Lingo implementation
	{ "scummvmAssert",	LB::b_scummvmassert,1, 2, 200, HBLTIN },
	{ "scummvmAssertEqual",	LB::b_scummvmassertequal,2,3,200,HBLTIN },
	{ "scummvmNoFatalError", LB::b_scummvmNoFatalError,1,1,200,HBLTIN },

	// XCMD/XFCN (HyperCard), normally exposed
	{ "GetVolumes", LB::b_getVolumes, 0, 0, 400, FBLTIN },

	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

/* These are related to Director Services API, used by Xtras
   to talk to Director. Unused in ScummVM. Leaving here for reference.

   Media Info:
   composite			//	D5
   editableMedia		//			D7
   image				//	D5
   palette				//	D5
   sound				//	D5
   score				//	D5
   scriptStyles			//		D6
   text					//	D5
   textSyles			//	D5

   Media Format:
   macColorTable		//	D5
   macGWorld			//	D5
   macPICT				//	D5
   macSnd				//	D5
   macTEStyles			//	D5
   moaHandle			//	D5
   moaPixels			//	D5
   moaSound				//	D5
   moaTEStyles			//	D5
   winDIB				//	D5
   winPALETTE			//	D5
   winPICT				//	D5
   winWAVE				//	D5

   Frame properties:
   palette				//	D5
   paletteFrames		//	D5
   paletteOverTime		//	D5
   paletteRef			//	D5
   paletteSpeed			//	D5
   paletteTransitionType//	D5
   script				//	D5
   tempo				//	D5
   transition			//	D5
   waitClick			//	D5
   waitDigitalVideo		//	D5
   waitSeconds			//	D5
   waitSound			//	D5

   Palette properties:
   fadeToBlack			//	D5
   fadeToWhite			//	D5
   normal				//	D5

   Sound properties:
   member				//	D5
   scoreColor			//	D5

   Sprite properties:
   member				//	D5
   scoreColor			//	D5
   script				//	D5
   scriptNum			//	D5
   size					//	D5
   loc					//	D5
   foreColor			//	D5
   color				//	D5
   backColor			//	D5
   bgColor				//			D7
   ink					//	D5
   trails				//	D5
   moveableSprite		//	D5
   editableText			//	D5
   blend				//	D5
   stretch				//	D5
   tweened				//		D6

   General properties:
   authorMode			//	D5
   folderName			//	D5
   maxMember			//	D5
   minMember			//	D5
   memberCount			//	D5
   modified				//	D5
   name					//	D5
   pathName				//	D5
   preloadMode			//				D8
   selectiomn			//	D5
   version				//	D5

   Movie properties:
   active3dRenderer		//				D8.5
   activeCast			//	D5
   activeCastLib		//	D5
   bgStageColor			//			D7
   castCount			//	D5
   createName			//	D5
   defaultColorDepth	//	D5
   defaultPalette		//	D5
   defaultStageRect		//	D5
   editShortcutsEnabled	//				D8
   enableFlashLingo		//				D8.5
   enableInkmodeLimitations//			D8
   frame				//	D5
   instance				//	D5
   lastChannel			//			D7
   modified				//	D5
   modifyName			//	D5
   movieAboutInfo		//			D7
   movieCopyrightInfo	//			D7
   movieFileVersion		//				D8
   movieImageCompression//				D8
   movieImageQuality	//				D8
   name					//	D5
   okToQueryKeyboard	//				D8.5
   pathName				//	D5
   playing				//	D5
   preferred3dRenderer	//				D8.5
   remapPalettes		//	D5
   scriptExecutionStyle	//					D10
   safePlayer			//		D6
   scoreSelection		//	D5
   stageColor			//	D5
   tempo				//	D5
   tempoScaleFactor		//			D7
   urlAdmin				//			D7
   version				//	D5

   Time Frame Prop:
   label				//	D5
   palette				//	D5
   script				//	D5
   tempo				//	D5
   transition			//	D5

   Host Info:
   appFileSpec			//	D5

   Types:
	bitmap
	button
	digitalVideo
	field
	filmLoop
	movie
	ole
	palette
	richText
	shape
	script
	sound
	transition
*/

void Lingo::initBuiltIns() {
	initBuiltIns(builtins);
}

void Lingo::initBuiltIns(const BuiltinProto protos[]) {
	for (const BuiltinProto *blt = protos; blt->name; blt++) {
		// The actions of the movies before D2 are translated to D2 Lingo
		if (blt->version > MAX<int>(_vm->getVersion(), 200))
			continue;

		Symbol sym;

		sym.name = new Common::String(blt->name);
		sym.type = blt->type;
		sym.nargs = blt->minArgs;
		sym.maxArgs = blt->maxArgs;

		sym.u.bltin = blt->func;

		switch (blt->type) {
		case CBLTIN:
			_builtinCmds[blt->name] = sym;
			break;
		case FBLTIN_LIST:
			_builtinListHandlers[blt->name] = sym; // fall-through
		case FBLTIN:
			_builtinFuncs[blt->name] = sym;
			break;
		case HBLTIN_LIST:
			_builtinListHandlers[blt->name] = sym; // fall-through
		case HBLTIN:
			_builtinCmds[blt->name] = sym;
			_builtinFuncs[blt->name] = sym;
			break;
		case KBLTIN:
			_builtinConsts[blt->name] = sym;
		default:
			break;
		}
	}
}

void Lingo::cleanupBuiltIns() {
	_builtinCmds.clear();
	_builtinFuncs.clear();
	_builtinConsts.clear();
}

void Lingo::cleanupBuiltIns(const BuiltinProto protos[]) {
	for (const BuiltinProto *blt = protos; blt->name; blt++) {
		switch (blt->type) {
		case CBLTIN:
			_builtinCmds.erase(blt->name);
			break;
		case FBLTIN:
			_builtinFuncs.erase(blt->name);
			break;
		case HBLTIN:
			_builtinCmds.erase(blt->name);
			_builtinFuncs.erase(blt->name);
			break;
		case KBLTIN:
			_builtinConsts.erase(blt->name);
		default:
			break;
		}
	}
}

void Lingo::printArgs(const char *funcname, int nargs, const char *prefix) {
	Common::String s;
	if (prefix)
		s += Common::String(prefix);

	s += Common::String(funcname);
	s += '(';

	for (int i = 0; i < nargs; i++) {
		Datum d = _state->stack[_state->stack.size() - nargs + i];

		s += d.asString(true);

		if (i != nargs - 1)
			s += ", ";
	}

	s += ")";

	debug(3, "%s", s.c_str());
}

void Lingo::convertVOIDtoString(int arg, int nargs) {
	if (_state->stack[_state->stack.size() - nargs + arg].type == VOID) {
		if (_state->stack[_state->stack.size() - nargs + arg].u.s != nullptr)
			g_lingo->_state->stack[_state->stack.size() - nargs + arg].type = STRING;
		else
			warning("Incorrect convertVOIDtoString for arg %d of %d", arg, nargs);
	}
}

void Lingo::dropStack(int nargs) {
	for (int i = 0; i < nargs; i++)
		pop();
}

void Lingo::drop(uint num) {
	if (num > _state->stack.size() - 1) {
		warning("Incorrect number of elements to drop from stack: %d > %d", num, _state->stack.size() - 1);
		return;
	}
	_state->stack.remove_at(_state->stack.size() - 1 - num);
}


///////////////////
// Math
///////////////////
// Not in the Director 7.0 player, but in 8.0
void LB::b_bitAnd(int nargs) {
	Datum b = g_lingo->pop();
	Datum a = g_lingo->pop();
	g_lingo->push(Datum(a.asInt() & b.asInt()));
}

void LB::b_bitNot(int nargs) {
	Datum a = g_lingo->pop();
	g_lingo->push(Datum(~a.asInt()));
}

void LB::b_bitOr(int nargs) {
	Datum b = g_lingo->pop();
	Datum a = g_lingo->pop();
	g_lingo->push(Datum(a.asInt() | b.asInt()));
}

void LB::b_bitXor(int nargs) {
	Datum b = g_lingo->pop();
	Datum a = g_lingo->pop();
	g_lingo->push(Datum(a.asInt() ^ b.asInt()));
}

void LB::b_abs(int nargs) {
	Datum d = g_lingo->pop();
	Datum res(0);

	if (d.type == INT)
		res = Datum(ABS(d.u.i));
	else if (d.type == FLOAT)
		res = Datum(ABS(d.u.f));

	g_lingo->push(res);
}

void LB::b_atan(int nargs) {
	Datum d = g_lingo->pop();
	Datum res(atan(d.asFloat()));
	g_lingo->push(res);
}

void LB::b_cos(int nargs) {
	Datum d = g_lingo->pop();
	Datum res(cos(d.asFloat()));
	g_lingo->push(res);
}

void LB::b_exp(int nargs) {
	Datum d = g_lingo->pop();
	// Lingo uses int, so we're enforcing it
	Datum res((double)exp((double)d.asInt()));
	g_lingo->push(res);
}

void LB::b_float(int nargs) {
	Datum d = g_lingo->pop();
	Datum res;

	if (d.type == STRING) {
		Common::String src = d.asString();
		char *endPtr = nullptr;
		double result = strtod(src.c_str(), &endPtr);
		if (*endPtr == 0) {
			res = result;
		} else {
			// for some reason, float(str) will return str if it doesn't work
			res = d;
		}
	} else if (d.type == INT || d.type == FLOAT) {
		res = d.asFloat();
	} else {
		warning("b_float: Attempted to process invalid type %s, returning same value", d.type2str());
		res = d;
	}

	g_lingo->push(res);
}

void LB::b_integer(int nargs) {
	Datum d = g_lingo->pop();
	Datum res;

	if (d.type == FLOAT) {
		if (g_director->getVersion() < 500) {	// Note that D4 behaves differently from asInt()
			res = (int)(d.u.f + 0.5);		// Yes, +0.5 even for negative numbers
		} else {
			res = (int)round(d.u.f);
		}
	} else if (d.type == STRING) {
		Common::String src = d.asString();
		char *endPtr = nullptr;
		int result = (int)strtol(src.c_str(), &endPtr, 10);
		// Stop conditions found by probing D4 for windows:
		// repeat with i = 0 to 255
		//   put i & " = " & integer("12345" & numToChar(i))
		// end repeat
		if (endPtr && endPtr != src.c_str() && (
			(*endPtr < 45) ||
			(*endPtr == 47) ||
			(*endPtr >= 58 && *endPtr < 65) ||
			(*endPtr >= 91 && *endPtr < 95) ||
			(*endPtr == 96) ||
			(*endPtr >= 123))
		) {
			res = result;
		}
	} else {
		res = d.asInt();
	}

	g_lingo->push(res);
}

void LB::b_log(int nargs) {
	Datum d = g_lingo->pop();
	Datum res(log(d.asFloat()));
	g_lingo->push(res);
}

void LB::b_pi(int nargs) {
	Datum res((double)M_PI);
	g_lingo->push(res);
}

void LB::b_power(int nargs) {
	Datum d1 = g_lingo->pop();
	Datum d2 = g_lingo->pop();
	Datum res(pow(d2.asFloat(), d1.asFloat()));
	g_lingo->push(res);
}

void LB::b_random(int nargs) {
	int max = g_lingo->pop().asInt();
	Datum res;
	// Output in D4/D5 seems to be bounded from 1-65535, regardless of input.
	if (max <= 0) {
		res = Datum((int)(g_director->_rnd.getRandom(65535) + 1));
	} else {
		max = MIN(max, 65535);
		res = Datum((int)(g_director->_rnd.getRandom(max) + 1));
	}
	g_lingo->push(res);
}

void LB::b_sin(int nargs) {
	Datum d = g_lingo->pop();
	Datum res(sin(d.asFloat()));
	g_lingo->push(res);
}

void LB::b_sqrt(int nargs) {
	Datum d = g_lingo->pop();
	Datum res;
	if (d.type == INT) {
		// integer input returns the sqrt rounded to the nearest int
		res = Datum((int)round(sqrt(d.asInt())));
	} else if (d.type == FLOAT) {
		// float input returns float output
		res = Datum(sqrt(d.asFloat()));
	} else if (d.type == STRING) {
		// string input attempts to coerce to float, else crash
		Common::String src = d.asString();
		char *endPtr = nullptr;
		double result = strtod(src.c_str(), &endPtr);
		if (*endPtr == 0) {
			res = Datum(sqrt(result));
		} else {
			g_lingo->lingoError("b_sqrt: Invalid string");
		}
	} else if (d.type == VOID) {
		// void input returns float 0.0
		res = Datum(0.0);
	} else {
		g_lingo->lingoError("b_sqrt: Invalid type");
	}
	g_lingo->push(res);
}

void LB::b_tan(int nargs) {
	Datum d = g_lingo->pop();
	Datum res(tan(d.asFloat()));
	g_lingo->push(res);
}

void LB::b_void(int nargs) {
	g_lingo->pushVoid();
}

///////////////////
// String
///////////////////
void LB::b_chars(int nargs) {
	Datum d3 = g_lingo->pop();
	Datum d2 = g_lingo->pop();
	Datum s = g_lingo->pop();
	TYPECHECK(s, STRING);

	if (g_director->getVersion() < 400 && (d2.type == FLOAT || d3.type == FLOAT)) {
		warning("LB::b_chars: Called with a float in Director 2 and 3 mode. chars' can't handle floats");
		g_lingo->push(Datum(0));
		return;
	}

	int to = d3.asInt();
	int from = d2.asInt();

	Common::U32String src = s.asString().decode(Common::kUtf8);

	int len = src.size();
	int f = MAX(0, MIN(len, from - 1));
	int t = MAX(0, MIN(len, to));

	Common::String res;
	if (f > t) {
		res = Common::String("");
	} else {
		res = src.substr(f, t - f).encode(Common::kUtf8);
	}

	g_lingo->push(res);
}

void LB::b_charToNum(int nargs) {
	Datum d = g_lingo->pop();
	TYPECHECK(d, STRING);

	Common::U32String str = d.asString().decode(Common::kUtf8);
	if (str.size() == 0) {
		g_lingo->push(0);
		return;
	}

	g_lingo->push(charToNum(str[0]));
}

void LB::b_length(int nargs) {
	Datum d = g_lingo->pop();
	if (d.type == INT || d.type == FLOAT || d.type == VOID) {
		g_lingo->push(0);
		return;
	}
	TYPECHECK(d, STRING);

	Common::U32String src = d.asString().decode(Common::kUtf8);
	int res = src.size();
	g_lingo->push(res);
}

void LB::b_numToChar(int nargs) {
	Datum d = g_lingo->pop();
	if (g_director->getVersion() < 400) {
		TYPECHECK(d, INT);
	} else if (d.type != INT) {
		warning("BUILDBOT: b_numToChar: Unimplemented behaviour for arg of type %s", (d).type2str());
		return;
	}

	int num = d.asInt();
	g_lingo->push(Common::U32String(numToChar(num)).encode(Common::kUtf8));
}

void LB::b_offset(int nargs) {
	if (nargs == 3) {
		b_offsetRect(nargs);
		return;
	}
	// Both are UTF-8, which findStringEquality decodes
	Common::String source = g_lingo->pop().asString();
	Common::String target = g_lingo->pop().asString();

	// An empty target matches at position 1, even in an empty string.
	// Checked in D4 for Windows.
	if (target.empty()) {
		g_lingo->push(Datum(1));
		return;
	}
	// Lingo character positions count characters, not UTF-8 bytes
	g_lingo->push(Datum(findStringEquality(source, target) + 1));
}

void LB::b_string(int nargs) {
	Datum d = g_lingo->pop();
	Datum res(d.asString());
	g_lingo->push(res);
}

void LB::b_value(int nargs) {
	Datum d = g_lingo->pop();
	if (d.type != STRING) {
		g_lingo->push(d);
		return;
	}

	Common::String expr = d.asString();
	expr.trim();
	if (expr.empty()) {
		g_lingo->push(Datum(0));
		return;
	}

	Common::String code = "return " + expr;
	// Compile the code to an anonymous function and call it
	ScriptContext *sc = g_lingo->_compiler->compileAnonymous(code, kLPPTrimGarbage);
	if (!sc) {
		warning("b_value(): Failed to parse expression \"%s\", returning void", expr.c_str());

		if (debugChannelSet(-1, kDebugLingoStrict)) {
			error("Uncaught Lingo error");
		}

		g_lingo->pushVoid();
		return;
	}
	Symbol sym = sc->_eventHandlers[kEventGeneric];
	LC::call(sym, 0, true);
}

///////////////////
// Lists
///////////////////
// The spriteNum that Lingo reads from a script object: its own, or one of its
// ancestors'. False when none of them has any.
static bool getInstanceSpriteNum(ScriptContext *ctx, Datum &value) {
	for (int depth = 0; ctx && !ctx->isDisposed() && depth < 100; depth++) {
		for (auto &name : ctx->getPropertyNames()) {
			if (name.equalsIgnoreCase("spriteNum")) {
				value = ctx->getProp(name);
				return true;
			}
		}
		if (ctx->_spriteNum) {
			value = Datum(ctx->_spriteNum);
			return true;
		}

		Datum ancestor;
		for (auto &name : ctx->getPropertyNames()) {
			if (name.equalsIgnoreCase("ancestor"))
				ancestor = ctx->getProp(name);
		}
		if (ancestor.type == SPRITEREF) {
			// The behaviors of that sprite
			value = Datum(ancestor.u.i);
			return true;
		}
		ctx = (ancestor.type == OBJECT && ancestor.u.obj->getObjType() == kScriptObj) ? static_cast<ScriptContext *>(ancestor.u.obj) : nullptr;
	}
	return false;
}

void LB::scriptInstanceListChanged(const Datum &list) {
	if (list.type != ARRAY || !list.u.farr->_spriteNum)
		return;

	// The sprite takes the mouse as long as the list isn't empty
	if (g_director->getVersion() >= 700) {
		Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(list.u.farr->_spriteNum);
		if (channel && channel->_scriptInstanceList.u.farr == list.u.farr)
			channel->_scriptsTakeMouse = !list.u.farr->arr.empty();
	}

	// D8 and later give the objects in a sprite's scriptInstanceList a
	// spriteNum whenever Lingo changes the list. This goes by the movie's
	// format: in a D7 movie even the MX engine sets none. A number from
	// another sprite stays, also after leaving the list. Checked against
	// D8.5, routine 68012da5 in Dirapi.dll.
	if (g_director->getVersion() < 800)
		return;

	for (auto &it : list.u.farr->arr) {
		if (it.type != OBJECT || it.u.obj->getObjType() != kScriptObj)
			continue;

		ScriptContext *ctx = static_cast<ScriptContext *>(it.u.obj);
		if (ctx->isDisposed())
			continue;

		Datum value;
		if (!getInstanceSpriteNum(ctx, value) || (value.type == INT && value.u.i == 0))
			ctx->setProp("spriteNum", Datum(list.u.farr->_spriteNum), true);
		else if (value.type == VOID)
			ctx->setProp("spriteNum", value, true); // Director writes the VOID back
	}
}

void LB::b_add(int nargs) {
	Datum value = g_lingo->pop();
	Datum list = g_lingo->pop();

	TYPECHECK(list, ARRAY);

	// If the list is sorted, keep the sort
	if (list.u.farr->_sorted) {
		if (list.u.farr->arr.empty()) {
			list.u.farr->arr.push_back(value);
		} else {
			// TODO: We'd better do a binary search here
			uint pos = list.u.farr->arr.size();
			for (uint i = 0; i < list.u.farr->arr.size(); i++) {
				if (list.u.farr->arr[i] > value) { // We are using Datum::compareTo() here
					pos = i;
					break;
				}
			}
			list.u.farr->arr.insert_at(pos, value);
		}
	} else {
		list.u.farr->arr.push_back(value);
		list.u.farr->_sorted = false;		// Drop the sorted flag
	}

	scriptInstanceListChanged(list);
}

void LB::b_addAt(int nargs) {
	Datum value = g_lingo->pop();
	Datum indexD = g_lingo->pop();
	Datum list = g_lingo->pop();

	TYPECHECK2(indexD, INT, FLOAT);
	int index = indexD.asInt();
	TYPECHECK(list, ARRAY);

	int size = list.u.farr->arr.size();
	if (index > size) {
		for (int i = 0; i < index - size - 1; i++)
			list.u.farr->arr.push_back(Datum(0));
	}
	list.u.farr->arr.insert_at(index - 1, value);

	scriptInstanceListChanged(list);
}

void LB::b_addProp(int nargs) {
	Datum value = g_lingo->pop();
	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();

	TYPECHECK(list, PARRAY);

	PCell cell = PCell(prop, value);

	if (list.u.parr->_sorted) {
		if (list.u.parr->arr.empty())
			list.u.parr->arr.push_back(cell);
		else {
			uint pos = list.u.parr->arr.size();
			for (uint i = 0; i < list.u.parr->arr.size(); i++) {
				if (list.u.parr->arr[i].p > cell.p) {
					pos = i;
					break;
				}
			}
			list.u.parr->arr.insert_at(pos, cell);
		}
	} else {
		list.u.parr->arr.push_back(cell);
	}
}

void LB::b_append(int nargs) {
	Datum value = g_lingo->pop();
	Datum list = g_lingo->pop();

	TYPECHECK(list, ARRAY);

	list.u.farr->arr.push_back(value);
	list.u.farr->_sorted = false;		// Drop the sorted flag

	scriptInstanceListChanged(list);
}

void LB::b_count(int nargs) {
	Datum prop = (nargs > 1) ? g_lingo->pop() : Datum();
	Datum list = g_lingo->pop();
	Datum result;
	result.type = INT;

	// Dot syntax: member(n).line.count is count(member(n), #line), and
	// vObject.vList.count is count(vObject, #vList). Other surplus arguments
	// are ignored.
	if (g_director->getVersion() >= 700 && prop.type == SYMBOL) {
		if (list.type == STRING || list.isRef()) {
			static const struct { const char *name; ChunkType type; } chunkTypes[] = {
				{ "char", kChunkChar }, { "word", kChunkWord }, { "item", kChunkItem }, { "line", kChunkLine }
			};
			for (auto &it : chunkTypes) {
				if (prop.u.s->equalsIgnoreCase(it.name)) {
					g_lingo->push(LC::lastChunk(it.type, list).u.cref->startChunk);
					return;
				}
			}
		}
		if (list.isVarRef())
			list = list.eval();
		// "buttonSprite.pList.count" asks for a property of a behaviour
		if (list.type == SPRITEREF || list.type == CASTREF ? true : list.type == OBJECT ? list.u.obj->hasProp(*prop.u.s) :
				list.type == PARRAY && LC::compareArrays(LC::eqData, list, prop, true).u.i > 0) {
			Common::String propName = *prop.u.s;
			g_lingo->getObjectProp(list, propName);
			list = g_lingo->pop();
		}
	}

	switch (list.type) {
	case ARRAY:
	case RECT:
	case POINT:
		result.u.i = list.u.farr->arr.size();
		break;
	case PARRAY:
		result.u.i = list.u.parr->arr.size();
		break;
	case OBJECT:
		result.u.i = list.u.obj->getPropCount();
		break;
	default:
		g_lingo->lingoError("count: List expected for handler, got %s", list.type2str());
		result = Datum();
		break;
	}

	g_lingo->push(result);
}

// list.deleteAll() empties the list and keeps it
void LB::b_deleteAll(int nargs) {
	Datum list = g_lingo->pop();
	TYPECHECK2(list, ARRAY, PARRAY);
	if (list.type == ARRAY)
		list.u.farr->arr.clear();
	else
		list.u.parr->arr.clear();
}

void LB::b_deleteAt(int nargs) {
	Datum indexD = g_lingo->pop();
	Datum list = g_lingo->pop();
	TYPECHECK2(indexD, INT, FLOAT);
	TYPECHECK2(list, ARRAY, PARRAY);
	int index = indexD.asInt();

	switch (list.type) {
	case ARRAY:
		list.u.farr->arr.remove_at(index - 1);
		break;
	case PARRAY:
		list.u.parr->arr.remove_at(index - 1);
		break;
	default:
		break;
	}

	scriptInstanceListChanged(list);
}

void LB::b_deleteOne(int nargs) {
	Datum val = g_lingo->pop();
	Datum list = g_lingo->pop();
	TYPECHECK2(list, ARRAY, PARRAY);

	switch (list.type) {
	case ARRAY: {
		g_lingo->push(list);
		g_lingo->push(val);
		b_getPos(nargs);
		int index = g_lingo->pop().asInt();
		if (index > 0) {
			list.u.farr->arr.remove_at(index - 1);
		}
		break;
	}
	case PARRAY: {
		Datum d;
		int index = LC::compareArrays(LC::eqData, list, val, true, true).u.i;
		if (index > 0) {
			list.u.parr->arr.remove_at(index - 1);
		}
		break;
	}
	default:
		TYPECHECK2(list, ARRAY, PARRAY);
	}

	scriptInstanceListChanged(list);
}


void LB::b_deleteProp(int nargs) {
	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();
	TYPECHECK2(list, ARRAY, PARRAY);

	switch (list.type) {
	case ARRAY:
		g_lingo->push(list);
		g_lingo->push(prop);
		b_deleteAt(nargs);
		break;
	case PARRAY: {
		int index = LC::compareArrays(LC::eqData, list, prop, true).u.i;
		if (index > 0) {
			list.u.parr->arr.remove_at(index - 1);
		}
		break;
	}
	default:
		break;
	}
}


void LB::b_duplicateList(int nargs) {
	// member(x).duplicate([position]) in D7; unlike the command, it gives
	// a member reference
	if (g_lingo->peek(nargs - 1).type == CASTREF) {
		CastMemberID from = *g_lingo->peek(nargs - 1).u.cast;
		if (nargs == 2 && g_lingo->peek(0).type == INT) {
			// the position is in the cast of the source
			int position = g_lingo->pop().asInt();
			g_lingo->push(Datum(CastMemberID(position, from.castLib)));
		}
		if (nargs == 1) {
			Movie *movie = g_director->getCurrentMovie();
			if (movie->getCasts()->contains(from.castLib)) {
				Cast *cast = movie->getCasts()->getVal(from.castLib);
				g_lingo->push(Datum(CastMemberID(cast->getNextUnusedID(), from.castLib)));
				nargs++;
			}
		}
		CastMemberID to = g_lingo->peek(0).asMemberID();
		b_duplicate(nargs);
		g_lingo->pop();
		g_lingo->push(Datum(to));
		return;
	}
	if (nargs > 1) {
		g_lingo->dropStack(nargs - 1);
		nargs = 1;
	}

	Datum list = g_lingo->pop();
	if (list.type == PICTUREREF) {
		LingoImage image(list);
		g_lingo->push(list.u.picture->_isImage && image.isValid() ? image.duplicate() : list);
		return;
	}
	TYPECHECK2(list, ARRAY, PARRAY);
	g_lingo->push(list.clone());
}

// object.handler(#name): whether a script or script instance has the handler.
// A sprite asks each of its behaviors and gives the answer of the last one
// (measured in Director 8.5).
void LB::b_handler(int nargs) {
	Common::String name = g_lingo->pop().asString();
	Datum target = g_lingo->pop();
	if (target.type == OBJECT) {
		g_lingo->push(Datum(target.u.obj->getMethod(name).type != VOIDSYM ? 1 : 0));
		return;
	}
	if (target.type == SPRITEREF) {
		Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(target.u.i);
		bool found = false;
		int result = 0;
		if (channel) {
			for (auto &it : channel->scriptInstances()) {
				if (it.type != OBJECT)
					continue;
				found = true;
				result = it.u.obj->getMethod(name).type != VOIDSYM ? 1 : 0;
			}
		}
		if (found) {
			g_lingo->push(Datum(result));
			return;
		}
	}
	g_lingo->lingoError("Handler not found in object");
	g_lingo->pushVoid();
}

// object.handlers(): the names of its handlers as symbols
void LB::b_handlers(int nargs) {
	Datum target = g_lingo->pop();
	if (target.type != OBJECT || !(target.u.obj->getObjType() & kScriptObj)) {
		g_lingo->lingoError("Handler not found in object");
		g_lingo->pushVoid();
		return;
	}
	Datum result;
	result.type = ARRAY;
	result.u.farr = new FArray;
	ScriptContext *script = static_cast<ScriptContext *>(target.u.obj);
	Common::Array<Common::String> names = script->_functionNames;
	if (names.empty()) {
		// a script compiled here
		for (auto &it : script->_functionHandlers)
			names.push_back(it._key);
	}
	for (auto &it : names) {
		Datum name(it);
		name.type = SYMBOL;
		result.u.farr->arr.push_back(name);
	}
	g_lingo->push(result);
}

void LB::b_findPos(int nargs) {
	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();
	Datum d(g_lingo->getVoid());
	TYPECHECK2(list, ARRAY, PARRAY);

	if (list.type == ARRAY) {
		if (g_director->getVersion() >= 700) {
			// Searches a list for the value, like getPos (measured in 7.0.2,
			// 8.0 and 8.5; 6.0 still wants an integer)
			d = MAX<int>(LC::compareArrays(LC::eqDataStrict, list, prop, true).u.i, 0);
		} else if (list.u.farr->_sorted) {
			int index = LC::compareArrays(LC::eqData, list, prop, true).u.i;
			if (index > 0)
				d = index;
			else
				d = 0;
		} else {
			if (prop.asInt() > 0 && prop.asInt() <= (int)list.u.farr->arr.size())
				d = prop.asInt();
			else
				d = 0;
		}
	} else {
		int index = LC::compareArrays(LC::eqData, list, prop, true).u.i;
		if (index > 0) {
			d = index;
		}
	}

	g_lingo->push(d);
}

void LB::b_findPosNear(int nargs) {
	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();
	Datum res;
	TYPECHECK2(list, PARRAY, ARRAY);

	// This requires more testing, but D4-D6 test show that it does not work as described.
	// The example:
	//   findPosNear([#Nile:2, #Pharaoh:4, #Raja:0], #Ni)  supposed to return 1, for #Nile, but it returns 4
	if (list.type == PARRAY) {
		res = Datum((int)list.u.parr->arr.size() + 1); // Set it to the end of array by default
		int index = LC::compareArrays(list.u.parr->_sorted ? LC::geData : LC::eqData, list, prop, true).u.i;
		if (index != 0) {
			res = index;
		}
	} else if (list.type == ARRAY) {
		res = prop; // set it to the returned value
		int index = LC::compareArrays(list.u.farr->_sorted ? LC::geData : LC::eqData, list, prop, true).u.i;
		if (index != 0) {
			res = index;
		}
	}

	g_lingo->push(res);
}

void LB::b_getaProp(int nargs) {
	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();

	switch (list.type) {
	case ARRAY:
		g_lingo->push(list);
		g_lingo->push(prop);
		b_getAt(nargs);
		break;
	case PARRAY: {
		Datum d;
		int index = LC::compareArrays(LC::eqData, list, prop, true).u.i;
		if (index > 0) {
			d = list.u.parr->arr[index - 1].v;
		}
		g_lingo->push(d);
		break;
	}
	case OBJECT:
		{
			if (prop.type != SYMBOL) {
				g_lingo->lingoError("b_getaProp(): symbol expected");
				return;
			}
			Datum d;
			if (list.u.obj->hasProp(*prop.u.s))
				d = list.u.obj->getProp(*prop.u.s);
			g_lingo->push(d);
		}
		break;
	default:
		TYPECHECK3(list, ARRAY, PARRAY, OBJECT);
		break;
	}
}

void LB::b_getAt(int nargs) {
	Datum indexD = g_lingo->pop();
	Datum list = g_lingo->pop();
	// list[#prop] in D8+ dot syntax compiles to getAt; on a property
	// list it looks the property up, giving VOID when it is missing
	if (list.type == PARRAY && indexD.type != INT && indexD.type != FLOAT) {
		g_lingo->push(list);
		g_lingo->push(indexD);
		LB::b_getaProp(2);
		return;
	}
	TYPECHECK2(indexD, INT, FLOAT);
	int index = indexD.asInt();

	switch (list.type) {
	case ARRAY:
	case POINT:
	case RECT:
		ARRBOUNDSCHECK(index, list);
		g_lingo->push(list.u.farr->arr[index - 1]);
		break;
	case PARRAY:
		ARRBOUNDSCHECK(index, list);
		g_lingo->push(list.u.parr->arr[index - 1].v);
		break;
	default:
		TYPECHECK4(list, ARRAY, PARRAY, POINT, RECT);
	}
}

void LB::b_getLast(int nargs) {
	Datum list = g_lingo->pop();
	switch (list.type) {
	case ARRAY:
		if (list.u.farr->arr.empty()) {
			g_lingo->pushVoid();
		} else {
			g_lingo->push(list.u.farr->arr.back());
		}
		break;
	case PARRAY:
		if (list.u.farr->arr.empty()) {
			g_lingo->pushVoid();
		} else {
			g_lingo->push(list.u.parr->arr.back().v);
		}
		break;
	default:
		TYPECHECK(list, ARRAY);
	}
}

void LB::b_getOne(int nargs) {
	Datum val = g_lingo->pop();
	Datum list = g_lingo->pop();

	switch (list.type) {
	case ARRAY:
		g_lingo->push(list);
		g_lingo->push(val);
		b_getPos(nargs);
		break;
	case PARRAY: {
		Datum d;
		int index = LC::compareArrays(LC::eqData, list, val, true, true).u.i;
		if (index > 0) {
			d = list.u.parr->arr[index - 1].p;
		}
		g_lingo->push(d);
		break;
	}
	default:
		TYPECHECK2(list, ARRAY, PARRAY);
	}
}

void LB::b_getPos(int nargs) {
	Datum val = g_lingo->pop();
	Datum list = g_lingo->pop();
	TYPECHECK2(list, ARRAY, PARRAY);

	switch (list.type) {
	case ARRAY: {
		Datum d(0);
		int index = LC::compareArrays(LC::eqDataStrict, list, val, true).u.i;
		if (index > 0) {
			d.u.i = index;
		}
		g_lingo->push(d);
		break;
	}
	case PARRAY: {
		Datum d(0);
		int index = LC::compareArrays(LC::eqDataStrict, list, val, true, true).u.i;
		if (index > 0) {
			d.u.i = index;
		}
		g_lingo->push(d);
		break;
	}
	default:
		break;
	}
}

// D7 compiles an assignment through an indexed dot property, e.g.
// me.quad[1].locV = 5, to getPropRef(me, #quad, 1) followed by a field
// assignment. Return the element itself (lists, points and rects share their
// storage) so the assignment changes the stored value; chunks of a string
// property become chunk references.
void LB::b_getPropRef(int nargs) {
	Datum indexTo = (nargs > 3) ? g_lingo->pop() : Datum(0);
	Datum indexFrom = g_lingo->pop();
	Datum prop = g_lingo->pop();
	Datum src = g_lingo->pop();

	if (prop.type != SYMBOL && prop.type != STRING) {
		g_lingo->lingoError("b_getPropRef: symbol expected, got %s", prop.type2str());
		g_lingo->push(Datum());
		return;
	}
	Common::String propName = prop.asString();

	// The chunks of a variable with a member in it are those of its text
	if (src.isVarRef()) {
		Datum value = src.eval();
		if (value.isCastRef())
			src = value;
	}

	if (src.type == STRING || src.isRef()) {
		ChunkType chunkType;
		bool isChunk = true;
		if (propName.equalsIgnoreCase("char"))
			chunkType = kChunkChar;
		else if (propName.equalsIgnoreCase("word"))
			chunkType = kChunkWord;
		else if (propName.equalsIgnoreCase("line"))
			chunkType = kChunkLine;
		else if (propName.equalsIgnoreCase("item"))
			chunkType = kChunkItem;
		else
			isChunk = false;
		if (isChunk) {
			g_lingo->push(LC::chunkRef(chunkType, indexFrom.asInt(), indexTo.asInt(), src));
			return;
		}
	}

	if (src.isVarRef())
		src = src.eval();
	g_lingo->getObjectProp(src, propName);
	Datum list = g_lingo->pop();

	// A property list is also indexed by property: gVar.list[#name]
	if (list.type == PARRAY && indexFrom.type != INT && indexFrom.type != FLOAT) {
		g_lingo->push(list);
		g_lingo->push(indexFrom);
		LB::b_getaProp(2);
		return;
	}

	int index = indexFrom.asInt();
	Datum result;
	switch (list.type) {
	case ARRAY:
	case POINT:
	case RECT:
		if (index > 0 && index <= (int)list.u.farr->arr.size())
			result = list.u.farr->arr[index - 1];
		else
			g_lingo->lingoError("b_getPropRef: index %d out of range for %s", index, list.type2str());
		break;
	case PARRAY:
		if (index > 0 && index <= (int)list.u.parr->arr.size())
			result = list.u.parr->arr[index - 1].v;
		else
			g_lingo->lingoError("b_getPropRef: index %d out of range for %s", index, list.type2str());
		break;
	default:
		g_lingo->lingoError("BUILDBOT: b_getPropRef: unhandled %s.%s[%d]", list.type2str(), propName.c_str(), index);
		break;
	}
	g_lingo->push(result);
}

void LB::b_getProp(int nargs) {
	// D7 compiles dot syntax chunks, e.g. vText.line[1] or vText.char[2..4],
	// to getProp(vText, #line, 1) and getProp(vText, #char, 2, 4)
	if (nargs > 2) {
		Datum indexTo = (nargs > 3) ? g_lingo->pop() : Datum(0);
		Datum indexFrom = g_lingo->pop();
		Datum prop = g_lingo->pop();
		Datum src = g_lingo->pop();

		ChunkType chunkType = kChunkChar;
		bool isChunk = prop.type == SYMBOL && (src.type == STRING || src.isRef());
		if (isChunk) {
			if (prop.u.s->equalsIgnoreCase("char"))
				chunkType = kChunkChar;
			else if (prop.u.s->equalsIgnoreCase("word"))
				chunkType = kChunkWord;
			else if (prop.u.s->equalsIgnoreCase("line"))
				chunkType = kChunkLine;
			else if (prop.u.s->equalsIgnoreCase("item"))
				chunkType = kChunkItem;
			else
				isChunk = false;
		}
		if (!isChunk) {
			if (nargs > 3 || (prop.type != SYMBOL && prop.type != STRING)) {
				g_lingo->lingoError("BUILDBOT: b_getProp: Unhandled call with %d args on %s, %s", nargs, src.type2str(), prop.asString(true).c_str());
				g_lingo->push(Datum());
				return;
			}
			// vObject.vList[index]
			Common::String propName = prop.asString();
			g_lingo->getObjectProp(src, propName);
			g_lingo->push(indexFrom);
			b_getAt(2);
			return;
		}
		g_lingo->push(LC::chunkRef(chunkType, indexFrom.asInt(), indexTo.asInt(), src).eval());
		return;
	}

	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();

	switch (list.type) {
	case ARRAY:
		if (g_director->getVersion() < 500) {
			// D4 allows getProp to be called on ARRAYs
			g_lingo->push(list);
			g_lingo->push(prop);
			b_getAt(nargs);
		} else {
			g_lingo->lingoError("BUILDBOT: b_getProp: Attempted to call on an ARRAY");
		}
		break;
	case PARRAY: {
		int index = LC::compareArrays(LC::eqData, list, prop, true).u.i;
		if (index > 0) {
			g_lingo->push(list.u.parr->arr[index - 1].v);
		} else {
			g_lingo->lingoError("BUILDBOT: b_getProp: Property %s not found", prop.asString().c_str());
		}
		break;
	}
	case OBJECT:
		{
			if (prop.type != SYMBOL) {
				g_lingo->lingoError("BUILDBOT: b_getProp(): symbol expected, got %s", prop.type2str());
				return;
			}
			Datum d;
			if (list.u.obj->hasProp(*prop.u.s))
				d = list.u.obj->getProp(*prop.u.s);
			g_lingo->push(d);
		}
		break;
	default:
		TYPECHECK3(list, ARRAY, PARRAY, OBJECT);
		break;
	}
}

void LB::b_getPropAt(int nargs) {
	Datum indexD = g_lingo->pop();
	Datum list = g_lingo->pop();
	TYPECHECK2(indexD, INT, FLOAT);
	int index = indexD.asInt();
	switch (list.type) {
	case PARRAY:
		{
			if ((index <= 0) || (index > (int)list.u.parr->arr.size())) {
				g_lingo->lingoError("b_getPropAt(): index out of range");
				return;
			}
			g_lingo->push(list.u.parr->arr[index - 1].p);
		}
		break;
	case OBJECT:
		{
			if ((index <= 0) || (index > (int)list.u.obj->getPropCount())) {
				g_lingo->lingoError("b_getPropAt(): index out of range");
				return;
			}
			Common::String key = list.u.obj->getPropAt(index);
			Datum result(key);
			result.type = SYMBOL;
			g_lingo->push(result);
		}
		break;
	default:
		TYPECHECK2(list, PARRAY, OBJECT);
		break;
	}

}

void LB::b_list(int nargs) {
	Datum result;
	result.type = ARRAY;
	result.u.farr = new FArray;

	for (int i = 0; i < nargs; i++)
		result.u.farr->arr.insert_at(0, g_lingo->pop());

	g_lingo->push(result);
}

void LB::b_listP(int nargs) {
	Datum list = g_lingo->pop();
	Datum d(0);
	if (list.type == ARRAY || list.type == PARRAY) {
		d.u.i = 1;
	}
	g_lingo->push(d);
}

void LB::b_max(int nargs) {
	Datum max;
	max.type = INT;
	max.u.i = 0;

	bool hasVoidQuirk = g_director->getVersion() < 500;

	Common::Array<Datum> testArr;

	if (nargs == 1) {
		Datum d = g_lingo->pop();
		if (d.type == ARRAY) {
			for (auto &it : d.u.farr->arr) {
				testArr.push_back(it);
			}
		} else {
			max = d;
		}
	} else if (nargs > 0) {
		for (int i = 0; i < nargs; i++) {
			Datum d = g_lingo->peek(nargs - i - 1);
			if (d.type == ARRAY) {
				warning("b_max: undefined behavior: array mixed with other args");
			}
			testArr.push_back(d);
		}
		g_lingo->dropStack(nargs);
	}

	if (!testArr.empty()) {
		// D4: if there is a VOID for the first arg of max, return VOID
		if (hasVoidQuirk && testArr[0].type == VOID) {
			g_lingo->pushVoid();
			return;
		}
		// The trick seems to be to compare each item in sequence.
		// D4: If we encounter a VOID, treat it as the smallest value possible.
		// D5+: If we encounter a string, and the current maximum is a VOID, it gets ignored.
		// D5+: If we encounter a VOID, and the current maximum is a STRING, set it to VOID.

		max = testArr[0];
		for (int i = 1; i < (int)testArr.size(); i++) {
			if (!hasVoidQuirk) {
				if ((max.type == VOID) && (testArr[i].type == STRING)) {
					continue;
				} else if ((testArr[i].type == VOID) && (max.type == STRING)) {
					max = Datum();
					continue;
				}
			}
			if (testArr[i] > max) {
				max = testArr[i];
			}
		}
	}

	g_lingo->push(max);
}

void LB::b_min(int nargs) {
	Datum min;
	min.type = INT;
	min.u.i = 0;

	bool hasVoidQuirk = g_director->getVersion() < 500;

	Common::Array<Datum> testArr;

	if (nargs == 1) {
		Datum d = g_lingo->pop();
		if (d.type == ARRAY) {
			for (auto &it : d.u.farr->arr) {
				testArr.push_back(it);
			}
		} else {
			min = d;
		}
	} else if (nargs > 0) {
		for (int i = 0; i < nargs; i++) {
			Datum d = g_lingo->peek(nargs - i - 1);
			if (d.type == ARRAY) {
				warning("b_min: undefined behavior: array mixed with other args");
			}
			testArr.push_back(d);
		}
		g_lingo->dropStack(nargs);
	}
	if (!testArr.empty()) {
		// D4: if there is a VOID for the last arg of min, return VOID
		if (hasVoidQuirk && testArr[testArr.size()-1].type == VOID) {
			g_lingo->pushVoid();
			return;
		}
		// The trick seems to be to compare each item in sequence.
		// If we encounter a VOID, and the current minimum is a number or a symbol, it gets converted to VOID.
		// If we encounter a VOID, and the current minimum is a string, we ignore it.
		// If the current minimum is VOID, and we encounter a string, the current minimum is set to the string.

		min = testArr[0];
		for (int i = 1; i < (int)testArr.size(); i++) {
			if (testArr[i].type == VOID) {
				if (min.type != STRING) {
					min = Datum();
				}
				continue;
			// D4: if the current minimum is VOID, set the next value as the new minimum
			// D5+: if the current minimum is VOID, and the next value is a string (coercable or not), set it as the new minimum
			} else if ((min.type == VOID) && (hasVoidQuirk || (testArr[i].type == STRING))) {
				min = testArr[i];
				continue;
			}
			if (testArr[i] < min) {
				min = testArr[i];
			}
		}
	}
	g_lingo->push(min);
}

void LB::b_setaProp(int nargs) {
	Datum value = g_lingo->pop();
	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();

	switch (list.type) {
	case ARRAY:
		g_lingo->push(list);
		g_lingo->push(prop);
		g_lingo->push(value);
		b_setAt(nargs);
		break;
	case PARRAY: {
		int index = LC::compareArrays(LC::eqData, list, prop, true).u.i;
		if (index > 0) {
			list.u.parr->arr[index - 1].v = value;
		} else {
			PCell cell = PCell(prop, value);
			list.u.parr->arr.push_back(cell);
		}
		break;
	}
	case OBJECT:
		{
			if (prop.type != SYMBOL) {
				g_lingo->lingoError("b_setaProp(): symbol expected");
				return;
			}
			list.u.obj->setProp(*prop.u.s, value);
		}
		break;
	default:
		TYPECHECK2(list, ARRAY, PARRAY);
	}
}

void LB::b_setAt(int nargs) {
	Datum value = g_lingo->pop();
	Datum indexD = g_lingo->pop();
	Datum list = g_lingo->pop();

	// list[#prop] = value: sets the property, adding it when missing
	if (list.type == PARRAY && indexD.type != INT && indexD.type != FLOAT) {
		g_lingo->push(list);
		g_lingo->push(indexD);
		g_lingo->push(value);
		LB::b_setaProp(3);
		return;
	}

	TYPECHECK2(indexD, INT, FLOAT);
	TYPECHECK4(list, ARRAY, PARRAY, POINT, RECT);
	int index = indexD.asInt();

	switch (list.type) {
	case ARRAY:
		if ((uint)index <= list.u.farr->arr.size()) {
			list.u.farr->arr[index - 1] = value;
		} else {
			int inserts = index - list.u.farr->arr.size();
			while (--inserts)
				list.u.farr->arr.push_back(Datum(0));
			list.u.farr->arr.push_back(value);
		}
		break;
	case PARRAY:
		ARRBOUNDSCHECK(index, list);
		list.u.parr->arr[index - 1].v = value;
		break;
	case POINT:
	case RECT:
		ARRBOUNDSCHECK(index, list);
		list.u.farr->arr[index-1] = value;
		break;
	default:
		break;
	}

	scriptInstanceListChanged(list);
}

void LB::b_setProp(int nargs) {
	Datum value = g_lingo->pop();

	// D7 compiles vObject.vList[index] = value to
	// setProp(vObject, #vList, index, value)
	if (nargs > 3) {
		Datum index = g_lingo->pop();
		Datum listProp = g_lingo->pop();
		Datum src = g_lingo->pop();
		if (listProp.type != SYMBOL && listProp.type != STRING) {
			g_lingo->lingoError("BUILDBOT: b_setProp(): symbol expected, got %s", listProp.type2str());
			return;
		}
		Common::String propName = listProp.asString();
		g_lingo->getObjectProp(src, propName);
		g_lingo->push(index);
		g_lingo->push(value);
		b_setAt(3);
		return;
	}

	Datum prop = g_lingo->pop();
	Datum list = g_lingo->pop();

	switch (list.type) {
	case PARRAY:
		{
			int index = LC::compareArrays(LC::eqData, list, prop, true).u.i;
			if (index > 0) {
				list.u.parr->arr[index - 1].v = value;
			} else {
				warning("b_setProp: Property not found");
			}
		}
		break;
	case OBJECT:
		{
			if (prop.type != SYMBOL) {
				g_lingo->lingoError("BUILDBOT: b_setProp(): symbol expected, got %s", prop.type2str());
				return;
			}
			// unlike the PARRAY case, OBJECT seems to create
			// new properties without throwing an error
			list.u.obj->setProp(*prop.u.s, value);
		}
		break;
	default:
		TYPECHECK2(list, PARRAY, OBJECT);
		break;
	}
}

static bool sortArrayHelper(const Datum &lhs, const Datum &rhs) {
	return lhs < rhs;
}

static bool sortNumericArrayHelper(const Datum &lhs, const Datum &rhs) {
	return lhs.asFloat() < rhs.asFloat();
}

static bool sortPArrayHelper(const PCell &lhs, const PCell &rhs) {
	return lhs.p < rhs.p;
}

static bool sortNumericPArrayHelper(const PCell &lhs, const PCell &rhs) {
	return lhs.p.asFloat() < rhs.p.asFloat();
}

void LB::b_sort(int nargs) {
	// in D4 manual, p266. linear list is sorted by values
	// property list is sorted alphabetically by properties
	// once the list is sorted, it maintains its sort order even when we add new variables using add command
	// see b_append to get more details.
	Datum list = g_lingo->pop();

	if (list.type == ARRAY) {
		if (list.u.farr->_sorted)
			return;

		// Check to see if the array is full of numbers
		bool isNumeric = true;
		for (const auto &it : list.u.farr->arr) {
			isNumeric &= it.isNumeric();
		}
		if (isNumeric) {
			// Sorting an array of numbers will use numeric sort order.
			Common::sort(list.u.farr->arr.begin(), list.u.farr->arr.end(), sortNumericArrayHelper);
		} else {
			// Sorting an array of strings will use the string sort order.
			// Sorting an array of mixed types is undefined behaviour; sometimes the interpreter
			// will give an answer nearly the same as the string sort order, other times
			// the interpreter will softlock.
			Common::sort(list.u.farr->arr.begin(), list.u.farr->arr.end(), sortArrayHelper);
		}
		list.u.farr->_sorted = true;

	} else if (list.type == PARRAY) {
		if (list.u.parr->_sorted)
			return;

		// Check to see if the array is full of numbers
		bool isNumeric = true;
		for (const auto &it : list.u.parr->arr) {
			isNumeric &= it.p.isNumeric();
		}
		if (isNumeric) {
			Common::sort(list.u.parr->arr.begin(), list.u.parr->arr.end(), sortNumericPArrayHelper);
		} else {
			Common::sort(list.u.parr->arr.begin(), list.u.parr->arr.end(), sortPArrayHelper);
		}
		list.u.parr->_sorted = true;

	} else {
		warning("LB::b_sort can not handle argument of type %s", list.type2str());
	}
}


///////////////////
// Files
///////////////////
void LB::b_closeDA(int nargs) {
	warning("BUILDBOT: closeDA is not supported in ScummVM");
}

void LB::b_closeResFile(int nargs) {
	// closeResFile closes only resource files that were opened with openResFile.

	if (nargs == 0) { // Close all open resource files
		for (auto &it : g_director->_openResFiles)
			g_director->_allOpenResFiles.remove(it._key);

		g_director->_openResFiles.clear();
		return;
	}

	Datum d = g_lingo->pop();
	Common::Path resFileName(g_director->getCurrentWindow()->getCurrentPath() + d.asString(), g_director->_dirSeparator);

	if (g_director->_openResFiles.contains(resFileName)) {
		g_director->_openResFiles.erase(resFileName);

		g_director->_allOpenResFiles.remove(resFileName);
	}
}

void LB::b_closeXlib(int nargs) {
	if (nargs ==0) { // Close all Xlibs
		g_lingo->closeOpenXLibs();
		return;
	}

	Datum d = g_lingo->pop();
	Common::String xlibName = getFileName(d.asString());
	g_lingo->closeXLib(xlibName);
}

void LB::b_quickTimeVersion(int nargs) {
	// Games ask for 3 or later
	g_lingo->push(Datum(5.0));
}

void LB::b_getNthFileNameInFolder(int nargs) {
	int fileNum = g_lingo->pop().asInt() - 1;
	Common::String pathRaw = g_lingo->pop().asString();
	if (pathRaw.empty()) {
		// If we receive a blank string as a path, it shouldn't match anything.
		g_lingo->push(Datum(""));
		return;
	}

	Common::StringArray fileNameList = listFolder(pathRaw, false);
	Datum r("");
	if ((uint)fileNum < fileNameList.size())
		r = Datum(fileNameList[fileNum]);

	g_lingo->push(r);
}

void LB::b_open(int nargs) {

	Datum ex = g_lingo->pop();
	Datum d;

	if (nargs == 2)
		d = g_lingo->pop();

	if (g_director->lingoOpenWrapper(g_director->getTargetName().c_str(), g_director->getPlatform(), ex.asString(), d.asString()))
		return;

	warning("LB::b_open(): Unsupported command open encountered -> The movie tried to open %s %s", ex.asString().c_str(), d.type != VOID ? d.asString().c_str() : "");

	if (!debugChannelSet(-1, kDebugFewFramesOnly) &&
		!(g_director->getGameGID() == GID_TEST || g_director->getGameGID() == GID_TESTALL)) {
		Common::U32String message = Common::String::format("Unsupported command open encountered -> The movie tried to execute open %s %s!", ex.asString().c_str(), d.type != VOID ? d.asString().c_str() : "");
		GUI::MessageDialog dialog(message);
		runModalDialog(dialog);
	}
}

void LB::b_openDA(int nargs) {
	Datum d = g_lingo->pop();

	warning("BUILDBOT: openDA is not supported in ScummVM");
}

void LB::b_openResFile(int nargs) {
	Datum d = g_lingo->pop();
	Common::Path resPath(g_director->getCurrentWindow()->getCurrentPath() + d.asString(), g_director->_dirSeparator);

	if (g_director->getPlatform() == Common::kPlatformWindows) {
 		warning("STUB: BUILDBOT: b_openResFile(%s) on Windows", d.asString().c_str());
 		return;
 	}

	if (!g_director->_allSeenResFiles.contains(resPath)) {
		Common::SharedPtr<Archive> arch(new MacArchive());
		if (arch->openFile(findPath(resPath))) {
			g_director->_openResFiles.setVal(resPath, arch);
			g_director->registerResFile(resPath, arch);
		}
	}
}

void LB::b_openXlib(int nargs) {
	Common::String xlibName;

	Datum d = g_lingo->pop();

	Common::Path xlibPath = findXLibPath(d.asString(), true, false);
	if (g_director->getPlatform() == Common::kPlatformMacintosh) {
		// try opening the file as a Macintosh resource fork
		MacArchive *resFile = new MacArchive();
		if (resFile->openFile(xlibPath)) {
			uint32 XCOD = MKTAG('X', 'C', 'O', 'D');
			uint32 XCMD = MKTAG('X', 'C', 'M', 'D');
			uint32 XFCN = MKTAG('X', 'F', 'C', 'N');

			Common::Array<uint32> rsrcList = resFile->getResourceIDList(XCOD);

			for (uint i = 0; i < rsrcList.size(); i++) {
				xlibName = resFile->getResourceDetail(XCOD, rsrcList[i]).name.c_str();
				g_lingo->openXLib(xlibName, kXObj, xlibPath);
			}

			rsrcList = resFile->getResourceIDList(XCMD);
			for (uint i = 0; i < rsrcList.size(); i++) {
				xlibName = resFile->getResourceDetail(XCMD, rsrcList[i]).name.c_str();
				g_lingo->openXLib(xlibName, kXObj, xlibPath);
			}

			rsrcList = resFile->getResourceIDList(XFCN);
			for (uint i = 0; i < rsrcList.size(); i++) {
				xlibName = resFile->getResourceDetail(XFCN, rsrcList[i]).name.c_str();
				g_lingo->openXLib(xlibName, kXObj, xlibPath);
			}

			// The XObject file stays open in the resource chain, so that its
			// other resources (e.g. cursors) can be found.
			if (!g_director->_allSeenResFiles.contains(xlibPath)) {
				resFile->setPathName(xlibPath);
				g_director->registerResFile(xlibPath, Common::SharedPtr<Archive>(resFile));
			} else {
				delete resFile;
				g_director->addArchiveToOpenList(xlibPath);
			}
			return;
		}
		delete resFile;
	}

	xlibName = getFileName(d.asString());

	// TODO: Figure out a nicer way of differentiating Xtras from XLibs on Mac
	if (xlibName.hasSuffixIgnoreCase(".x16") || xlibName.hasSuffixIgnoreCase(".x32")) {
		g_lingo->openXLib(xlibName, kXtraObj, xlibPath);
	} else {
		g_lingo->openXLib(xlibName, kXObj, xlibPath);
	}
}

void LB::b_save(int nargs) {
	// save castLib whichCast [, path]
	Common::String filename;
	if (nargs > 1)
		filename = g_lingo->pop().asString();
	Datum castLib = g_lingo->pop();

	Movie *movie = g_director->getCurrentMovie();
	Cast *cast = castLib.type == CASTLIBREF ? movie->getCast(CastMemberID(0, castLib.u.i)) : nullptr;
	if (!cast || !cast->_isExternal || !cast->getArchive()) {
		warning("LB::b_save(): %s is not an external cast library", castLib.asString(true).c_str());
		return;
	}
	if (cast->getArchive()->writeToFile(filename, movie))
		cast->_isModified = false;
}

void LB::b_saveMovie(int nargs) {
	Common::String filename;
	if (nargs) {
		filename = g_lingo->pop().asString();
	}
	debugC(2, kDebugSaving, "b_saveMovie(\"%s\") from:\n%s", filename.c_str(), g_lingo->formatCallStack(g_lingo->_state->pc).c_str());
	g_director->getCurrentMovie()->getArchive()->writeToFile(filename, g_director->getCurrentMovie());
}

void LB::b_setCallBack(int nargs) {
	g_lingo->printSTUBWithArglist("b_setCallBack", nargs);
	g_lingo->dropStack(nargs);
}

void LB::b_showResFile(int nargs) {
	if (nargs)
		g_lingo->pop();
	Common::String out;
	for (auto &it : g_director->_allOpenResFiles)
		out += it.toString(g_director->_dirSeparator) + "\n";
	g_debugger->debugLogFile(out, false);
}

void LB::b_showXlib(int nargs) {
	if (nargs)
		g_lingo->pop();
	Common::String out;
	for (auto &it : g_lingo->_openXLibs)
		out += it._key + "\n";
	g_debugger->debugLogFile(out, false);
}

void LB::b_xFactoryList(int nargs) {
	g_lingo->pop();
	Datum d("");

	for (auto &it : g_lingo->_openXLibs)
		*d.u.s += it._key + "\n";
	g_lingo->push(d);
}

void LB::b_xtra(int nargs) {
	Datum d = g_lingo->pop();
	if (d.type == INT) {
		int i = d.asInt() - 1; // Lingo index for XTRAs start at 1
		if (i >= 0 && (uint)i < g_lingo->_openXtraObjects.size()) {
			Datum var = g_lingo->_openXtraObjects[i];
			g_lingo->push(var);
			return;
		}
	} else {
		Common::String name = d.asString();
		for (uint i = 0; i < g_lingo->_openXtras.size(); i++) {
			if (name.equalsIgnoreCase(g_lingo->_openXtras[i])) {
				Datum var = g_lingo->_openXtraObjects[i];
				g_lingo->push(var);
				return;
			}
		}
	}
	g_lingo->lingoError("Xtra not found: %s", d.asString().c_str());
}

///////////////////
// Control
///////////////////
void LB::b_abort(int nargs) {
	g_lingo->_abort = true;
}

// Helper: call a named handler on a single behavior instance with extra args.
// extraArgs is stored in reverse order (as popped from stack).
static Datum callBehaviorHandler(Datum &instance, const Common::String &msgName, const Common::Array<Datum> &extraArgs) {
	Symbol sym = instance.u.obj->getMethod(msgName);
	if (sym.type == VOIDSYM)
		return Datum();

	uint stackSize = g_lingo->_state->stack.size();
	g_lingo->push(instance);
	for (int j = (int)extraArgs.size() - 1; j >= 0; j--)
		g_lingo->push(extraArgs[j]);

	int frame = g_lingo->_state->callstack.size();
	LC::call(sym, 1 + (int)extraArgs.size(), true);
	g_lingo->execute(frame);
	// A handler aborted by a Lingo error leaves no return value
	if (g_lingo->_state->stack.size() <= stackSize)
		return Datum();
	return g_lingo->pop();
}

void LB::b_call(int nargs) {
	bool allowRetVal = g_lingo->pop().asInt() != 0;
	if (nargs < 2) {
		warning("b_call: expected at least 2 args, got %d", nargs);
		g_lingo->dropStack(nargs);
		if (allowRetVal)
			g_lingo->pushVoid();
		return;
	}

	int numExtraArgs = nargs - 2;
	Common::Array<Datum> extraArgs;
	for (int i = 0; i < numExtraArgs; i++)
		extraArgs.push_back(g_lingo->pop());

	Datum script = g_lingo->pop();
	Datum message = g_lingo->pop();
	Common::String msgName = message.asString();

	Datum result;
	if (script.type == OBJECT) {
		result = callBehaviorHandler(script, msgName, extraArgs);
	} else if (script.type == ARRAY) {
		for (uint i = 0; i < script.u.farr->arr.size(); i++) {
			Datum instance = script.u.farr->arr[i];
			if (instance.type == OBJECT)
				result = callBehaviorHandler(instance, msgName, extraArgs);
		}
	} else {
		warning("b_call: expected OBJECT or list for script argument");
	}

	if (allowRetVal)
		g_lingo->push(result);
}

static Symbol getMovieScriptHandler(const Common::String &name) {
	Movie *movie = g_director->getCurrentMovie();
	Common::Array<LingoArchive *> archives;
	for (auto &cast : *movie->getCasts())
		archives.push_back(cast._value->_lingoArchive);
	if (movie->getSharedLingoArch())
		archives.push_back(movie->getSharedLingoArch());

	for (auto &archive : archives) {
		for (auto &it : archive->scriptContexts[kMovieScript]) {
			if (it._value->_functionHandlers.contains(name))
				return it._value->_functionHandlers[name];
		}
	}
	return Symbol();
}

// A message no behavior took goes on to the movie's handlers. From D6 on,
// a handler in a behavior (score) script is not among them: it only runs
// for an instance, and calling it without one leaves 'me' void (Bad Milk
// nav.dxr: sendSprite(n, #rotateAndFlyIn) to Dan's panel, which has no
// fly-in behavior). A movie script handler of the same name still runs.
static Datum callUnhandledMessage(const Common::String &msgName, Common::Array<Datum> &extraArgs) {
	Symbol h = g_lingo->getHandler(msgName);
	if (g_director->getVersion() >= 600 && h.type != VOIDSYM && h.ctx && h.ctx->_scriptType == kScoreScript)
		h = getMovieScriptHandler(msgName);
	if (h.type == VOIDSYM)
		return Datum();

	uint stackSize = g_lingo->_state->stack.size();
	for (int j = (int)extraArgs.size() - 1; j >= 0; j--)
		g_lingo->push(extraArgs[j]);
	int frame = g_lingo->_state->callstack.size();
	LC::call(h, (int)extraArgs.size(), true);
	g_lingo->execute(frame);
	// A handler aborted by a Lingo error leaves no return value
	if (g_lingo->_state->stack.size() > stackSize)
		return g_lingo->pop();
	return Datum();
}

void LB::b_callAncestor(int nargs) {
	g_lingo->printSTUBWithArglist("b_callAncestor", nargs);
	g_lingo->dropStack(nargs);
}

void LB::b_cancelIdleLoad(int nargs) {
	g_lingo->printSTUBWithArglist("b_cancelIdleLoad", nargs);
	g_lingo->dropStack(nargs);
}

void LB::b_continue(int nargs) {
	Window *window = g_director->getCurrentWindow();
	const bool wasPaused = window->_playbackPaused;
	window->_playbackPaused = false;
	if (wasPaused && window->getCurrentMovie())
		window->getCurrentMovie()->getScore()->restartSoundsAfterPause();
}

void LB::b_dontPassEvent(int nargs) {
	g_lingo->_passEvent = false;
}

void LB::b_nothing(int nargs) {
	// Noop
}

void LB::b_delay(int nargs) {
	Datum d = g_lingo->pop();
	g_director->getCurrentMovie()->getScore()->setDelay(d.asInt());
}

// delete vText.char[1] in D8: the chunk comes as a reference
void LB::b_delete(int nargs) {
	LC::c_delete();
}

void LB::b_do(int nargs) {
	Common::String code = g_lingo->pop().asString();

	if (code.empty())
		return;

	uint32 flags = 0;
	flags |= g_director->getVersion() < 400 ? kLPPTrimGarbage : 0;

	ScriptContext *sc = g_lingo->_compiler->compileAnonymous(code, flags);
	if (!sc) {
		warning("b_do(): compilation failed, ignoring");

		if (debugChannelSet(-1, kDebugLingoStrict)) {
			error("Uncaught Lingo error");
		}

		return;
	} else if (!sc->_eventHandlers.contains(kEventGeneric)) {
		warning("b_do(): compiled code did not return handler, ignoring");
		return;
	}
	Symbol sym = sc->_eventHandlers[kEventGeneric];

	// Check if we have anything to execute
	if (sym.type == VOIDSYM)
		return;

	LC::call(sym, 0, false);
}

void LB::b_finishIdleLoad(int nargs) {
	g_lingo->printSTUBWithArglist("b_finishIdleLoad", nargs);
	g_lingo->dropStack(nargs);
}

void LB::b_go(int nargs) {
	// Builtin function for go as used by the Director bytecode engine.
	//
	// Accepted arguments:
	// "loop"
	// "next"
	// "previous"
	// (STRING|INT) frame
	// STRING movie, (STRING|INT) frame

	if (nargs >= 1 && nargs <= 2) {
		Datum firstArg = g_lingo->pop();
		nargs -= 1;
		bool callSpecial = false;

		if (firstArg.type == SYMBOL) {
			if (*firstArg.u.s == "loop") {
				g_lingo->func_gotoloop();
				callSpecial = true;
			} else if (*firstArg.u.s == "next") {
				g_lingo->func_gotonext();
				callSpecial = true;
			} else if (*firstArg.u.s == "previous") {
				g_lingo->func_gotoprevious();
				callSpecial = true;
			}
		}

		if (!callSpecial) {
			Datum movie;
			Datum frame;

			if (nargs > 0 && firstArg.type == STRING) {
				movie = firstArg;
				TYPECHECK(movie, STRING);

				frame = g_lingo->pop();
				nargs -= 1;
			// Even if there's more than one argument, if the first
			// arg is an int, Director discards the remainder and
			// treats it as the frame.
			} else if (nargs > 0 && firstArg.type == INT) {
				frame = g_lingo->pop();
				nargs -= 1;
			} else {
				frame = firstArg;
			}

			if (frame.type != STRING && frame.type != INT) {
				warning("b_go: frame arg should be of type STRING or INT, not %s", frame.type2str());
			}

			// "go" replaces the return point of an earlier "play done"
			g_lingo->_state->playReturn = MovieReference();
			g_lingo->func_goto(frame, movie, true);
		}

		if (nargs > 0) {
			warning("b_go: ignoring %d extra args", nargs);
			g_lingo->dropStack(nargs);
		}

	} else {
		warning("b_go: expected 1 or 2 args, not %d", nargs);
		g_lingo->dropStack(nargs);
	}
}

void LB::b_halt(int nargs) {
	b_quit(nargs);

	warning("Movie halted");
}

void LB::b_idleLoadDone(int nargs) {
	g_lingo->printSTUBWithArglist("b_idleLoadDone", nargs);
	g_lingo->dropStack(nargs);
	Datum res(1);
	g_lingo->push(res);
}

void LB::b_pass(int nargs) {
	g_lingo->_passEvent = true;

	// Director's `pass` stops the current handler
	g_lingo->_abort = true;
}

void LB::b_pause(int nargs) {
	Window *window = g_director->getCurrentWindow();
	window->_playbackPaused = true;
	if (window->getCurrentMovie())
		window->getCurrentMovie()->getScore()->stopSoundsForPause();
}

// Calls a sprite method of an Asset Xtra member, as sprite(n).play() does
static bool callXtraSpriteMethod(int spriteNum, const char *name) {
	Movie *movie = g_director->getCurrentMovie();
	Channel *channel = movie ? movie->getScore()->getChannelById(spriteNum) : nullptr;
	CastMember *member = (channel && channel->_sprite) ? movie->getCastMember(channel->_sprite->_castId) : nullptr;
	if (!member || member->_type != kCastXtra)
		return false;
	Datum result;
	return member->callSpriteMethod(channel, name, Common::Array<Datum>(), result);
}

void LB::b_play(int nargs) {
	// Builtin function for play as used by the Director bytecode engine.
	//
	// Accepted arguments:
	// 0  									# "play done"
	// (STRING|INT) frame
	// STRING movie, (STRING|INT) frame

	Datum movie;
	Datum frame;

	switch (nargs) {
	case 2:
		movie = g_lingo->pop();
		// fall through
	case 1:
		frame = g_lingo->pop();
		if (frame.type == SPRITEREF && nargs == 1) {
			// play(sprite n): start a Flash sprite
			if (!callXtraSpriteMethod(frame.u.i, "play"))
				warning("b_play: sprite %d is no Flash sprite", frame.u.i);
			return;
		}
		if (!(frame.type == INT && frame.u.i == 0 && nargs == 1))
			break;
		// fall through
	case 0:
		frame.type = SYMBOL;
		frame.u.s = new Common::String("done");
		break;
	default:
		warning("b_play: expected 0, 1 or 2 args, not %d", nargs);
		g_lingo->dropStack(nargs);

		return;
	}

	g_lingo->func_play(frame, movie);
}

void LB::b_rewind(int nargs) {
	// rewind(sprite n): rewind a Flash sprite
	Datum d = g_lingo->pop();
	if (d.type != SPRITEREF || !callXtraSpriteMethod(d.u.i, "rewind"))
		warning("b_rewind: %s is no Flash sprite", d.asString(true).c_str());
}

void LB::b_playAccel(int nargs) {
/*
	byFrame	Read one frame at a time from disk.
	click		Stop and pass on mouse event.
	clickStop	Stop and don't pass on mouse event.
	loop		Play movie continuously.
	noFlush		Prevents the current interactive movie from being
				removed from memory when the Accelerator
				document is loaded.
	noSound		Don’t play sound.
	noUpdate	Don’t update screen at end of movie.
	playRect, l, t, r, b
				Stop the movie when the pointer is moved outside the coordinates (left, top, right, bottom).
	repeat, n 	Number of times to repeat.
	sync		Attempt to play in sync with scan rate of monitor.
	whatFits	Play only what fits into memory.
	tempo, n	Set the tempo of the movie.
*/
	if (nargs < 1) {
		warning("b_playAccel: no file name");
		g_lingo->dropStack(nargs);
		return;
	}

	Common::Array<Datum> args;
	args.resize(nargs);
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();

	AccelOptions opts;
	auto intArg = [&](int &i) {
		if (i + 1 < nargs && args[i + 1].type != SYMBOL)
			return args[++i].asInt();
		warning("b_playAccel: missing value for %s", args[i].asString().c_str());
		return 0;
	};

	for (int i = 1; i < nargs; i++) {
		Common::String opt = args[i].asString();
		if (opt.equalsIgnoreCase("repeat")) {
			opts.repeat = MAX(intArg(i), 1);
		} else if (opt.equalsIgnoreCase("tempo")) {
			opts.tempo = intArg(i);
		} else if (opt.equalsIgnoreCase("loop")) {
			opts.loop = true;
		} else if (opt.equalsIgnoreCase("click")) {
			opts.click = true;
		} else if (opt.equalsIgnoreCase("clickStop")) {
			opts.clickStop = true;
		} else if (opt.equalsIgnoreCase("noUpdate")) {
			opts.noUpdate = true;
		} else if (opt.equalsIgnoreCase("playRect")) {
			int l = intArg(i), t = intArg(i), r = intArg(i), b = intArg(i);
			opts.playRect = Common::Rect(l, t, r, b);
			opts.usePlayRect = true;
		} else if (opt.equalsIgnoreCase("byFrame") || opt.equalsIgnoreCase("noFlush") ||
				opt.equalsIgnoreCase("noSound") || opt.equalsIgnoreCase("sync") ||
				opt.equalsIgnoreCase("whatFits")) {
			// Memory and timing hints, nothing to do
		} else {
			warning("b_playAccel: unknown option %s", opt.c_str());
		}
	}

	Common::String file = args[0].asString();
	Common::Path path = findPath(file);
	if (path.empty()) {
		warning("b_playAccel: couldn't find %s", file.c_str());
		return;
	}

	g_director->getCurrentWindow()->playAccel(path, opts);
}

// We do not unload casts, but "the loaded" of the ones from..to reads 0 until
// they are drawn or preloaded again (D4 for Windows)
static void markCastUnloaded(const CastMemberID &from, const CastMemberID &to, bool unloaded) {
	Movie *movie = g_director->getCurrentMovie();
	Cast *cast = movie ? movie->getCasts()->getValOrDefault(from.castLib) : nullptr;
	if (!cast || !cast->_loadedCast)
		return;
	for (auto &it : *cast->_loadedCast) {
		if (it._value && it._key >= MIN(from.member, to.member) && it._key <= MAX(from.member, to.member))
			it._value->setUnloaded(unloaded);
	}
}

static void markAllCastsUnloaded(bool unloaded) {
	Movie *movie = g_director->getCurrentMovie();
	if (!movie)
		return;
	for (auto &it : *movie->getCasts())
		markCastUnloaded(CastMemberID(0, it._key), CastMemberID(0x7fffffff, it._key), unloaded);
}

// The members that the sprites of the frames from..to use
static void markFrameCastsUnloaded(int from, int to, bool unloaded) {
	Movie *movie = g_director->getCurrentMovie();
	if (!movie)
		return;
	for (auto &it : movie->getScore()->getUsedCasts(from, to))
		it->setUnloaded(unloaded);
}

static void markCastArgsUnloaded(int nargs, bool unloaded) {
	if (nargs <= 0) {
		markAllCastsUnloaded(unloaded);
		return;
	}
	CastMemberID last = g_lingo->peek(0).asMemberID();
	CastMemberID first = nargs > 1 ? g_lingo->peek(1).asMemberID() : last;
	markCastUnloaded(first, last, unloaded);
}

void LB::b_preLoad(int nargs) {
	// We always pretend we preloaded the members of all the frames,
	// returning the number of the last frame successfully "loaded".
	// The frames start at the current one unless there are two arguments,
	// and the wrong way around, nothing is loaded and the result is 0
	// (D4 for Windows)
	Score *score = g_director->getCurrentMovie()->getScore();
	int first = score->getCurrentFrameNum();
	if (nargs == 0) {
		markFrameCastsUnloaded(first, score->getFramesNum(), false);
		g_lingo->_theResult = Datum((int)score->getFramesNum() - 1);
		return;
	}

	Datum last = g_lingo->pop();
	if (nargs > 1)
		first = g_lingo->pop().asInt();
	if (nargs > 2)
		g_lingo->dropStack(nargs - 2);

	markFrameCastsUnloaded(first, last.asInt(), false);
	g_lingo->_theResult = first > last.asInt() ? Datum(0) : last;
}

void LB::b_preLoadCast(int nargs) {
	// We always pretend we preloaded all cast
	// Returning the number of the last cast successfully "loaded"
	markCastArgsUnloaded(nargs, false);

	if (nargs > 0) {
		g_lingo->_theResult = g_lingo->pop();
		g_lingo->dropStack(nargs - 1);
	} else if (g_director->getVersion() >= 500) {
		// Measured in D5, D8 and D8.5 for Windows
		g_lingo->_theResult = 1;
	} else {
		// D4 for Windows goes on to the last number there is room for
		Cast *cast = g_director->getCurrentMovie()->getCast();
		g_lingo->_theResult = cast ? (int)cast->_castArrayEnd : 0;
	}
}

void LB::b_preLoadMovie(int nargs) {
	g_lingo->printSTUBWithArglist("b_preLoadMovie", nargs);
	g_lingo->dropStack(nargs);
}

void LB::b_framesToHMS(int nargs) {
	int fractionalSeconds = g_lingo->pop().asInt();
	int dropFrame = g_lingo->pop().asInt();
	int fps = g_lingo->pop().asInt();
	int frames = g_lingo->pop().asInt();

	fps = MAX(1, fps);

	bool negative = frames < 0;
	if (negative)
		frames = -frames;

	int framesPerMin = 60 * fps;
	int framesPerHour = 60 * framesPerMin;

	if (dropFrame)
		warning("STUB: b_framesToHMS: Unhandled dropFrame option");

	int h = MIN(frames / framesPerHour, 99);
	int m = (frames % framesPerHour) / framesPerMin;
	int s = (frames % framesPerMin) / fps;

	int residual;
	if (fractionalSeconds) {
		int ms = (1000 * (frames % fps)) / fps;
		residual = (ms + 5) / 10; // round to nearest centisecond
	} else {
		residual = frames % fps;
	}

	Common::String hms = Common::String::format(
		"%c%02d:%02d:%02d.%02d%c",
		negative ? '-' : ' ',
		h, m, s, residual,
		dropFrame ? 'd' : ' '
	);

	g_lingo->push(hms);
}

void LB::b_HMStoFrames(int nargs) {
	// The original implementation of this accepts some really weird,
	// seemingly malformed input strings.
	// (Try, for example, "12345678901234567890")
	// It's probably not worth supporting them all unless we need to,
	// so only well-formed input is handled right now.

	int fractionalSeconds = g_lingo->pop().asInt();
	int dropFrame = g_lingo->pop().asInt();
	int fps = g_lingo->pop().asInt();
	Common::String hms = g_lingo->pop().asString();

	if (fps <= 0)
		fps = 1;

	const char *ptr = hms.c_str();
	while (Common::isSpace(*ptr))
		ptr++;

	// read sign
	bool negative = false;
	if (*ptr == '-') {
		negative = true;
		ptr++;
	}

	// read HH, MM, and SS
	int secs = 0;
	for (int i = 0; i < 3; i++) {
		if (*ptr == ':' || Common::isSpace(*ptr))
			ptr ++;

		if (!Common::isDigit(*ptr))
			break;

		int part = 0;
		for (int j = 0; j < 2 && Common::isDigit(*ptr); j++) {
			part = (10 * part) + (*ptr - '0');
			ptr++;
		}
		secs = (60 * secs) + part;
	}
	int frames = secs * fps;

	// read FF
	if (*ptr == '.') {
		ptr++;

		int part = 0;
		for (int i = 0; i < 2 && Common::isDigit(*ptr); i++) {
			part = (10 * part) + (*ptr - '0');
			ptr++;
		}
		if (fractionalSeconds) {
			frames += (part * fps + 50) / 100; // round to nearest frame
		} else {
			frames += part;
		}
	}

	// read D
	if (*ptr == 'd' || *ptr == 'D') {
		ptr++;
		dropFrame = 1;
	}

	while (Common::isSpace(*ptr))
		ptr++;

	if (*ptr != '\0')
		warning("b_HMStoFrames: Unexpected character '%c'", *ptr);

	if (dropFrame)
		warning("STUB: b_HMStoFrames: Unhandled dropFrame option");

	if (negative)
		frames = -frames;

	g_lingo->push(frames);
}

void LB::b_param(int nargs) {
	int pos = g_lingo->pop().asInt();
	Datum result;
	CFrame *cf = g_lingo->_state->callstack[g_lingo->_state->callstack.size() - 1];
	// for named parameters, b_param must return what the current value is (i.e.
	// if the handler has changed it, return that)
	if (pos > 0 && cf->sp.argNames && pos <= (int)cf->sp.argNames->size()) {
		Datum func((*cf->sp.argNames)[pos - 1]);
		func.type = LOCALREF;
		result = g_lingo->varFetch(func);
	} else if (pos > 0 && pos <= (int)cf->paramList.size()) {
		// otherwise, if a function was called with extra unnamed arguments,
		// return that.
		result = cf->paramList[pos - 1];
	} else {
		warning("Invalid argument position %d", pos);
	}
	g_lingo->push(result);
}

void LB::b_printFrom(int nargs) {
	warning("BUILDBOT: printFrom is not supported in ScummVM");

	g_lingo->dropStack(nargs);
}

void LB::b_quit(int nargs) {
	Movie *movie = g_director->getCurrentMovie();
	if (movie)
		movie->getScore()->_playState = kPlayStopped;

	g_lingo->pushVoid();
}

void LB::b_return(int nargs) {
	CFrame *fp = g_lingo->_state->callstack.back();

	Datum retVal;
	if (nargs > 0) {
		retVal = g_lingo->pop();
		// A chunk is returned as text, the variable it is of may be gone
		if (retVal.type == CHUNKREF)
			retVal = retVal.eval();
	}

	// clear any temp values from loops
	while (g_lingo->_state->stack.size() > fp->stackSizeBefore)
		g_lingo->pop();

	// Do not allow a factory's mNew method to return a value
	if (nargs > 0 && !(g_lingo->_state->me.type == OBJECT && g_lingo->_state->me.u.obj->getObjType() == kFactoryObj
			&& fp->sp.name->equalsIgnoreCase("mNew"))) {
		g_lingo->push(retVal);
	}

	LC::procret();
}

void LB::b_restart(int nargs) {
	b_quit(nargs);

	warning("Computer restarts");
}

void LB::b_shutDown(int nargs) {
	b_quit(nargs);

	warning("Computer shuts down");
}

void LB::b_startTimer(int nargs) {
	// This also restarts the lastClick, the lastKey, the lastRoll and with
	// them the lastEvent: VideoWorks 2.2 0x12a06, Director 4 for Mac
	// 0x577a8, DIRAPI of Director 8.5 0x68012380.
	Movie *movie = g_director->getCurrentMovie();
	movie->_lastTimerReset = g_director->getMacTicks();
	movie->_lastClickTime = movie->_lastTimerReset;
	movie->_lastKeyTime = movie->_lastTimerReset;
	movie->_lastRollTime = movie->_lastTimerReset;
	movie->_lastEventTime = movie->_lastTimerReset;
}

void LB::b_stopEvent(int nargs) {
	// Equivalent to the dontPassEvent command used in earlier
	// versions of Director, this command also applies to sprite scripts.
	// Kitchenette calls it in tight loops: warn once only.
	static bool warned = false;
	if (!warned) {
		warning("STUB: b_stopEvent: does not stop the event's other behaviors");
		warned = true;
	}
	g_lingo->_passEvent = false;
}

///////////////////
// Types
///////////////////
void LB::b_factory(int nargs) {
	Datum factoryName = g_lingo->pop();
	factoryName.type = GLOBALREF;
	Datum o = g_lingo->varFetch(factoryName);
	if (o.type == OBJECT && (o.u.obj->getObjType() & (kFactoryObj | kXObj))
			&& o.u.obj->getName().equalsIgnoreCase(*factoryName.u.s) && o.u.obj->getInheritanceLevel() == 1) {
		g_lingo->push(o);
	} else {
		g_lingo->push(Datum(0));
	}
}

void LB::b_floatP(int nargs) {
	Datum d = g_lingo->pop();
	Datum res((d.type == FLOAT) ? 1 : 0);
	g_lingo->push(res);
}

void LB::b_ilk(int nargs) {
	Datum res(0);
	if (nargs > 2) {
		warning("b_ilk: dropping %d extra args", nargs - 2);
		g_lingo->dropStack(nargs - 2);
		nargs = 2;
	}

	Datum type;
	if (nargs == 2)
		type = g_lingo->pop();
	Datum item = g_lingo->pop();

	const int version = g_director->getVersion();
	const bool isObject = item.type == OBJECT || item.type == CASTREF || item.type == CASTLIBREF ||
		item.type == SPRITEREF || (item.type == PICTUREREF && item.u.picture->_isImage);
	Common::String name = item.type2str(true);
	// D4 calls every kind of object #object (checked in D4.0)
	if (isObject && version < 500)
		name = "object";

	if (nargs < 2) {
		// Single-argument mode returns the type of the item as a symbol.
		// D4 is inconsistent about what types this variant is allowed to work with; e.g. #integer is fine,
		// but #proplist is not. For now, give a response for all types.
		// A linear list is #list here, and #linearList only matches in the two-argument mode
		// (checked in D5.0, D6.0, D7.0.2 and D8.0). D4 answers #linearList (checked in D4.0).
		res = Datum(item.type == ARRAY && version >= 500 ? Common::String("list") : name);
		res.type = SYMBOL;
		g_lingo->push(res);
		return;
	}

	// Two argument mode checks the type of the item against a symbol.
	if (type.type != SYMBOL) {
		warning("b_ilk: expected a symbol for second arg");
	} else {
		Common::String typeCopy = type.asString();

		// A special case is #list, which is the equivalent of checking the item type is one of #linearlist,
		// #proplist, #point and #rect.
		if (typeCopy.equalsIgnoreCase("list")) {
			res.u.i = item.type == ARRAY || item.type == PARRAY || item.type == POINT || item.type == RECT;
		} else if (isObject && typeCopy.equalsIgnoreCase("object")) {
			// Every kind of object is an #object too
			res.u.i = 1;
		} else if (isObject && version < 700) {
			// Before D7 they are only known as #object here (checked in D4.0, D5.0 and D6.0)
			res.u.i = 0;
		} else {
			res.u.i = typeCopy.equalsIgnoreCase(name) ? 1 : 0;
		}
	}
	g_lingo->push(res);
}

void LB::b_integerp(int nargs) {
	Datum d = g_lingo->pop();
	Datum res((d.type == INT) ? 1 : 0);
	g_lingo->push(res);
}

void LB::b_objectp(int nargs) {
	Datum d = g_lingo->pop();
	Datum res;
	if (d.type == OBJECT) {
		res = !d.u.obj->isDisposed();
	} else if (d.type == ARRAY || d.type == PARRAY) {
		res = 1;
	} else if (d.type == PICTUREREF) {
		// An image is an object, a picture is not
		res = d.u.picture->_isImage ? 1 : 0;
	} else {
		res = 0;
	}
	g_lingo->push(res);
}

void LB::b_pictureP(int nargs) {
	Datum d = g_lingo->pop();
	Datum res((d.type == PICTUREREF) ? 1 : 0);
	g_lingo->push(res);
}

void LB::b_stringp(int nargs) {
	Datum d = g_lingo->pop();
	Datum res((d.type == STRING) ? 1 : 0);
	g_lingo->push(res);
}

void LB::b_symbol(int nargs) {
	Datum d = g_lingo->pop();
	switch (d.type) {
	case SYMBOL:
		g_lingo->push(d);
		break;
	case STRING:
		{
			Common::String payload = d.asString();
			// Takes the first token of the string, as measured in D7: spaces, tabs
			// and linefeeds before it are skipped, but not a return. The token is a
			// run of [a-zA-Z0-9_], or else a single character.
			uint start = 0;
			while (start < payload.size() && (payload[start] == ' ' || payload[start] == '\t' || payload[start] == '\n'))
				start++;
			uint end = start;
			while (end < payload.size() && (Common::isAlnum(payload[end]) || payload[end] == '_'))
				end++;
			if (end == start && end < payload.size() && payload[end] != '\r')
				end++;
			payload = payload.substr(start, end - start);

			Datum result(payload);
			result.type = SYMBOL;
			g_lingo->push(result);
		}
		break;
	default:
		g_lingo->pushVoid();
		break;
	}
}

void LB::b_symbolp(int nargs) {
	Datum d = g_lingo->pop();
	Datum res((d.type == SYMBOL) ? 1 : 0);
	g_lingo->push(res);
}


void LB::b_voidP(int nargs) {
	Datum d = g_lingo->pop();
	Datum res((d.type == VOID) ? 1 : 0);
	g_lingo->push(res);
}


///////////////////
// Misc
///////////////////
void LB::b_alert(int nargs) {
	// Let the movie know not to record mouse and key events
	// While there is an GUI alert box being shown
	// It may happen the user clicks on the button on the GUI message and
	// due to it getting recorded as a movie event, causes unpredictable changes
	g_director->getCurrentMovie()->_inGuiMessageBox = true;

	Datum d = g_lingo->pop();

	Common::String alert = d.asString();
	warning("b_alert(%s)", alert.c_str());

	if (g_director->getGameGID() == GID_TEST) {
		warning("b_alert: Skipping due to tests");

		return;
	}

	if (!debugChannelSet(-1, kDebugFewFramesOnly)) {
		g_director->_wm->clearHandlingWidgets();
		GUI::MessageDialog dialog(alert.c_str());
		runModalDialog(dialog);
	}

	// Movie can process events as normal now
	g_director->getCurrentMovie()->_inGuiMessageBox = false;
}

void LB::b_clearGlobals(int nargs) {
	for (auto &it : g_lingo->_globalvars) {
		if (!it._value.ignoreGlobal) {
			// For some reason, factory objects are not removed
			// by this command.
			if (it._value.type == OBJECT && it._value.u.obj->getObjType() & (kFactoryObj | kScriptObj))
				continue;
			g_lingo->_globalvars.erase(it._key);
		}
	}
}

void LB::b_cursor(int nargs) {
	Datum d = g_lingo->pop();
	g_lingo->func_cursor(d);
}

void LB::b_put(int nargs) {
	// Prints a statement to the Message window
	Common::String output;
	for (int i = nargs - 1; i >= 0; i--) {
		output += g_lingo->peek(i).asString(true);
		if (i > 0)
			output += " ";
	}
	if (g_debugger->isActive()) {
		g_debugger->debugLogFile(output, true);
	} else {
		debug("-- %s", output.c_str());
	}
	g_lingo->dropStack(nargs);
}

void LB::b_setPref(int nargs) {
	g_lingo->printSTUBWithArglist("b_setPref", nargs);
	g_lingo->dropStack(nargs);
}

void LB::b_showGlobals(int nargs) {
	b_version(0);
	Datum ver = g_lingo->pop();
	Common::String global_out = "-- Global Variables --\nversion = ";
	global_out += ver.asString() + "\n";
	if (g_lingo->_globalvars.size()) {
		for (auto it = g_lingo->_globalvars.begin(); it != g_lingo->_globalvars.end(); it++) {
			if (!it->_value.ignoreGlobal) {
				global_out += it->_key + " = " + it->_value.asString() + "\n";
			}
		}
	}
	g_debugger->debugLogFile(global_out, false);
}

void LB::b_showLocals(int nargs) {
	Common::String local_out = "-- Local Variables --\n";
	if (g_lingo->_state->localVars) {
		for (auto it = g_lingo->_state->localVars->begin(); it != g_lingo->_state->localVars->end(); it++) {
			local_out += it->_key + " = " + it->_value.asString() + "\n";
		}
	}
	g_debugger->debugLogFile(local_out, false);
}

///////////////////
// Score
///////////////////
void LB::b_constrainH(int nargs) {
	Datum num = g_lingo->pop();
	Datum sprite = g_lingo->pop();
	Score *score = g_director->getCurrentMovie()->getScore();
	int res = 0;
	if (score) {
		Channel *ch = score->getChannelById(sprite.asInt());
		if (ch) {
			res = CLIP<int> (num.asInt(), ch->getBbox().left, ch->getBbox().right);
		} else {
			warning("b_constrainH: cannot find channel %d", sprite.asInt());
		}
	} else {
		warning("b_constrainH: no score");
	}

	g_lingo->push(Datum(res));
}

void LB::b_constrainV(int nargs) {
	Datum num = g_lingo->pop();
	Datum sprite = g_lingo->pop();

	Score *score = g_director->getCurrentMovie()->getScore();
	int res = 0;
	if (score) {
		Channel *ch = score->getChannelById(sprite.asInt());
		if (ch) {
			res = CLIP<int> (num.asInt(), ch->getBbox().top, ch->getBbox().bottom);
		} else {
			warning("b_constrainH: cannot find channel %d", sprite.asInt());
		}
	} else {
		warning("b_constrainV: no score");
	}

	g_lingo->push(Datum(res));
}

void LB::b_copyToClipBoard(int nargs) {
	Datum d = g_lingo->pop();
	g_director->_clipBoard = new CastMemberID(d.asMemberID());
}

void LB::b_duplicate(int nargs) {
	Datum to;
	Datum from;
	Movie *movie = g_director->getCurrentMovie();

	if (nargs >= 2) {
		nargs -= 2;
		g_lingo->dropStack(nargs);
		to = g_lingo->pop();
		from = g_lingo->pop();
		if (from.type != CASTREF)
			error("b_duplicate(): expected CASTREF for from, got %s", from.type2str());
		if (to.type == INT)
			to = Datum(movie->resolveLegacyMemberNumber(to.asInt()));
		else if (to.type != CASTREF)
			error("b_duplicate(): expected CASTREF or INT for to, got %s", to.type2str());
	} else if (nargs == 1) {
		// use next available slot in the same cast library
		from = g_lingo->pop();
		if (from.type != CASTREF)
			error("b_duplicate(): expected CASTREF for from, got %s", from.type2str());
		if (!movie->getCasts()->contains(from.u.cast->castLib))
			error("b_duplicate(): couldn't find cast lib %d", from.u.cast->castLib);

		Cast *cast = movie->getCasts()->getVal(from.u.cast->castLib);
		to = Datum(CastMemberID(cast->getNextUnusedID(), from.u.cast->castLib));
	} else {
		error("b_duplicate(): expected at least 1 argument");
	}

	// Copying a member onto itself leaves it as it is
	if (*from.u.cast != *to.u.cast && !movie->duplicateCastMember(*from.u.cast, *to.u.cast)) {
		warning("b_duplicate(): failed to copy cast member %s to %s", from.u.cast->asString().c_str(), to.u.cast->asString().c_str());
	}

	Score *score = movie->getScore();
	// force redraw any sprites
	score->refreshPointersForCastMemberID(*to.u.cast);
	b_updateStage(0);
	g_lingo->push(Datum(to.u.cast->member));
}

// new(#type [, member n | castLib n]) makes an empty cast member. Without
// a slot, it goes to the first free one of castLib 1. new() on a script
// or object is caught as a method call in LC::call before it gets here.
void LB::b_new(int nargs) {
	Datum target;
	if (nargs >= 2) {
		g_lingo->dropStack(nargs - 2);
		target = g_lingo->pop();
	}
	Datum type = g_lingo->pop();
	Movie *movie = g_director->getCurrentMovie();

	if (type.type != SYMBOL && type.type != STRING) {
		g_lingo->lingoError("b_new(): expected a member type, got %s", type.type2str());
		g_lingo->pushVoid();
		return;
	}

	CastMemberID id(0, DEFAULT_CAST_LIB);
	if (target.type == CASTREF) {
		id = *target.u.cast;
	} else if (target.type == CASTLIBREF) {
		id.castLib = target.u.i;
	} else if (target.type != VOID) {
		// Only a member or a castLib says where: real Director 8.5 stops
		// with "Wrong type" for new(#field, 2)
		g_lingo->lingoError("b_new(): wrong type %s for the place of the new member", target.type2str());
		g_lingo->pushVoid();
		return;
	}
	Cast *cast = movie->getCasts()->getValOrDefault(id.castLib, nullptr);
	if (!cast) {
		g_lingo->lingoError("b_new(): castLib %d not found", id.castLib);
		g_lingo->pushVoid();
		return;
	}
	if (id.member <= 0)
		id.member = cast->getNextUnusedID();

	// Egypt makes an #MMVideo member on Windows (an MPEG player Xtra) and
	// a #quickTimeMedia one on the Mac, then plays it by fileName
	Common::String name = *type.u.s;
	CastMember *member = nullptr;
	if (name.equalsIgnoreCase("digitalVideo") || name.equalsIgnoreCase("quickTimeMedia") ||
			name.equalsIgnoreCase("MMVideo")) {
		member = new DigitalVideoCastMember(cast, id.member);
	} else if (name.equalsIgnoreCase("sound")) {
		member = new SoundCastMember(cast, id.member);
	} else if (name.equalsIgnoreCase("bitmap")) {
		// Egypt makes an empty #bitmap, then sets its fileName to a SWF
		member = new BitmapCastMember(cast, id.member);
#ifdef USE_RUFFLE
	} else if (name.equalsIgnoreCase("flash")) {
		member = Flash::createEmptyCastMember(cast, id.member);
#endif
	} else if (name.equalsIgnoreCase("text") && g_director->getVersion() >= 700) {
		member = TextXtra::createEmptyCastMember(cast, id.member);
	} else if (name.equalsIgnoreCase("field")) {
		// Barbie as the Princess and the Pauper keeps the player's data in
		// fields it makes in the saved "PLAYER" cast
		member = new TextCastMember(cast, id.member);
	} else if (name.equalsIgnoreCase("MMBigImg")) {
		// Egypt's magnifier: set gBI to new(#MMBigImg)
		member = new MMBigImgCastMember(cast, id.member);
	} else {
		warning("STUB: b_new(): cannot create #%s members", name.c_str());
		g_lingo->pushVoid();
		return;
	}

	cast->createCastMember(id.member, member);
	// Without room for its strings the name isn't saved
	if (cast->_version >= kFileVer500)
		cast->getCastMemberInfo(id.member)->count = 15;
	movie->getScore()->refreshPointersForCastMemberID(id);
	debugC(3, kDebugLingoExec, "b_new(): created #%s as %s", name.c_str(), id.asString().c_str());
	g_lingo->push(Datum(id));
}

void LB::b_editableText(int nargs) {
	// editableText is deprecated in D4+ with the addition of "the editableText",
	// but is still a valid function call.
	Score *sc = g_director->getCurrentMovie()->getScore();
	if (!sc) {
		warning("b_editableText: no score");
		g_lingo->dropStack(nargs);
		return;
	}

	if (nargs == 2) {
		Datum state = g_lingo->pop();
		Datum sprite = g_lingo->pop();
		if ((uint)sprite.asInt() < sc->_channels.size()) {
			sc->getSpriteById(sprite.asInt())->_editable = state.asInt();
			sc->getOriginalSpriteById(sprite.asInt())->_editable = state.asInt();
		} else {
			warning("b_editableText: sprite index out of bounds");
		}
	} else if (nargs == 0) {
		g_lingo->dropStack(nargs);

		if (g_lingo->_state->currentChannelId == -1) {
			warning("b_editableText: channel Id is missing");
			return;
		}
		sc->getSpriteById(g_lingo->_state->currentChannelId)->_editable = true;
		sc->getOriginalSpriteById(g_lingo->_state->currentChannelId)->_editable = true;
	} else {
		warning("b_editableText: unexpectedly received %d arguments", nargs);
		g_lingo->dropStack(nargs);
	}
}

void LB::b_erase(int nargs) {
	Datum d = g_lingo->pop();
	Movie *movie = g_director->getCurrentMovie();
	if (movie->getCastMember(d.asMemberID())) {
		CastMember *member = movie->getCastMember(d.asMemberID());
		Common::Array<Channel *> later;
		Channel *lowest = nullptr;
		Score *score = movie->getScore();
		if (g_director->getVersion() >= 400 && g_director->getVersion() < 500 && score) {
			bool first = true;
			for (uint i = 0; i < score->_channels.size(); i++) {
				Channel *ch = score->_channels[i];
				if (ch && ch->_sprite && ch->_sprite->_cast == member) {
					if (first)
						lowest = ch;
					else
						later.push_back(ch);
					first = false;
				}
			}
		}
		movie->eraseCastMember(d.asMemberID());
		// D4 redraws each sprite that showed the member in turn, lowest
		// channel first. The first redraw already works out every
		// channel's rect again, so the later sprites have no old rect
		// left to clear and their image stays on the stage (T_SPRT10;
		// Mac projector 0x6c858 and 0x47dd0, Windows 4.0.4 130f:0efc).
		// D5 and D6 collect the rects of all the channels first.
		// A sprite without its member has an empty rect.
		if (lowest)
			lowest->_sprite->_width = lowest->_sprite->_height = 0;
		for (auto &ch : later) {
			ch->_sprite->_width = ch->_sprite->_height = 0;
			ch->_needsDraw = false;
			ch->_lastRenderedBbox = Common::Rect();
		}
		movie->getWindow()->render();
		g_director->draw();
	}
}

void LB::b_findEmpty(int nargs) {
	Datum d = g_lingo->pop();

	if (d.type != CASTREF) {
		warning("Incorrect argument type for findEmpty");
		return;
	}

	// Search the cast library the member is in
	Cast *cast = g_director->getCurrentMovie()->getCast(*d.u.cast);
	if (!cast) {
		warning("b_findEmpty(): no cast library for %s", d.u.cast->asString().c_str());
		g_lingo->push(Datum(0));
		return;
	}

	// The first free member from the given one on, also past the last member
	// the library was saved with (checked in D7.0.2 and D8.0)
	int id = MAX<int>(d.u.cast->member, 1);
	while (true) {
		CastMember *member = cast->_loadedCast->getValOrDefault(id, nullptr);
		if (!member || member->_type == kCastTypeNull)
			break;
		id++;
	}
	g_lingo->push(Datum(id));
}

void LB::b_importFileInto(int nargs) {

	Common::String file = g_lingo->pop().asString();
	Datum dst = g_lingo->pop();

	if (!dst.isCastRef()) {
		warning("b_importFileInto(): bad cast ref field type: %s", dst.type2str());
		return;
	}

	CastMemberID memberID = *dst.u.cast;

	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie->getScore();
	Cast *cast = movie->getCast(memberID);
	if (!cast) {
		return;
	}

	Common::Path path = findPath(file);
	if (path.empty()) {
		warning("b_importFileInto(): couldn't find target file %s", file.c_str());
		return;
	}

	cast->importFileInto(memberID.member, path);

	score->refreshPointersForCastMemberID(dst.asMemberID());
	movie->markModified(dst.asMemberID());
}

void menuCommandsCallback(int action, Common::String &text, void *data) {
	g_director->getStage()->getCurrentMovie()->queueInputEvent(kEventMenuCallback, action);
}

void LB::b_installMenu(int nargs) {
	// installMenu castNum
	Datum d = g_lingo->pop();

	CastMemberID memberID = d.asMemberID(kCastText);
	if (memberID.member == 0) {
		debugC(3, kDebugLoading, "LB::b_installMenu(): removing menu");
		g_director->_wm->removeMenu();
		g_director->_wm->setFullRefresh(true);
		return;
	}
	// FIXME: it might be possible for other windows than the stage to create and use menus.
	// This would probably mean reworking MacWindowManager to have a per-window menu model.
	Window *window = g_director->getStage();
	Movie *movie = window->getCurrentMovie();
	CastMember *member = movie->getCastMember(memberID);
	if (!member) {
		g_lingo->lingoError("installMenu: Unknown %s", memberID.asString().c_str());
		return;
	}
	if (member->_type != kCastText) {
		g_lingo->lingoError("installMenu: %s is not a field", memberID.asString().c_str());
		return;
	}
	TextCastMember *field = static_cast<TextCastMember *>(member);

	Common::String menuStxt = field->getRawText();
	// clang reports linenum variable is unused
	// int linenum = -1; // We increment it before processing

	Graphics::MacMenu *menu = g_director->_wm->addMenu();
	int submenu = -1;
	Common::String submenuText;
	Common::String command;
	int commandId = 100;

	menu->setCommandsCallback(menuCommandsCallback, g_director);

	// The player for VideoWorks II movies draws the menu bar over the stage
	// for as long as there is a menu (version 2.2, 0xedee and 0x12592), and so
	// does the D2 player (0x20d32), also with movies of later versions. The
	// Mac D3 player does the same (0x1b2be). There the bar belongs to the
	// screen, so it only covers the stage if that is as high as the screen.
	// TODO: D4 on the Mac has the same code, but was not compared yet.
	const bool isVideoWorks = movie->getArchive() && movie->getArchive()->isVideoWorks();
	const bool isMacD3 = g_director->getPlatform() == Common::kPlatformMacintosh &&
		g_director->getDescriptionVersion() < 400 && movie->_movieRect.height() >= 480;
	if (isVideoWorks || g_director->getDescriptionVersion() < 300 || isMacD3)
		g_director->_wm->_mode &= ~Graphics::kWMModeFullscreen;

	debugC(3, kDebugLoading, "LB::b_installMenu(): installing menu - '%s'", Common::toPrintable(menuStxt).c_str());

	LingoArchive *mainArchive = movie->getMainLingoArch();

	// STXT sections use Mac-style carriage returns for line breaks.
	const char LINE_BREAK_CHAR = '\x0D';
	// Menu definitions use the character 0xc5 to denote a code separator.
	// For Mac D4 and below, this is ≈. For Windows D4 and below, this is Å.
	char CODE_SEPARATOR_CHAR = '\xC5';
	// FIXME: For some reason there are games which use º (Mac) or ¼ (Win) and it works too?
	char CODE_SEPARATOR_CHAR_2 = '\xBC';
	// D5 changed this to be the pipe | character, the same in Windows and Mac. ≈ also works.
	char CODE_SEPARATOR_CHAR_3 = (g_director->getVersion() >= 500) ? '\x7C' : '\xC5';
	// Continuation character is 0xac to denote a line running over.
	// For Mac, this is ¨. For Windows, this is ¬.
	const char CONTINUATION_CHAR = '\xAC';
	// Menu definitions use the character 0xc3 to denote a checkmark.
	// For Mac, this is √. For Windows, this is Ã.
	// This is used by MacMenu::createSubMenuFromString.

	const bool keepBlankLines = g_director->getPlatform() == Common::kPlatformWindows &&
		g_director->getVersion() >= 400 && g_director->getVersion() < 500;

	Common::String line;

	auto it = menuStxt.begin();
	while (it != menuStxt.end()) {
		// Unlike in scripts, "--" doesn't start a comment here: in real D4 such a
		// line is a menu item like any other. Simpsons Trivia uses one as a
		// separator, and counts on it when it sets the checkMark of the items.
		line.clear();
		while (it != menuStxt.end() && *it != LINE_BREAK_CHAR) {
			if (*it == CONTINUATION_CHAR) { // fast forward to the next line
				it++;
				if (it != menuStxt.end() && *it == LINE_BREAK_CHAR) {
					line += ' ';
					it++;
				}
			} else {
				line += *it++;
			}
		}
		if (it != menuStxt.end()) // skip the line break
			++it;
		// clang reports linenum variable is unused
		// linenum++;

		// D4 for Windows makes an empty menu item of a blank line
		if (line.empty() && !keepBlankLines)
			continue;

		if (line.hasPrefixIgnoreCase("menu:")) {
			const char *p = &line.c_str()[5];

			while (*p && (*p == ' ' || *p == '\t'))
				p++;

			if (!submenuText.empty()) { // Adding submenu for previous menu
				menu->createSubMenuFromString(submenu, submenuText.c_str(), 0);
			}

			if (!strcmp(p, "@"))
				p = "\xf0";	// Apple symbol

			submenu = menu->addMenuItem(nullptr, Common::String(p));

			submenuText.clear();

			continue;
		}

		// Real D4 ignores everything before the first "menu:" line
		if (submenu == -1)
			continue;

		// Split the line at the code separator
		size_t sepOffset = line.find(CODE_SEPARATOR_CHAR);
		if (sepOffset == Common::String::npos)
			sepOffset = line.find(CODE_SEPARATOR_CHAR_2);
		if (sepOffset == Common::String::npos)
			sepOffset = line.find(CODE_SEPARATOR_CHAR_3);

		Common::String text;

		if (sepOffset != Common::String::npos) {
			text = Common::String(line.c_str(), line.c_str() + sepOffset);
			command = Common::String(line.c_str() + sepOffset + 1);
		} else {
			text = line;
			command = "";
		}

		text.trim();
		command.trim();

		// The item of a blank line is called " " (T_MENU01)
		if (text.empty() && keepBlankLines)
			text = " ";

		submenuText += text;

		if (!submenuText.empty()) {
			if (isVideoWorks) {
				// These are the numbers of lines, see parseVideoWorksMenuBars()
				submenuText += Common::String::format("[%d];", kVideoWorksMenuScript + atoi(command.c_str()));
			} else if (!command.empty()) {
				while (mainArchive->getScriptContext(kEventScript, commandId)) {
					commandId++;
				}
				Common::U32String script = command.decode(Common::kMacRoman);
				mainArchive->replaceCode(script, kEventScript, commandId);
				g_lingo->_menuScripts[commandId] = script.encode();
				debugC(3, kDebugLoading, "LB::b_installMenu(): %s -> %s (EventScript %d)", text.c_str(), command.c_str(), commandId);
				submenuText += Common::String::format("[%d];", commandId);
			} else {
				submenuText += ';';
			}
		}
	}

	if (!submenuText.empty()) {
		menu->createSubMenuFromString(submenu, submenuText.c_str(), 0);
	}
}

void LB::b_label(int nargs) {
	// label functions as marker when the input is an int
	Datum d = g_lingo->pop();
	int marker;
	if (d.type == STRING) {
		marker = g_lingo->func_label(d);
	} else {
		marker = g_lingo->func_marker(d.asInt());
	}
	g_lingo->push(marker);
}

void LB::b_marker(int nargs) {
	// marker functions as label when the input is a string
	Datum d = g_lingo->pop();
	int marker;
	if (d.type == STRING) {
		marker = g_lingo->func_label(d);
	} else {
		marker = g_lingo->func_marker(d.asInt());
	}
	g_lingo->push(marker);
}

void LB::b_move(int nargs) {
	Datum src, dest;

	if (nargs == 1) {
		int id = (int) g_director->getCurrentMovie()->getCast()->_castArrayStart;
		CastMemberID castId(id, DEFAULT_CAST_LIB);
		Datum d = Datum(castId);
		g_lingo->push(d);
		b_findEmpty(1);
	} else if (nargs == 2) {
		// pass
	} else {
		ARGNUMCHECK(2);
		g_lingo->dropStack(nargs);
		return;
	}
	dest = g_lingo->pop();
	src = g_lingo->pop();

	// Convert dest datum to type CASTREF if it is INT.
	// Confirmed to always move to DEFAULT_CAST_LIB in D5, unless the
	// number is an old shared cast slot (T_LEGN01)
	if (dest.type == INT) {
		dest = Datum(g_director->getCurrentMovie()->resolveLegacyMemberNumber(dest.asInt()));
	}

	// No need to move if src and dest are same
	if (src == dest) {
		return;
	}

	Movie *movie = g_director->getCurrentMovie();
	CastMember *toMove = movie->getCastMember(src.asMemberID());

	if (!toMove) {
		warning("b_move: Source CastMember doesn't exist");
		return;
	}

	g_lingo->push(dest);
	Score *score = movie->getScore();
	uint16 frame = score->getCurrentFrameNum();

	score->renderFrame(frame, kRenderForceUpdate);

	movie->duplicateCastMember(src.asMemberID(), dest.asMemberID());
	movie->eraseCastMember(src.asMemberID());

	score->refreshPointersForCastMemberID(dest.asMemberID());
	score->refreshPointersForCastMemberID(src.asMemberID());

	score->renderFrame(frame, kRenderForceUpdate);
}

void LB::b_moveableSprite(int nargs) {
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie->getScore();
	Frame *frame = score->_currentFrame;

	if (g_lingo->_state->currentChannelId == -1) {
		warning("b_moveableSprite: channel Id is missing");
		assert(0);
		return;
	}

	// since we are using value copying, in order to make it taking effect immediately. we modify the sprites in channel
	if (score->_channels[g_lingo->_state->currentChannelId])
		score->_channels[g_lingo->_state->currentChannelId]->_sprite->_moveable = true;
	frame->_sprites[g_lingo->_state->currentChannelId]->_moveable = true;
}

void LB::b_pasteClipBoardInto(int nargs) {
	Datum to = g_lingo->pop();
	if (!g_director->_clipBoard) {
		warning("LB::b_pasteClipBoardInto(): Nothing to paste from clipboard, skipping paste..");
		return;
	}

	Movie *movie = g_director->getCurrentMovie();

	CastMember *castMember = movie->getCastMember(*g_director->_clipBoard);
	if (!castMember) {
		warning("LB:B_pasteClipBoardInto(): castMember not found");
		return;
	}

	Score *score = movie->getScore();
	castMember->setModified(true);
	movie->duplicateCastMember(*g_director->_clipBoard, *to.u.cast);
	score->refreshPointersForCastMemberID(to.asMemberID());
}

static const struct PaletteNames {
	const char *name;
	PaletteType type;
} paletteNames[] = {
	{ "System", kClutSystemMac },
	{ "System - Mac", kClutSystemMac },
	{ "Rainbow", kClutRainbow },
	{ "Grayscale", kClutGrayscale },
	{ "Pastels", kClutPastels },
	{ "Vivid", kClutVivid },
	{ "NTSC", kClutNTSC },
	{ "Metallic", kClutMetallic },
	//{ "Web 216", },
	//{ "VGA", },
	{ "System - Win", kClutSystemWinD5 },
	{ "SYSTEM - WIN (DIR 4)", kClutSystemWin },

	// Japanese palette names.
	// TODO: Check encoding. Original is SJIS
	{ "\x83V\x83X\x83""e\x83\x80 - Mac", kClutSystemMac },				// システム - Mac
	{ "\x83\x8C>\x83""C\x83\x93\x83{\x81[", kClutRainbow },				// レインボー
	{ "\x83O\x83>\x8C\x81[\x83X\x83P\x81[\x83\x8B", kClutGrayscale },	// グレースケール
	{ "\x83p\x83>X\x83""e\x83\x8B", kClutPastels },						// パステル
	{ "\x83r\x83>r\x83""b\x83h", kClutVivid },							// ビビッド
	{ "\x83\x81\x83^\x83\x8A\x83""b\x83N", kClutMetallic },				// メタリック
	{ "\x83V\x83X\x83""e\x83\x80 - Win", kClutSystemWinD5 },							// システム - Win
	{ "\x83V\x83X\x83""e\x83\x80 - Win (Dir 4)", kClutSystemWin },		// システム - Win (Dir 4)
};

void LB::b_puppetPalette(int nargs) {
	g_lingo->convertVOIDtoString(0, nargs);
	int numFrames = 0, speed = 0;
	CastMemberID palette(0, 0);
	Datum d;
	Movie *movie = g_director->getCurrentMovie();

	switch (nargs) {
	case 3:
		numFrames = g_lingo->pop().asInt();
		// fall through
	case 2:
		speed = g_lingo->pop().asInt();
		// fall through
	case 1:
		d = g_lingo->pop();

		if (d.type == STRING) {
			// TODO: It seems that there are not strings for Mac and Win system palette
			Common::String palStr = d.asString();

			for (int i = 0; i < ARRAYSIZE(paletteNames); i++) {
				if (palStr.equalsIgnoreCase(paletteNames[i].name)) {
					palette = CastMemberID(paletteNames[i].type, -1);
					if (g_director->getVersion() < 500 && paletteNames[i].type == kClutSystemWinD5)
						palette.member = kClutSystemWin;
					break;
				}
			}

		}
		if (palette.isNull()) {
			CastMember *member = movie->getCastMember(d.asMemberID());

			if (member && member->_type == kCastPalette)
				palette = ((PaletteCastMember *)member)->getPaletteId();
		}
		break;
	default:
		ARGNUMCHECK(1);
		return;
	}

	Score *score = movie->getScore();
	if (g_director->getVersion() >= 700) {
		if (score->_framePaletteHold == Score::kNotHeld)
			score->_heldFramePalette = score->getCurrentPalette();
		score->_framePaletteHold = palette.isNull() ? Score::kHeldUntilUpdate : Score::kHeldUntilFrame;
	}
	if (!palette.isNull()) {
		g_director->setPalette(palette);
		g_director->_lastPuppetPalette = palette;
		score->_puppetPalette = true;
	} else {
		// Setting puppetPalette to 0 disables it (Lingo Dictionary, 226)

		score->_puppetPalette = false;
		g_director->_lastPuppetPalette = CastMemberID();
		// FIXME: set system palette decided by platform, should be fixed after windows palette is working.
		// try to set mac system palette if lastPalette is 0.
		if (g_director->_lastPalette.isNull())
			g_director->setPalette(CastMemberID(kClutSystemMac, -1));
		else
			g_director->setPalette(g_director->_lastPalette);
	}

	// TODO: Implement advanced features that use these.
	if (numFrames || speed)
		warning("b_puppetPalette: Skipping extra features");
}

void LB::b_puppetSound(int nargs) {

	if (nargs < 1 || nargs >= 3) {
		warning("b_puppetSound(): needs 1 or 2 args, got %d", nargs);
		if (nargs < 1)
			return;
		g_lingo->dropStack(nargs - 2);
	}

	// TODO
	// Midi variant is similar to playAccel
	//
	// and contains these commands:
	//
	// midiBeat
	// midiContinue
	// midiSong
	// midiSongpointer
	// midiStart
	// midiStop

	DirectorSound *sound = g_director->getCurrentWindow()->getSoundManager();
	Score *score = g_director->getCurrentMovie()->getScore();

	if (!score) {
		warning("b_puppetSound(): no score");
		return;
	}

	// Most variants of puppetSound don't actually play the sound
	// until the playback head moves or updateStage is called.
	// So we'll just queue it to be played later.

	if (nargs == 1) {
		Datum arg = g_lingo->pop();
		// D4 takes no member number here (Mac D4 LB_b_puppetSound, Jewels
		// 0x4be94; Mac and Win 4.0.4 T_SNDM01/02): puppetSound n stops sound
		// channel n at once (above 32: channel 1) and plays nothing. Only
		// n >= 22 also makes channel 1 a puppet, with sound type n & 0xff
		// and no member: silent until puppetSound 0, except type 0x16, which
		// the next update releases after stopping the sound. A name or cast
		// ref plays.
		// D5-D7 do the same without the puppet: puppetSound 1 stops channel
		// 1, puppetSound 22 or 23 leaves it playing and the score keeps it
		// (real Win D5 T_SNDM01-03, Win D6 and D7 T_SNDM04).
		// D3 has no one-number form: Mac D3.1.3 (L-Zone FUN_00027028) wants
		// "puppetSound type, member" for any n other than 0 and stops with
		// "comma required" otherwise.
		if ((arg.type == INT || arg.type == FLOAT) && arg.asInt() != 0) {
			int version = g_director->getVersion();
			if (version >= 300 && version < 400) {
				warning("b_puppetSound(): puppetSound %d needs a second argument in D3", arg.asInt());
				return;
			}
			if (version >= 400) {
				int n = arg.asInt();
				if (n < 0)
					return;
				if (n >= 22 && version < 500)
					sound->setPuppetSound(SoundID(kSoundNone, 0, 0), 1, (n & 0xff) == 0x16);
				sound->stopSound(n > 32 ? 1 : n);
				return;
			}
		}
		CastMemberID castMember = arg.asMemberID(kCastSound);

		// in D2 manual p206, puppetSound 0 will turn off the puppet status of sound
		sound->setPuppetSound(castMember, 1);
	} else {
		if (g_director->getVersion() < 400) {
			// in D2/3/3.1 interactivity manual, 2 args represent the menu and submenu sounds
			int submenu = g_lingo->pop().asInt();
			int menu = g_lingo->pop().asInt();

			// D3 reads the two numbers as sound type and member (Mac D3.1.3
			// L-Zone FUN_00027028): type 0x17 is a cast member, which plays
			// as a puppet like puppetSound "name".
			if (g_director->getVersion() >= 300 && menu == 0x17) {
				sound->setPuppetSound(CastMemberID(submenu, DEFAULT_CAST_LIB), 1);
				return;
			}

			if (menu < kMinSampledMenu || menu > kMaxSampledMenu)
				warning("LB::puppetSound: menu number is not available");

			sound->setPuppetSound(SoundID(kSoundExternal, menu, submenu), 1);
		} else {
			// Two-argument puppetSound is undocumented in D4.
			// It is however documented in the D5 Lingo dictionary.
			Datum arg2 = g_lingo->pop();
			Datum arg1 = g_lingo->pop();
			if (arg1.type == STRING || arg1.isCastRef()) {
				// A member first is the 1-arg case: real Win D4 plays
				// puppetSound(cast "x", 2) and ("x", 2) in channel 1, and
				// only at the next update. Skyborg starts its intro music
				// with puppetSound(cast "SKYBORG.AIF", 1).
				sound->setPuppetSound(arg1.asMemberID(kCastSound), 1);
				return;
			}
			// FIXME: Figure out how to deal with multilib in D5+
			CastMemberID castMember = arg2.asMemberID(kCastSound);
			int channel = arg1.asInt();
			// Real Win D4-D7 play the sound at once without making the
			// channel a puppet: the score's next change stops it (T_PSND01,
			// D5 T_SNDM01, D6 and D7 T_SNDM04)
			sound->playChannelSound(castMember, channel);
		}
	}
}

void LB::b_immediateSprite(int nargs) {
	Score *sc = g_director->getCurrentMovie()->getScore();
	if (!sc) {
		warning("b_immediateSprite: no score");
		g_lingo->dropStack(nargs);
		return;
	}

	if (nargs == 2) {
		Datum state = g_lingo->pop();
		Datum sprite = g_lingo->pop();

		if ((uint)sprite.asInt() < sc->_channels.size()) {
			sc->getSpriteById(sprite.asInt())->_immediate = (bool)state.asInt();
		} else {
			warning("b_immediateSprite: sprite index out of bounds");
		}
	} else if (nargs == 0 && g_director->getVersion() < 400) {
		g_lingo->dropStack(nargs);

		if (g_lingo->_state->currentChannelId == -1) {
			warning("b_immediateSprite: channel Id is missing");
			return;
		}
		sc->getSpriteById(g_lingo->_state->currentChannelId)->_immediate = true;
	} else {
		warning("b_immediateSprite: unexpectedly received %d arguments", nargs);
		g_lingo->dropStack(nargs);
	}
}

void LB::b_puppetSprite(int nargs) {
	Movie *movie = g_director->getCurrentMovie();
	Score *sc = movie->getScore();
	if (!sc) {
		warning("b_puppetSprite: no score");
		g_lingo->dropStack(nargs);
		return;
	}

	if (nargs == 2) {
		Datum state = g_lingo->pop();
		Datum sprite = g_lingo->pop();

		if ((uint)sprite.asInt() < sc->_channels.size()) {
			int spriteId = sprite.asInt();
			Sprite *target = sc->getSpriteById(spriteId);
			bool val = (bool)state.asInt();
			target->_puppet = val;
		} else {
			warning("b_puppetSprite: sprite index out of bounds");
		}
	} else if (nargs == 0 && g_director->getVersion() < 400) {
		g_lingo->dropStack(nargs);

		if (g_lingo->_state->currentChannelId == -1) {
			warning("b_puppetSprite: channel Id is missing");
			return;
		}
		sc->getSpriteById(g_lingo->_state->currentChannelId)->_puppet = true;
	} else {
		warning("b_puppetSprite: unexpectedly received %d arguments", nargs);
		g_lingo->dropStack(nargs);
	}
}

void LB::b_puppetTempo(int nargs) {
	g_director->getCurrentMovie()->getScore()->setPuppetTempo(g_lingo->pop().asInt());
}

void LB::b_puppetTransition(int nargs) {
	// puppetTransition whichTransition [, time] [, chunkSize] [, changeArea]
	Window *stage = g_director->getCurrentWindow();
	uint16 duration = 250, area = 1, chunkSize = 1, type = 0;

	TransitionCastMember *tcast = nullptr;

	switch (nargs) {
	case 4:
		area = g_lingo->pop().asInt();
		// fall through
	case 3:
		chunkSize = g_lingo->pop().asInt();
		// fall through
	case 2:
		// units are quarter-seconds
		duration = g_lingo->pop().asInt() * 250;
		// fall through
	case 1:
		{
			Datum d = g_lingo->pop();
			// A transition member can be given by its name alone
			// (Tokimemo GS Typing)
			if (g_director->getVersion() >= 700 && d.type == STRING) {
				CastMemberID castId = stage->getCurrentMovie()->getCastMemberIDByNameAndType(*d.u.s, 0, kCastTransition);
				if (castId.member <= 0) {
					warning("b_puppetTransition: no transition member '%s'", d.u.s->c_str());
					return;
				}
				d = Datum(castId);
			}
			if (d.type == CASTREF) {
				CastMemberID castId = d.asMemberID();
				CastMember *cast = stage->getCurrentMovie()->getCastMember(castId);
				if (cast && cast->_type == kCastTransition) {
					tcast = (TransitionCastMember *)cast;
				} else {
					warning("b_puppetTransition: expected transition cast member");
					return;
				}
			} else {
				type = ((TransitionType)(d.asInt()));
			}
		}
		break;
	default:
		ARGNUMCHECK(1);
		g_lingo->dropStack(nargs);
		return;
	}

	if (stage->_puppetTransition) {
		warning("b_puppetTransition: Transition already queued");
		delete stage->_puppetTransition;
		stage->_puppetTransition = nullptr;
	}
	if (tcast) {
		stage->_puppetTransition = new TransParams(tcast->_durationMillis, tcast->_area, tcast->getPlayedChunkSize(), tcast->getPlayedType());
	} else {
		stage->_puppetTransition = new TransParams(duration, area, chunkSize, ((TransitionType)type));
	}
	debugC(3, kDebugImages, "b_puppetTransition(): type: %d, duration: %d, chunkSize: %d, area: %d",
			stage->_puppetTransition->type, stage->_puppetTransition->duration, stage->_puppetTransition->chunkSize, stage->_puppetTransition->area);

}

void LB::b_ramNeeded(int nargs) {
	int lastFrame = g_lingo->pop().asInt();
	int firstFrame = g_lingo->pop().asInt();

	// We have all the RAM, but D4 returns the sizes of the cast members on
	// those frames, each counted once, and 0 for the wrong way around
	int total = 0;
	for (auto &it : g_director->getCurrentMovie()->getScore()->getUsedCasts(firstFrame, lastFrame))
		total += it->getField(kTheSize).asInt();

	g_lingo->push(Datum(total));
}

void LB::b_rollOver(int nargs) {
	Datum d(0);
	if (nargs == 1) {
		d = g_lingo->pop();
	}
	Datum res(0);
	int arg = 0;
	if (d.type == SPRITEREF) {
		arg = d.u.i;
	} else {
		arg = d.asInt();
	}

	Score *score = g_director->getCurrentMovie()->getScore();

	if (!score) {
		warning("b_rollOver: Reference to an empty score");
		return;
	}

	if ((arg >= (int32) score->_channels.size()) || (arg < 0)) {
		g_lingo->lingoError("b_rollOver: Sprite number %d out of range", arg);
		return;
	}

	Common::Point pos = g_director->getCurrentWindow()->getMousePos();

	if (arg == 0) {
		if (g_director->getVersion() >= 500) {
			// return the channel ID under the pointer, or 0 for no match
			res.u.i = score->getRollOverSpriteIDFromPos(pos);
			g_lingo->push(res);
			return;
		} else {
			g_lingo->lingoError("b_rollOver: 0 not supported as an argument in D4 or lower");
			return;
		}
	}

	if (score->checkSpriteRollOver(arg, pos))
		res.u.i = 1; // TRUE

	g_lingo->push(res);
}

void LB::b_sendAllSprites(int nargs) {
	bool allowRetVal = g_lingo->pop().asInt() != 0;
	if (nargs < 1) {
		warning("b_sendAllSprites: expected at least 1 arg, got %d", nargs);
		if (allowRetVal)
			g_lingo->pushVoid();
		return;
	}

	int numExtraArgs = nargs - 1;
	Common::Array<Datum> extraArgs;
	for (int i = 0; i < numExtraArgs; i++)
		extraArgs.push_back(g_lingo->pop());

	Datum message = g_lingo->pop();
	Common::String msgName = message.asString();

	Datum result;
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie ? movie->getScore() : nullptr;
	if (score) {
		// D7 leaves a sprite that has not begun yet without the message
		if (g_director->getVersion() < 700)
			score->createScriptInstances(score->getCurrentFrameNum());

		bool anyHandled = false;
		uint savedSpriteNum = movie->_currentSpriteNum;
		for (uint ch = 1; ch < score->_channels.size(); ch++) {
			Channel *channel = score->_channels[ch];
			if (!channel)
				continue;
			for (uint i = 0; i < channel->scriptInstances().size(); i++) {
				Datum instance = channel->scriptInstances()[i];
				if (instance.type != OBJECT)
					continue;
				Symbol sym = instance.u.obj->getMethod(msgName);
				if (sym.type == VOIDSYM)
					continue;
				movie->_currentSpriteNum = ch;
				result = callBehaviorHandler(instance, msgName, extraArgs);
				movie->_currentSpriteNum = savedSpriteNum;
				anyHandled = true;
			}
		}

		if (!anyHandled) {
			result = callUnhandledMessage(msgName, extraArgs);
		}
	}

	if (allowRetVal)
		g_lingo->push(result);
}

// D7 compiles "put value into member m" (and after/before) to a call to these,
// with the target first: push value, push target, swap (opcode 0x21), call.
// F13's Evil Genius clears its typing members this way
void LB::b_setContents(int nargs) {
	Datum value = g_lingo->pop();
	Datum target = g_lingo->pop();
	g_lingo->varAssign(target, value);
}

void LB::b_setContentsAfter(int nargs) {
	Datum value = g_lingo->pop();
	Datum target = g_lingo->pop();
	g_lingo->varAssign(target, Datum(g_lingo->varFetch(target).asString() + value.asString()));
}

void LB::b_setContentsBefore(int nargs) {
	Datum value = g_lingo->pop();
	Datum target = g_lingo->pop();
	g_lingo->varAssign(target, Datum(value.asString() + g_lingo->varFetch(target).asString()));
}

void LB::b_sendSprite(int nargs) {
	bool allowRetVal = g_lingo->pop().asInt() != 0;
	if (nargs < 2) {
		warning("b_sendSprite: expected at least 2 args, got %d", nargs);
		g_lingo->dropStack(nargs);
		if (allowRetVal)
			g_lingo->pushVoid();
		return;
	}

	int numExtraArgs = nargs - 2;
	Common::Array<Datum> extraArgs;
	for (int i = 0; i < numExtraArgs; i++)
		extraArgs.push_back(g_lingo->pop());

	Datum message = g_lingo->pop();
	int spriteNum = g_lingo->pop().asInt();
	Common::String msgName = message.asString();

	Datum result;
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie ? movie->getScore() : nullptr;
	Channel *channel = score ? score->getChannelById((uint16)spriteNum) : nullptr;
	if (channel) {
		// D7 leaves a sprite that has not begun yet without the message
		if (g_director->getVersion() < 700 && channel->scriptInstances().empty() && channel->_sprite && !channel->_sprite->_behaviors.empty())
			score->createScriptInstances(score->getCurrentFrameNum());

		bool handled = false;
		uint savedSpriteNum = movie->_currentSpriteNum;
		for (uint i = 0; i < channel->scriptInstances().size(); i++) {
			Datum instance = channel->scriptInstances()[i];
			if (instance.type != OBJECT)
				continue;
			Symbol sym = instance.u.obj->getMethod(msgName);
			if (sym.type == VOIDSYM)
				continue;
			movie->_currentSpriteNum = (uint)spriteNum;
			result = callBehaviorHandler(instance, msgName, extraArgs);
			movie->_currentSpriteNum = savedSpriteNum;
			handled = true;
		}

		if (!handled) {
			result = callUnhandledMessage(msgName, extraArgs);
		}
	}

	if (allowRetVal)
		g_lingo->push(result);
}

void LB::b_spriteBox(int nargs) {
	int b = g_lingo->pop().asInt();
	int r = g_lingo->pop().asInt();
	int t = g_lingo->pop().asInt();
	int l = g_lingo->pop().asInt();
	int spriteId = g_lingo->pop().asInt();
	Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(spriteId);

	if (!channel)
		return;

	channel->setDirty();
	channel->setBbox(l, t, r, b);
	if (channel->_sprite->_cast)
		channel->_sprite->_cast->setModified(true);
}

void LB::b_unLoad(int nargs) {
	// Only the members the score uses are unloaded (D4 for Windows). With
	// frame arguments only those of the frames are; ignore that
	if (nargs == 0)
		markFrameCastsUnloaded(1, g_director->getCurrentMovie()->getScore()->getFramesNum(), true);

	g_lingo->dropStack(nargs);
}

void LB::b_unLoadCast(int nargs) {
	markCastArgsUnloaded(nargs, true);

	g_lingo->dropStack(nargs);
}

void LB::b_unLoadMovie(int nargs) {
	g_lingo->printSTUBWithArglist("b_unLoadMovie", nargs);
	g_lingo->dropStack(nargs);
}

void LB::b_videoWorksWindow(int nargs) {
	Common::Array<Datum> args(nargs);
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();
	if (args.empty())
		return;

	VideoWorksWindow *window = g_director->getCurrentWindow()->getVideoWorksWindow();
	const Common::String what = args[0].asString();
	if (what == "hide") {
		window->hide();
	} else if (what == "title" && nargs == 2) {
		window->setWindowTitle(args[1].asString());
	} else if (what == "cast" && nargs == 2) {
		window->displayCast(args[1].asInt());
	} else if (what == "style" && nargs == 7) {
		const int numbers[3] = { args[4].asInt(), args[5].asInt(), args[6].asInt() };
		window->setStyle(args[1].asInt(), args[2].asInt(), args[3].asInt(), numbers);
	} else if (what == "field" && nargs == 3) {
		Movie *movie = g_director->getCurrentMovie();
		movie->_videoWorksFieldKeys = args[1].asInt() != 0;
		movie->_videoWorksFieldFrame = args[2].asInt() != 0;
	}
}

void LB::b_zoomBox(int nargs) {
	// zoomBox startSprite, endSprite [, delatTicks]
	//   ticks are in 1/60th, default 1
	if (nargs < 2 || nargs > 3) {
		warning("b_zoomBox: expected 2 or 3 arguments, got %d", nargs);

		g_lingo->dropStack(nargs);

		return;
	}

	int delayTicks = 1;
	if (nargs > 2) {
		Datum d = g_lingo->pop();
		delayTicks = d.asInt();
	}

	int endSpriteId = g_lingo->pop().asInt();
	int startSpriteId = g_lingo->pop().asInt();

	Score *score = g_director->getCurrentMovie()->getScore();
	uint16 curFrame = score->getCurrentFrameNum();

	Common::Rect startRect = score->_channels[startSpriteId]->getBbox();
	if (startRect.isEmpty()) {
		warning("b_zoomBox: unknown start sprite #%d", startSpriteId);
		return;
	}

	// Looks for endSprite in the current frame, otherwise
	// Looks for endSprite in the next frame
	// A VideoWorks II movie always takes it from the next frame ("Touring
	// Engine" 2.2, 0xab12)
	Common::Rect endRect;
	if (!g_director->getCurrentMovie()->getArchive()->isVideoWorks())
		endRect = score->_channels[endSpriteId]->getBbox();
	if (endRect.isEmpty()) {
		if ((uint)curFrame + 1 < score->getFramesNum()) {
			Frame *nextFrame = score->getFrameData(curFrame + 1);
			if (nextFrame) {
				Channel endChannel(nullptr, nextFrame->_sprites[endSpriteId]);
				endRect = endChannel.getBbox();
				delete nextFrame;
			}
		}
	}

	if (endRect.isEmpty()) {
		if ((uint)curFrame - 1 > 0) {
			Frame *prevFrame = score->getFrameData(curFrame - 1);
			if (prevFrame) {
				Channel endChannel(nullptr, prevFrame->_sprites[endSpriteId]);
				endRect = endChannel.getBbox();
				delete prevFrame;
			}
		}
	}

	if (endRect.isEmpty()) {
		warning("b_zoomBox: unknown end sprite #%d", endSpriteId);
		return;
	}

	if (Director::g_director->desktopEnabled()) {
		Director::Datum stageRect = Director::g_director->getStage()->getStageRect();
		Common::Point stageOffset(stageRect.u.farr->arr[0].asInt(), stageRect.u.farr->arr[1].asInt());
		startRect.translate(stageOffset.x, stageOffset.y);
		endRect.translate(stageOffset.x, stageOffset.y);
	}

	Graphics::ZoomBox *box = new Graphics::ZoomBox;
	box->start = startRect;
	box->end = endRect;
	box->delay = delayTicks;
	box->step = 0;
	box->startTime = g_system->getMillis();
	box->nextTime  = g_system->getMillis() + 1000 * box->step / 60;

	g_director->_wm->addZoomBox(box);
}

void LB::b_updateStage(int nargs) {
	if (g_director->getGameGID() == GID_TEST) {
		warning("b_updateStage: Skipping due to tests");

		return;
	}

	Movie *movie = g_director->getCurrentMovie();
	if (!movie) {
		warning("b_updateStage: no movie");

		return;
	}

	Score *score = movie->getScore();
	Window *window = movie->getWindow();

	if (score->_disableGoPlayUpdateStage) {
		warning("Lingo::b_updateStage(): ignoring updateStage due to disableGoPlayUpdateStage flag");
		return;
	}

	// Director 7 steps the actorList and sends prepareFrame before every
	// updateStage, as it does before it draws a frame. An updateStage inside
	// a prepareFrame handler sends neither, and is ignored above. Measured
	// in Director 7.0.2 for Windows (T_PREP01).
	if (g_director->getVersion() >= 700) {
		bool prevDis = score->_disableGoPlayUpdateStage;
		bool prevSending = score->_sendingBeginOrPrepare;
		score->_disableGoPlayUpdateStage = true;
		score->_sendingBeginOrPrepare = true;

		g_lingo->executePerFrameHook(score->getCurrentFrameNum(), 0);
		movie->broadcastEvent(kEventPrepareFrame);

		score->_disableGoPlayUpdateStage = prevDis;
		score->_sendingBeginOrPrepare = prevSending;
	}

	if (score->_framePaletteHold == Score::kHeldUntilUpdate)
		score->_framePaletteHold = Score::kNotHeld;
	for (auto &it : score->_channels) {
		CastMember *cast = it->_sprite->_cast;
		if (cast && cast->_type == kCastDigitalVideo)
			((DigitalVideoCastMember *)cast)->startPendingVideo();
	}
	// Lingo's changes to a puppet are complete once they are drawn here. The
	// next frame must not draw it again, which would undo a trails sprite with
	// reverse ink (T_UPDS01).
	for (uint i = 0; i < score->_channels.size() && i < score->_currentFrame->_sprites.size(); i++) {
		Channel *channel = score->_channels[i];
		if (channel->_widgetDirty && channel->_sprite->_puppet)
			channel->setClean(score->_currentFrame->_sprites[i], true);
	}
	// D6 loads every member on the stage again here, even when nothing
	// changed; D5 only those it draws (T_LING10)
	if (g_director->getVersion() >= 600 && g_director->getVersion() < 700) {
		for (auto &it : score->_channels)
			if (it->_visible && it->_sprite && it->_sprite->_cast)
				it->_sprite->_cast->setUnloaded(false);
	}
	// A pending puppetTempo takes the place of the frame's wait, and before
	// Director 4 so does a transition
	const uint32 startTime = g_system->getMillis();
	const bool frameWait = !score->hasPendingPuppetTempo() &&
		(g_director->getVersion() >= 400 || !window->_puppetTransition);
	score->updateStageTempo();
	score->notifyVideosOfUpdate();
	score->updateWidgets(movie->_videoPlayback);
	// The sprites are drawn now: Lingo reads their new rects from here on
	for (auto &it : score->_channels)
		it->_hasLingoBbox = false;
	score->_frameLoadedNotDrawn = false;
	// updateStage draws even while "the updateLock" is set. Safecracker
	// checks the lock itself before calling updateStage to keep the stage
	// still.
	bool updateLock = window->_updateLock;
	window->_updateLock = false;
	if (window->_puppetTransition) {
		window->playTransition(score->getCurrentFrameNum(), kRenderModeNormal, window->_puppetTransition->duration, window->_puppetTransition->area, window->_puppetTransition->chunkSize, window->_puppetTransition->type, score->_currentFrame->_mainChannels.scoreCachedPaletteId);
		delete window->_puppetTransition;
		window->_puppetTransition = nullptr;
	} else {
		movie->getWindow()->render();
	}
	window->_updateLock = updateLock;

	// play any puppet sounds that have been queued
	score->playSoundChannel(true);

	if (score->_cursorDirty) {
		score->renderCursor(movie->getWindow()->getMousePos());
		score->_cursorDirty = false;
	}

	g_director->draw();

	if (frameWait)
		score->waitInUpdateStage(startTime);

	if (debugChannelSet(-1, kDebugFewFramesOnly)) {
		g_director->_framesRan++;
		warning("LB::b_updateStage(): ran frame %0d", g_director->_framesRan);

		if (g_director->_framesRan > kFewFamesMaxCounter) {
			warning("b_updateStage(): exiting due to debug few frames only");
			score->_playState = kPlayStopped;
		}
	}
}

///////////////////
// Score recording
///////////////////

void LB::b_clearFrame(int nargs) {
	g_lingo->printSTUBWithArglist("b_clearFrame", nargs);
	g_lingo->dropStack(nargs);
}

void LB::b_deleteFrame(int nargs) {
	g_lingo->printSTUBWithArglist("b_deleteFrame", nargs);
	g_lingo->dropStack(nargs);
}

void LB::b_duplicateFrame(int nargs) {
	g_lingo->printSTUBWithArglist("b_duplicateFrame", nargs);
	g_lingo->dropStack(nargs);
}

void LB::b_insertFrame(int nargs) {
	g_lingo->printSTUBWithArglist("b_insertFrame", nargs);
	g_lingo->dropStack(nargs);
}

void LB::b_updateFrame(int nargs) {
	g_lingo->printSTUBWithArglist("b_updateFrame", nargs);
	g_lingo->dropStack(nargs);
}

///////////////////
// Point
///////////////////
// D7 keeps the decimals of the coordinates. What uses the point or rect rounds
// them, except for arithmetic.
static Datum popCoordinate() {
	Datum d = g_lingo->pop();
	if (d.type == FLOAT && g_director->getVersion() >= 700)
		return d;
	return Datum(d.asInt());
}

void LB::b_point(int nargs) {
	Datum y(popCoordinate());
	Datum x(popCoordinate());
	Datum d;

	d.u.farr = new FArray;

	d.u.farr->arr.push_back(x);
	d.u.farr->arr.push_back(y);
	d.type = POINT;

	g_lingo->push(d);
}

// D7 colour objects. rgb() also takes a hex string, "#FF0000" or "FF0000".
static bool parseHexColor(const Common::String &str, ColorRef &color) {
	const char *s = str.c_str();
	if (*s == '#')
		s++;
	if (strlen(s) != 6)
		return false;
	uint32 val = 0;
	for (int i = 0; i < 6; i++) {
		char c = s[i];
		int v;
		if (c >= '0' && c <= '9')
			v = c - '0';
		else if (c >= 'a' && c <= 'f')
			v = c - 'a' + 10;
		else if (c >= 'A' && c <= 'F')
			v = c - 'A' + 10;
		else
			return false;
		val = (val << 4) | v;
	}
	color.setRGB((val >> 16) & 0xff, (val >> 8) & 0xff, val & 0xff);
	return true;
}

static Datum makeRGB(const Datum *args, int nargs) {
	ColorRef color;
	if (nargs == 3) {
		color.setRGB(CLIP(args[0].asInt(), 0, 255), CLIP(args[1].asInt(), 0, 255), CLIP(args[2].asInt(), 0, 255));
	} else if (nargs == 1 && args[0].type == STRING) {
		if (!parseHexColor(args[0].asString(), color))
			warning("LB::b_rgb: Invalid colour string \"%s\"", args[0].asString().c_str());
	} else {
		warning("LB::b_rgb: Unsupported arguments");
	}
	return Datum(color);
}

void LB::b_color(int nargs) {
	Common::Array<Datum> args(nargs);
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();

	Datum res;
	Common::String colorType = args[0].asString();
	if (colorType.equalsIgnoreCase("rgb")) {
		res = makeRGB(&args[1], nargs - 1);
	} else if (colorType.equalsIgnoreCase("paletteIndex") && nargs == 2) {
		res = Datum(ColorRef(CLIP(args[1].asInt(), 0, 255)));
	} else {
		warning("LB::b_color: Unsupported colour type #%s with %d args", colorType.c_str(), nargs - 1);
	}
	g_lingo->push(res);
}

void LB::b_paletteIndex(int nargs) {
	Datum d = g_lingo->pop();
	g_lingo->push(Datum(ColorRef(CLIP(d.asInt(), 0, 255))));
}

void LB::b_rgb(int nargs) {
	Common::Array<Datum> args(nargs);
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();
	g_lingo->push(makeRGB(args.data(), nargs));
}

void LB::b_rect(int nargs) {
	Datum d(0);

	if (nargs == 4) {
		Datum bottom(popCoordinate());
		Datum right(popCoordinate());
		Datum top(popCoordinate());
		Datum left(popCoordinate());

		d.u.farr = new FArray;
		d.u.farr->arr.push_back(left);
		d.u.farr->arr.push_back(top);
		d.u.farr->arr.push_back(right);
		d.u.farr->arr.push_back(bottom);
		d.type = RECT;
	} else if (nargs == 2) {
		Datum p2 = g_lingo->pop();
		Datum p1 = g_lingo->pop();

		if (p2.type == POINT && p1.type == POINT) {
			d.u.farr = new FArray;
			// Two points do lose their decimals here
			d.u.farr->arr.push_back(Datum(p1.u.farr->arr[0].asInt()));
			d.u.farr->arr.push_back(Datum(p1.u.farr->arr[1].asInt()));
			d.u.farr->arr.push_back(Datum(p2.u.farr->arr[0].asInt()));
			d.u.farr->arr.push_back(Datum(p2.u.farr->arr[1].asInt()));
			d.type = RECT;
		} else
			warning("LB::b_rect: Rect need 2 Point variable as argument");

	} else {
		warning("LB::b_rect: Rect doesn't support %d args", nargs);
		g_lingo->dropStack(nargs);
	}

	g_lingo->push(d);
}

// A rect as Lingo holds it. Games can build inverted rects (e.g. the
// Daedalus combat hotspots), which Common::Rect asserts on. Like a
// QuickDraw rect, an empty or inverted one contains no points.
struct LingoRect {
	int left, top, right, bottom;

	explicit LingoRect(const Datum &d) :
		left(d.u.farr->arr[0].asInt()), top(d.u.farr->arr[1].asInt()),
		right(d.u.farr->arr[2].asInt()), bottom(d.u.farr->arr[3].asInt()) {}
	LingoRect(int l, int t, int r, int b) : left(l), top(t), right(r), bottom(b) {}

	bool isEmpty() const { return right <= left || bottom <= top; }
	bool contains(int x, int y) const { return x >= left && x < right && y >= top && y < bottom; }

	Datum toDatum() const {
		Datum d;
		d.type = RECT;
		d.u.farr = new FArray;
		d.u.farr->arr.push_back(Datum(left));
		d.u.farr->arr.push_back(Datum(top));
		d.u.farr->arr.push_back(Datum(right));
		d.u.farr->arr.push_back(Datum(bottom));
		return d;
	}
};

void LB::b_intersect(int nargs) {
	Datum r2 = g_lingo->pop();
	Datum r1 = g_lingo->pop();
	TYPECHECK(r1, RECT);
	TYPECHECK(r2, RECT);
	LingoRect rect1(r1);
	LingoRect rect2(r2);

	// Return the overlapping area as a rect (rect(0,0,0,0) if none).
	LingoRect inter(MAX(rect1.left, rect2.left), MAX(rect1.top, rect2.top),
		MIN(rect1.right, rect2.right), MIN(rect1.bottom, rect2.bottom));
	if (rect1.isEmpty() || rect2.isEmpty() || inter.isEmpty())
		inter = LingoRect(0, 0, 0, 0);

	g_lingo->push(inter.toDatum());
}

void LB::b_inflate(int nargs) {
	int inflateHeight = g_lingo->pop().asInt();
	int inflateWidth = g_lingo->pop().asInt();
	Datum sR = g_lingo->pop();

	TYPECHECK(sR, RECT);

	LingoRect sourceRect(sR);
	LingoRect inflatedRect(sourceRect.left - inflateWidth, sourceRect.top - inflateHeight,
		sourceRect.right + inflateWidth, sourceRect.bottom + inflateHeight);

	g_lingo->push(inflatedRect.toDatum());
}

void LB::b_inside(int nargs) {
	Datum d;
	Datum r2 = g_lingo->pop();
	Datum p1 = g_lingo->pop();

	// A sprite reference can be void before its init handler runs, giving a void
	// rect; return FALSE rather than aborting the builtin with no value.
	if (p1.type != POINT || r2.type != RECT) {
		warning("LB::b_inside(): expected a point and a rect, got %s and %s", p1.type2str(), r2.type2str());
		d = 0;
		g_lingo->push(d);
		return;
	}

	// Like the Mac PtInRect, an empty or inverted rect contains no points
	d = LingoRect(r2).contains(p1.u.farr->arr[0].asInt(), p1.u.farr->arr[1].asInt()) ? 1 : 0;

	g_lingo->push(d);
}

static bool isRectDatum(const Datum &d) {
	return d.type == RECT || (d.type == ARRAY && d.u.farr->arr.size() == 4);
}

// Checked in Director 4: map scales by the real ratio of the two rects,
// truncating, and maps a rect corner by corner.
void LB::b_map(int nargs) {
	Datum toRect = g_lingo->pop();
	Datum fromRect = g_lingo->pop();
	Datum src = g_lingo->pop();

	if (!isRectDatum(toRect) || !isRectDatum(fromRect)) {
		warning("LB::b_map(): Invalid Datum Type of source and destination Rects");
		g_lingo->push(src);
		return;
	}
	bool srcIsRect = isRectDatum(src);
	if (!srcIsRect && !(src.type == POINT || (src.type == ARRAY && src.u.farr->arr.size() == 2))) {
		warning("LB::b_map(): Invalid Datum type of input Point / Rect");
		g_lingo->push(src);
		return;
	}

	LingoRect from(fromRect), to(toRect);
	int fromWidth = from.right - from.left;
	int fromHeight = from.bottom - from.top;
	if (fromWidth == 0 || fromHeight == 0) {
		warning("LB::b_map(): Empty source rect");
		g_lingo->push(src);
		return;
	}
	int toWidth = to.right - to.left;
	int toHeight = to.bottom - to.top;

	Datum d;
	d.type = srcIsRect ? RECT : POINT;
	d.u.farr = new FArray();
	for (uint i = 0; i < src.u.farr->arr.size(); i += 2) {
		int x = src.u.farr->arr[i].asInt();
		int y = src.u.farr->arr[i + 1].asInt();
		d.u.farr->arr.push_back(Datum((int)((int64)(x - from.left) * toWidth / fromWidth) + to.left));
		d.u.farr->arr.push_back(Datum((int)((int64)(y - from.top) * toHeight / fromHeight) + to.top));
	}
	g_lingo->push(d);
}

// Checked in Director 4: a positive vertical change moves the rect down,
// and the rect passed in is left as it is.
void LB::b_offsetRect(int nargs) {
	Datum vert = g_lingo->pop();
	Datum hori = g_lingo->pop();
	Datum rect = g_lingo->pop();

	bool validOffsets = (vert.type == INT || vert.type == FLOAT) && (hori.type == INT || hori.type == FLOAT);
	if (!validOffsets || !(rect.type == RECT || (rect.type == ARRAY && rect.u.farr->arr.size() >= 4))) {
		warning("LB::b_offsetRect(): Invalid DatumType of inputs");
		g_lingo->push(rect);
		return;
	}

	// Checked in Director 4 and 5: the decimals of the offsets are dropped
	// (1.6 moves the rect by 1 and -1.6 by -1). Director 7 rounds them, a
	// half away from zero (T_LING11).
	int dx = hori.asInt();
	int dy = vert.asInt();

	LingoRect r(rect);
	r.left += dx;
	r.right += dx;
	r.top += dy;
	r.bottom += dy;
	Datum res = r.toDatum();
	res.type = rect.type;
	g_lingo->push(res);
}

void LB::b_union(int nargs) {
	if (nargs != 2) {
		warning("Wrong number of arguments for b_union: Expected 2, got %d", nargs);
		g_lingo->dropStack(nargs);
		g_lingo->push(Datum(0));
		return;
	}

	Datum rect1 = g_lingo->pop();
	Datum rect2 = g_lingo->pop();

	if (rect1.type != RECT || rect2.type != RECT) {
		warning("Wrong type of arguments for b_union");
		g_lingo->push(Datum(0));
		return;
	}

	LingoRect r1(rect1);
	LingoRect r2(rect2);
	LingoRect res(MIN(r1.left, r2.left), MIN(r1.top, r2.top), MAX(r1.right, r2.right), MAX(r1.bottom, r2.bottom));

	g_lingo->push(res.toDatum());
}


///////////////////
// Sound
///////////////////
void LB::b_beep(int nargs) {
	int repeat = 1;
	if (nargs == 1) {
		Datum d = g_lingo->pop();
		repeat = d.u.i;
	}
	g_lingo->func_beep(repeat);
}

void LB::b_mci(int nargs) {
	Datum d = g_lingo->pop();

	g_lingo->func_mci(d.asString());
}

void LB::b_mciwait(int nargs) {
	Datum d = g_lingo->pop();

	g_lingo->func_mciwait(d.asString());
}

// timeout("name") in D8 and later (7.0.2 does not know it): an object that calls a handler again
// and again, every "period" milliseconds, until it is told to forget
class TimeoutObject : public Object<TimeoutObject> {
public:
	TimeoutObject(const Common::String &name) : Object<TimeoutObject>("timeout"), _timeoutName(name) {
		_objType = kXtraObj;
	}

	// new starts the object it is called on, not a copy
	AbstractObject *clone() override { return this; }

	Common::String asString() override {
		return Common::String::format("timeOut(\"%s\")", _timeoutName.c_str());
	}

	bool hasProp(const Common::String &propName) override {
		return propName.equalsIgnoreCase("name") || propName.equalsIgnoreCase("period") ||
			propName.equalsIgnoreCase("persistent") || propName.equalsIgnoreCase("target") ||
			propName.equalsIgnoreCase("time") || propName.equalsIgnoreCase("timeoutHandler");
	}
	Datum getProp(const Common::String &propName) override {
		if (propName.equalsIgnoreCase("name"))
			return Datum(_timeoutName);
		if (propName.equalsIgnoreCase("period"))
			return Datum(_period);
		if (propName.equalsIgnoreCase("persistent"))
			return Datum(_persistent ? 1 : 0);
		if (propName.equalsIgnoreCase("target"))
			return _target;
		if (propName.equalsIgnoreCase("time"))
			return Datum((int)_nextTime);
		if (propName.equalsIgnoreCase("timeoutHandler")) {
			Datum d(_handler);
			d.type = SYMBOL;
			return d;
		}
		return Datum();
	}
	void setProp(const Common::String &propName, const Datum &value, bool force) override {
		if (propName.equalsIgnoreCase("period")) {
			_period = MAX(1, value.asInt());
			_nextTime = g_system->getMillis() + _period;
		} else if (propName.equalsIgnoreCase("persistent")) {
			_persistent = value.asInt() != 0;
		} else if (propName.equalsIgnoreCase("target")) {
			_target = value;
		} else if (propName.equalsIgnoreCase("time")) {
			_nextTime = value.asInt();
		} else if (propName.equalsIgnoreCase("timeoutHandler")) {
			_handler = value.asString();
		}
	}

	static int indexOf(const Common::String &name) {
		for (uint i = 0; i < g_lingo->_timeoutObjects.size(); i++) {
			if (static_cast<TimeoutObject *>(g_lingo->_timeoutObjects[i].u.obj)->_timeoutName.equalsIgnoreCase(name))
				return i;
		}
		return -1;
	}

	static void m_new(int nargs);
	static void m_forget(int nargs);

	Common::String _timeoutName;
	Common::String _handler;
	Datum _target;
	int _period = 0;
	uint32 _nextTime = 0;
	bool _persistent = false;
};

static MethodProto timeoutMethods[] = {
	{ "new",		TimeoutObject::m_new,		2, 4, 800 },
	{ "forget",		TimeoutObject::m_forget,	0, 0, 800 },
	{ nullptr, nullptr, 0, 0, 0 }
};

// timeout(name).new(period, #handler {, target}), or, in D10,
// timeout().new(name, period, #handler {, target})
void TimeoutObject::m_new(int nargs) {
	Datum me = g_lingo->_state->me;
	bool named = !static_cast<TimeoutObject *>(me.u.obj)->_timeoutName.empty();
	if (nargs < (named ? 2 : 3) || nargs > (named ? 3 : 4)) {
		warning("TimeoutObject::m_new: wrong number of arguments (%d)", nargs);
		g_lingo->dropStack(nargs);
		g_lingo->pushVoid();
		return;
	}

	Datum target = nargs > (named ? 2 : 3) ? g_lingo->pop() : Datum();
	Common::String handler = g_lingo->pop().asString();
	int period = MAX(1, g_lingo->pop().asInt());
	if (!named)
		me = Datum(new TimeoutObject(g_lingo->pop().asString()));

	TimeoutObject *timeout = static_cast<TimeoutObject *>(me.u.obj);
	timeout->_target = target;
	timeout->_handler = handler;
	timeout->_period = period;
	timeout->_nextTime = g_system->getMillis() + timeout->_period;

	int index = indexOf(timeout->_timeoutName);
	if (index >= 0)
		g_lingo->_timeoutObjects[index] = me;
	else
		g_lingo->_timeoutObjects.push_back(me);
	g_lingo->push(me);
}

void TimeoutObject::m_forget(int nargs) {
	TimeoutObject *timeout = static_cast<TimeoutObject *>(g_lingo->_state->me.u.obj);
	int index = indexOf(timeout->_timeoutName);
	if (index >= 0)
		g_lingo->_timeoutObjects.remove_at(index);
	g_lingo->pushVoid();
}

// keyPressed(character or key code): whether that key is down. Without an
// argument it is the same as "the keyPressed".
void LB::b_keyPressed(int nargs) {
	if (nargs == 0) {
		Datum id;
		id.type = VOID;
		g_lingo->push(g_lingo->getTheEntity(kTheKeyPressed, id, 0));
		return;
	}

	Datum d = g_lingo->pop();
	bool held = false;
	if (d.type == INT || d.type == FLOAT) {
		int code = d.asInt();
		for (auto &it : g_director->_heldKeys) {
			if (g_director->_KeyCodes.contains(it._key) && g_director->_KeyCodes[it._key] == code) {
				held = true;
				break;
			}
		}
	} else {
		Common::U32String s = d.asString().decode(Common::kUtf8);
		int c = s.empty() ? 0 : (int)s[0];
		switch (c) {
		case 0:
			break;
		case 3:
			held = g_director->isKeyHeld(Common::KEYCODE_KP_ENTER);
			break;
		case 28:
			held = g_director->isKeyHeld(Common::KEYCODE_LEFT);
			break;
		case 29:
			held = g_director->isKeyHeld(Common::KEYCODE_RIGHT);
			break;
		case 30:
			held = g_director->isKeyHeld(Common::KEYCODE_UP);
			break;
		case 31:
			held = g_director->isKeyHeld(Common::KEYCODE_DOWN);
			break;
		default:
			// The key codes of ScummVM are the characters the keys type, in lower case
			held = g_director->isKeyHeld(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
			break;
		}
	}
	g_lingo->push(Datum((int)held));
}

void LB::b_timeout(int nargs) {
	if (nargs == 0) {
		// The name comes with new
		g_lingo->push(Datum(new TimeoutObject("")));
		return;
	}
	Common::String name = g_lingo->pop().asString();
	int index = TimeoutObject::indexOf(name);
	if (index >= 0)
		g_lingo->push(g_lingo->_timeoutObjects[index]);
	else
		g_lingo->push(Datum(new TimeoutObject(name)));
}

// Call the handlers of the timeout objects that are due
void Lingo::updateTimeoutObjects() {
	if (_timeoutObjects.empty())
		return;

	// The handlers may start and forget timeout objects
	Common::Array<Datum> objects = _timeoutObjects;
	uint32 now = g_system->getMillis();
	for (auto &it : objects) {
		TimeoutObject *timeout = static_cast<TimeoutObject *>(it.u.obj);
		int index = TimeoutObject::indexOf(timeout->_timeoutName);
		if (index < 0 || _timeoutObjects[index].u.obj != timeout || (int32)(now - timeout->_nextTime) < 0)
			continue;

		timeout->_nextTime = now + timeout->_period;
		int nargs = 1;
		// A sprite passes the call on to its behaviors
		if (timeout->_target.type == OBJECT || timeout->_target.type == SPRITEREF) {
			push(timeout->_target);
			nargs++;
		}
		push(it);
		executeHandler(timeout->_handler, nargs);
	}
}

// Another movie only keeps the persistent timeout objects
void Lingo::clearTimeoutObjects() {
	for (int i = (int)_timeoutObjects.size() - 1; i >= 0; i--) {
		if (!static_cast<TimeoutObject *>(_timeoutObjects[i].u.obj)->_persistent)
			_timeoutObjects.remove_at(i);
	}
}

// sound(n) in D7 and later: the object of a sound channel, which
// takes the play, stop, fadeIn and fadeOut methods
class SoundChannelObject : public Object<SoundChannelObject> {
public:
	SoundChannelObject(int channel) : Object<SoundChannelObject>("SoundChannel"), _channel(channel) {
		_objType = kXtraObj;
	}

	bool hasProp(const Common::String &propName) override {
		return propName.equalsIgnoreCase("volume") || propName.equalsIgnoreCase("channel") ||
			propName.equalsIgnoreCase("pan") ||
			propName.equalsIgnoreCase("status") || propName.equalsIgnoreCase("elapsedTime") ||
			propName.equalsIgnoreCase("endTime") || propName.equalsIgnoreCase("member") ||
			propName.equalsIgnoreCase("startTime") || propName.equalsIgnoreCase("currentTime") ||
			propName.equalsIgnoreCase("loopStartTime") || propName.equalsIgnoreCase("loopEndTime") ||
			propName.equalsIgnoreCase("loopCount") || propName.equalsIgnoreCase("loopsRemaining");
	}
	Datum getProp(const Common::String &propName) override {
		if (propName.equalsIgnoreCase("channel"))
			return Datum(_channel);
		// D8+: 0 idle, 1 loading, 2 queued, 3 playing, 4 paused
		if (propName.equalsIgnoreCase("status")) {
			const Lingo::SoundQueue &queue = g_lingo->_soundQueues[_channel];
			if (g_director->getCurrentWindow()->getSoundManager()->isChannelActive(_channel))
				return Datum(queue.paused ? 4 : 3);
			return Datum(queue.loading ? 1 : 0);
		}
		if (propName.equalsIgnoreCase("member")) {
			DirectorSound *soundManager = g_director->getCurrentWindow()->getSoundManager();
			SoundID sound = soundManager->getLastPlayedSound(_channel);
			if (!soundManager->isChannelActive(_channel) || sound.type != kSoundCast || !sound.u.cast.member)
				return Datum();
			return Datum(CastMemberID(sound.u.cast.member, sound.u.cast.castLib));
		}
		// -100 (left) to 100 (right)
		if (propName.equalsIgnoreCase("pan"))
			return Datum(g_director->getCurrentWindow()->getSoundManager()->getChannelPan(_channel));
		if (propName.equalsIgnoreCase("volume"))
			return Datum(g_director->getCurrentWindow()->getSoundManager()->getChannelVolume(_channel, true));
		// The times are floats in milliseconds
		if (propName.equalsIgnoreCase("elapsedTime"))
			return Datum((double)g_director->getCurrentWindow()->getSoundManager()->getChannelElapsedTime(_channel));
		if (propName.equalsIgnoreCase("endTime"))
			return Datum((double)g_director->getCurrentWindow()->getSoundManager()->getChannelEndTime(_channel));

		// The times of the part that plays; 0 on an idle channel
		DirectorSound *soundManager = g_director->getCurrentWindow()->getSoundManager();
		bool active = soundManager->isChannelActive(_channel);
		uint32 elapsed = soundManager->getChannelElapsedTime(_channel);
		const SoundRange *range = soundManager->getChannelRange(_channel);
		SoundRange whole;
		if (!range) {
			whole.end = whole.loopEnd = soundManager->getChannelEndTime(_channel);
			whole.loopStart = 0;
			whole.loops = active ? g_lingo->_soundQueues[_channel].loopCount : 0;
			if (whole.loopEnd <= 0) {
				// The length of a loop of the member's own is not known here
				if (propName.equalsIgnoreCase("currentTime"))
					return Datum((double)elapsed);
				if (propName.equalsIgnoreCase("loopsRemaining"))
					return Datum(0);
			}
			range = &whole;
		}
		if (propName.equalsIgnoreCase("startTime"))
			return Datum((double)range->start);
		if (propName.equalsIgnoreCase("loopStartTime"))
			return Datum((double)range->loopStart);
		if (propName.equalsIgnoreCase("loopEndTime"))
			return Datum((double)range->loopEnd);
		if (propName.equalsIgnoreCase("loopCount"))
			return Datum(range->broken ? 1 : range->loops); // 1 after breakLoop(), T_SNDQ05
		if (propName.equalsIgnoreCase("currentTime"))
			return Datum((double)range->timeAt(elapsed));
		if (propName.equalsIgnoreCase("loopsRemaining"))
			return Datum(range->loopsRemainingAt(elapsed));
		return Datum();
	}
	void setProp(const Common::String &propName, const Datum &value, bool force) override {
		if (propName.equalsIgnoreCase("volume"))
			g_director->getCurrentWindow()->getSoundManager()->setChannelVolume(_channel, CLIP<int>(value.asInt(), 0, 255));
		else if (propName.equalsIgnoreCase("pan"))
			g_director->getCurrentWindow()->getSoundManager()->setChannelPan(_channel, CLIP<int>(value.asInt(), -100, 100));
	}

	static void m_play(int nargs);
	static void m_queue(int nargs);
	static void m_getPlaylist(int nargs);
	static void m_setPlaylist(int nargs);
	static void m_playNext(int nargs);
	static void m_pause(int nargs);
	static void m_rewind(int nargs);
	static void m_breakLoop(int nargs);
	static void m_isBusy(int nargs);
	static void m_stop(int nargs);
	static void m_fadeIn(int nargs);
	static void m_fadeTo(int nargs);
	static void m_fadeOut(int nargs);
	static void m_playFile(int nargs);

	int _channel;
};

void LB::b_isPastCuePoint(int nargs) {
	Datum cue = g_lingo->pop();
	Datum source = g_lingo->pop();
	Common::StringArray names;
	uint passed = 0;

	if (source.type == OBJECT && source.u.obj->getName().equalsIgnoreCase("SoundChannel")) {
		passed = g_director->getCurrentWindow()->getSoundManager()->getPassedCuePoints(static_cast<SoundChannelObject *>(source.u.obj)->_channel, names);
	} else if (source.type == SPRITEREF) {
		Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(source.u.i);
		CastMember *member = (channel && channel->_sprite) ? channel->_sprite->_cast : nullptr;
		if (member && member->_type == kCastDigitalVideo) {
			names = ((DigitalVideoCastMember *)member)->_cuePointNames;
			passed = ((DigitalVideoCastMember *)member)->getPassedCuePoints();
		}
	} else {
		warning("LB::b_isPastCuePoint(): Unhandled source of type %s", source.type2str());
	}

	// With a name, count how often a cue point of that name was passed
	int result = 0;
	if (cue.type == STRING || cue.type == SYMBOL) {
		for (uint i = 0; i < passed && i < names.size(); i++) {
			if (names[i].equalsIgnoreCase(cue.asString()))
				result++;
		}
	} else {
		result = (cue.asInt() >= 1 && (uint)cue.asInt() <= passed) ? 1 : 0;
	}
	g_lingo->push(Datum(result));
}

static MethodProto soundChannelMethods[] = {
	{ "play",		SoundChannelObject::m_play,		0, 1, 700 },
	{ "queue",		SoundChannelObject::m_queue,	1, 1, 800 },
	{ "getPlaylist", SoundChannelObject::m_getPlaylist, 0, 0, 800 },
	{ "setPlaylist", SoundChannelObject::m_setPlaylist, 1, 1, 800 },
	{ "playNext",	SoundChannelObject::m_playNext,	0, 0, 800 },
	{ "pause",		SoundChannelObject::m_pause,	0, 0, 800 },
	{ "rewind",		SoundChannelObject::m_rewind,	0, 0, 800 },
	{ "breakLoop",	SoundChannelObject::m_breakLoop, 0, 0, 800 },
	{ "isBusy",		SoundChannelObject::m_isBusy,	0, 0, 700 },
	{ "stop",		SoundChannelObject::m_stop,		0, 0, 700 },
	{ "fadeIn",		SoundChannelObject::m_fadeIn,	0, 1, 700 },
	{ "fadeOut",	SoundChannelObject::m_fadeOut,	0, 1, 700 },
	{ "fadeTo",		SoundChannelObject::m_fadeTo,	1, 2, 700 },
	{ "playFile",	SoundChannelObject::m_playFile,	1, 1, 800 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static int soundChannelOf(int nargs) {
	return static_cast<SoundChannelObject *>(g_lingo->_state->me.u.obj)->_channel;
}

// A sound of a playlist is a property list; a member alone is put in one
static Datum soundQueueEntry(const Datum &sound) {
	if (sound.type == PARRAY)
		return sound;
	Datum entry, key("member");
	key.type = SYMBOL;
	entry.type = PARRAY;
	entry.u.parr = new PArray;
	entry.u.parr->arr.push_back(PCell(key, sound));
	return entry;
}

void Lingo::playQueuedSound(int channel, const Datum &sound) {
	SoundQueue &queue = _soundQueues[channel];
	queue.current = sound;
	queue.totalMs = 0;
	queue.paused = false;
	queue.loading = false;
	queue.active = false;

	CastMemberID id;
	int loopCount = -1;
	SoundRange range;
	bool hasRange = false;
	for (auto &it : sound.u.parr->arr) {
		Common::String key = it.p.asString();
		if (key.equalsIgnoreCase("member"))
			id = it.v.asMemberID(kCastSound);
		else if (key.equalsIgnoreCase("loopCount"))
			loopCount = MAX(0, it.v.asInt());
		int *time = nullptr;
		if (key.equalsIgnoreCase("startTime"))
			time = &range.start;
		else if (key.equalsIgnoreCase("endTime"))
			time = &range.end;
		else if (key.equalsIgnoreCase("loopStartTime"))
			time = &range.loopStart;
		else if (key.equalsIgnoreCase("loopEndTime"))
			time = &range.loopEnd;
		if (time) {
			*time = MAX(0, it.v.asInt());
			hasRange = true;
		}
	}

	CastMember *member = id.member ? g_director->getCurrentMovie()->getCastMember(id) : nullptr;
	if (!member || member->_type != kCastSound) {
		warning("Lingo::playQueuedSound(): no sound member in %s", sound.asString(true).c_str());
		return;
	}

	// 0 loops for ever. Without a loopCount the loop flag of the member
	// decides (T_SNDQ03)
	SoundCastMember *soundMember = static_cast<SoundCastMember *>(member);
	bool looping = soundMember->_looping;
	if (loopCount == -1)
		loopCount = looping ? 0 : 1;
	queue.loopCount = loopCount;
	DirectorSound *soundManager = g_director->getCurrentWindow()->getSoundManager();
	if (hasRange) {
		range.loops = loopCount;
		soundManager->playCastMember(id, channel, true, g_director->getCurrentWindow(), &range);
		const SoundRange *played = soundManager->getChannelRange(channel);
		queue.totalMs = played ? played->totalTime() : 0;
		queue.active = true;
		return;
	}
	soundMember->_looping = loopCount != 1;
	soundManager->playCastMember(id, channel, true, g_director->getCurrentWindow());
	soundMember->_looping = looping;
	if (loopCount > 1)
		soundManager->setChannelLoops(channel, loopCount);

	queue.totalMs = soundManager->getChannelEndTime(channel) * loopCount;
	queue.active = true;
}

void Lingo::updateSoundQueues() {
	if (_soundQueues.empty())
		return;

	DirectorSound *soundManager = g_director->getCurrentWindow()->getSoundManager();
	for (auto &it : _soundQueues) {
		SoundQueue &queue = it._value;
		if (!queue.active)
			continue;

		bool playing = soundManager->isChannelActive(it._key);
		if (queue.next.type == VOID && !queue.playlist.empty() && (!playing ||
				(queue.totalMs && soundManager->getChannelElapsedTime(it._key) + 1000 >= queue.totalMs)))
			queue.next = queue.playlist.remove_at(0);

		if (playing)
			continue;
		queue.active = false;
		queue.current = Datum();
		if (queue.next.type != VOID) {
			Datum next = queue.next;
			queue.next = Datum();
			playQueuedSound(it._key, next);
		}
	}
}

// queue(member) or queue([#member: m, #loopCount: n, ...]), D8
void SoundChannelObject::m_queue(int nargs) {
	int channel = soundChannelOf(nargs);
	Lingo::SoundQueue &queue = g_lingo->_soundQueues[channel];
	queue.playlist.push_back(soundQueueEntry(g_lingo->pop()));
	queue.loading = true;
	g_lingo->pushVoid();
}

// The sounds still waiting, without the current and the next one
void SoundChannelObject::m_getPlaylist(int nargs) {
	Datum result;
	result.type = ARRAY;
	result.u.farr = new FArray;
	result.u.farr->arr = g_lingo->_soundQueues[soundChannelOf(nargs)].playlist;
	g_lingo->push(result);
}

void SoundChannelObject::m_setPlaylist(int nargs) {
	Lingo::SoundQueue &queue = g_lingo->_soundQueues[soundChannelOf(nargs)];
	Datum list = g_lingo->pop();
	queue.playlist.clear();
	if (list.type == ARRAY) {
		for (auto &it : list.u.farr->arr)
			queue.playlist.push_back(soundQueueEntry(it));
	}
	queue.loading = !queue.playlist.empty();
	g_lingo->pushVoid();
}

// play() or play(member) or play([#member: m, #loopCount: n])
void SoundChannelObject::m_play(int nargs) {
	int channel = soundChannelOf(nargs);
	Datum arg = nargs > 0 ? g_lingo->pop() : Datum();
	Lingo::SoundQueue &queue = g_lingo->_soundQueues[channel];
	DirectorSound *soundManager = g_director->getCurrentWindow()->getSoundManager();

	if (arg.type != VOID) {
		queue.playlist.clear();
		queue.next = Datum();
		g_lingo->playQueuedSound(channel, soundQueueEntry(arg));
	} else if (queue.paused) {
		soundManager->pauseChannel(channel, false);
		queue.paused = false;
	} else if (!soundManager->isChannelActive(channel) && !queue.playlist.empty()) {
		g_lingo->playQueuedSound(channel, queue.playlist.remove_at(0));
	}
	g_lingo->pushVoid();
}

void SoundChannelObject::m_playNext(int nargs) {
	int channel = soundChannelOf(nargs);
	Lingo::SoundQueue &queue = g_lingo->_soundQueues[channel];
	Datum next = queue.next;
	queue.next = Datum();
	if (next.type == VOID && !queue.playlist.empty())
		next = queue.playlist.remove_at(0);
	if (next.type != VOID)
		g_lingo->playQueuedSound(channel, next);
	else
		g_director->getCurrentWindow()->getSoundManager()->stopSound(channel);
	g_lingo->pushVoid();
}

void SoundChannelObject::m_pause(int nargs) {
	int channel = soundChannelOf(nargs);
	DirectorSound *soundManager = g_director->getCurrentWindow()->getSoundManager();
	if (soundManager->isChannelActive(channel) && !g_lingo->_soundQueues[channel].paused) {
		soundManager->pauseChannel(channel, true);
		g_lingo->_soundQueues[channel].paused = true;
	}
	g_lingo->pushVoid();
}

void SoundChannelObject::m_rewind(int nargs) {
	int channel = soundChannelOf(nargs);
	Datum current = g_lingo->_soundQueues[channel].current;
	if (current.type != VOID)
		g_lingo->playQueuedSound(channel, current);
	g_lingo->pushVoid();
}

void SoundChannelObject::m_breakLoop(int nargs) {
	int channel = soundChannelOf(nargs);
	DirectorSound *soundManager = g_director->getCurrentWindow()->getSoundManager();
	Lingo::SoundQueue &queue = g_lingo->_soundQueues[channel];
	uint32 length = soundManager->getChannelEndTime(channel);
	if (length)
		queue.totalMs = (soundManager->getChannelElapsedTime(channel) / length + 1) * length;
	soundManager->breakLoop(channel);
	const SoundRange *range = soundManager->getChannelRange(channel);
	if (range)
		queue.totalMs = range->totalTime();
	g_lingo->pushVoid();
}

void SoundChannelObject::m_isBusy(int nargs) {
	g_lingo->push(Datum(g_director->getCurrentWindow()->getSoundManager()->isChannelActive(soundChannelOf(nargs)) ? 1 : 0));
}

void SoundChannelObject::m_stop(int nargs) {
	int channel = soundChannelOf(nargs);
	Lingo::SoundQueue &queue = g_lingo->_soundQueues[channel];
	queue.current = queue.next = Datum();
	queue.active = queue.paused = queue.loading = false;
	g_director->getCurrentWindow()->getSoundManager()->stopSound(channel);
	g_lingo->pushVoid();
}

// The D7 fades take milliseconds, 1000 by default
static void soundChannelFade(int nargs, bool fadeIn) {
	int channel = soundChannelOf(nargs);
	int ms = 1000;
	if (nargs > 0)
		ms = g_lingo->pop().asInt();
	g_lingo->dropStack(nargs > 1 ? nargs - 1 : 0);

	g_director->getCurrentWindow()->getSoundManager()->registerFade(channel, fadeIn, ms * 60 / 1000);
	g_director->getCurrentMovie()->getScore()->_activeFade = true;
	g_lingo->pushVoid();
}

// sound(n).fadeTo(volume[, milliseconds]), from the current volume
void SoundChannelObject::m_fadeTo(int nargs) {
	int channel = soundChannelOf(nargs);
	int ms = 1000;
	if (nargs > 1)
		ms = g_lingo->pop().asInt();
	int volume = CLIP<int>(g_lingo->pop().asInt(), 0, 255);

	g_director->getCurrentWindow()->getSoundManager()->registerFadeTo(channel, volume, ms * 60 / 1000);
	g_director->getCurrentMovie()->getScore()->_activeFade = true;
	g_lingo->pushVoid();
}

// sound(n).playFile(path), D8: plays an external sound file
void SoundChannelObject::m_playFile(int nargs) {
	int channel = soundChannelOf(nargs);
	Datum path = g_lingo->pop();
	g_lingo->dropStack(nargs > 1 ? nargs - 1 : 0);
	g_director->getCurrentWindow()->getSoundManager()->playFile(path.asString(), channel);
	g_lingo->pushVoid();
}

void SoundChannelObject::m_fadeIn(int nargs) {
	soundChannelFade(nargs, true);
}

void SoundChannelObject::m_fadeOut(int nargs) {
	soundChannelFade(nargs, false);
}

// The methods of the objects that the builtins return
void Lingo::initObjectMethods() {
	TimeoutObject::initMethods(timeoutMethods);
	SoundChannelObject::initMethods(soundChannelMethods);
}

void Lingo::cleanupObjectMethods() {
	TimeoutObject::cleanupMethods();
	SoundChannelObject::cleanupMethods();
}

void LB::b_sound(int nargs) {
	if (nargs == 1) {
		Datum channel = g_lingo->pop();
		if (g_director->getVersion() < 700) {
			warning("b_sound: expected 2 or 3 args, not 1");
			return;
		}
		g_lingo->push(Datum(new SoundChannelObject(channel.asInt())));
		return;
	}

	// Builtin function for sound as used by the Director bytecode engine.
	//
	// Accepted arguments:
	// "close", INT soundChannel
	// "fadeIn", INT soundChannel(, INT ticks)
	// "fadeOut", INT soundChannel(, INT ticks)
	// "playFile", INT soundChannel, STRING fileName
	// "stop", INT soundChannel

	if (nargs < 2 || nargs > 3) {
		warning("b_sound: expected 2 or 3 args, not %d", nargs);
		g_lingo->dropStack(nargs);

		return;
	}

	int ticks;
	Datum secondArg = g_lingo->pop();
	Datum firstArg = g_lingo->pop();
	Datum verb;
	if (nargs > 2) {
		verb = g_lingo->pop();
	} else {
		verb = firstArg;
		firstArg = secondArg;
	}

	if (verb.type != STRING && verb.type != SYMBOL) {
		warning("b_sound: verb arg should be of type STRING, not %s", verb.type2str());
		return;
	}

	DirectorSound *soundManager = g_director->getCurrentWindow()->getSoundManager();
	Score *score = g_director->getCurrentMovie()->getScore();

	if (verb.u.s->equalsIgnoreCase("close") || verb.u.s->equalsIgnoreCase("stop")) {
		if (nargs != 2) {
			warning("sound %s: expected 1 argument, got %d", verb.u.s->c_str(), nargs - 1);
			return;
		}

		TYPECHECK(firstArg, INT);
		if (g_director->getVersion() >= 400 && g_director->getVersion() < 500) {
			// Real Win D4 doesn't start the score's sound again until the
			// score has a different one (T_PSND01)
			soundManager->playChannelSound(CastMemberID(), firstArg.u.i);
		} else {
			soundManager->stopSound(firstArg.u.i);
		}
	} else if (verb.u.s->equalsIgnoreCase("fadeIn")) {
		if (nargs > 2) {
			TYPECHECK2(secondArg, INT, FLOAT);
			ticks = secondArg.asInt();
		} else {
			ticks = score->_currentFrameRate > 0 ? 15 * (60 / score->_currentFrameRate) : 0;
		}

		TYPECHECK(firstArg, INT);
		soundManager->registerFade(firstArg.u.i, true, ticks);
		score->_activeFade = true;
		return;
	} else if (verb.u.s->equalsIgnoreCase("fadeOut")) {
		if (nargs > 2) {
			TYPECHECK2(secondArg, INT, FLOAT);
			ticks = secondArg.asInt();
		} else {
			ticks = score->_currentFrameRate > 0 ? 15 * (60 / score->_currentFrameRate) : 0;
		}

		TYPECHECK2(firstArg, INT, FLOAT);
		soundManager->registerFade(firstArg.asInt(), false, ticks);
		score->_activeFade = true;
		return;
	} else if (verb.u.s->equalsIgnoreCase("playFile")) {
		ARGNUMCHECK(3)

		TYPECHECK(firstArg, INT);
		TYPECHECK(secondArg, STRING);

		soundManager->playFile(*secondArg.u.s, firstArg.u.i);
	} else {
		warning("b_sound: unknown verb %s", verb.u.s->c_str());
	}
}

void LB::b_soundBusy(int nargs) {
	DirectorSound *sound = g_director->getCurrentWindow()->getSoundManager();
	Datum whichChannel = g_lingo->pop();

	// Horror Tour 2 calls this with a void argument
	TYPECHECK2(whichChannel, INT, VOID);
	int channel = whichChannel.u.i;
	if (whichChannel.type == VOID || channel == 0) {
		channel = 1;
	}

	bool isBusy = sound->isChannelActive(channel);
	Datum result;
	result.type = INT;
	result.u.i = isBusy ? 1 : 0;
	g_lingo->push(result);
}

///////////////////
// Constants
///////////////////
void LB::b_backspace(int nargs) {
	g_lingo->push(Datum(Common::String("\b")));
}

void LB::b_empty(int nargs) {
	g_lingo->push(Datum(Common::String("")));
}

void LB::b_enter(int nargs) {
	g_lingo->push(Datum(Common::String("\03")));
}

void LB::b_false(int nargs) {
	g_lingo->push(Datum(0));
}

void LB::b_quote(int nargs) {
	g_lingo->push(Datum(Common::String("\"")));
}

void LB::b_returnconst(int nargs) {
	g_lingo->push(Datum(Common::String("\r")));
}

void LB::b_space(int nargs) {
	g_lingo->push(Datum(Common::String(" ")));
}

void LB::b_tab(int nargs) {
	g_lingo->push(Datum(Common::String("\t")));
}

void LB::b_true(int nargs) {
	g_lingo->push(Datum(1));
}

void LB::b_version(int nargs) {
	int major = g_director->getVersion() / 100;
	int minor = (g_director->getVersion() / 10) % 10;
	int patch = g_director->getVersion() % 10;
	Common::String res;
	if (patch) {
		res = Common::String::format("%d.%d.%d", major, minor, patch);
	} else {
		res = Common::String::format("%d.%d", major, minor);
	}
	g_lingo->push(res);
}

///////////////////
// References
///////////////////
void LB::b_castLib(int nargs) {
	Datum d = g_lingo->pop();
	Datum res(0);
	if (d.type == STRING) {
		Movie *movie = g_director->getCurrentMovie();
		res.u.i = movie->getCastLibIDByName(*d.u.s);
	} else {
		res.u.i = d.asInt();
	}
	res.type = CASTLIBREF;
	g_lingo->push(res);
}

void LB::b_member(int nargs) {
	CastMemberID res;
	if (nargs == 1) {
		Datum member = g_lingo->pop();
		res = member.asMemberID();
	} else if (nargs == 2) {
		if (g_director->getVersion() < 500) {
			warning("b_member: included a castLib argument! These aren't supposed to exist until D5");
		}
		Datum library = g_lingo->pop();
		Datum member = g_lingo->pop();
		res = g_lingo->toCastMemberID(member, library);
	}

	if (res.member > g_lingo->getMembersNum(res.castLib)) {
		// D6 and up does not error on non-existing cast members
		if (g_director->getVersion() < 600) {
			debugC(5, kDebugLingoExec, "b_member: Cast member ID %s out of range! In real D5 this would cause Lingo errors for some use cases", res.asString().c_str());
		}
	}
	g_lingo->push(res);
}

void LB::b_script(int nargs) {
	CastMemberID memberID;
	if (nargs == 1) {
		Datum member = g_lingo->pop();
		memberID = member.asMemberID();
	} else if (nargs == 2) {
		Datum library = g_lingo->pop();
		Datum member = g_lingo->pop();
		memberID = g_lingo->toCastMemberID(member, library);
	}
	CastMember *cast = g_director->getCurrentMovie()->getCastMember(memberID);

	if (cast) {
		ScriptContext *script = nullptr;

		if (cast->_type == kCastLingoScript) {
			// script cast can be either a movie script, score script, or parent script (D5+)
			script = g_director->getCurrentMovie()->getScriptContext(kMovieScript, memberID);
			if (!script)
				script = g_director->getCurrentMovie()->getScriptContext(kScoreScript, memberID);
			if (!script)
				script = g_director->getCurrentMovie()->getScriptContext(kParentScript, memberID);
		} else {
			script = g_director->getCurrentMovie()->getScriptContext(kCastScript, memberID);
		}

		if (script) {
			g_lingo->push(script);
			return;
		}
	}
	warning("b_script(): No script context found for '%s'", memberID.asString().c_str());
	g_lingo->push(Datum());
}

void LB::b_sprite(int nargs) {
	Datum d = g_lingo->pop();
	// The argument can also be a sprite already, as in the video slider
	// behaviors of Tabuleiro's Mpeg Advance Xtra
	Datum res(d.type == SPRITEREF ? d.u.i : d.asInt());
	res.type = SPRITEREF;
	g_lingo->push(res);
}

void LB::b_window(int nargs) {
	Datum d = g_lingo->pop();
	FArray *windowList = g_lingo->_windowList.u.farr;

	// Refer window by-indexing, lingo can request using "window #index" where #index is the index of window that is previously
	// created, in tutorial workshop `rect of window`, a window is created using 'open(window "ball")' and the same window is
	// referenced by 'window 1', ie 'put the rect of window 1 into field 9'
	if (d.type == INT || d.type == FLOAT) {
		int windowIndex = d.asInt() - 1;

		if (windowIndex >= 0 && windowIndex < (int)windowList->arr.size()) {
			if (windowList->arr[windowIndex].type == OBJECT && windowList->arr[windowIndex].u.obj->getObjType() == kWindowObj) {
				Window *window = static_cast<Window *>(windowList->arr[windowIndex].u.obj);
				g_lingo->push(window);
				return;
			}
		} else {
			warning("LB::b_window: Window referenced by index %d, out of bounds.", windowIndex);
		}
	}

	Common::String windowName = d.asString();
	Window *window = g_director->getOrCreateWindow(windowName);
	bool isNewWindow = true;
	for (auto &it : windowList->arr) {
		if (it.type == OBJECT && it.u.obj == window) {
			isNewWindow = false;
			break;
		}
	}
	if (isNewWindow)
		windowList->arr.push_back(Datum(window));

	g_lingo->push(window);
}

void LB::b_windowPresent(int nargs) {
	g_lingo->printSTUBWithArglist("b_windowPresent", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(1));
}

void LB::b_charPosToLoc(int nargs) {
	Datum charNum = g_lingo->pop();
	Datum memberRef = g_lingo->pop();

	Common::Point loc(0, 0);
	Movie *movie = g_director->getCurrentMovie();
	CastMember *member = movie ? movie->getCastMember(memberRef.asMemberID()) : nullptr;
	if (!member || !member->getCharLoc(charNum.asInt(), loc))
		warning("b_charPosToLoc: %s is not a text member", memberRef.asString().c_str());
	debugC(5, kDebugLingoExec, "b_charPosToLoc(%s, %d) = %d, %d", memberRef.asString().c_str(), charNum.asInt(), loc.x, loc.y);
	g_lingo->push(Datum(loc));
}

void LB::b_linePosToLocV(int nargs) {
	// Distance in pixels from the top of a field member to the top of a line
	Datum lineNum = g_lingo->pop();
	Datum memberRef = g_lingo->pop();

	CastMember *member = g_director->getCurrentMovie()->getCastMember(memberRef.asMemberID());
	if (!member || member->_type != kCastText) {
		g_lingo->lingoError("b_linePosToLocV: %s is not a field", memberRef.asString().c_str());
		g_lingo->push(0);
		return;
	}

	g_lingo->push(((TextCastMember *)member)->linePosToLocV(lineNum.asInt()));
}

void LB::b_locToCharPos(int nargs) {
	Datum loc = g_lingo->pop();
	Datum memberRef = g_lingo->pop();

	CastMember *member = g_director->getCurrentMovie()->getCastMember(memberRef.asMemberID());
	if (!member || member->_type != kCastText) {
		g_lingo->lingoError("b_locToCharPos: %s is not a field", memberRef.asString().c_str());
		g_lingo->push(0);
		return;
	}

	g_lingo->push(((TextCastMember *)member)->getLocChar(loc.asPoint()));
}

void LB::b_locVToLinePos(int nargs) {
	Datum locV = g_lingo->pop();
	Datum memberRef = g_lingo->pop();

	CastMember *member = g_director->getCurrentMovie()->getCastMember(memberRef.asMemberID());
	if (!member || member->_type != kCastText) {
		g_lingo->lingoError("b_locVToLinePos: %s is not a field", memberRef.asString().c_str());
		g_lingo->push(0);
		return;
	}

	g_lingo->push(((TextCastMember *)member)->locVToLinePos(locV.asInt()));
}

static CastMember *popScrollMember(const char *caller, int &count) {
	count = g_lingo->pop().asInt();
	CastMemberID id = g_lingo->pop().asMemberID();
	CastMember *member = g_director->getCurrentMovie()->getCastMember(id);
	if (!member) {
		g_lingo->lingoError("%s: Could not resolve cast member %s", caller, id.asString().c_str());
	} else if (!member->hasField(kTheScrollTop)) {
		g_lingo->lingoError("%s: Expected cast member %s to be text, got %s", caller, id.asString().c_str(), castType2str(member->_type));
		return nullptr;
	}
	return member;
}

void LB::b_scrollByLine(int nargs) {
	ARGNUMCHECK(2);
	int count;
	if (CastMember *member = popScrollMember("b_scrollByLine", count))
		member->scrollByLine(count);
}

void LB::b_scrollByPage(int nargs) {
	ARGNUMCHECK(2);
	int count;
	if (CastMember *member = popScrollMember("b_scrollByPage", count))
		member->scrollByPage(count);
}

void LB::b_lineHeight(int nargs) {
	Datum lineNum = g_lingo->pop();
	Datum castRef = g_lingo->pop();

	if (castRef.type != CASTREF) {
		g_lingo->lingoError("Incorrect argument type for lineHeight");
		g_lingo->push(1);
        return;
	}

	CastMember *member = g_director->getCurrentMovie()->getCastMember(*castRef.u.cast);

	if (member->_type != kCastText) {
		g_lingo->lingoError("Incorrect member type for lineHeight");
		g_lingo->push(1);
		return;
	}

	// MacText::getLineHeigt() is zero-indexed, we are one-indexed
	int lineHeight = ((TextCastMember *)member)->getLineHeight(lineNum.u.i - 1);
	g_lingo->push(lineHeight);
}

void LB::b_numberofchars(int nargs) {
	Datum d = g_lingo->pop();
	Datum chunkRef = LC::lastChunk(kChunkChar, d);
	g_lingo->push(chunkRef.u.cref->startChunk);
}

void LB::b_numberofitems(int nargs) {
	Datum d = g_lingo->pop();
	Datum chunkRef = LC::lastChunk(kChunkItem, d);
	g_lingo->push(chunkRef.u.cref->startChunk);
}

void LB::b_numberoflines(int nargs) {
	Datum d = g_lingo->pop();
	Datum chunkRef = LC::lastChunk(kChunkLine, d);
	g_lingo->push(chunkRef.u.cref->startChunk);
}

void LB::b_numberofwords(int nargs) {
	Datum d = g_lingo->pop();
	Datum chunkRef = LC::lastChunk(kChunkWord, d);
	g_lingo->push(chunkRef.u.cref->startChunk);
}

// The track functions take a sprite or a cast member with a digital video
static DigitalVideoCastMember *getTrackVideo(const Datum &video, const char *func) {
	CastMember *member = nullptr;
	if (video.type == SPRITEREF) {
		Sprite *sprite = g_director->getCurrentMovie()->getScore()->getSpriteById(video.u.i);
		if (sprite)
			member = sprite->_cast;
	} else if (video.isCastRef()) {
		member = g_director->getCurrentMovie()->getCastMember(video.asMemberID());
	}
	if (!member || member->_type != kCastDigitalVideo) {
		g_lingo->lingoError("%s: not a digital video: %s", func, video.asString(true).c_str());
		return nullptr;
	}
	if (!member->isLoaded())
		member->load();
	return (DigitalVideoCastMember *)member;
}

void LB::b_trackCount(int nargs) {
	Datum whichVideo = g_lingo->pop();
	DigitalVideoCastMember *video = getTrackVideo(whichVideo, "trackCount");
	g_lingo->push(video ? video->getTrackCount() : 0);
}

// The tracks of a video are taken to fill the whole of it
void LB::b_trackStartTime(int nargs) {
	g_lingo->pop();	// track
	Datum whichVideo = g_lingo->pop();
	getTrackVideo(whichVideo, "trackStartTime");
	g_lingo->push(0);
}

void LB::b_trackStopTime(int nargs) {
	g_lingo->pop();	// track
	Datum whichVideo = g_lingo->pop();
	DigitalVideoCastMember *video = getTrackVideo(whichVideo, "trackStopTime");
	g_lingo->push(video ? (int)video->getMovieTotalTime() : 0);
}

void LB::b_trackType(int nargs) {
	int track = g_lingo->pop().asInt();
	Datum whichVideo = g_lingo->pop();
	DigitalVideoCastMember *video = getTrackVideo(whichVideo, "trackType");
	// #text and #music are possible too, but the decoders skip such tracks
	Datum result(video && video->isSoundTrack(track) ? "sound" : "video");
	result.type = SYMBOL;
	g_lingo->push(result);
}

void LB::b_pointInHyperlink(int nargs) {
	Datum point = g_lingo->pop();
	Datum whichSprite = g_lingo->pop();
	Score *score = g_director->getCurrentMovie()->getScore();
	Channel *channel = score->getChannelById(whichSprite.type == SPRITEREF ? whichSprite.u.i : whichSprite.asInt());
	if (point.type != POINT || !channel || !channel->_sprite || !channel->_sprite->_cast) {
		g_lingo->push(Datum(0));
		return;
	}
	Common::Point pos(point.u.farr->arr[0].asInt(), point.u.farr->arr[1].asInt());
	g_lingo->push(Datum(channel->_sprite->_cast->getHyperlinkAt(channel, pos).empty() ? 0 : 1));
}

// Sends a message to the behaviours of a sprite, as sendSprite does
void LB::sendSpriteMessage(uint16 spriteNum, const Common::String &msgName, const Common::Array<Datum> &args) {
	g_lingo->push(Datum((int)spriteNum));
	g_lingo->push(Datum(Common::String(msgName)));
	for (uint i = 0; i < args.size(); i++)
		g_lingo->push(args[i]);
	g_lingo->push(Datum(0));
	b_sendSprite(2 + args.size());
}

void LB::b_trackEnabled(int nargs) {
	Datum whichTrack = g_lingo->pop();
	Datum whichSprite = g_lingo->pop();
	TYPECHECK(whichSprite, SPRITEREF);

	Score *score = g_director->getCurrentMovie()->getScore();
	Sprite *sprite = score->getSpriteById(whichSprite.u.i);
	if (!sprite) {
		g_lingo->push(0);
		g_lingo->lingoError("b_trackEnabled: invalid sprite reference received");
		return;
	}
	if (!sprite->_cast || (sprite->_cast->_type != kCastDigitalVideo)) {
		g_lingo->push(0);
		g_lingo->lingoError("b_trackEnabled: non-digital-video sprite reference received");
		return;
	}

	g_lingo->push(((DigitalVideoCastMember *)(sprite->_cast))->getTrackEnabled(whichTrack.asInt()));
}

void LB::b_setTrackEnabled(int nargs) {
	Datum trueOrFalse = g_lingo->pop();
	Datum whichTrack = g_lingo->pop();
	Datum whichSprite = g_lingo->pop();
	TYPECHECK(whichSprite, SPRITEREF);

	Score *score = g_director->getCurrentMovie()->getScore();
	Sprite *sprite = score->getSpriteById(whichSprite.u.i);
	if (!sprite) {
		g_lingo->lingoError("b_setTrackEnabled: invalid sprite reference received");
		return;
	}
	if (!sprite->_cast || (sprite->_cast->_type != kCastDigitalVideo)) {
		g_lingo->lingoError("b_setTrackEnabled: non-digital-video sprite reference received");
		return;
	}

	((DigitalVideoCastMember *)(sprite->_cast))->setTrackEnabled(whichTrack.asInt(), trueOrFalse.asInt());
}

void LB::b_scummvmassert(int nargs) {
	Datum line = g_lingo->pop();
	Datum d = g_lingo->pop();

	if (d.asInt() == 0) {
		warning("BUILDBOT: LB::b_scummvmassert: is false at line %d", line.asInt());
	}
	if (debugChannelSet(-1, kDebugLingoStrict)) {
		assert(d.asInt() != 0);
	}
}

void LB::b_scummvmassertequal(int nargs) {
	Datum line = g_lingo->pop();
	Datum d2 = g_lingo->pop();
	Datum d1 = g_lingo->pop();

	int result;

	if (d1.type == ARRAY && d2.type == ARRAY) {
		result = LC::eqData(d1, d2).u.i;
	} else if (d1.type == PARRAY && d2.type == PARRAY) {
		result = LC::eqData(d1, d2).u.i;
	} else if (d1.type == FLOAT && d2.type == FLOAT) {
		// Use tolerance
		result = (ABS(d1.asFloat() - d2.asFloat()) < 0.000001) ? 1 : 0;
	} else {
		result = (d1 == d2);
	}

	if (!result) {
		warning("BUILDBOT: LB::b_scummvmassertequal: %s is not equal %s at line %d", formatStringForDump(d1.asString()).c_str(), formatStringForDump(d2.asString()).c_str(), line.asInt());
	}
	if (debugChannelSet(-1, kDebugLingoStrict)) {
		assert(result == 1);
	}
}

void LB::b_scummvmNoFatalError(int nargs) {
	Datum flag = g_lingo->pop();

	g_director->_noFatalLingoError = (flag.asInt() != 0);

	debug("> scummvmNoFatalEror is set to %d", g_director->_noFatalLingoError);
}

void LB::b_getVolumes(int nargs) {
	// Right now, only "Journeyman Project 2: Buried in Time" is known to check
	// for its volume name.
	Datum d;
	d.type = ARRAY;
	d.u.farr = new FArray;
	d.u.farr->arr.push_back(Datum("Buried in Time\252 1"));

	g_lingo->push(d);
}

// Partly a stub: updateFrame and the other recording commands don't change
// the score yet. A recording session only stops jumps from rebuilding the
// frame, so the sprites Lingo sets up stay in place.
static void setScoreRecording(bool recording) {
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie ? movie->getScore() : nullptr;
	if (score)
		score->_recording = recording;
}

void LB::b_beginRecording(int nargs) {
	g_lingo->printSTUBWithArglist("b_beginRecording", nargs);
	g_lingo->dropStack(nargs);
	setScoreRecording(true);
}

void LB::b_endRecording(int nargs) {
	g_lingo->printSTUBWithArglist("b_endRecording", nargs);
	g_lingo->dropStack(nargs);
	setScoreRecording(false);
}

// Shockwave D6
void LB::b_externalParamCount(int nargs) {
	g_lingo->printSTUBWithArglist("b_externalParamCount", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void LB::b_externalParamName(int nargs) {
	g_lingo->printSTUBWithArglist("b_externalParamName", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void LB::b_externalParamValue(int nargs) {
	g_lingo->printSTUBWithArglist("b_externalParamValue", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void LB::b_frameReady(int nargs) {
	g_lingo->printSTUBWithArglist("b_frameReady", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void LB::b_getPref(int nargs) {
	g_lingo->printSTUBWithArglist("b_getPref", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void LB::b_netPresent(int nargs) {
	// Once NETLINGO.X32 is implmemented, this should return 1
	g_lingo->printSTUBWithArglist("b_netPresent", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

} // End of namespace Director
