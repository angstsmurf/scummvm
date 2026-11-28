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

#ifndef DIRECTOR_LINGO_XLIBS_HENRY10_H
#define DIRECTOR_LINGO_XLIBS_HENRY10_H

namespace Director {

namespace Henry10Internal {

// The files of Henry 1.0 are dumps of its memory structures. Lists are
// {int16 count, int16 elSize, uint32 handle} headers inside a structure;
// the elements follow in the file, then the lists of each element.
// Nodes keep the raw bytes, so a save writes back what was read.
struct HNode;

struct List {
	uint16 off = 0;
	Common::Array<HNode> els;
};

struct HNode {
	Common::Array<byte> raw;
	Common::Array<List> lists;
	// The ActionSet of a room, camera or view (stored in the file),
	// or the ConditionSet inside a response of type 0x12 (inline)
	Common::SharedPtr<HNode> inner;
	bool innerInline = false;

	Common::Array<HNode> &list(uint16 off);
	byte u8(uint off) const { return off < raw.size() ? raw[off] : 0; }
	int16 s16(uint off) const;
	int32 s32(uint off) const;
	Common::String str(uint off, uint maxLen = 64) const;
	void setS32(uint off, int32 value);
	void setU8(uint off, byte value) { if (off < raw.size()) raw[off] = value; }
};

struct Position {
	int16 level = -1;
	int16 room = -1;
	int16 camera = -1;
	int16 view = -1;
	int16 subView = -1;
	Common::String roomName;
	Common::String cameraName;
	Common::String viewName;
	Common::String subViewName;

	void read(const byte *data);
	void write(byte *data) const;
};

struct State {
	Common::Array<byte> game;
	Common::String prefix;
	int loadedLevel = -1;
	HNode level;  // the rooms list is at offset 0
	HNode vars;   // state variables at 0, items at 8, timers at 0x10
	Position cur;
	Position prev;
	Position lastRollOver;
	int16 rollOverIndex = -1;
	int16 hand = -1;
};

} // End of namespace Henry10Internal

class Henry10XObject : public Object<Henry10XObject> {
public:
	Henry10Internal::State *_state;

	Henry10XObject(ObjectType objType);
	Henry10XObject(const Henry10XObject &other);
	~Henry10XObject();
};

namespace Henry10XObj {

extern const char *const xlibName;

bool isVersion10(const Common::Path &path);
void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_dispose(int nargs);
void m_userHitMouse(int nargs);
void m_startNewPosition(int nargs);
void m_startNewPositionSubView(int nargs);
void m_committNewPosition(int nargs);
void m_doLeftTurn(int nargs);
void m_doRightTurn(int nargs);
void m_checkCursor(int nargs);
void m_getCurrentPosition(int nargs);
void m_getRoomList(int nargs);
void m_getCameraList(int nargs);
void m_getViewList(int nargs);
void m_getVariableList(int nargs);
void m_getItemList(int nargs);
void m_getPreLoadList(int nargs);
void m_getMouseActionList(int nargs);
void m_getEntryActions(int nargs);
void m_peekEntryActions(int nargs);
void m_getExitActions(int nargs);
void m_getTimerActionsForTimer(int nargs);
void m_saveGameState(int nargs);
void m_loadGameState(int nargs);
void m_getStateVariable(int nargs);
void m_setStateVariable(int nargs);
void m_startTimer(int nargs);
void m_abortTimer(int nargs);
void m_checkTimers(int nargs);
void m_dropItem(int nargs);
void m_putItemInHand(int nargs);
void m_putItemInEnvironment(int nargs);
void m_putItemInBag(int nargs);
void m_getItemLocation(int nargs);
void m_handContents(int nargs);
void m_getMemoryUsed(int nargs);

} // End of namespace Henry10XObj

} // End of namespace Director

#endif
