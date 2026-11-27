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

#ifndef DIRECTOR_LINGO_XLIBS_HENRY_H
#define DIRECTOR_LINGO_XLIBS_HENRY_H

namespace Director {

namespace HenryInternal {

struct Range {
	char type = 0;
	int32 start = 0;
	int32 end = 0;
};


enum ItemKind {
	kItemKindCanBag = 0x14,
	kItemKindCanMove = 0x15,
	kItemKindCantTake = 0x16,
};

enum ItemWhere {
	kItemUnknown = 0x0,
	kItemInBag = 0x1,
	kItemInHand = 0x2,
	kItemInEnvironment = 0x3,
	kItemDumped = 0x4,
};

struct Item {
	char type;
	ItemKind kind;
	Common::String name;
	Common::String desc;
	ItemWhere where;
	int16 levelId;
	int16 roomIndex;
	int16 cameraIndex;
	int16 viewIndex;
	int16 subViewIndex;
	Common::String roomName;
	Common::String cameraName;
	Common::String viewName;
	Common::String subViewName;

	static Common::SharedPtr<Item> read(Common::SeekableReadStream *stream);
	static void write(Common::SeekableWriteStream *stream, Common::SharedPtr<Item> &item);
};

struct Timer {
	Common::String name;
	uint32 startTicks;
	uint32 duration;
	bool hasRange = false;
	Range range;
	bool enabled = false;

	static Common::SharedPtr<Timer> read(Common::SeekableReadStream *stream);
	static void write(Common::SeekableWriteStream *stream, Common::SharedPtr<Timer> &timer);
};

struct Position {
	int16 levelId = 0;
	int16 roomIndex = -1;
	int16 cameraIndex = -1;
	int16 viewIndex = -1;
	int16 subViewIndex = -1;
	Common::String roomName;
	Common::String cameraName;
	Common::String viewName;
	Common::String subViewName;

	static Common::SharedPtr<Position> read(Common::SeekableReadStream *stream);
	static void write(Common::SeekableWriteStream *stream, Common::SharedPtr<Position> &pos);
};


enum FactorType {
	kFactorNumber = 1,
	kFactorString = 2,
	kFactorStateVariable = 3,
	kFactorTimer = 4,
	kFactorItem = 5,
	kFactorUnk = 6,
	kFactorPosition = 7,
	kFactorUnk1 = 8,
	kFactorUnk2 = 9,
	kFactorUnk3 = 10,
};

struct FactorResult {
	FactorType type = kFactorNumber;
	int num = 0;
	Common::String str;
};

struct Factor {
	FactorType type = kFactorNumber;
	int32 num = 0;
	bool hasRange = false;
	Range range;
	Common::String str;
	static Factor read(Common::SeekableReadStream *stream, bool small);
	static void write(Common::SeekableWriteStream *stream, bool small, Factor &factor);
};


struct StateVariable {
	Common::String name;
	Factor factor;

	static Common::SharedPtr<StateVariable> read(Common::SeekableReadStream *stream);
	static void write(Common::SeekableWriteStream *stream, Common::SharedPtr<StateVariable> var);
};

struct Operator {
	short data = 0;

	static Operator read(Common::SeekableReadStream *stream);
};

struct Expression {
	char type = 0;
	Common::Array<Factor> factors;
	Common::Array<Operator> operators;
	bool isPlainFactor = false;
	Factor plainFactor;

	static Common::SharedPtr<Expression> read(Common::SeekableReadStream *stream);
};

struct ComparisonSet;

enum ResponseCode {
	kResponseNoMode = 0x00,
	kResponseAudio = 0x11,
	kResponseCallAction = 0x12,
	kResponseCloseUp = 0x19,
	kResponseEndMouseScan = 0x24,
	kResponseHandler = 0x28,
	kResponseItem = 0x2d,
	kResponseLooping = 0x33,
	kResponseMove = 0x35,
	kResponseOff = 0x37,
	kResponseOn = 0x38,
	kResponseOnFront = 0x3b,
	kResponsePicture = 0x43,
	kResponseSetVariable = 0x4b,
	kResponseSwap = 0x50,
	kResponseSynch = 0x52,
	kResponseTimer = 0x54,
	kResponseVideo = 0x56,
};

struct Response {
	char type = 0;

	Common::SharedPtr<Expression> expr;
	Common::SharedPtr<Expression> expr2;
	Common::SharedPtr<Expression> expr3;
	Common::SharedPtr<Common::String> str;
	Common::String field2str;
	Common::String field6str;
	Common::String fieldastr;
	Common::Array<Factor> factors;
	Common::Array<ComparisonSet> comparisons;
	Common::Array<Response> responses;
	int16 payload[9] = {0};

	static Response read(Common::SeekableReadStream *stream);
};

enum ComparisonOp {
	kOpTrue = 0x0,
	kOpNotEq = 0x1,
	kOpAdd = 0x4,
	kOpSub = 0x7,
	kOpLessThan = 0xa,
	kOpLessThanEq = 0xb,
	kOpEq = 0xc,
	kOpGreatThan = 0xd,
	kOpGreatThanEq = 0xe,
	kOpAnd = 0xf,
	kOpContains = 0x1a,
	kOpNotContains = 0x23,
	kOpOr = 0x42,
};

struct Comparison {
	Common::SharedPtr<Expression> lhs;
	Common::SharedPtr<Expression> rhs;
	ComparisonOp op;
	ComparisonOp join;
	byte unk3;

	static Comparison read(Common::SeekableReadStream *stream);
};

struct ComparisonSet {
	int16 comparisonCount;
	int16 responseCount;
	Common::Array<Comparison> comparisons;
	Common::Array<Response> responses;
	static ComparisonSet read(Common::SeekableReadStream *stream);
};

struct Action {
	int16 responseCount = 0;
	Common::Array<Response> responses;
	char unk;
	Common::String name;
	int16 rectCount = 0;
	Common::Array<Common::Rect> rects;
	Common::String cursor;

