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

#include "common/macresman.h"
#include "common/savefile.h"
#include "common/system.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/h/henry10.h"

/**************************************************
 *
 * USED IN:
 * Frankenstein: Through the Eyes of the Monster (Mac demo)
 *
 **************************************************/

/*
-- Henry, Version 1.0, May 10, 1994 by Peter Young
--Henry
IS     mNew
X      mDispose
SIII   mUserHitMouse
XSSS   mStartNewPosition
XSS    mStartNewPositionSubView
S      mCommittNewPosition
S      mDoLeftTurn
S      mDoRightTurn
SII    mCheckCursor
S      mGetCurrentPosition
S      mGetRoomList
S      mGetCameraList
S      mGetViewList
S      mGetVariableList
SI     mGetItemList
S      mGetPreLoadList
S      mGetMouseActionList
S      mGetEntryActions
S      mPeekEntryActions
S      mGetExitActions
SS     mGetTimerActionsForTimer
SS     mSaveGameState
SS     mLoadGameState
IS     mGetStateVariable
XSI    mSetStateVariable
XSI    mStartTimer
XS     mAbortTimer
S      mCheckTimers
XS     mDropItem
XS     mPutItemInHand
XS     mPutItemInEnvironment
XS     mPutItemInBag
SS     mGetItemLocation
S      mHandContents
I      mGetMemoryUsed
 */