	static Common::SharedPtr<Action> read(Common::SeekableReadStream *stream);
};

struct View {
	Common::String name;
	short unk1;
	Common::String unk2;
	Common::SharedPtr<Expression> imageNameExpr;
	short actionCount;
	Common::Array<Common::SharedPtr<Action>> actions;

	static Common::SharedPtr<View> read(Common::SeekableReadStream *stream);
};

struct Camera {
	Common::String name;
	short viewCount;
	Common::Array<Common::SharedPtr<View>> views;
	short actionCount;
	Common::Array<Common::SharedPtr<Action>> actions;

	static Common::SharedPtr<Camera> read(Common::SeekableReadStream *stream);
};

struct Image {
	Common::String name;
	Common::Point loc;
	static Common::SharedPtr<Image> read(Common::SeekableReadStream *stream);
};

struct Audio {
	Common::String name;
	static Common::SharedPtr<Audio> read(Common::SeekableReadStream *stream);
};

struct Video {
	Common::String name;
	Common::Point loc;
	static Common::SharedPtr<Video> read(Common::SeekableReadStream *stream);
};

struct Room {
	Common::String levelName;
	short levelId = 0;
	short cameraCount = 0;
	Common::Array<Common::SharedPtr<Camera>> cameras;
	short viewCount = 0;
	Common::Array<Common::SharedPtr<View>> views;
	short actionCount = 0;
	Common::Array<Common::SharedPtr<Action>> actions;
	short stateVariableCount = 0;
	Common::Array<Common::SharedPtr<StateVariable>> stateVariables;
	short imageCount = 0;
	Common::Array<Common::SharedPtr<Image>> images;
	short audioCount = 0;
	Common::Array<Common::SharedPtr<Audio>> audios;
	short videoCount = 0;
	Common::Array<Common::SharedPtr<Video>> videos;

	static Common::SharedPtr<Room> read(Common::SeekableReadStream *stream);
};

struct StateTable {
	Common::String suffix;
	Common::String gamePath;
	short levelActiveSize = 0;
	char levelActive[40] = { 0 };
	uint32 levelSize = 0;

	Common::Array<Common::SharedPtr<Action>> actions;
	short roomCount;
	Common::Array<Common::SharedPtr<Room>> rooms;
	char usePrevPosition = 0;
	char mouseScan = 0;
	uint32 gameStateSize = 0;
	// GlobalActions globalActions;
	uint32 globalActionsSize;
	// Nowhere until the game files are read; a game whose files
	// cannot be read still asks for state variables
	Common::SharedPtr<Position> curPosition = Common::SharedPtr<Position>(new Position());
	Common::SharedPtr<Position> prevPosition = Common::SharedPtr<Position>(new Position());
	short mouseOverActionIndex = -1;
	Common::String itemNameInHand;
	Common::Array<Common::SharedPtr<Item>> items;
	Common::Array<Common::SharedPtr<StateVariable>> stateVariables;
	Common::Array<Common::SharedPtr<Timer>> timers;
};

} // end of namespace HenryInternal


class HenryXObject : public Object<HenryXObject> {
public:
	HenryInternal::StateTable *_state;

	HenryXObject(ObjectType objType);
	// clone() copies the factory for each instance: copy the state,
	// not the pointer, or both delete it
	HenryXObject(const HenryXObject &other);
	~HenryXObject();
};

namespace HenryXObj {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_dispose(int nargs);
void m_name(int nargs);
void m_userHitMouse(int nargs);
void m_startNewPosition(int nargs);
void m_startNewPositionSubView(int nargs);
void m_committNewPosition(int nargs);
void m_doLeftTurn(int nargs);
void m_doRightTurn(int nargs);
void m_checkCursor(int nargs);
void m_getRollOverActions(int nargs);
void m_getEntryActions(int nargs);
void m_peekEntryActions(int nargs);
void m_getExitActions(int nargs);
void m_getStateVariable(int nargs);
void m_setStateVariable(int nargs);
void m_getStringVariable(int nargs);
void m_setStringVariable(int nargs);
void m_startTimer(int nargs);
void m_abortTimer(int nargs);
void m_checkTimers(int nargs);
void m_getTimerStatus(int nargs);
void m_dropItem(int nargs);
void m_dumpItem(int nargs);
void m_getCurrentPosition(int nargs);
void m_showCursor(int nargs);
void m_releaseCursor(int nargs);
void m_getRoomList(int nargs);
void m_getItemList(int nargs);
void m_getItemLocation(int nargs);

void m_setSavedPosition(int nargs);
void m_pickUpItem(int nargs);
void m_returnItem(int nargs);
void m_ingestItem(int nargs);
void m_putItemInContainer(int nargs);
void m_putItemAtLocation(int nargs);
void m_getPlayerProperties(int nargs);
void m_saveGame(int nargs);
void m_loadGame(int nargs);
void m_getCurrentItem(int nargs);
void m_getCurrentContainer(int nargs);
void m_getCurrentInteraction(int nargs);
void m_getContainerContents(int nargs);
void m_pauseGame(int nargs);
void m_resumeGame(int nargs);

void m_putItemInHand(int nargs);
void m_putItemInEnvironment(int nargs);
void m_putItemInBag(int nargs);
void m_getVariableList(int nargs);
void m_getTimerActionsForTimer(int nargs);
void m_saveGameState(int nargs);
void m_loadGameState(int nargs);


} // End of namespace HenryXObj

} // End of namespace Director

#endif