namespace Director {

namespace Henry10Internal {

// Translated from a disassembly of the 68k XCOD

enum {
	kRespConditionSet = 0x12,
	kRespPicture = 0x15,
	kRespItemContainer = 0x16,
	kRespMove = 0x36,
	kRespCloseUp = 0x37,
	kRespVideo = 0x39,
	kRespAudio = 0x3a,
	kRespHandler = 0x3b,
	kRespTimer = 0x3d,
	kRespSetVariable = 0x3e,
};

enum {
	kModeNone = 0x00,
	kModeOn = 0x0c,
	kModeLooping = 0x17,
	kModeOnFront = 0x18,
	kModeOff = 0x19,
	kModeOn2 = 0x1a,
};

enum {
	kItemInBag = 1,
	kItemInHand = 2,
	kItemInEnvironment = 3,
};

// Offsets of the action lists in an ActionSet
enum {
	kActEntry = 0x0,
	kActExit = 0x8,
	kActMouseUp = 0x10,
	kActMouseDown = 0x18,
	kActRollOver = 0x20,
	kActTimer = 0x28,
};

enum HNodeKind {
	kNodePlain,
	kNodeRoom,
	kNodeCamera,
	kNodeView,
	kNodeAction,
	kNodeConditionSet,
	kNodeResponse,
	kNodeTimer,
};

static const uint kPositionSize = 0x2e;

int16 HNode::s16(uint off) const {
	return off + 2 <= raw.size() ? (int16)READ_BE_UINT16(&raw[off]) : 0;
}

int32 HNode::s32(uint off) const {
	return off + 4 <= raw.size() ? (int32)READ_BE_UINT32(&raw[off]) : 0;
}

void HNode::setS32(uint off, int32 value) {
	if (off + 4 <= raw.size())
		WRITE_BE_UINT32(&raw[off], (uint32)value);
}

Common::String HNode::str(uint off, uint maxLen) const {
	Common::String result;
	for (uint i = off; i < raw.size() && i < off + maxLen && raw[i]; i++)
		result += (char)raw[i];
	return result;
}

Common::Array<HNode> &HNode::list(uint16 off) {
	for (auto &it : lists) {
		if (it.off == off)
			return it.els;
	}
	// The list is empty: it was not read
	lists.push_back(List());
	lists.back().off = off;
	return lists.back().els;
}

static Common::String readCStr(const byte *data, uint maxLen) {
	Common::String result;
	for (uint i = 0; i < maxLen && data[i]; i++)
		result += (char)data[i];
	return result;
}

static void writeCStr(byte *data, const Common::String &s, uint maxLen) {
	memset(data, 0, maxLen);
	memcpy(data, s.c_str(), MIN<uint>(s.size(), maxLen - 1));
}

void Position::read(const byte *data) {
	level = (int16)READ_BE_UINT16(data);
	room = (int16)READ_BE_UINT16(data + 2);
	camera = (int16)READ_BE_UINT16(data + 4);
	view = (int16)READ_BE_UINT16(data + 6);
	subView = (int16)READ_BE_UINT16(data + 8);
	roomName = readCStr(data + 0xa, 9);
	cameraName = readCStr(data + 0x13, 9);
	viewName = readCStr(data + 0x1c, 9);
	subViewName = readCStr(data + 0x25, 9);
}

void Position::write(byte *data) const {
	WRITE_BE_UINT16(data, level);
	WRITE_BE_UINT16(data + 2, room);
	WRITE_BE_UINT16(data + 4, camera);
	WRITE_BE_UINT16(data + 6, view);
	WRITE_BE_UINT16(data + 8, subView);
	writeCStr(data + 0xa, roomName, 9);
	writeCStr(data + 0x13, cameraName, 9);
	writeCStr(data + 0x1c, viewName, 9);
	writeCStr(data + 0x25, subViewName, 9);
}

// Reading and writing the lists

static bool readNode(Common::SeekableReadStream *stream, HNode &node, HNodeKind kind);

static bool readList(Common::SeekableReadStream *stream, HNode &parent, uint16 off, HNodeKind kind) {
	int16 count = parent.s16(off);
	int16 elSize = parent.s16(off + 2);
	if (count <= 0)
		return true;
	if (elSize <= 0)
		return false;
	List list;
	list.off = off;
	for (int i = 0; i < count; i++) {
		HNode el;
		el.raw.resize(elSize);
		if (stream->read(el.raw.data(), elSize) != (uint32)elSize)
			return false;
		list.els.push_back(el);
	}
	for (auto &el : list.els) {
		if (!readNode(stream, el, kind))
			return false;
	}
	parent.lists.push_back(list);
	return true;
}

static bool readActionSet(Common::SeekableReadStream *stream, HNode &parent, uint ptrOff) {
	if (parent.s32(ptrOff) == 0)
		return true;
	Common::SharedPtr<HNode> set(new HNode());
	set->raw.resize(0x30);
	if (stream->read(set->raw.data(), 0x30) != 0x30)
		return false;
	parent.inner = set;
	static const uint16 order[] = { kActMouseUp, kActMouseDown, kActRollOver, kActEntry, kActExit, kActTimer };
	for (auto off : order) {
		if (!readList(stream, *set, off, kNodeAction))
			return false;
	}
	return true;
}

static bool readNode(Common::SeekableReadStream *stream, HNode &node, HNodeKind kind) {
	switch (kind) {
	case kNodeRoom:
		return readList(stream, node, 0xc, kNodeCamera) &&
			readList(stream, node, 0x14, kNodeView) &&
			readActionSet(stream, node, 0x1c);
	case kNodeCamera:
		return readList(stream, node, 0xa, kNodeView) &&
			readActionSet(stream, node, 0x12);
	case kNodeView:
		return readActionSet(stream, node, 0x12);
	case kNodeAction:
		return readList(stream, node, 0, kNodeConditionSet);
	case kNodeConditionSet:
		return readList(stream, node, 0, kNodePlain) &&
			readList(stream, node, 8, kNodeResponse) &&
			readList(stream, node, 0x10, kNodeResponse);
	case kNodeResponse:
		if (node.u8(0) == kRespConditionSet && node.raw.size() >= 2 + 0x18) {
			Common::SharedPtr<HNode> set(new HNode());
			set->raw = Common::Array<byte>(&node.raw[2], 0x18);
			node.inner = set;
			node.innerInline = true;
			return readNode(stream, *set, kNodeConditionSet);
		}
		return true;
	case kNodeTimer:
		return readList(stream, node, 0x14, kNodeResponse);
	default:
		return true;
	}
}

static void writeNodeLists(Common::WriteStream *stream, const HNode &node) {
	for (auto &list : node.lists) {
		for (auto &el : list.els)
			stream->write(el.raw.data(), el.raw.size());
		for (auto &el : list.els)
			writeNodeLists(stream, el);
	}
	if (node.inner) {
		if (!node.innerInline)
			stream->write(node.inner->raw.data(), node.inner->raw.size());
		writeNodeLists(stream, *node.inner);
	}
}

static Common::SeekableReadStream *openFile(const Common::String &rawPath) {
	Common::Path path = findPath(rawPath);
	if (path.empty())
		return nullptr;
	return Common::MacResManager::openFileOrDataFork(path);
}

// Files

static bool readLevel(State &state, int level) {
	Common::String rawPath = state.prefix + Common::String::format("LVL%d", level);
	Common::SeekableReadStream *stream = openFile(rawPath);
	if (!stream) {
		warning("Henry10: couldn't open level file %s", rawPath.c_str());
		return false;
	}
	HNode node;
	node.raw = Common::Array<byte>(&state.game[0x116], 8);
	bool ok = readList(stream, node, 0, kNodeRoom);
	delete stream;
	if (!ok) {
		warning("Henry10: invalid level file %s", rawPath.c_str());
		return false;
	}
	state.level = node;
	state.loadedLevel = level;
	int16 levelCount = (int16)READ_BE_UINT16(&state.game[0x10a]);
	for (int i = 1; i <= levelCount && 0x10c + i < 0x116; i++)
		state.game[0x10c + i] = 0;
	if (0x10c + level < 0x116)
		state.game[0x10c + level] = 1;
	return true;
}

static bool readGameState(State &state, Common::SeekableReadStream *stream) {
	byte head[2 * kPositionSize + 0x18];
	if (stream->read(head, sizeof(head)) != sizeof(head))
		return false;
	HNode vars;
	vars.raw = Common::Array<byte>(&head[2 * kPositionSize], 0x18);
	if (!readList(stream, vars, 0, kNodePlain) ||
			!readList(stream, vars, 8, kNodePlain) ||
			!readList(stream, vars, 0x10, kNodeTimer))
		return false;
	state.cur.read(head);
	state.prev.read(head + kPositionSize);
	state.vars = vars;
	return true;
}

static bool writeGameState(State &state, Common::WriteStream *stream) {
	byte head[2 * kPositionSize];
	state.cur.write(head);
	state.prev.write(head + kPositionSize);
	stream->write(head, sizeof(head));
	stream->write(state.vars.raw.data(), state.vars.raw.size());
	writeNodeLists(stream, state.vars);
	return !stream->err();
}

static bool readStateTable(State &state, const Common::String &prefix) {
	Common::SeekableReadStream *stream = openFile(prefix + "Game");
	if (!stream) {
		warning("Henry10: couldn't open %sGame", prefix.c_str());
		return false;
	}
	state.game.resize(0x170);
	bool ok = stream->read(state.game.data(), 0x170) == 0x170;
	delete stream;
	if (!ok)
		return false;
	state.prefix = prefix;
	state.hand = -1;
	state.rollOverIndex = (int16)READ_BE_UINT16(&state.game[0x154]);
	state.lastRollOver.read(&state.game[0x126]);

	stream = openFile(prefix + "State");
	if (!stream) {
		warning("Henry10: couldn't open %sState", prefix.c_str());
		return false;
	}
	ok = readGameState(state, stream);
	delete stream;
	if (!ok)
		return false;
	readLevel(state, state.cur.level);
	return true;
}

// Lookups

static Common::Array<HNode> &rooms(State &state) { return state.level.list(0); }
static Common::Array<HNode> &stateVars(State &state) { return state.vars.list(0); }
static Common::Array<HNode> &items(State &state) { return state.vars.list(8); }
static Common::Array<HNode> &timers(State &state) { return state.vars.list(0x10); }

static HNode *getEl(Common::Array<HNode> &list, int idx) {
	if (idx < 0 || idx >= (int)list.size())
		return nullptr;
	return &list[idx];
}

static int findEl(Common::Array<HNode> &list, const Common::String &name, uint maxLen, uint off = 0) {
	for (uint i = 0; i < list.size(); i++) {
		if (list[i].str(off, maxLen) == name)
			return i;
	}
	return -1;
}

static HNode *getRoom(State &state, int idx) { return getEl(rooms(state), idx); }
static HNode *getCamera(HNode *room, int idx) { return room ? getEl(room->list(0xc), idx) : nullptr; }
static HNode *getView(HNode *camera, int idx) { return camera ? getEl(camera->list(0xa), idx) : nullptr; }
static HNode *getSubView(HNode *room, int idx) { return room ? getEl(room->list(0x14), idx) : nullptr; }
static HNode *actionSet(HNode *node) { return node ? node->inner.get() : nullptr; }

static HNode *curRoom(State &state) { return getRoom(state, state.cur.room); }
static HNode *curCamera(State &state) { return getCamera(curRoom(state), state.cur.camera); }
static HNode *curView(State &state) { return getView(curCamera(state), state.cur.view); }
static HNode *curSubView(State &state) { return getSubView(curRoom(state), state.cur.subView); }

static HNode *findVar(State &state, const Common::String &name) {
	int idx = findEl(stateVars(state), name, 10);
	return idx < 0 ? nullptr : &stateVars(state)[idx];
}

static int findItem(State &state, const Common::String &name) {
	return findEl(items(state), name, 9, 2);
}

static HNode *findTimer(State &state, const Common::String &name) {
	int idx = findEl(timers(state), name, 10);
	return idx < 0 ? nullptr : &timers(state)[idx];
}

static int32 getVar(State &state, const Common::String &name) {
	HNode *var = findVar(state, name);
	return var ? var->s32(10) : -1;
}

static void setVar(State &state, const Common::String &name, int32 value) {
	HNode *var = findVar(state, name);
	if (var)
		var->setS32(10, value);
}

static int16 viewCount(HNode *camera) { return camera ? camera->s16(0xa) : 0; }

// Positions

static bool loadRoom(State &state, HNode *room) {
	int level = room->s16(0xa);
	if (level >= 0 && 0x10c + level < 0x116 && state.game[0x10c + level] == 0)
		return readLevel(state, level);
	return true;
}

static bool setRoom(State &state, const Common::String &name) {
	int idx = findEl(rooms(state), name, 10);
	if (idx < 0)
		return false;
	loadRoom(state, &rooms(state)[idx]);
	HNode *room = getRoom(state, idx);
	if (!room)
		return false;
	state.cur.room = idx;
	state.cur.level = room->s16(0xa);
	state.cur.roomName = name;
	return true;
}

static bool setCamera(State &state, const Common::String &name) {
	HNode *room = curRoom(state);
	if (!room)
		return false;
	int idx = findEl(room->list(0xc), name, 10);
	if (idx < 0)
		return false;
	state.cur.camera = idx;
	state.cur.cameraName = name;
	return true;
}

static bool setView(State &state, const Common::String &name) {
	HNode *camera = curCamera(state);
	if (!camera)
		return false;
	int idx = findEl(camera->list(0xa), name, 9);
	if (idx < 0)
		return false;
	state.cur.view = idx;
	state.cur.viewName = name;
	return true;
}

static bool setSubView(State &state, const Common::String &name) {
	if (name.empty()) {
		state.cur.subView = -1;
		state.cur.subViewName.clear();
		return true;
	}
	HNode *room = curRoom(state);
	if (!room)
		return false;
	int idx = findEl(room->list(0x14), name, 9);
	if (idx < 0)
		return false;
	state.cur.subView = idx;
	state.cur.subViewName = name;
	return true;
}

static void startNewPosition(State &state, const Common::String &room, const Common::String &camera, const Common::String &view, const Common::String &subView) {
	state.prev = state.cur;
	state.cur.level = state.cur.room = state.cur.camera = state.cur.view = state.cur.subView = -1;
	state.cur.roomName = room;
	state.cur.cameraName = camera;
	state.cur.viewName = view;
	state.cur.subViewName = subView;
}

static Common::String committNewPosition(State &state) {
	if (!setRoom(state, state.cur.roomName))
		return "";
	if (state.cur.subViewName.empty()) {
		if (!setCamera(state, state.cur.cameraName) || !setView(state, state.cur.viewName))
			return "";
		return curView(state)->str(9, 9) + (viewCount(curCamera(state)) > 1 ? " CanTurn" : " CantTurn");
	}
	if (!setSubView(state, state.cur.subViewName))
		return "";
	return curSubView(state)->str(9, 9);
}

static Common::String doTurn(State &state, int dir) {
	if (state.cur.view == -1 || state.cur.camera == -1 || state.cur.room == -1)
		return "";
	HNode *camera = curCamera(state);
	int count = viewCount(camera);
	if (!camera || count <= 0)
		return "";
	state.prev = state.cur;
	int view = state.cur.view + dir;
	if (view >= count)
		view = 0;
	else if (view < 0)
		view = count - 1;
	state.cur.view = view;
	HNode *node = curView(state);
	if (!node)
		return "";
	state.cur.viewName = node->str(0, 9);
	return node->str(0, 9) + " " + node->str(9, 9);
}

// Items

static bool isItemAtLocation(State &state, HNode &item) {
	if (item.u8(0x14) != kItemInEnvironment || item.s16(0x18) != state.cur.room)
		return false;
	if (item.s16(0x1e) == -1)
		return item.s16(0x1a) == state.cur.camera && item.s16(0x1c) == state.cur.view;
	return item.s16(0x1e) == state.cur.subView;
}

static void playerTakesItem(State &state, int idx) {
	items(state)[idx].setU8(0x14, kItemInHand);
	state.hand = idx;
}

static void playerDropsItem(State &state, int idx) {
	items(state)[idx].setU8(0x14, kItemInEnvironment);
	state.hand = -1;
}

static void playerPlacesItem(State &state, int idx) {
	HNode &item = items(state)[idx];
	item.setU8(0x14, kItemInEnvironment);
	if (item.raw.size() >= 0x16 + kPositionSize)
		state.cur.write(&item.raw[0x16]);
	state.hand = -1;
}

static void playerBagsItem(State &state, int idx) {
	items(state)[idx].setU8(0x14, kItemInBag);
	state.hand = -1;
}

static Common::String itemTypeToStr(HNode &item) {
	switch (item.u8(0)) {
	case 0x15:
		return "  Picture  " + item.str(0xb, 9);
	case '$':
		return "  Cursor " + item.str(0xb, 9);
	default:
		return "  BadItemType  None ";
	}
}

static Common::String itemKindToStr(byte kind) {
	switch (kind) {
	case 0x1f:
		return " CantTake ";
	case 0x20:
		return " CanBag ";
	case 0x21:
		return " CanMove ";
	default:
		return "";
	}
}

// Conditions and responses

static bool isComparisonMet(State &state, HNode &cmp) {
	Common::String name = cmp.str(0, 10);
	int32 value = cmp.s32(0xa);
	int16 op = cmp.s16(0xe);
	if (op == 0x34 || op == 0x35) {
		int idx = findItem(state, name);
		bool there = idx >= 0 && isItemAtLocation(state, items(state)[idx]);
		return op == 0x34 ? there : !there;
	}
	if (op == 0x33) {
		int idx = findItem(state, name);
		return idx >= 0 && items(state)[idx].u8(0x14) == kItemInHand;
	}
	int32 var = getVar(state, name);
	switch (op) {
	case 0:
		return true;
	case 0x2a:
		return var == value;
	case 0x2b:
		return var < value;
	case 0x2c:
		return var <= value;
	case 0x2d:
		return var > value;
	case 0x2e:
		return var >= value;
	case 0x2f:
		return var != value;
	default:
		return false;
	}
}

static void addResponseList(State &state, bool peek, Common::Array<HNode> &responses, Common::String &out);

static void addConditionSet(State &state, bool peek, HNode &set, Common::String &out) {
	Common::Array<HNode> &cmps = set.list(0);
	bool met = true;
	if (!cmps.empty()) {
		met = isComparisonMet(state, cmps[0]);
		byte join = cmps[0].u8(0x10);
		for (uint i = 1; i < cmps.size(); i++) {
			bool r = isComparisonMet(state, cmps[i]);
			if (join == 0x1b)
				met = met && r;
			else if (join == 0x1c)
				met = met || r;
			join = cmps[i].u8(0x10);
		}
	}
	if (met)
		addResponseList(state, peek, set.list(8), out);
	else if (!set.list(0x10).empty())
		addResponseList(state, peek, set.list(0x10), out);
}

static void addAction(State &state, bool peek, HNode &action, Common::String &out) {
	for (auto &set : action.list(0))
		addConditionSet(state, peek, set, out);
}

static void addActions(State &state, bool peek, HNode *node, uint16 off, Common::String &out) {
	HNode *set = actionSet(node);
	if (!set)
		return;
	for (auto &action : set->list(off))
		addAction(state, peek, action, out);
}

// A media response in OnlyOnce mode plays once: the variable named
// after the file remembers that it played
static bool checkActionForOnlyOnce(State &state, bool peek, byte mode, const Common::String &name) {
	if (mode != kModeOn)
		return true;
	HNode *var = findVar(state, name);
	if (!var)
		return true;
	if (var->s32(10) == 1)
		return false;
	if (!peek)
		var->setS32(10, 1);
	return true;
}

static const char *mediaMode(byte mode, bool padded, bool picture) {
	switch (mode) {
	case kModeNone:
		return padded ? "NoMode  " : "NoMode";
	case kModeOn:
	case kModeOn2:
		return padded ? "On " : "On";
	case kModeLooping:
		return padded ? "Looping  " : "Looping";
	case kModeOnFront:
		return picture ? "OnFront" : "";
	case kModeOff:
		return padded ? "Off  " : "Off";
	default:
		return "";
	}
}

static Common::String num(int value) {
	return Common::String::format("%d", value);
}

static void addResponse(State &state, bool peek, HNode &resp, Common::String &out) {
	const uint p = 2;
	byte type = resp.u8(0);
	Common::String name = resp.str(p, 9);
	byte mode = resp.u8(p + 9);
	switch (type) {
	case kRespConditionSet:
		if (resp.inner)
			addConditionSet(state, peek, *resp.inner, out);
		break;
	case kRespItemContainer: {
		int idx = findItem(state, name);
		if (idx < 0) {
			out += "No Such Item for Item Container Action: " + name + "\r";
			break;
		}
		HNode &item = items(state)[idx];
		bool atLocation = isItemAtLocation(state, item);
		bool inHand = item.u8(0x14) == kItemInHand;
		if (!atLocation && !inHand) {
			out += "Item not in hand or location: " + name + "\r";
			break;
		}
		out += "ItemContainer   " + name + "   " + num(resp.s16(p + 0xc)) + " " + num(resp.s16(p + 0xa));
		if (atLocation && state.hand == -1) {
			if (!peek)
				playerTakesItem(state, idx);
			out += "  Present ";
		} else if (inHand) {
			if (!peek)
				playerPlacesItem(state, idx);
			out += "  InHand ";
		} else {
			out += "  NotPresent ";
		}
		out += itemTypeToStr(item);
		out += itemKindToStr(item.u8(1));
		out += resp.str(p + 0xe);
		out += "\r";
		break;
	}
	case kRespMove:
		out += "Move   " + name + "   " + resp.str(p + 9, 9) + "   " + resp.str(p + 0x12) + "   \r";
		break;
	case kRespCloseUp:
		out += "CloseUp   " + name + "   " + resp.str(p + 9, 9) + "   \r";
		break;
	case kRespAudio:
		if (!checkActionForOnlyOnce(state, peek, mode, name))
			break;
		out += "Audio ";
		out += mediaMode(mode, true, false);
		out += resp.u8(p + 0xa) == 0x22 ? "Synch  " : "ASynch  ";
		out += name + "\r";
		break;
	case kRespVideo:
		if (!checkActionForOnlyOnce(state, peek, mode, name))
			break;
		out += "Video  ";
		out += mediaMode(mode, false, false);
		out += "   ";
		if (mode != kModeOff) {
			out += num(resp.s16(p + 0xc)) + " " + num(resp.s16(p + 0xa)) + "   ";
			out += resp.u8(p + 0xe) == 0x22 ? "Synch  " : "ASynch  ";
			out += resp.u8(p + 0xf) ? "DirectToStage  " : "Cached  ";
			out += resp.u8(p + 0x10) ? "PlayEveryFrame " : "PlayDropFrame ";
			byte rate = resp.u8(p + 0x11);
			if (rate == 0xfe)
				out += "PlayAtMoviesRate ";
			else if (rate == 0xff)
				out += "PlayAsFastAsPossible ";
			else
				out += num((int8)rate) + "  ";
		}
		out += name + "\r";
		break;
	case kRespPicture:
		if (!checkActionForOnlyOnce(state, peek, mode, name))
			break;
		out += "Picture  ";
		out += mediaMode(mode, false, true);
		out += "   ";
		if (mode != kModeOff)
			out += num(resp.s16(p + 0xc)) + " " + num(resp.s16(p + 0xa)) + "   ";
		out += name + "\r";
		break;
	case kRespHandler:
		out += "Handler   " + name + "   " + resp.str(p + 9) + "\r";
		break;
	case kRespTimer:
		out += "Timer   " + name + "   " + resp.str(p + 9) + "\r";
		break;
	case kRespSetVariable: {
		bool immediate = mode == 0;
		out += "SetVariable   ";
		out += immediate ? "Immediate    " : "Deferred    ";
		out += name + "   ";
		// The original writes through a null pointer when the
		// variable is missing
		HNode *var = findVar(state, name);
		bool apply = immediate && !peek && var;
		switch (resp.u8(p + 0xa)) {
		case 0x2a:
			out += num(resp.s32(p + 0xc));
			if (apply)
				var->setS32(10, resp.s32(p + 0xc));
			break;
		case 0x31:
			if (apply)
				var->setS32(10, var->s32(10) + 1);
			out += "Increment";
			break;
		case 0x32:
			if (apply)
				var->setS32(10, var->s32(10) - 1);
			out += "Decrement";
			break;
		case 0x30:
			if (apply)
				var->setS32(10, var->s32(10) == 0 ? 1 : 0);
			out += "Not";
			break;
		default:
			break;
		}
		out += "\r";
		break;
	}
	default:
		break;
	}
}

static void addResponseList(State &state, bool peek, Common::Array<HNode> &responses, Common::String &out) {
	// Responses can change the lists they live in only through raw
	// bytes, so iterating by index is safe
	for (uint i = 0; i < responses.size(); i++)
		addResponse(state, peek, responses[i], out);
}

static void stripLast(Common::String &s) {
	if (!s.empty())
		s.deleteLastChar();
}

// Actions

static Common::String getEntryActions(State &state, bool peek) {
	Common::String out;
	HNode *room = curRoom(state);
	HNode *camera = curCamera(state);
	bool roomChanged = false;
	if (state.prev.room != state.cur.room) {
		addActions(state, peek, room, kActEntry, out);
		roomChanged = true;
	}
	if (state.cur.subView == -1) {
		if (state.prev.camera != state.cur.camera || roomChanged)
			addActions(state, peek, camera, kActEntry, out);
		addActions(state, peek, curView(state), kActEntry, out);
	} else {
		addActions(state, peek, curSubView(state), kActEntry, out);
	}
	stripLast(out);
	return out;
}

static Common::String getExitActions(State &state) {
	Common::String out;
	HNode *room = getRoom(state, state.prev.room);
	if (!room)
		return out;
	bool roomChanged = false;
	if (state.prev.roomName != state.cur.roomName) {
		addActions(state, false, room, kActExit, out);
		roomChanged = true;
	}
	if (state.prev.subViewName.empty()) {
		HNode *camera = getCamera(room, state.prev.camera);
		if (!camera) {
			out += "Bad Camera";
		} else {
			if (roomChanged || state.prev.cameraName != state.cur.cameraName)
				addActions(state, false, camera, kActExit, out);
			HNode *view = getView(camera, state.prev.view);
			if (!view)
				out += "Bad View";
			else
				addActions(state, false, view, kActExit, out);
		}
	} else {
		HNode *subView = getSubView(room, state.prev.subView);
		if (subView)
			addActions(state, false, subView, kActExit, out);
	}
	stripLast(out);
	return out;
}

static void addTimerActions(State &state, HNode *node, const Common::String &name, Common::String &out) {
	HNode *set = actionSet(node);
	if (!set)
		return;
	for (auto &action : set->list(kActTimer)) {
		if (action.str(0xa) == name)
			addAction(state, false, action, out);
	}
}

static Common::String getTimerActionsForTimer(State &state, const Common::String &name) {
	Common::String out;
	addTimerActions(state, curRoom(state), name, out);
	if (state.cur.subView == -1) {
		addTimerActions(state, curCamera(state), name, out);
		addTimerActions(state, curView(state), name, out);
	} else {
		addTimerActions(state, curSubView(state), name, out);
	}
	stripLast(out);
	return out;
}

static int32 ticks() {
	return g_director->getMacTicks();
}

static bool timerExpired(HNode &timer, int32 now) {
	return timer.u8(0x12) == 1 && now > timer.s32(0xa) + timer.s32(0xe);
}

static Common::String checkTimers(State &state) {
	Common::String out;
	int32 now = ticks();
	for (auto &timer : timers(state)) {
		if (!timerExpired(timer, now))
			continue;
		out = "Timer " + timer.str(0, 10) + "  ";
		addResponseList(state, false, timer.list(0x14), out);
	}
	for (auto &timer : timers(state)) {
		if (timerExpired(timer, now))
			timer.setU8(0x12, 0);
	}
	return out;
}

// Mac PtInRect: the right and bottom edges are outside
static bool ptInRect(HNode &action, int h, int v) {
	int16 top = action.s16(0xa), left = action.s16(0xc), bottom = action.s16(0xe), right = action.s16(0x10);
	return h >= left && h < right && v >= top && v < bottom;
}

static bool rectIsZero(HNode &action) {
	return action.s32(0xa) == 0 && action.s32(0xe) == 0;
}

static Common::String getMouseResponse(State &state, int h, int v, bool isMouseUp) {
	Common::String out;
	HNode *set = actionSet(curView(state));
	if (!set)
		return out;
	for (auto &action : set->list(isMouseUp ? kActMouseUp : kActMouseDown)) {
		if (ptInRect(action, h, v) || rectIsZero(action))
			addAction(state, false, action, out);
	}
	return out;
}

static Common::String checkCursor(State &state, int h, int v) {
	HNode *hand = getEl(items(state), state.hand);
	if (hand && hand->u8(0) == '$')
		return hand->str(0xb, 9);
	Common::String out;
	HNode *set = actionSet(curView(state));
	if (!set)
		return out;
	Common::Array<HNode> &rollOvers = set->list(kActRollOver);
	for (uint i = 0; i < rollOvers.size(); i++) {
		if (!ptInRect(rollOvers[i], h, v))
			continue;
		// The original also compares the position of the last
		// rollover with the current one, which always matches
		if ((int)i == state.rollOverIndex)
			out = "Same";
		else
			addAction(state, false, rollOvers[i], out);
		state.lastRollOver = state.cur;
		state.rollOverIndex = i;
		return out;
	}
	for (auto &action : set->list(kActMouseUp)) {
		if (ptInRect(action, h, v))
			out = "Cursor " + action.str(0x12, 10);
	}
	return out;
}

// Lists

static Common::String getCurrentPosition(State &state) {
	Common::String out;
	HNode *room = curRoom(state);
	out += room ? state.cur.roomName : "NoRoom";
	out += " ";
	if (state.cur.subView == -1) {
		HNode *camera = curCamera(state);
		out += camera ? state.cur.cameraName : "NoCamera";
		out += " ";
		HNode *view = curView(state);
		if (view)
			out += state.cur.viewName + " " + view->str(9, 9) + " " + (viewCount(camera) >= 2 ? "CanTurn" : "CantTurn");
		else
			out += "NoView";
	} else {
		HNode *subView = curSubView(state);
		out += state.cur.subViewName + " " + (subView ? subView->str(9, 9) : Common::String()) + " CantTurn";
	}
	return out;
}

static Common::String getItemLocation(State &state, const Common::String &name) {
	int idx = findItem(state, name);
	if (idx < 0)
		return "";
	HNode &item = items(state)[idx];
	Common::String out = name + " " + itemKindToStr(item.u8(1)) + itemTypeToStr(item);
	switch (item.u8(0x14)) {
	case kItemInEnvironment: {
		Position pos;
		if (item.raw.size() >= 0x16 + kPositionSize)
			pos.read(&item.raw[0x16]);
		out += " InEnvironment  " + pos.roomName + "  ";
		if (pos.subView == -1)
			out += pos.cameraName + "  " + pos.viewName;
		else
			out += pos.subViewName;
		break;
	}
	case kItemInHand:
		out += " InHand";
		break;
	case kItemInBag:
		out += " InBag";
		break;
	default:
		out += " UnkownItemLocation";
		break;
	}
	return out;
}

static Common::String getItemList(State &state, int flag) {
	Common::String out;
	if (flag == 0) {
		for (auto &item : items(state)) {
			Common::String name = item.str(2, 9);
			if (item.u8(1) != ' ' || name == "Bag")
				continue;
			out += name + (item.u8(0x14) == kItemInBag ? "  InBag" : "  NotInBag") + "\r";
		}
		return out;
	}
	out = "Menu: Items\r";
	for (auto &item : items(state)) {
		Common::String name = item.str(2, 9);
		out += name;
		switch (item.u8(0x14)) {
		case kItemInEnvironment:
			out += " In Location ";
			break;
		case kItemInBag:
			out += " In Bag ";
			break;
		case kItemInHand:
			out += " In Hand ";
			break;
		default:
			out += " Unkown Item Location " + num(item.u8(0x14));
			break;
		}
		out += " \xc5 HandleItemHit \"" + name + "\"\r";
	}
	return out;
}

static Common::String getNameList(Common::Array<HNode> &list, const char *menu, const char *handler, uint maxLen) {
	Common::String out = Common::String::format("Menu: %s\r", menu);
	for (auto &it : list) {
		Common::String name = it.str(0, maxLen);
		out += name + Common::String::format(" \xc5 %s\"", handler) + name + "\"\r";
	}
	return out;
}

static Common::String getVariableList(State &state) {
	Common::String out = "Menu: Variables\r";
	for (auto &var : stateVars(state)) {
		Common::String name = var.str(0, 10);
		out += name + "  " + num(var.s32(10)) + " \xc5 HandleVariableHit\"" + name + "\"\r";
	}
	return out;
}

static Common::String saveName(const Common::String &fileName) {
	Common::String name = lastPathComponent(fileName, ':');
	name = lastPathComponent(name, '/');
	Common::String prefix = savePrefix();
	if (!name.hasPrefix(prefix))
		name = prefix + name;
	return name;
}

} // End of namespace Henry10Internal

using namespace Henry10Internal;

const char *const Henry10XObj::xlibName = "Henry";

static const MethodProto xlibMethods[] = {
	{ "new",						Henry10XObj::m_new,						1, 1,	400 },
	{ "dispose",					Henry10XObj::m_dispose,					0, 0,	400 },
	{ "userHitMouse",				Henry10XObj::m_userHitMouse,			3, 3,	400 },
	{ "startNewPosition",			Henry10XObj::m_startNewPosition,		3, 3,	400 },
	{ "startNewPositionSubView",	Henry10XObj::m_startNewPositionSubView,	2, 2,	400 },
	{ "committNewPosition",			Henry10XObj::m_committNewPosition,		0, 0,	400 },
	{ "doLeftTurn",					Henry10XObj::m_doLeftTurn,				0, 0,	400 },
	{ "doRightTurn",				Henry10XObj::m_doRightTurn,				0, 0,	400 },
	{ "checkCursor",				Henry10XObj::m_checkCursor,				2, 2,	400 },
	{ "getCurrentPosition",			Henry10XObj::m_getCurrentPosition,		0, 0,	400 },
	{ "getRoomList",				Henry10XObj::m_getRoomList,				0, 0,	400 },
	{ "getCameraList",				Henry10XObj::m_getCameraList,			0, 0,	400 },
	{ "getViewList",				Henry10XObj::m_getViewList,				0, 0,	400 },
	{ "getVariableList",			Henry10XObj::m_getVariableList,			0, 0,	400 },
	{ "getItemList",				Henry10XObj::m_getItemList,				1, 1,	400 },
	{ "getPreLoadList",				Henry10XObj::m_getPreLoadList,			0, 0,	400 },
	{ "getMouseActionList",			Henry10XObj::m_getMouseActionList,		0, 0,	400 },
	{ "getEntryActions",			Henry10XObj::m_getEntryActions,			0, 0,	400 },
	{ "peekEntryActions",			Henry10XObj::m_peekEntryActions,		0, 0,	400 },
	{ "getExitActions",				Henry10XObj::m_getExitActions,			0, 0,	400 },
	{ "getTimerActionsForTimer",	Henry10XObj::m_getTimerActionsForTimer,	1, 1,	400 },
	{ "saveGameState",				Henry10XObj::m_saveGameState,			1, 1,	400 },
	{ "loadGameState",				Henry10XObj::m_loadGameState,			1, 1,	400 },
	{ "getStateVariable",			Henry10XObj::m_getStateVariable,		1, 1,	400 },
	{ "setStateVariable",			Henry10XObj::m_setStateVariable,		2, 2,	400 },
	{ "startTimer",					Henry10XObj::m_startTimer,				2, 2,	400 },
	{ "abortTimer",					Henry10XObj::m_abortTimer,				1, 1,	400 },
	{ "checkTimers",				Henry10XObj::m_checkTimers,				0, 0,	400 },
	{ "dropItem",					Henry10XObj::m_dropItem,				1, 1,	400 },
	{ "putItemInHand",				Henry10XObj::m_putItemInHand,			1, 1,	400 },
	{ "putItemInEnvironment",		Henry10XObj::m_putItemInEnvironment,	1, 1,	400 },
	{ "putItemInBag",				Henry10XObj::m_putItemInBag,			1, 1,	400 },
	{ "getItemLocation",			Henry10XObj::m_getItemLocation,			1, 1,	400 },
	{ "handContents",				Henry10XObj::m_handContents,			0, 0,	400 },
	{ "getMemoryUsed",				Henry10XObj::m_getMemoryUsed,			0, 0,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

Henry10XObject::Henry10XObject(ObjectType objType) : Object<Henry10XObject>("Henry") {
	_objType = objType;
	_state = nullptr;
}

Henry10XObject::Henry10XObject(const Henry10XObject &other) : Object<Henry10XObject>(other) {
	_state = other._state ? new State(*other._state) : nullptr;
}

Henry10XObject::~Henry10XObject() {
	delete _state;
	_state = nullptr;
}

bool Henry10XObj::isVersion10(const Common::Path &path) {
	Common::MacResManager resMan;
	if (path.empty() || !resMan.open(path) || !resMan.hasResFork())
		return false;
	Common::MacResIDArray ids = resMan.getResIDArray(MKTAG('X', 'C', 'O', 'D'));
	// The full Mac release keeps the "Version 1.0" banner, but its Henry
	// takes (gamePath, suffix) and reads the .HNR files, like Windows.
	// Only the demo's Henry 1.0 has the camera and view methods.
	static const char marker[] = "mGetCameraList";
	for (auto id : ids) {
		Common::SeekableReadStream *stream = resMan.getResource(MKTAG('X', 'C', 'O', 'D'), id);
		if (!stream)
			continue;
		Common::Array<byte> data(stream->size());
		stream->read(data.data(), data.size());
		delete stream;
		for (uint i = 0; i + sizeof(marker) - 1 <= data.size(); i++) {
			if (!memcmp(&data[i], marker, sizeof(marker) - 1))
				return true;
		}
	}
	return false;
}

void Henry10XObj::open(ObjectType type, const Common::Path &path) {
	Henry10XObject::initMethods(xlibMethods);
	Henry10XObject *xobj = new Henry10XObject(type);
	g_lingo->exposeXObject(xlibName, xobj);
}

void Henry10XObj::close(ObjectType type) {
	Henry10XObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

#define HENRY10_ME \
	Henry10XObject *me = (Henry10XObject *)g_lingo->_state->me.u.obj; \
	State *state = me->_state;

#define HENRY10_STRING_METHOD(method, expr) \
	void Henry10XObj::method(int nargs) { \
		ARGNUMCHECK(0); \
		HENRY10_ME \
		Common::String result = state ? (expr) : Common::String(); \
		debugC(5, kDebugXObj, "Henry10XObj::" #method ": \"%s\"", formatStringForDump(result).c_str()); \
		g_lingo->push(result); \
	}

void Henry10XObj::m_new(int nargs) {
	ARGNUMCHECK(1);
	Common::String prefix = g_lingo->pop().asString();
	Henry10XObject *me = (Henry10XObject *)g_lingo->_state->me.u.obj;
	State *state = new State();
	if (!readStateTable(*state, prefix)) {
		delete state;
		warning("Henry10XObj::m_new: couldn't read the game files at %s", prefix.c_str());
		g_lingo->push(Datum(-0x3e9));
		return;
	}
	delete me->_state;
	me->_state = state;
	debugC(5, kDebugXObj, "Henry10XObj::m_new: %s", prefix.c_str());
	g_lingo->push(g_lingo->_state->me);
}

XOBJSTUBNR(Henry10XObj::m_dispose)

void Henry10XObj::m_userHitMouse(int nargs) {
	ARGNUMCHECK(3);
	int isMouseUp = g_lingo->pop().asInt();
	int v = g_lingo->pop().asInt();
	int h = g_lingo->pop().asInt();
	HENRY10_ME
	Common::String result;
	if (!state || state->cur.view == -1)
		result = "NoCurrentView";
	else
		result = getMouseResponse(*state, h, v, isMouseUp != 0);
	debugC(5, kDebugXObj, "Henry10XObj::m_userHitMouse: %d, %d, %d -> \"%s\"", h, v, isMouseUp, formatStringForDump(result).c_str());
	g_lingo->push(result);
}

void Henry10XObj::m_startNewPosition(int nargs) {
	ARGNUMCHECK(3);
	Common::String view = g_lingo->pop().asString();
	Common::String camera = g_lingo->pop().asString();
	Common::String room = g_lingo->pop().asString();
	HENRY10_ME
	debugC(5, kDebugXObj, "Henry10XObj::m_startNewPosition: %s, %s, %s", room.c_str(), camera.c_str(), view.c_str());
	if (state)
		startNewPosition(*state, room, camera, view, "");
}

void Henry10XObj::m_startNewPositionSubView(int nargs) {
	ARGNUMCHECK(2);
	Common::String subView = g_lingo->pop().asString();
	Common::String room = g_lingo->pop().asString();
	HENRY10_ME
	debugC(5, kDebugXObj, "Henry10XObj::m_startNewPositionSubView: %s, %s", room.c_str(), subView.c_str());
	if (state)
		startNewPosition(*state, room, "", "", subView);
}

HENRY10_STRING_METHOD(m_committNewPosition, committNewPosition(*state))
HENRY10_STRING_METHOD(m_doLeftTurn, doTurn(*state, -1))
HENRY10_STRING_METHOD(m_doRightTurn, doTurn(*state, 1))
HENRY10_STRING_METHOD(m_getCurrentPosition, getCurrentPosition(*state))
HENRY10_STRING_METHOD(m_getRoomList, getNameList(rooms(*state), "Room", "HandleRoomHit", 10))
HENRY10_STRING_METHOD(m_getCameraList, curRoom(*state) ? getNameList(curRoom(*state)->list(0xc), "Cameras", "HandleCameraHit", 10) : Common::String("NoCurrentRoom"))
HENRY10_STRING_METHOD(m_getViewList, curCamera(*state) ? getNameList(curCamera(*state)->list(0xa), "Views", "HandleViewHit", 9) : Common::String("NoCurrentCamera"))
HENRY10_STRING_METHOD(m_getVariableList, getVariableList(*state))
HENRY10_STRING_METHOD(m_getPreLoadList, Common::String())
HENRY10_STRING_METHOD(m_getMouseActionList, Common::String())
HENRY10_STRING_METHOD(m_getEntryActions, getEntryActions(*state, false))
HENRY10_STRING_METHOD(m_peekEntryActions, getEntryActions(*state, true))
HENRY10_STRING_METHOD(m_getExitActions, getExitActions(*state))
HENRY10_STRING_METHOD(m_checkTimers, checkTimers(*state))
HENRY10_STRING_METHOD(m_handContents, getEl(items(*state), state->hand) ? getEl(items(*state), state->hand)->str(2, 9) : Common::String("Empty"))

void Henry10XObj::m_checkCursor(int nargs) {
	ARGNUMCHECK(2);
	int v = g_lingo->pop().asInt();
	int h = g_lingo->pop().asInt();
	HENRY10_ME
	Common::String result = state ? checkCursor(*state, h, v) : Common::String();
	debugC(5, kDebugXObj, "Henry10XObj::m_checkCursor: %d, %d -> \"%s\"", h, v, formatStringForDump(result).c_str());
	g_lingo->push(result);
}

void Henry10XObj::m_getItemList(int nargs) {
	ARGNUMCHECK(1);
	int flag = g_lingo->pop().asInt();
	HENRY10_ME
	Common::String result = state ? getItemList(*state, flag) : Common::String();
	debugC(5, kDebugXObj, "Henry10XObj::m_getItemList: %d -> \"%s\"", flag, formatStringForDump(result).c_str());
	g_lingo->push(result);
}

void Henry10XObj::m_getTimerActionsForTimer(int nargs) {
	ARGNUMCHECK(1);
	Common::String name = g_lingo->pop().asString();
	HENRY10_ME
	Common::String result = state ? getTimerActionsForTimer(*state, name) : Common::String();
	debugC(5, kDebugXObj, "Henry10XObj::m_getTimerActionsForTimer: %s -> \"%s\"", name.c_str(), formatStringForDump(result).c_str());
	g_lingo->push(result);
}

void Henry10XObj::m_saveGameState(int nargs) {
	ARGNUMCHECK(1);
	Common::String fileName = g_lingo->pop().asString();
	HENRY10_ME
	Common::String result;
	if (state) {
		Common::String name = saveName(fileName);
		Common::OutSaveFile *file = g_system->getSavefileManager()->openForSaving(name, false);
		bool ok = file && writeGameState(*state, file);
		if (file)
			file->finalize();
		if (!ok || file->err()) {
			warning("Henry10XObj::m_saveGameState: couldn't write %s", name.c_str());
		}
		delete file;
	}
	debugC(5, kDebugXObj, "Henry10XObj::m_saveGameState: %s", fileName.c_str());
	g_lingo->push(result);
}

void Henry10XObj::m_loadGameState(int nargs) {
	ARGNUMCHECK(1);
	Common::String fileName = g_lingo->pop().asString();
	HENRY10_ME
	Common::String result;
	if (state) {
		Common::SeekableReadStream *stream = g_system->getSavefileManager()->openForLoading(saveName(fileName));
		if (!stream)
			stream = openFile(fileName);
		if (!stream || !readGameState(*state, stream))
			warning("Henry10XObj::m_loadGameState: couldn't read %s", fileName.c_str());
		delete stream;
		// The original starts the saved position as a view even when
		// it is a subview
		Position pos = state->cur;
		startNewPosition(*state, pos.roomName, pos.cameraName, pos.viewName, "");
		result = committNewPosition(*state);
	}
	debugC(5, kDebugXObj, "Henry10XObj::m_loadGameState: %s -> \"%s\"", fileName.c_str(), result.c_str());
	g_lingo->push(result);
}

void Henry10XObj::m_getStateVariable(int nargs) {
	ARGNUMCHECK(1);
	Common::String name = g_lingo->pop().asString();
	HENRY10_ME
	int32 result = state ? getVar(*state, name) : -1;
	debugC(5, kDebugXObj, "Henry10XObj::m_getStateVariable: %s -> %d", name.c_str(), result);
	g_lingo->push(Datum((int)result));
}

void Henry10XObj::m_setStateVariable(int nargs) {
	ARGNUMCHECK(2);
	int value = g_lingo->pop().asInt();
	Common::String name = g_lingo->pop().asString();
	HENRY10_ME
	debugC(5, kDebugXObj, "Henry10XObj::m_setStateVariable: %s, %d", name.c_str(), value);
	if (state)
		setVar(*state, name, value);
}

void Henry10XObj::m_startTimer(int nargs) {
	ARGNUMCHECK(2);
	int duration = g_lingo->pop().asInt();
	Common::String name = g_lingo->pop().asString();
	HENRY10_ME
	debugC(5, kDebugXObj, "Henry10XObj::m_startTimer: %s, %d", name.c_str(), duration);
	HNode *timer = state ? findTimer(*state, name) : nullptr;
	if (!timer)
		return;
	if (duration > 0)
		timer->setS32(0xe, duration);
	timer->setS32(0xa, ticks());
	timer->setU8(0x12, 1);
}

void Henry10XObj::m_abortTimer(int nargs) {
	ARGNUMCHECK(1);
	Common::String name = g_lingo->pop().asString();
	HENRY10_ME
	debugC(5, kDebugXObj, "Henry10XObj::m_abortTimer: %s", name.c_str());
	HNode *timer = state ? findTimer(*state, name) : nullptr;
	if (timer)
		timer->setU8(0x12, 0);
}

#define HENRY10_ITEM_METHOD(method, func) \
	void Henry10XObj::method(int nargs) { \
		ARGNUMCHECK(1); \
		Common::String name = g_lingo->pop().asString(); \
		HENRY10_ME \
		debugC(5, kDebugXObj, "Henry10XObj::" #method ": %s", name.c_str()); \
		int idx = state ? findItem(*state, name) : -1; \
		if (idx >= 0) \
			func(*state, idx); \
	}

HENRY10_ITEM_METHOD(m_dropItem, playerDropsItem)
HENRY10_ITEM_METHOD(m_putItemInHand, playerTakesItem)
HENRY10_ITEM_METHOD(m_putItemInEnvironment, playerPlacesItem)
HENRY10_ITEM_METHOD(m_putItemInBag, playerBagsItem)

void Henry10XObj::m_getItemLocation(int nargs) {
	ARGNUMCHECK(1);
	Common::String name = g_lingo->pop().asString();
	HENRY10_ME
	Common::String result = state ? getItemLocation(*state, name) : Common::String();
	debugC(5, kDebugXObj, "Henry10XObj::m_getItemLocation: %s -> \"%s\"", name.c_str(), formatStringForDump(result).c_str());
	g_lingo->push(result);
}

XOBJSTUB(Henry10XObj::m_getMemoryUsed, 0)

} // End of namespace Director
