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
#include "director/lingo/xlibs/h/henry.h"
#include "director/lingo/xlibs/h/henry10.h"

/**************************************************
 *
 * USED IN:
 * Mummy: Tomb of the Pharaoh
 * Frankenstein: Through the Eyes of the Monster
 *
 **************************************************/

/*
-- From Mummy:
-- Henry XObject. Mar 21, 95 JPY
--Henry
ISS    mNew                --Creates a new instance of the XObject
X      mDispose            --Disposes of XObject instance
S      mName
SIIS           mUserHitMouse                   --
XSSS           mStartNewPosition                       --
XSS            mStartNewPositionSubView --
S                      mCommittNewPosition --
S                      mDoLeftTurn                             --
S              mDoRightTurn            --
SII    mCheckCursor            --
SII    mGetRollOverActions --
S              mGetEntryActions        --
S              mPeekEntryActions       --
S              mGetExitActions         --
S              mSetSavedPosition
IS             mGetStateVariable       --
XSI    mSetStateVariable       --
SS             mGetStringVariable      --
XSS    mSetStringVariable      --
XSI    mStartTimer             --
XS             mAbortTimer             --
S              mCheckTimers            --
SS             mGetTimerStatus
SS             mPickUpItem
XS             mDropItem               --
XS             mDumpItem
SS             mReturnItem
SS             mIngestItem
SSS    mPutItemInContainer
SSSSS  mPutItemAtLocation
S              mGetCurrentPosition
S              mGetPlayerProperties
SSS    mSaveGame               --
SS             mLoadGame               --
XI             mShowCursor             --
X              mReleaseCursor          --
S              mGetRoomList            --
SI             mGetItemList --
S              mGetCurrentItem --
S              mGetCurrentContainer --
S              mGetCurrentInteraction --
SS             mGetItemLocation --
SS             mGetContainerContents --
X              mPauseGame --
X              mResumeGame --

-- From Frankenstein
-- Henry XObject. Mar 21, 95 JPY
--Henry
ISS    mNew                --Creates a new instance of the XObject
X      mDispose            --Disposes of XObject instance
S      mName
SIII           mUserHitMouse                   --
XSSS           mStartNewPosition                       --
XSS            mStartNewPositionSubView --
S                      mCommittNewPosition --
S                      mDoLeftTurn                             --
S              mDoRightTurn            --
SII    mCheckCursor            --
SII    mGetRollOverActions --
S              mGetCurrentPosition             --
S              mGetRoomList            --
S              mGetVariableList                --
SI             mGetItemList --
S              mGetEntryActions        --
S              mPeekEntryActions       --
S              mGetExitActions         --
SS             mGetTimerActionsForTimer --
SS             mGetTimerStatus
SSS    mSaveGameState          --
SS             mLoadGameState          --
IS             mGetStateVariable       --
XSI    mSetStateVariable       --
SS             mGetStringVariable      --
XSS    mSetStringVariable      --
XSI    mStartTimer             --
XS             mAbortTimer             --
S              mCheckTimers            --
XS             mDropItem               --
XS             mDumpItem
XS             mPutItemInHand          --
XS             mPutItemInEnvironment           --
XS             mPutItemInBag           --
SS             mGetItemLocation                --
XI             mShowCursor             --
X              mReleaseCursor          --

 */

namespace Director {

namespace HenryInternal {

// Below was translated from a disassembly of the Henry XObject from frankenstein-mac. It was built with MacsBug function name data, which is mostly reused here.

bool CheckKey(Common::SeekableReadStream *stream) {
	return stream->readUint32BE() == 4;
}

uint32 TickCount() {
	return Director::g_director->getMacTicks();
}

int LocalRandom(int lower, int upper) {
	return lower + Director::g_director->_rnd.getRandom(upper - lower + 1);
}

Common::String String_Read(Common::SeekableReadStream *stream) {
	uint8 len = stream->readByte() + 1;
	stream->seek(-1, SEEK_CUR);
	stream->hexdump(len+1);
	stream->skip(1);
	Common::String result = stream->readString(0, len);
	debugC(4, Director::kDebugXObj, "HenryXObj: String_Read: \"%s\"", result.c_str());
	return result;
}

void String_Write(Common::SeekableWriteStream *stream, const Common::String &str) {
	stream->writeByte(str.size());
	stream->writeString(str);
	stream->writeByte(0);
}

void String_WritePad(Common::SeekableWriteStream *stream, const Common::String &str, int len) {
	int pos = 0;
	for (; pos < MIN(len, (int)str.size()); pos++) {
		stream->writeByte(str[pos]);
	}
	for (; pos < len; pos++) {
		stream->writeByte(0);
	}
}

short ListRef_Read(Common::SeekableReadStream *stream, short elSize) {
	short listSize = stream->readSint16BE();
	short els = stream->readSint16BE();
	if (els != elSize) {
		error("HenryXObj: ListRef_Read: expected el size %d, got %d", elSize, els);
		return -1;
	}
	stream->skip(4);
	return listSize;
}


void ListRef_Write(Common::SeekableWriteStream *stream, short listSize, short elSize) {
	stream->writeSint16BE(listSize);
	stream->writeSint16BE(elSize);
	stream->writeUint32BE(0xbbbbbbbb);
}

Common::Rect Rect_Read(Common::SeekableReadStream *stream) {
	Common::Rect rect;
	rect.top = stream->readSint16BE();
	rect.left = stream->readSint16BE();
	rect.bottom = stream->readSint16BE();
	rect.right = stream->readSint16BE();
	return rect;
}

void PointCat(Common::String &result, const Common::Point point) {
	result += Common::String::format("%d  %d  ", point.x, point.y);
}

Range Range_Read(Common::SeekableReadStream *stream) {
	Range result;
	uint32 pos = stream->pos();
	result.type = stream->readSByte();
	stream->skip(1);
	result.start = stream->readSint32BE();
	result.end = stream->readSint32BE();
	debugC(4, Director::kDebugXObj, "HenryXObj: Range_Read: [%08x] type: %d, start: %d, end: %d", pos, result.type, result.start, result.end);
	return result;
}

void Range_Write(Common::SeekableWriteStream *stream, Range &range) {
	stream->writeByte(range.type);
	stream->writeByte(0);
	stream->writeSint32BE(range.start);
	stream->writeSint32BE(range.end);
}

Common::SharedPtr<Item> Item::read(Common::SeekableReadStream *stream) {
	Common::SharedPtr<Item> item(new Item);
	stream->hexdump(0x34);
	item->type = stream->readSByte();
	item->kind = (ItemKind)stream->readByte();
	stream->readUint32BE();
	item->desc = stream->readString(0, 9);
	item->where = (ItemWhere)stream->readByte();
	item->levelId = stream->readSint16BE();
	item->roomIndex = stream->readSint16BE();
	item->cameraIndex = stream->readSint16BE();
	item->viewIndex = stream->readSint16BE();
	item->subViewIndex = stream->readSint16BE();
	item->roomName = stream->readString(0, 4);
	item->cameraName = stream->readString(0, 4);
	item->viewName = stream->readString(0, 9);
	item->subViewName = stream->readString(0, 9);
	debugC(5, Director::kDebugXObj, "HenryXObj: Item::read: type: %d, kind: %d, desc: %s, where: %d, levelId: %d, roomIndex: %d, cameraIndex: %d, viewIndex: %d, subViewIndex: %d, roomName: \"%s\", \"%s\", \"%s\", \"%s\"", item->type, item->kind, item->desc.c_str(), item->where, item->levelId, item->roomIndex, item->cameraIndex, item->viewIndex, item->subViewIndex, item->roomName.c_str(), item->cameraName.c_str(), item->viewName.c_str(), item->subViewName.c_str());
	return item;
}

void Item::write(Common::SeekableWriteStream *stream, Common::SharedPtr<Item> &item) {
	stream->writeSByte(item->type);
	stream->writeByte(item->kind);
	stream->writeUint32BE(0xbbbbbbbb);
	String_WritePad(stream, item->desc, 9);
	stream->writeByte(item->where);
	stream->writeSint16BE(item->levelId);
	stream->writeSint16BE(item->roomIndex);
	stream->writeSint16BE(item->cameraIndex);
	stream->writeSint16BE(item->viewIndex);
	stream->writeSint16BE(item->subViewIndex);
	String_WritePad(stream, item->roomName, 4);
	String_WritePad(stream, item->cameraName, 4);
	String_WritePad(stream, item->viewName, 9);
	String_WritePad(stream, item->subViewName, 9);
}

void Item_Read(Common::SeekableReadStream *stream, Common::SharedPtr<Item> &item) {
	uint32 pos = stream->pos();
	item->name = String_Read(stream);
	debugC(5, Director::kDebugXObj, "HenryXObj: Item_Read: [%08x] name: %s", pos, item->name.c_str());
}

void Item_Write(Common::SeekableWriteStream *stream, Common::SharedPtr<Item> &item) {
	String_Write(stream, item->name);
}

bool Item_IsItemInHand(const Common::SharedPtr<Item> &item) {
	if (item)
		return item->where == kItemInHand;
	return false;
}

void Item_KindToStr(ItemKind kind, Common::String &result) {
	switch (kind) {
	case kItemKindCantTake:
		result += Common::String(" CantTake ");
		break;
	case kItemKindCanBag:
		result += Common::String(" CanBag ");
		break;
	case kItemKindCanMove:
		result += Common::String(" CanMove ");
		break;
	default:
		break;
	}
}

void Item_TypeToStr(Common::SharedPtr<Item> &item, Common::String &result) {
	if ((item->type == 0x43) || (item->type == 0x20)) {
		if (item->type == 0x43) {
			result += Common::String("  Picture  ");
		} else if (item->type == 0x20) {
			result += Common::String("  Cursor ");
		}
		result += item->desc;
	} else {
		result += Common::String("  BadItemType  None ");
	}
}

Common::SharedPtr<Timer> StateTable_GetTimerByName(StateTable &state, const Common::String &name);

Common::SharedPtr<Timer> Timer::read(Common::SeekableReadStream *stream) {
	Common::SharedPtr<Timer> timer(new Timer);
	stream->hexdump(0x12);
	stream->skip(4);
	timer->startTicks = stream->readUint32BE();
	timer->duration = stream->readUint32BE();
	timer->hasRange = stream->readUint32BE() != 0;
	timer->enabled = stream->readByte() != 0;
	stream->readByte();
	debugC(4, Director::kDebugXObj, "HenryXObj: Timer::read: startTicks: %d, duration: %d, hasRange: %d, enabled: %d", timer->startTicks, timer->duration, timer->hasRange, timer->enabled);

	return timer;
}

void Timer::write(Common::SeekableWriteStream *stream, Common::SharedPtr<Timer> &timer) {
	stream->writeUint32BE(0xbbbbbbbb);
	stream->writeUint32BE(timer->startTicks);
	stream->writeUint32BE(timer->duration);
	stream->writeUint32BE(timer->hasRange ? 0xbbbbbbbb : 0);
	stream->writeByte(timer->enabled ? 1 : 0);
	stream->writeByte(0);
}

void Timer_Read(Common::SeekableReadStream *stream, Common::SharedPtr<Timer> &timer) {
	timer->name = String_Read(stream);
	debugC(5, Director::kDebugXObj, "HenryXObj: Timer_Read: name: %s", timer->name.c_str());
	if (timer->hasRange) {
		timer->range = Range_Read(stream);
	}
}

void Timer_Write(Common::SeekableWriteStream *stream, Common::SharedPtr<Timer> &timer) {
	String_Write(stream, timer->name);
	if (timer->hasRange) {
		Range_Write(stream, timer->range);
	}
}

void Timer_Start(StateTable &state, const Common::String &timerName, int32 duration) {
	Common::SharedPtr<Timer> timer = StateTable_GetTimerByName(state, timerName);
	if (timer) {
		if (duration > 0) {
			timer->duration = duration;
		} else if (timer->hasRange) {
			timer->duration = LocalRandom(timer->range.start, timer->range.end);
		}
		timer->startTicks = TickCount();
		timer->enabled = true;
	}
}

void Timer_Abort(StateTable &state, const Common::String &timerName) {
	Common::SharedPtr<Timer> timer = StateTable_GetTimerByName(state, timerName);
	if (timer) {
		timer->enabled = false;
	}
}

void Timer_Halt(Common::SharedPtr<Timer> &timer) {
	if (timer->enabled) {
		timer->startTicks = TickCount() - timer->startTicks;
	}
}

void Timer_Resume(Common::SharedPtr<Timer> &timer) {
	timer->startTicks = TickCount() - timer->startTicks;
}

Common::SharedPtr<Position> Position::read(Common::SeekableReadStream *stream) {
	Common::SharedPtr<Position> pos(new Position);
	stream->hexdump(0x24);
	pos->levelId = stream->readSint16BE();
	pos->roomIndex = stream->readSint16BE();
	pos->cameraIndex = stream->readSint16BE();
	pos->viewIndex = stream->readSint16BE();
	pos->subViewIndex = stream->readSint16BE();
	pos->roomName = stream->readString(0, 4);
	pos->cameraName = stream->readString(0, 4);
	pos->viewName = stream->readString(0, 9);
	pos->subViewName = stream->readString(0, 9);
	debugC(4, Director::kDebugXObj, "HenryXObj: Position::read: levelId: %d, roomIndex: %d, cameraIndex: %d, viewIndex: %d, subViewIndex: %d, roomId: %s, cameraName: %s, viewName: %s, subViewName: %s", pos->levelId, pos->roomIndex, pos->cameraIndex, pos->viewIndex, pos->subViewIndex, pos->roomName.c_str(), pos->cameraName.c_str(), pos->viewName.c_str(), pos->subViewName.c_str());
	return pos;
}

void Position::write(Common::SeekableWriteStream *stream, Common::SharedPtr<Position> &pos) {
	if (!pos) {
		error("HenryXObj: Position::write: no data");
		return;
	}
	stream->writeSint16BE(pos->levelId);
	stream->writeSint16BE(pos->roomIndex);
	stream->writeSint16BE(pos->cameraIndex);
	stream->writeSint16BE(pos->viewIndex);
	stream->writeSint16BE(pos->subViewIndex);
	String_WritePad(stream, pos->roomName, 4);
	String_WritePad(stream, pos->cameraName, 4);
	String_WritePad(stream, pos->viewName, 9);
	String_WritePad(stream, pos->subViewName, 9);
}



Factor Factor::read(Common::SeekableReadStream *stream, bool small) {
	Factor result;
	stream->hexdump(small ? 6 : 10);
	result.type = (FactorType)stream->readByte();
	stream->readByte();
	result.num = stream->readSint32BE();
	result.range.start = result.num;
	if (!small) {
		result.range.end = stream->readSint32BE();
	} else {
		result.range.end = 0;
	}
	result.hasRange = result.range.end != 0;
	debugC(4, Director::kDebugXObj, "HenryXObj: Factor::read: type: %d, data: %08x %08x", result.type, (uint32)result.range.start, (uint32)result.range.end);
	return result;
}

void Factor::write(Common::SeekableWriteStream *stream, bool small, Factor &factor) {
	stream->writeByte(factor.type);
	stream->writeByte(0);
	if (small) {
		stream->writeSint32BE(factor.num);
	} else {
		stream->writeSint32BE(factor.range.start);
		stream->writeSint32BE(factor.range.end);
	}
}

int Factor_GetNumber(const Factor &factor) {
	return factor.num;
}

void Factor_SetNumber(Factor &factor, int32 value, FactorType type) {
	factor.num = value;
	factor.type = type;
}

Common::String Factor_GetString(const Factor &factor) {
	return factor.str;
}

void Factor_SetString(Factor &factor, const Common::String &str, FactorType type) {
	factor.str = str;
	factor.type = type;
}

Common::SharedPtr<StateVariable> StateVariable::read(Common::SeekableReadStream *stream) {
	Common::SharedPtr<StateVariable> var(new StateVariable);
	stream->hexdump(4);
	stream->skip(4);
	debugC(5, Director::kDebugXObj, "HenryXObj: StateVariable::read:");

	var->factor = Factor::read(stream, false);
	return var;
}

void StateVariable::write(Common::SeekableWriteStream *stream, Common::SharedPtr<StateVariable> var) {
	stream->writeUint32BE(0xbbbbbbbb);
	Factor::write(stream, false, var->factor);
}



Common::SharedPtr<StateVariable> StateTable_GetStateVariableByName(StateTable &state, const Common::String &name);
Common::SharedPtr<Item> StateTable_GetItemByName(StateTable &state, const Common::String &name);
Common::SharedPtr<Position> GetCurPosition(StateTable &state);

int Factor_Evaluate(StateTable &state, const Factor &input, FactorResult &result) {
	result.type = input.type;
	result.num = 0;
	result.str = Common::String();
	if (input.type < 8) {
		switch(input.type) {
		case kFactorNumber:
			result.num = Factor_GetNumber(input);
			result.str = Common::String::format("%d", result.num);
			break;
		case kFactorString:
			result.str = Factor_GetString(input);
			break;
		case kFactorStateVariable:
			{
				Common::String varName = Factor_GetString(input);
				Common::SharedPtr<StateVariable> var = StateTable_GetStateVariableByName(state, varName);
				if (var) {
					Factor_Evaluate(state, var->factor, result);
				}
			}
			break;
		case kFactorTimer:
			{
				Common::String timerName = Factor_GetString(input);
				Common::SharedPtr<Timer> timer = StateTable_GetTimerByName(state, timerName);
				result.num = 0;
				if (timer && timer->enabled) {
					uint32 ticks = TickCount();
					result.num = timer->duration + timer->startTicks - ticks;
				}
			}
			break;
		case kFactorItem:
			{
				Common::String itemName = Factor_GetString(input);
				Common::SharedPtr<Item> item = StateTable_GetItemByName(state, itemName);
				if (item)
					result.str = item->name;
			}
			break;
		case kFactorUnk:
			// An item location (0x2c here, 0x2e in bag, 0x2f in hand),
			// compared with an item in Comparison_IsComparisonMet
			result.num = Factor_GetNumber(input);
			break;
		case kFactorPosition:
			{
				Common::SharedPtr<Position> pos = GetCurPosition(state);
				int num = Factor_GetNumber(input);
				if (num >= 0) {
					num -= 0x1d;
					if (num == 0x1d) {
						result.str = pos->roomName;
					} else if (num < 0) {
						if (num == -2) {
							result.str = pos->cameraName;
						}
					} else if (num == 2) {
						result.str = pos->viewName;
					} else if (num < 0x1f) {
						result.str = pos->subViewName;
					}
				}
			}
			break;
		default:
			break;
		}
	}
	return 0;
}

void Factor_Read(Common::SeekableReadStream *stream, Factor &factor) {
	if ((factor.type >= 0) && (factor.type < 6) && (factor.type > 1)) {
		factor.str = String_Read(stream);
	}
}

void Factor_Write(Common::SeekableWriteStream *stream, Factor &factor) {
	if ((factor.type >= 0) && (factor.type < 6) && (factor.type > 1)) {
		String_Write(stream, factor.str);
	}
}


void EvalFactorCat(StateTable &state, FactorResult &fr, Common::String &result, bool space) {
	switch (fr.type) {
	case kFactorNumber:
	case kFactorTimer:
		fr.str = Common::String::format("%d", fr.num);
		break;
	case kFactorString:
	case kFactorItem:
	case kFactorUnk:
	case kFactorPosition:
		break;
	default:
		fr.str = Common::String("BadFactor");
		break;
	}
	if (space) {
		result += Common::String::format("%s  ", fr.str.c_str());
	} else {
		result += Common::String::format("%s", fr.str.c_str());
	}
}

void FactorCat(StateTable &state, Factor &factor, Common::String &result, bool space) {
	FactorResult local;
	Factor_Evaluate(state, factor, local);
	EvalFactorCat(state, local, result, space);
}



void StateVariable_Read(Common::SeekableReadStream *stream, Common::SharedPtr<StateVariable> &var) {
	uint32 pos= stream->pos();
	var->name = String_Read(stream);
	debugC(5, Director::kDebugXObj, "HenryXObj: StateVariable_Read: [%08x] name: %s", pos, var->name.c_str());
	if (var->factor.type == kFactorString) {
		var->factor.num = (int32)0xbbbbbbbb;
		var->factor.str = stream->readString(0, 0x20);
		debugC(5, Director::kDebugXObj, "HenryXObj: StateVariable_Read: [%08x] factor.str: \"%s\"", pos, var->factor.str.c_str());
	}
	if (var->factor.hasRange) {
		var->factor.range = Range_Read(stream);
	}
}

void StateVariable_Write(Common::SeekableWriteStream *stream, Common::SharedPtr<StateVariable> &var) {
	String_Write(stream, var->name);
	if (var->factor.type == kFactorString) {
		String_WritePad(stream, var->factor.str, 0x20);
	}
	if (var->factor.hasRange) {
		Range_Write(stream, var->factor.range);
	}
}

void StateVariable_Constrain(Common::SharedPtr<StateVariable> &var) {
	// Only number variables have a range. Setting the type here
	// unconditionally turned string variables into numbers.
	if (var && var->factor.type == kFactorNumber) {
		int32 value = Factor_GetNumber(var->factor);
		if (var->factor.hasRange) {
			if (var->factor.range.type == 0x48) {
				if (value < var->factor.range.start)
					value = var->factor.range.start;
				if (value > var->factor.range.end)
					value = var->factor.range.end;
			} else if (var->factor.range.type == 0x32) {
				if (value < var->factor.range.start)
					value = var->factor.range.end;
				if (value > var->factor.range.end)
					value = var->factor.range.start;
			}
		}
		Factor_SetNumber(var->factor, value, kFactorNumber);
	}
}

void StateVariable_SetNumValue(Common::SharedPtr<StateVariable> &var, int value) {
	if (var) {
		StateVariable_Constrain(var);
		Factor_SetNumber(var->factor, value, kFactorNumber);
	}
}

void StateVariable_SetStrValue(Common::SharedPtr<StateVariable> &var, const Common::String &value) {
	if (var) {
		Factor_SetString(var->factor, value, kFactorString);
	}
}

Operator Operator::read(Common::SeekableReadStream *stream) {
	Operator op;
	stream->hexdump(2);
	op.data = stream->readSint16BE();
	debugC(4, Director::kDebugXObj, "HenryXObj: Operator::read: %04x", op.data);
	return op;
}

void Operator_Read(Common::SeekableReadStream *stream, Operator &op) {

}


Common::SharedPtr<Expression> Expression::read(Common::SeekableReadStream *stream) {
	Common::SharedPtr<Expression> result(new Expression);
	result->type = stream->readSByte();
	stream->seek(-1, SEEK_CUR);
	if (result->type == 0x65) {
		stream->hexdump(0x12);
		stream->skip(2);
		short factorCount = ListRef_Read(stream, 0x6);
		short operatorCount = ListRef_Read(stream, 0x2);
		debugC(5, Director::kDebugXObj, "HenryXObj: Expression::read: type: %d, factorCount: %d, operatorCount: %d", result->type, factorCount, operatorCount);
		for (int i = 0; i < factorCount; i++) {
			result->factors.push_back(Factor::read(stream, true));
		}
		for (auto &it : result->factors) {
			Factor_Read(stream, it);
		}
		for (int i = 0; i < operatorCount; i++) {
			result->operators.push_back(Operator::read(stream));
		}
		for (auto &it : result->operators) {
			Operator_Read(stream, it);
		}

	} else {
		debugC(5, Director::kDebugXObj, "HenryXObj: Expression::read: plain factor");
		result->isPlainFactor = true;
		result->plainFactor = Factor::read(stream, true);
		Factor_Read(stream, result->plainFactor);
	}
	return result;
}

void Expression_Evaluate(StateTable &state, Common::SharedPtr<Expression> &expr, FactorResult &result) {
	if (!expr) {
		error("HenryXObj: Expression_Evaluate: null pointer");
		return;
	}
	FactorResult local;
	if (!expr->isPlainFactor) {
		Factor base = expr->factors[0];
		Factor_Evaluate(state, base, result);
		for (short i = 0; i < (short)expr->operators.size(); i++) {
			Operator op = expr->operators[i];
			Factor subject = expr->factors[i+1];
			Factor_Evaluate(state, subject, local);
			switch (local.type) {
			case kFactorNumber:
			case kFactorTimer:
				if (op.data >= 0) {
					if (op.data == kOpSub) {
						result.num -= local.num;
						result.type = kFactorNumber;
					} else if (op.data == kOpAdd) {
						result.num += local.num;
						result.type = kFactorNumber;
					}
				}
				break;
			case kFactorString:
			case kFactorUnk3:
				if (op.data >= 0) {
					if (op.data == kOpAdd) {
						result.str += local.str;
						result.type = kFactorString;
					}
				}
				break;
			default:
				break;
			}
		}
	} else {
		Factor_Evaluate(state, expr->plainFactor, result);
	}
	return;
}



Response Response::read(Common::SeekableReadStream *stream) {
	Response response;
	stream->hexdump(0x14);
	response.type = (ResponseCode)stream->readSByte();
	stream->readByte();
	for (int i = 0; i < 9; i++) {
		response.payload[i] = stream->readSint16BE();
	}
	stream->seek(-0x12, SEEK_CUR);
	response.field2str = stream->readString(0, 0x4);
	response.field6str = stream->readString(0, 0xe);
	stream->seek(-0xa, SEEK_CUR);
	response.fieldastr = stream->readString(0, 0xa);
	debugC(5, Director::kDebugXObj, "HenryXObj: Response::read: type: %02x", response.type);
	return response;
};

void Response_Read(Common::SeekableReadStream *stream, Response &response);

Comparison Comparison::read(Common::SeekableReadStream *stream) {
	Comparison comp;
	stream->hexdump(0xc);
	stream->skip(0x8);
	comp.op = (ComparisonOp)stream->readSint16BE();
	comp.join = (ComparisonOp)stream->readSByte();
	comp.unk3 = stream->readSByte();
	debugC(5, Director::kDebugXObj, "HenryXObj: Comparison::read: op: %d, join: %d, unk3: %d", comp.op, comp.join, comp.unk3);
	return comp;
}

void Comparison_Read(Common::SeekableReadStream *stream, Comparison &comp) {
	comp.lhs = Expression::read(stream);
	comp.rhs = Expression::read(stream);
}


ComparisonSet ComparisonSet::read(Common::SeekableReadStream *stream) {
	ComparisonSet set;
	stream->hexdump(0x10);
	set.comparisonCount = stream->readSint16BE();
	stream->skip(6);
	set.responseCount = stream->readSint16BE();
	stream->skip(6);
	debugC(5, Director::kDebugXObj, "HenryXObj: ComparisonSet::read: comparisonCount: %d, responseCount: %d", set.comparisonCount, set.responseCount);
	return set;
}

void ComparisonSet_Read(Common::SeekableReadStream *stream, ComparisonSet &set) {
	for (int i = 0; i < set.comparisonCount; i++) {
		set.comparisons.push_back(Comparison::read(stream));
	}
	for (auto &it : set.comparisons) {
		Comparison_Read(stream, it);
	}
	for (int i = 0; i < set.responseCount; i++) {
		set.responses.push_back(Response::read(stream));
	}
	for (auto &it : set.responses) {
		Response_Read(stream, it);
	}
}

bool StateTable_IsItemAtLocation(StateTable &state, const Common::SharedPtr<Item> &item);

bool Comparison_IsComparisonMet(StateTable &state, Comparison &comp) {
	FactorResult lhs;
	FactorResult rhs;
	Expression_Evaluate(state, comp.lhs, lhs);
	Expression_Evaluate(state, comp.rhs, rhs);
	bool result = false;
	if ((lhs.type == kFactorItem) || (rhs.type == kFactorItem)) {
		FactorResult *l = (lhs.type == kFactorItem) ? &lhs : &rhs;
		FactorResult *r = (lhs.type == kFactorItem) ? &rhs : &lhs;
		Common::SharedPtr<Item> item = StateTable_GetItemByName(state, l->str);
		if (item && (r->type == kFactorUnk)) {
			int unk = r->num;
			if (unk >= 0) {
				if (unk == 0x2e) {
					result = item->where == kItemInBag;
					if (comp.op != kOpEq)
						result = !result;
				} else if (unk < 0x2e) {
					if (unk == 0x2c) {
						result = StateTable_IsItemAtLocation(state, item);
						if (comp.op != kOpEq)
							result = !result;
					}
				} else if (unk < 0x30) {
					result = item->where == kItemInHand;
					if (comp.op != kOpEq)
						result = !result;
				}
			}
		}
	} else {
		result = (lhs.type == kFactorString) || (lhs.type == kFactorPosition);
		bool test = (rhs.type == kFactorString) || (rhs.type == kFactorPosition);
		if (result && test) {
			switch (comp.op) {
			case kOpTrue:
				result = true;
				break;
			case kOpContains:
				result = lhs.str.contains(rhs.str);
				break;
			case kOpEq:
				result = lhs.str.equals(rhs.str);
				break;
			case kOpNotEq:
				result = !lhs.str.equals(rhs.str);
				break;
			case kOpNotContains:
				result = !lhs.str.contains(rhs.str);
				break;
			default:
				result = false;
				break;
			}
		} else {
			result = ((rhs.type == kFactorNumber) || (rhs.type == kFactorTimer));
			test = ((lhs.type == kFactorNumber) || (lhs.type == kFactorTimer));
			if (result && test) {
				switch (comp.op) {
				case kOpTrue:
					result = true;
					break;
				case kOpNotEq:
					result = lhs.num != rhs.num;
					break;
				case kOpLessThan:
					result = lhs.num < rhs.num;
					break;
				case kOpLessThanEq:
					result = lhs.num <= rhs.num;
					break;
				case kOpEq:
					result = lhs.num == rhs.num;
					break;
				case kOpGreatThan:
					result = lhs.num > rhs.num;
					break;
				case kOpGreatThanEq:
					result = lhs.num >= rhs.num;
					break;
				case kOpContains:
					result = (lhs.num & rhs.num) != 0;
					break;
				case kOpNotContains:
					result = (lhs.num & rhs.num) == 0;
					break;
				default:
					result = false;
					break;
				}
			} else {
				result = false;
			}
		}
	}
	return result;
}

bool AreConditionsMet(StateTable &state, ComparisonSet &set) {
	if (set.comparisons.empty())
		return true;
	Comparison &orig = set.comparisons[0];
	bool result = Comparison_IsComparisonMet(state, orig);
	ComparisonOp unk = orig.join;
	for (short i = 1; i < (short)set.comparisons.size(); i++) {
		bool test2 = Comparison_IsComparisonMet(state, set.comparisons[i]);
		if (unk == kOpAnd) {
			result = !(!result || !test2);
		}
		if (unk == kOpOr) {
			result = !(!result && !test2);
		}
		unk = set.comparisons[i].join;
	}
	return result;
}


void SwitchStmt_Read(Common::SeekableReadStream *stream, Response &response) {
	if ((response.payload[1] != 16) && (response.payload[5] != 20)) {
		error("SwitchStmt_Read: unpacker has gone off the rails");
		return;
	}
	for (int i = 0; i < response.payload[0]; i++) {
		response.comparisons.push_back(ComparisonSet::read(stream));
	}
	for (auto &it : response.comparisons) {
		ComparisonSet_Read(stream, it);
	}
	for (int i = 0; i < response.payload[4]; i++) {
		response.responses.push_back(Response::read(stream));
	}
	for (auto &it : response.responses) {
		Response_Read(stream, it);
	}
}

void CallAction_Read(Common::SeekableReadStream *stream, Response &response) {
	response.str = Common::SharedPtr<Common::String>(new Common::String(String_Read(stream)));
	if (response.payload[3] != 6) {
		error("HenryXOobj: CallAction_Read: decoder has gone off the rails");
		return;
	}
	for (int i = 0; i < response.payload[2]; i++) {
		response.factors.push_back(Factor::read(stream, true));
	}
	for (auto &it : response.factors) {
		Factor_Read(stream, it);
	}

}

void Response_Read(Common::SeekableReadStream *stream, Response &response) {
	if (response.type >= 0) {
		if (response.type == kResponsePicture) {
			response.expr = Expression::read(stream);
			if ((response.payload[5] | response.payload[6]) != 0) {
				response.expr2 = Expression::read(stream);
			}
			return;
		} else if (response.type < kResponsePicture) {
			if (response.type == kResponseHandler) {
				response.str = Common::SharedPtr<Common::String>(new Common::String(String_Read(stream)));
				if ((response.payload[3] != 6)) {
					error("HenryXObj: Response_Read: decoder has gone off the rails");
					return;
				}

				for (int i = 0; i < response.payload[2]; i++) {
					response.factors.push_back(Factor::read(stream, true));
				}
				for (auto &it : response.factors) {
					Factor_Read(stream, it);
				}
				return;
			}
			if (response.type < kResponseHandler) {
				if (response.type == kResponseCallAction) {
					CallAction_Read(stream, response);
					return;
				}
				if (response.type == kResponseAudio) {
					response.expr = Expression::read(stream);
					return;
				}
				return;
			}
			if (response.type == kResponseItem) {
				response.expr = Expression::read(stream);
				return;
			}
			if (response.type > 0x2c) {
				return;
			}
			if (response.type > 0x29) {
				return;
			}
		} else {
			if (response.type == kResponseTimer) {
				response.str = Common::SharedPtr<Common::String>(new Common::String(String_Read(stream)));
				return;
			}
			if (response.type > 0x53) {
				if (response.type != kResponseVideo)
					return;
				response.expr = Expression::read(stream);
				return;
			}
			if (response.type != 0x51) {
				if (response.type > 0x50) {
					return;
				}
				if (response.type != kResponseSetVariable) {
					return;
				}
				response.str = Common::SharedPtr<Common::String>(new Common::String(String_Read(stream)));
				if ((response.payload[3] | response.payload[4]) == 0) {
					return;
				}
				response.expr3 = Expression::read(stream);
				return;
			}
		}
		SwitchStmt_Read(stream, response);
	}
}


Common::SharedPtr<Action> Action::read(Common::SeekableReadStream *stream) {
	Common::SharedPtr<Action> action(new Action);
	stream->hexdump(0x24);
	action->responseCount = stream->readSint16BE();
	stream->skip(6);
	action->unk = stream->readSByte();
	if ((action->unk >= 0) && (action->unk < 0x40) && (action->unk > 0x3d)) {
		action->name = stream->readString(0, 9);
		action->rectCount = stream->readSint16BE();
		stream->skip(6);
	} else {
		action->name = stream->readString(0, 17);
	}

	action->cursor = stream->readString(0, 10);
	debugC(5, Director::kDebugXObj, "HenryXObj: Action::read: responseCount: %d, unk: %d, rectCount: %d, name: \"%s\", cursor: \"%s\"", action->responseCount, action->unk, action->rectCount, action->name.c_str(), action->cursor.c_str());
	return action;
}

void Action_Read(Common::SeekableReadStream *stream, Common::SharedPtr<Action> &action) {
	for (int i = 0; i < action->responseCount; i++) {
		action->responses.push_back(Response::read(stream));
	}
	for (auto &it : action->responses) {
		Response_Read(stream, it);
	}
	for (int i = 0; i < action->rectCount; i++) {
		action->rects.push_back(Rect_Read(stream));
	}
}

Common::Rect Action_GetRect(const Common::SharedPtr<Action> &action, short index) {
	if (action && (index >= 0) && (index < (short)action->rects.size())) {
		return action->rects[index];
	}
	return Common::Rect();
}

byte CheckActionForOnlyOnce(StateTable &state, byte unk1, short unk2, Common::String &varName) {
	Common::SharedPtr<StateVariable> var;
	if (unk2 == 0x3c) {
		var = StateTable_GetStateVariableByName(state, varName);
		if (var && (var->factor.type == kFactorNumber)) {
			if (var->factor.num == 1)
				return 0;
			if (unk1 == 0)
				var->factor.num = 1;
		}
	}
	return 1;
}

void Response_AddResponseList(StateTable &state, byte unk, Common::String &result, Common::Array<Response> &responses);

void Response_AddActiveSwitch(StateTable &state, byte unk, Common::String &result, Response &response) {
	bool met = false;
	for (auto &it : response.comparisons) {
		if (AreConditionsMet(state, it)) {
			met = true;
			Response_AddResponseList(state, unk, result, it.responses);
		}
	}
	if (!met && !response.responses.empty()) {
		Response_AddResponseList(state, unk, result, response.responses);
	}
}

void GetRoutineActions(StateTable &state, byte bitfield, byte unk1, byte unk2, const Common::String &name, Common::String &result);
void PlayerPlacesItem(StateTable &state, Common::SharedPtr<Item> &item, const Common::String &itemName);
void PlayerTakesItem(StateTable &state, Common::SharedPtr<Item> &item, const Common::String &itemName);
Common::SharedPtr<Image> GetImageByName(StateTable &state, const Common::String &name);
Common::SharedPtr<Video> GetVideoByName(StateTable &state, const Common::String &name);

void Response_AddResponseList(StateTable &state, byte unk, Common::String &result, Common::Array<Response> &responses) {
	FactorResult local1;
	FactorResult local2;
	for (short i = 0; i < (short)responses.size(); i++) {
		Response &response = responses[i];
		debugC(5, kDebugXObj, "HenryXObj: Response_AddResponseList: responses[%d].type: 0x%02x", i, response.type);
		switch (response.type) {
		case kResponseAudio:
			{
				Expression_Evaluate(state, response.expr, local1);
				short mode = response.payload[2] >> 8;
				short unk1 = response.payload[2] & 0xff;
				if (CheckActionForOnlyOnce(state, unk, mode, local1.str)) {
					local2.str = local1.str;
					result += Common::String("Audio ");
					switch (mode) {
					case kResponseNoMode:
						result += Common::String("NoMode  ");
						break;
					case kResponseLooping:
						result += Common::String("Looping  ");
						break;
					case kResponseOn:
					case 0x3c:
						result += Common::String("On ");
						break;
					default:
						break;
					}
					if (unk1 == kResponseSynch) {
						result += Common::String("Synch  ");
					} else {
						result += Common::String("ASynch  ");
					}
					result += local2.str;
					result += Common::String("\r");
				}
			}
			break;
		case kResponseCallAction:
			if (response.str->equals("random")) {
				if ((unk == 0) && (response.factors.size() >= 3)) {
					Factor &fact = response.factors[0];
					if (fact.type == kFactorStateVariable) {
						Common::String name = Factor_GetString(fact);
						Common::SharedPtr<StateVariable> var1 = StateTable_GetStateVariableByName(state, name);
						if (var1) {
							Factor_Evaluate(state, response.factors[1], local2);
							int lower = local2.num;
							Factor_Evaluate(state, response.factors[2], local2);
							int upper = local2.num;
							StateVariable_SetNumValue(var1, LocalRandom(lower, upper));
						}
					}
				}
			} else {
				GetRoutineActions(state, 0xff, 0, unk, *response.str, result);
			}
			break;
		case kResponseCloseUp:
			result += Common::String::format("CloseUp  %s  %s  \r", response.field2str.c_str(), response.field6str.c_str());
			break;
		case kResponseEndMouseScan:
			state.mouseScan = 0;
			break;
		case kResponseHandler:
			result += Common::String::format("Handler  %s  ", response.str->c_str());
			for (auto &it : response.factors) {
				FactorCat(state, it, result, true);
			}
			result += Common::String("\r");
			break;
		case 0x29:
		case 0x51:
			Response_AddActiveSwitch(state, unk, result, response);
			break;
		case kResponseItem:
			{
				Expression_Evaluate(state, response.expr, local1);
				Common::SharedPtr<Item> item = StateTable_GetItemByName(state, local1.str);
				if (item) {
					if (Item_IsItemInHand(item) || StateTable_IsItemAtLocation(state, item)) {
						result += Common::String::format("ItemContainer  %s  ", item->name.c_str());
						PointCat(result, Common::Point(response.payload[3], response.payload[2]));
						if (!StateTable_IsItemAtLocation(state, item)) {
							if (!Item_IsItemInHand(item)) {
								result += Common::String("  NotPresent ");
							} else {
								if (unk == 0) {
									PlayerPlacesItem(state, item, Common::String());
								}
								result += Common::String("  InHand ");
							}
						} else if (state.itemNameInHand.empty()) {
							if (unk == 0) {
								PlayerTakesItem(state, item, Common::String());
							}
							result += Common::String("  Present ");
						} else {
							result += Common::String("  HandFull ");
						}
						Item_TypeToStr(item, result);
						Item_KindToStr(item->kind, result);
						result += Common::String::format("%s\r", response.fieldastr.c_str());
					}
				}
			}
			break;
		case kResponseMove:
			result += Common::String::format("Move  %s  %s  %s\r", response.field2str.c_str(), response.field6str.c_str(), response.fieldastr.c_str());
			break;
		case kResponsePicture:
			{
				Expression_Evaluate(state, response.expr, local1);
				char test = (char)(response.payload[2] >> 8);
				if (CheckActionForOnlyOnce(state, unk, test, local1.str)) {
					result += Common::String("Picture  ");
					switch (test) {
					case kResponseMove:
						result += Common::String("Move  ");
						break;
					case kResponseOff:
						result += Common::String("Off  ");
						break;
					case kResponseOn:
						result += Common::String("On  ");
						break;
					case kResponseOnFront:
						result += Common::String("OnFront  ");
						break;
					case kResponseSwap:
						result += Common::String("Swap  ");
						break;
					default:
						warning("HenryXObj: Response_AddResponseList: unhandled picture instruction type %d", test);
						result += Common::String("What?");
						break;
					}

				}
				if (test != kResponseOff) {
					if (response.payload[4] == -1) {
						Common::SharedPtr<Image> img = GetImageByName(state, local1.str);
						if (!img) {
							result += Common::String::format("Missing  %s  \r", local1.str.c_str());
							break;
						}
						PointCat(result, Common::Point(response.payload[5], response.payload[4]));
					} else {
						PointCat(result, Common::Point(response.payload[4], response.payload[3]));
					}
				}
				result += Common::String::format("%s  ", local1.str.c_str());
				if (test == kResponseSwap) {
					Expression_Evaluate(state, response.expr2, local1);
					EvalFactorCat(state, local1, result, 0);
				}
				result += Common::String("\r");
			}
			break;
		case kResponseSetVariable:
			{
				Common::SharedPtr<StateVariable> var = StateTable_GetStateVariableByName(state, *response.str);
				if (!var) {
					result += Common::String::format("*Cant find variable to set: %s", response.str->c_str());
				} else {
					char test = (char)(response.payload[2] >> 8);

					switch (test) {
					case 0x18:
					case 0x4a:
					case 0x55:
						if (unk == 0) {
							Expression_Evaluate(state, response.expr2, local1);
							int value = Factor_GetNumber(var->factor);
							if (test == 0x4a) {
								value |= local1.num;
							} else if (test < 0x4a) {
								if (test == 0x18) {
									value &= ~local1.num;
								}
							} else if (test == 0x55) {
								if ((value & (local1.num == 0)) == 0) {
									value &= ~local1.num;
								} else {
									value |= local1.num;
								}
							}
							Factor_SetNumber(var->factor, value, kFactorNumber);
						}
						break;
					case 0x08:
						if (unk == 0) {
							Factor_SetNumber(var->factor, Factor_GetNumber(var->factor) - 1, kFactorNumber);
						}
						break;
					case 0x05:
						if (unk == 0) {
							Factor_SetNumber(var->factor, Factor_GetNumber(var->factor) + 1, kFactorNumber);
						}
						break;
					case 0x0c:
						if (unk == 0) {
							Expression_Evaluate(state, response.expr3, local1);
							if ((var->factor.type == local1.type) && (local1.type > 0)) {
								if (local1.type == kFactorString) {
									Factor_SetString(var->factor, local1.str, kFactorString);
								} else if (local1.type == kFactorNumber) {
									Factor_SetNumber(var->factor, local1.num, kFactorNumber);
								}
							}
						}
						break;
					case 0x36:
						if (unk == 0) {
							Factor_SetNumber(var->factor, Factor_GetNumber(var->factor) == 0, kFactorNumber);
						}
						break;
					default:
						break;
					}
				}
				StateVariable_Constrain(var);
			}
			break;
		case kResponseTimer:
			result += Common::String::format("Timer  %s  %s\r", response.str->c_str(), response.field6str.c_str());
			break;
		case kResponseVideo:
			{
				Expression_Evaluate(state, response.expr, local1);
				char mode = (char)(response.payload[2] >> 8);
				if (CheckActionForOnlyOnce(state, unk, mode, local1.str)) {
					result += Common::String("Video  ");
					switch (mode) {
					case kResponseNoMode:
						result += Common::String("NoMode");
						break;
					case kResponseLooping:
						result += Common::String("Looping");
						break;
					case kResponseOff:
						result += Common::String("Off");
						break;
					case kResponseOn:
						result += Common::String("On");
						break;
					default:
						warning("HenryXObj: Response_AddResponseList: unhandled video instruction type %d", mode);
						result += Common::String("What?");
						break;
					}
					result += Common::String("   ");
					if (mode != kResponseOff) {
						if (response.payload[4] == -1) {
							Common::SharedPtr<Video> video = GetVideoByName(state, local1.str);
							if (!video) {
								result += Common::String::format("Missing  %s\r", local1.str.c_str());
								break;
							}
							PointCat(result, video->loc);
						} else {
							PointCat(result, Common::Point(response.payload[4], response.payload[3]));
						}
						if ((response.payload[5] >> 8) == kResponseSynch) {
							result += Common::String("Synch  ");
						} else {
							result += Common::String("ASynch  ");
						}
						if ((response.payload[6] & 0xff) == 1) {
							result += Common::String("DeferCleanUp  ");
						} else {
							result += Common::String("CleanUp  ");
						}
						if ((response.payload[5] & 0xff) == 0) {
							result += Common::String("PlayDropFrame ");
						} else {
							result += Common::String("PlayEveryFrame ");
						}
						if ((response.payload[6] >> 8) == -2) {
							result += Common::String("PlayAtMoviesRate ");
						} else if ((response.payload[6] >> 8) == -1) {
							result += Common::String("PlayAsFastAsPossible ");
						} else {
							result += Common::String::format("%d  ", (response.payload[6] >> 8));
						}
						result += Common::String::format("%s\r", local1.str.c_str());
					}
				}
			}
			break;
		default:
			warning("HenryXObj: Response_AddResponseList: unhandled response type %d", response.type);
			break;
		}

	}
	debugC(5, kDebugXObj, "HenryXObj: Response_AddResponseList: %s", formatStringForDump(result).c_str());

}

void Response_AddAction(StateTable &state, byte unk, Common::String &result, Common::SharedPtr<Action> &action) {
	if (action) {
		Response_AddResponseList(state, unk, result, action->responses);
	}
}


Common::SharedPtr<View> View::read(Common::SeekableReadStream *stream) {
	Common::SharedPtr<View> view(new View);
	stream->hexdump(0x16);
	// this structure seems to be some weird union
	view->name = stream->readString(0, 10);
	stream->seek(-6, SEEK_CUR);
	view->unk1 = stream->readSint16BE();
	view->unk2 = stream->readString(0, 4);
	stream->readSint32BE(); // expr pointer
	view->actionCount = stream->readSint16BE();
	stream->skip(6);
	debugC(5, Director::kDebugXObj, "HenryXObj: View::read: name: %s, unk1: %d, unk2: %s, actionCount: %d", view->name.c_str(), view->unk1, view->unk2.c_str(), view->actionCount);

	return view;
}

void View_Read(Common::SeekableReadStream *stream, Common::SharedPtr<View> &view) {
	view->imageNameExpr = Expression::read(stream);
	for (int i = 0; i < view->actionCount; i++) {
		view->actions.push_back(Action::read(stream));
	}
	for (auto &it : view->actions) {
		Action_Read(stream, it);
	}
}


Common::SharedPtr<Camera> Camera::read(Common::SeekableReadStream *stream) {
	Common::SharedPtr<Camera> cam(new Camera);
	stream->hexdump(0x14);
	cam->name = stream->readString(0, 4);
	cam->viewCount = stream->readSint16BE();
	stream->skip(6);
	cam->actionCount = stream->readSint16BE();
	stream->skip(6);
	debugC(5, Director::kDebugXObj, "HenryXObj: Camera::read: name: %s, viewCount: %d, actionCount: %d", cam->name.c_str(), cam->viewCount, cam->actionCount);
	return cam;
}

void Camera_Read(Common::SeekableReadStream *stream, Common::SharedPtr<Camera> &camera) {
	for (int i = 0; i < camera->viewCount; i++) {
		camera->views.push_back(View::read(stream));
	}
	for (auto &it : camera->views) {
		View_Read(stream, it);
	}
	for (int i = 0; i < camera->actionCount; i++) {
		camera->actions.push_back(Action::read(stream));
	}
	for (auto &it : camera->actions) {
		Action_Read(stream, it);
	}
}

Common::SharedPtr<View> Camera_GetView(Common::SharedPtr<Camera> &cam, short index) {
	Common::SharedPtr<View> view;
	if (cam && (index >= 0) && (index < (short)cam->views.size())) {
		view = cam->views[index];
	}
	return view;
}

Common::SharedPtr<Room> GetCorrectRoom(StateTable &state);

Common::SharedPtr<Image> Image::read(Common::SeekableReadStream *stream) {
	Common::SharedPtr<Image> image(new Image);
	stream->hexdump(0xe);
	image->name = stream->readString(0, 0xa);
	image->loc.y = stream->readSint16BE();
	image->loc.x = stream->readSint16BE();
	debugC(5, Director::kDebugXObj, "HenryXObj: Image::read: name: %s, loc: %d, %d", image->name.c_str(), image->loc.x, image->loc.y);
	return image;
}

void Image_Read(Common::SeekableReadStream *stream, Common::SharedPtr<Image> &image) {
}

Common::SharedPtr<Image> GetImageByName(StateTable &state, const Common::String &name) {
	Common::SharedPtr<Image> img;
	Common::SharedPtr<Room> room = GetCorrectRoom(state);
	if (room) {
		for (auto &it : room->images) {
			if (it->name == name) {
				img = it;
				break;
			}
		}
	}
	return img;
}

Common::SharedPtr<Audio> Audio::read(Common::SeekableReadStream *stream) {
	Common::SharedPtr<Audio> audio(new Audio);
	stream->hexdump(0xa);
	audio->name = stream->readString(0, 0xa);
	debugC(5, Director::kDebugXObj, "HenryXObj: Audio::read: name: %s", audio->name.c_str());
	return audio;
}

void Audio_Read(Common::SeekableReadStream *stream, Common::SharedPtr<Audio> &audio) {
}

Common::SharedPtr<Audio> GetAudioByName(StateTable &state, const Common::String &name) {
	Common::SharedPtr<Audio> audio;
	Common::SharedPtr<Room> room = GetCorrectRoom(state);
	if (room) {
		for (auto &it : room->audios) {
			if (it->name == name) {
				audio = it;
				break;
			}
		}
	}
	return audio;
}

Common::SharedPtr<Video> Video::read(Common::SeekableReadStream *stream) {
	Common::SharedPtr<Video> video(new Video);
	stream->hexdump(0xe);
	video->name = stream->readString(0, 0xa);
	video->loc.y = stream->readSint16BE();
	video->loc.x = stream->readSint16BE();
	debugC(5, Director::kDebugXObj, "HenryXObj: Video::read: name: %s, loc: %d, %d", video->name.c_str(), video->loc.x, video->loc.y);
	return video;
}

void Video_Read(Common::SeekableReadStream *stream, Common::SharedPtr<Video> &video) {
}

Common::SharedPtr<Video> GetVideoByName(StateTable &state, const Common::String &name) {
	Common::SharedPtr<Video> video;
	Common::SharedPtr<Room> room = GetCorrectRoom(state);
	if (room) {
		for (auto &it : room->videos) {
			if (it->name == name) {
				video = it;
				break;
			}
		}
	}
	return video;
}

Common::SharedPtr<Room> Room::read(Common::SeekableReadStream *stream) {
	Common::SharedPtr<Room> result(new Room);
	stream->hexdump(0x3e);
	result->levelName = stream->readString(0, 4);
	result->levelId = stream->readSint16BE();
	result->cameraCount = stream->readSint16BE();
	stream->skip(6);
	result->viewCount = stream->readSint16BE();
	stream->skip(6);
	result->actionCount = stream->readSint16BE();
	stream->skip(6);
	result->stateVariableCount = stream->readSint16BE();
	stream->skip(6);
	result->imageCount = stream->readSint16BE();
	stream->skip(6);
	result->audioCount = stream->readSint16BE();
	stream->skip(6);
	result->videoCount = stream->readSint16BE();
	stream->skip(6);
	debugC(4, Director::kDebugXObj, "HenryXObj: Room::read: levelName: %s, levelId: %d, cameraCount: %d, viewCount: %d, actionCount: %d, stateVariableCount: %d, imageCount: %d, audioCount: %d, videoCount: %d", result->levelName.c_str(), result->levelId, result->cameraCount, result->viewCount, result->actionCount, result->stateVariableCount, result->imageCount, result->audioCount, result->videoCount);
	return result;
}

void Room_Read(Common::SeekableReadStream *stream, Common::SharedPtr<Room> &room) {
	for (int i = 0; i < room->cameraCount; i++) {
		room->cameras.push_back(Camera::read(stream));
	}
	for (auto &it : room->cameras) {
		Camera_Read(stream, it);
	}
	for (int i = 0; i < room->viewCount; i++) {
		room->views.push_back(View::read(stream));
	}
	for (auto &it : room->views) {
		View_Read(stream, it);
	}
	for (int i = 0; i < room->actionCount; i++) {
		room->actions.push_back(Action::read(stream));
	}
	for (auto &it : room->actions) {
		Action_Read(stream, it);
	}
	for (int i = 0; i < room->stateVariableCount; i++) {
		room->stateVariables.push_back(StateVariable::read(stream));
	}
	for (auto &it : room->stateVariables) {
		StateVariable_Read(stream, it);
	}
	for (int i = 0; i < room->imageCount; i++) {
		room->images.push_back(Image::read(stream));
	}
	for (auto &it : room->images) {
		Image_Read(stream, it);
	}
	for (int i = 0; i < room->audioCount; i++) {
		room->audios.push_back(Audio::read(stream));
	}
	for (auto &it : room->audios) {
		Audio_Read(stream, it);
	}
	for (int i = 0; i < room->videoCount; i++) {
		room->videos.push_back(Video::read(stream));
	}
	for (auto &it : room->videos) {
		Video_Read(stream, it);
	}
}

Common::SharedPtr<Room> StateTable_GetRoom(StateTable &state, short roomIndex) {
	Common::SharedPtr<Room> result;
	if (roomIndex != -1) {
		result = state.rooms[roomIndex];
	}
	return result;
}


Common::SharedPtr<Room> GetCurrentRoom(StateTable &state) {
	Common::SharedPtr<Room> result;
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	return StateTable_GetRoom(state, pos->roomIndex);
}

Common::SharedPtr<Camera> GetCurrentCamera(StateTable &state) {
	Common::SharedPtr<Room> room = GetCurrentRoom(state);
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	Common::SharedPtr<Camera> cam;
	if (room && pos && (pos->cameraIndex != -1)) {
		cam = room->cameras[pos->cameraIndex];
	}
	return cam;
}

Common::SharedPtr<View> GetCurrentSubView(StateTable &state) {
	Common::SharedPtr<Room> room = GetCurrentRoom(state);
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	Common::SharedPtr<View> view;
	if (room && pos && (pos->subViewIndex != -1)) {
		view = room->views[pos->subViewIndex];
	}
	return view;
}

Common::SharedPtr<View> GetCurrentView(StateTable &state) {
	Common::SharedPtr<Room> room = GetCurrentRoom(state);
	Common::SharedPtr<Camera> cam = GetCurrentCamera(state);
	Common::SharedPtr<View> view;
	if (room) {
		view = GetCurrentSubView(state);
	}
	if (cam && !view) {
		Common::SharedPtr<Position> pos = GetCurPosition(state);
		if (pos && (pos->viewIndex != -1) && (pos->viewIndex < (short)cam->views.size())) {
			view = cam->views[pos->viewIndex];
		}
	}
	return view;
}


Common::SharedPtr<Position> GetCurPosition(StateTable &state) {
	return state.curPosition;
}

Common::SharedPtr<Position> GetPreviousPosition(StateTable &state) {
	return state.prevPosition;
}


Common::SharedPtr<Room> GetCorrectRoom(StateTable &state) {
	Common::SharedPtr<Room> result;
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	short index = pos->roomIndex;
	if (state.usePrevPosition == 1) {
		index = state.prevPosition->roomIndex;
	}
	if (index != -1) {
		result = StateTable_GetRoom(state, index);
	}
	return result;
}

Common::SharedPtr<Camera> GetCorrectCamera(StateTable &state) {
	Common::SharedPtr<Camera> cam;
	Common::SharedPtr<Room> room = GetCorrectRoom(state);
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	short index = pos->cameraIndex;
	if (state.usePrevPosition == 1) {
		index = state.prevPosition->cameraIndex;
	}
	if (index != -1) {
		cam = room->cameras[index];
	}
	return cam;
}

Common::SharedPtr<View> GetCorrectSubView(StateTable &state) {
	Common::SharedPtr<View> subView;
	Common::SharedPtr<Room> room = GetCorrectRoom(state);
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	short index = pos->subViewIndex;
	if (state.usePrevPosition == 1) {
		index = state.prevPosition->subViewIndex;
	}
	if (index != -1) {
		subView = room->views[index];
	}
	return subView;
}

Common::SharedPtr<View> GetCorrectView(StateTable &state) {
	Common::SharedPtr<View> view;
	Common::SharedPtr<Room> room = GetCorrectRoom(state);
	Common::SharedPtr<Camera> cam = GetCorrectCamera(state);
	if (!room) {
		view = GetCorrectSubView(state);
	}
	if (cam && !view) {
		Common::SharedPtr<Position> pos = GetCurPosition(state);
		short index = pos->viewIndex;
		if (state.usePrevPosition == 1) {
			index = state.prevPosition->viewIndex;
		}
		if (index != -1) {
			view = cam->views[index];
		}
	}

	return view;
}

short FindRoom(Common::Array<Common::SharedPtr<Room>> &rooms, const Common::String &levelName, Common::SharedPtr<Room> &result) {
	short index = -1;
	for (short i = 0 ; i < (short)rooms.size(); i++) {
		if (rooms[i]->levelName == levelName) {
			index = (short)i;
			result = rooms[i];
			break;
		}
	}
	return index;
}

void StateTable_LoadRoom(StateTable &state, Common::SharedPtr<Room> &room);

Common::SharedPtr<Room> SetRoom(StateTable &state, const Common::String &name) {
	Common::SharedPtr<Room> room;
	short roomIndex = FindRoom(state.rooms, name, room);
	if (room) {
		StateTable_LoadRoom(state, room);
		Common::SharedPtr<Position> pos = GetCurPosition(state);
		pos->roomIndex = roomIndex;
		pos->levelId = room->levelId;
		pos->roomName = name;
		room = StateTable_GetRoom(state, roomIndex);
	}
	return room;
}

short FindView(Common::SharedPtr<Camera> &cam, const Common::String &name, Common::SharedPtr<View> &result) {
	short index = -1;
	for (short i = 0; i < (short)cam->views.size(); i++) {
		if (cam->views[i]->name == name) {
			index = i;
			result = cam->views[i];
			break;
		}
	}
	return index;
}

short FindCamera(Common::SharedPtr<Room> &room, const Common::String &name, Common::SharedPtr<Camera> &result) {
	short index = -1;
	for (short i = 0; i < (short)room->cameras.size(); i++) {
		if (room->cameras[i]->name == name) {
			index = i;
			result = room->cameras[i];
			break;
		}
	}
	return index;

}

Common::SharedPtr<Camera> SetCamera(StateTable &state, const Common::String &name) {
	Common::SharedPtr<Camera> cam;
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	Common::SharedPtr<Room> room = StateTable_GetRoom(state, pos->roomIndex);
	short camIndex = -1;
	if (room) {
		camIndex = FindCamera(room, name, cam);
	}
	if (cam) {
		pos = GetCurPosition(state);
		pos->cameraIndex = camIndex;
		pos->cameraName = name;
	}
	return cam;
}

Common::SharedPtr<View> SetView(StateTable &state, const Common::String &name) {
	Common::SharedPtr<View> view;
	Common::SharedPtr<Camera> cam = GetCurrentCamera(state);
	short viewIndex = -1;
	if (cam) {
		viewIndex = FindView(cam, name, view);
	}
	if (view) {
		Common::SharedPtr<Position> pos = GetCurPosition(state);
		pos->viewIndex = viewIndex;
		pos->viewName = name;
	}
	return view;
}

short FindSubView(Common::SharedPtr<Room> &room, const Common::String &name, Common::SharedPtr<View> &result) {
	short index = -1;
	for (short i = 0; i < (short)room->views.size(); i++) {
		if (room->views[i]->name == name) {
			index = i;
			result = room->views[i];
			break;
		}
	}
	return index;
}

Common::SharedPtr<View> SetSubView(StateTable &state, const Common::String &name) {
	Common::SharedPtr<View> subView;
	Common::SharedPtr<Room> room = GetCurrentRoom(state);
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	short index = -1;
	if (name.empty()) {
		pos->subViewIndex = -1;
		pos->subViewName.clear();
	} else {
		if (room) {
			index = FindSubView(room, name, subView);
		}
		if (subView) {
			pos->subViewIndex = index;
			pos->subViewName = name;
		}
	}
	return subView;
}

bool StateTable_AddRoutine(StateTable &state, byte unk1, byte unk2, const Common::String &name, Common::String &result, Common::Array<Common::SharedPtr<Action>> &actionList) {
	for (short i = 0; i < (short)actionList.size(); i++) {
		Common::SharedPtr<Action> &action = actionList[i];
		if (action->name == name) {
			Response_AddAction(state, unk2, result, action);
			if (unk1 == 0)
				return true;
		}
	}
	return false;
}

Common::SharedPtr<Action> StateTable_GetGlobalActionByName(StateTable &state, const Common::String &name) {
	Common::SharedPtr<Action> action;
	for (auto &it : state.actions) {
		if (it->name == name) {
			action = it;
			break;
		}
	}
	return action;
}

void GetRoutineActions(StateTable &state, byte bitfield, byte unk1, byte unk2, const Common::String &name, Common::String &result) {
	bool test = false;
	if (bitfield & 4) {
		Common::SharedPtr<View> subView = GetCorrectSubView(state);
		if (subView) {
			test = StateTable_AddRoutine(state, unk1, unk2, name, result, subView->actions);
			bitfield &= 0xf5;
		}
	}
	if (!test || (unk1 != 0)) {
		Common::SharedPtr<View> view = GetCorrectView(state);
		if (view) {
			test = StateTable_AddRoutine(state, unk1, unk2, name, result, view->actions);
		}
		if (!test || (unk1 != 0)) {
			if (bitfield & 2) {
				Common::SharedPtr<Camera> cam = GetCorrectCamera(state);
				test = StateTable_AddRoutine(state, unk1, unk2, name, result, cam->actions);
			}
			if (bitfield & 0x10) {
				Common::SharedPtr<Action> action = StateTable_GetGlobalActionByName(state, name);
				if (action) {
					Response_AddAction(state, unk2, result, action);
				}
			}
		}
	}
}

Common::String GetEntryActions(StateTable &state, byte peek) {
	Common::String result;
	byte bitfield = 0;
	bool bvar2 = state.prevPosition->roomIndex != state.curPosition->roomIndex;
	if (state.curPosition->subViewIndex == -1) {
		if ((state.prevPosition->cameraIndex != state.curPosition->cameraIndex) ||
			bvar2) {
			bitfield |= (bvar2 ? 1 : 0) | 2;
		}
		if ((state.prevPosition->viewIndex != state.curPosition->viewIndex) ||
			(bitfield & 1) || (bitfield & 2)) {
			bitfield |= 8;
		}
	} else {
		bitfield = (bvar2 ? 1 : 0) | 4;
	}
	GetRoutineActions(state, bitfield, 1, peek, Common::String("Entry"), result);
	if (!result.empty()) {
		result = result.substr(0, result.size()-1);
	}
	return result;
}

Common::String GetExitActions(StateTable &state) {
	Common::String result;
	Common::SharedPtr<Room> room = StateTable_GetRoom(state, state.prevPosition->roomIndex);
	byte bitfield = 0;
	if (room) {
		bool bvar3 = state.prevPosition->roomName != state.curPosition->roomName;

		if (!state.prevPosition->subViewName.empty()) {
			bitfield |= 4;
		} else {
			if (bvar3) {
				bitfield |= 3;
			} else {
				bool bvar4 = state.prevPosition->cameraName == state.curPosition->cameraName;
				if (!bvar4) {
					bitfield = 2;
				}
			}
			bvar3 = state.prevPosition->viewName != state.curPosition->viewName;
			if ((bitfield & 1) || (bitfield & 2) || bvar3) {
				bitfield |= 8;
			}
		}
	}
	GetRoutineActions(state, bitfield, 1, 0, Common::String("Exit"), result);
	if (!result.empty()) {
		result = result.substr(0, result.size()-1);
	}
	return result;
}


Common::String GetItemLocation(StateTable &state, const Common::String &name) {
	Common::SharedPtr<Item> item = StateTable_GetItemByName(state, name);
	Common::String result;
	if (item) {
		result = Common::String::format("%s ", item->name.c_str());
		Item_KindToStr(item->kind, result);
		Item_TypeToStr(item, result);
		if (item->where > 0) {
			if (item->where == 3) {
				result += Common::String::format(" InEnvironment  %s  ", item->roomName.c_str());
				if (item->subViewIndex == -1) {
					result += Common::String::format("%s  %s", item->cameraName.c_str(), item->viewName.c_str());
					return result;
				}
				result += item->subViewName;
				return result;
			}
			if (item->where < 3) {
				if (item->where < 2) {
					result += Common::String(" InBag");
					return result;
				}
				result += Common::String(" InHand");
				return result;
			}
			if (item->where < 5) {
				result += Common::String(" Dumped");
				return result;
			}
		}
	}
	result += Common::String(" UnknownItemLocation");
	return result;
}

Common::String CommittNewPosition(StateTable &state) {
	Common::String result;
	FactorResult fr;
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	Common::SharedPtr<Room> room = SetRoom(state, pos->roomName);
	if (room) {
		pos = GetCurPosition(state);
		if (pos->subViewName.empty()) {
			Common::SharedPtr<Camera> cam = SetCamera(state, pos->cameraName);
			if (cam) {
				Common::SharedPtr<View> view = SetView(state, pos->viewName);
				if (view) {
					Expression_Evaluate(state, view->imageNameExpr, fr);
					result += fr.str;
					if (cam->views.size() < 2) {
						result += Common::String(" CantTurn");
					} else {
						result += Common::String(" CanTurn");
					}
				}
			}
		} else {
			Common::SharedPtr<View> subView = SetSubView(state, pos->subViewName);
			if (subView) {
				Expression_Evaluate(state, subView->imageNameExpr, fr);
				result += fr.str;
			}
		}
	}
	state.usePrevPosition = 0;
	return result;
}

short GameFile_Read(StateTable &state, const Common::String &gamePath, const Common::String &suffix) {
	Common::String rawPath = gamePath + suffix + Common::String("Game.HNR");
	Common::Path path = Director::findPath(rawPath);
	Common::SeekableReadStream *stream = Common::MacResManager::openFileOrDataFork(path);
	if (!stream) {
		warning("HenryXObj: GameFile_Read: couldn't read file %s", rawPath.c_str());
		return -1003;
	}
	debugC(4, Director::kDebugXObj, "HenryXObj: GameFile_Read: opening %s", rawPath.c_str());
	stream->hexdump(stream->size());
	if (!CheckKey(stream)) {
		warning("HenryXObj: GameFile_Read: invalid file");
		delete stream;
		return -1002;
	}

	warning("STUB: HenryXObj: GameFile_Read: skipping lots");
	state.suffix = stream->readString(0, 4);
	state.gamePath = stream->readString(0, 24);
	stream->skip(0x104-0x1c);
	state.levelActiveSize = stream->readSint16BE();
	if (state.levelActiveSize > 40) {
		error("HenryXObj: GameFile_Read: reader went off the rails");
		return -1000;
	}
	for (int i = 0; i < 40; i++) {
		state.levelActive[i] = stream->readSByte();
	}
	state.levelSize = stream->readUint32BE();
	stream->readUint32BE(); // level_ptr
	stream->skip(8);
	state.roomCount = stream->readSint16BE();
	stream->skip(6);
	state.usePrevPosition = stream->readSByte();
	state.mouseScan = stream->readSByte();
	stream->readUint32BE(); // gamestate_ptr
	state.gameStateSize = stream->readUint32BE();
	stream->readUint32BE(); // globalactions_ptr
	state.globalActionsSize = stream->readUint32BE();
	state.curPosition = Position::read(stream);
	state.prevPosition = Position::read(stream);
	state.mouseOverActionIndex = stream->readSint16BE();
	state.itemNameInHand = stream->readString(0, 32);

	stream->skip(0x1de - 0x1c2);

	delete stream;
	return 0;
}

short GameState_Read(StateTable &state, const Common::String &gamePath, const Common::String &filename, Common::String &saveInfo) {
	Common::String rawPath = gamePath + filename;
	Common::Path path = Director::findPath(rawPath);
	Common::SeekableReadStream *stream = Common::MacResManager::openFileOrDataFork(path);
	if (!stream) {
		warning("HenryXObj: GameState_Read: couldn't read file %s", rawPath.c_str());
		return -1005;
	}
	debugC(4, Director::kDebugXObj, "HenryXObj: GameState_Read: opening %s", rawPath.c_str());
	stream->hexdump(stream->size());
	if (!CheckKey(stream)) {
		warning("HenryXObj: GameState_Read: invalid file");
		delete stream;
		return -1002;
	}
	state.curPosition = Position::read(stream);
	state.prevPosition = Position::read(stream);
	state.itemNameInHand = stream->readString(0, 32);
	int16 stateVariablesCount = ListRef_Read(stream, 0xe);
	int16 itemsCount = ListRef_Read(stream, 0x34);
	int16 timersCount = ListRef_Read(stream, 0x12);
	state.stateVariables.clear();
	state.items.clear();
	state.timers.clear();
	for (int i = 0; i < stateVariablesCount; i++) {
		state.stateVariables.push_back(StateVariable::read(stream));
	}
	for (auto &it : state.stateVariables) {
		StateVariable_Read(stream, it);
	}
	for (int i = 0; i < itemsCount; i++) {
		state.items.push_back(Item::read(stream));
	}
	for (auto &it : state.items) {
		Item_Read(stream, it);
	}
	for (int i = 0; i < timersCount; i++) {
		state.timers.push_back(Timer::read(stream));
	}
	for (auto &it : state.timers) {
		Timer_Read(stream, it);
	}
	for (auto &it : state.timers) {
		Timer_Resume(it);
	}
	if (!saveInfo.empty()) {
		int saveSize = stream->readByte();
		stream->readByte();
		saveInfo = stream->readString(0, saveSize);
		if (saveInfo.empty()) {
			saveInfo = Common::String("No save Information");
		}
	}

	delete stream;
	return 0;
}

void WriteKey(Common::SeekableWriteStream *stream) {
	stream->writeSint32BE(4);
}

short GameState_Write(StateTable &state, const Common::String &filename, const Common::String &saveInfo) {
	Common::String rawPath;
	if (filename.empty()) {
		rawPath = Common::String::format("%s%sSTATE.%s", state.gamePath.c_str(), state.suffix.c_str(), state.suffix.c_str());
	} else {
		rawPath = filename;
	}
	Common::SaveFileManager *saves = g_system->getSavefileManager();
	Common::String prefix = Director::savePrefix();
	if (!rawPath.hasSuffix(prefix)) {
		rawPath = prefix + rawPath;
	}
	Common::SeekableWriteStream *stream = saves->openForSaving(rawPath, false);
	if (!stream) {
		return -1000;
	};
	WriteKey(stream);
	Position::write(stream, state.curPosition);
	Position::write(stream, state.prevPosition);
	String_WritePad(stream, state.itemNameInHand, 32);
	ListRef_Write(stream, (short)state.stateVariables.size(), 0xe);
	ListRef_Write(stream, (short)state.items.size(), 0x34);
	ListRef_Write(stream, (short)state.timers.size(), 0x12);
	for (auto &it : state.stateVariables) {
		StateVariable::write(stream, it);
	}
	for (auto &it : state.stateVariables) {
		StateVariable_Write(stream, it);
	}
	for (auto &it : state.items) {
		Item::write(stream, it);
	}
	for (auto &it : state.items) {
		Item_Write(stream, it);
	}
	for (auto &it : state.timers) {
		Timer_Halt(it);
	}
	for (auto &it : state.timers) {
		Timer::write(stream, it);
	}
	for (auto &it : state.timers) {
		Timer_Write(stream, it);
	}
	for (auto &it : state.timers) {
		Timer_Resume(it);
	}
	if (saveInfo.empty()) {
		stream->writeUint16BE(0);
	} else {
		stream->writeByte(saveInfo.size()+1);
		stream->writeByte(0);
		String_WritePad(stream, saveInfo, saveInfo.size()+1);
	}
	stream->finalize();
	delete stream;
	return 0;
}


short GlobalActions_Read(StateTable &state) {
	Common::String rawPath = Common::String::format("%s%sGLOBL.HNR", state.gamePath.c_str(), state.suffix.c_str());
	Common::Path path = Director::findPath(rawPath);
	Common::SeekableReadStream *stream = Common::MacResManager::openFileOrDataFork(path);
	if (!stream) {
		warning("HenryXObj: GlobalActions_Read: couldn't read file %s", rawPath.c_str());
		return -1004;
	}
	debugC(4, Director::kDebugXObj, "HenryXObj: GlobalActions_Read: opening %s", rawPath.c_str());
	stream->hexdump(stream->size());
	if (!CheckKey(stream)) {
		warning("HenryXObj: GlobalActions_Read: invalid file");
		delete stream;
		return -1002;
	}
	// stream->skip(state.globalActionsSize);
	int16 actionsCount = stream->readSint16BE();
	stream->skip(6);
	debugC(4, Director::kDebugXObj, "HenryXObj: GlobalActions_Read: actionsCount: %d", actionsCount);
	for (int i = 0; i < actionsCount; i++) {
		state.actions.push_back(Action::read(stream));
	}
	for (auto &it : state.actions) {
		Action_Read(stream, it);
	}

	return 0;
}

Common::String StateTable_GetCurrentPositionString(StateTable &state) {
	Common::SharedPtr<Room> room = GetCurrentRoom(state);
	Common::String result;
	FactorResult fr;
	if (!room) {
		result = Common::String("NoRoom");
	} else {
		result = Common::String::format("%s ", room->levelName.c_str());
		Common::SharedPtr<Position> pos = GetCurPosition(state);
		if (pos->subViewIndex == -1) {
			Common::SharedPtr<Camera> cam = GetCurrentCamera(state);
			if (!cam) {
				result += Common::String("NoCamera");
			} else {
				result += cam->name;
			}
			result += Common::String(" ");
			Common::SharedPtr<View> view = GetCurrentView(state);
			if (!view) {
				result += Common::String("NoView");
			} else {
				result += Common::String::format("%s ", view->name.c_str());
				Expression_Evaluate(state, view->imageNameExpr, fr);
				result += fr.str;
				result += Common::String(" ");
				if (cam && (cam->views.size() < 2)) {
					result += Common::String("CantTurn");
				} else {
					result += Common::String("CanTurn");

				}
			}
		} else {
			Common::SharedPtr<View> subView = GetCurrentSubView(state);
			if (subView) {
				result += Common::String::format("%s ", subView->name.c_str());
				Expression_Evaluate(state, subView->imageNameExpr, fr);
				result += fr.str;
				result += Common::String(" CantTurn");
			}
		}
	}
	return result;
}

Common::SharedPtr<Item> StateTable_GetItemByName(StateTable &state, const Common::String &name) {
	Common::SharedPtr<Item> item;
	for (auto &it : state.items) {
		if (it->name == name)
			item = it;
	}
	return item;
}

Common::SharedPtr<StateVariable> StateTable_GetStateVariableByName(StateTable &state, const Common::String &name) {
	Common::SharedPtr<StateVariable> result;
	Common::SharedPtr<Room> room = GetCorrectRoom(state);
	if (room) {
		for (auto &it : room->stateVariables) {
			if (it->name == name) {
				result = it;
				break;
			}
		}
	}
	if (!result) {
		for (auto &it : state.stateVariables) {
			if (it->name == name) {
				result = it;
				break;
			}
		}
	}
	return result;
}

int StateTable_GetStateVariableValue(StateTable &state, const Common::String &name) {
	Common::SharedPtr<StateVariable> var = StateTable_GetStateVariableByName(state, name);
	FactorResult result;
	if (var) {
		Factor_Evaluate(state, var->factor, result);
	} else {
		result.num = -1;
	}
	return result.num;
	return 0;
}

Common::String StateTable_GetStateVariableString(StateTable &state, const Common::String &name) {
	Common::String result;
	FactorResult local;
	Common::SharedPtr<StateVariable> var = StateTable_GetStateVariableByName(state, name);
	if (!var) {
		result = Common::String("No Such Variable");
	} else {
		Factor_Evaluate(state, var->factor, local);
		result = local.str;
	}
	return result;
}

void StateTable_SetStateVariableValue(StateTable &state, const Common::String &name, int value) {
	Common::SharedPtr<StateVariable> var = StateTable_GetStateVariableByName(state, name);
	StateVariable_SetNumValue(var, value);
}

void StateTable_SetStateVariableString(StateTable &state, const Common::String &name, const Common::String &value) {
	Common::SharedPtr<StateVariable> var = StateTable_GetStateVariableByName(state, name);
	if (var) {
		StateVariable_SetStrValue(var, value);
	}
}



bool StateTable_IsItemAtLocation(StateTable &state, const Common::SharedPtr<Item> &item) {
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	if ((item->where == kItemInEnvironment) && (item->roomIndex == pos->roomIndex)) {
		if ((item->subViewIndex == -1) && (item->cameraIndex == pos->cameraIndex) && (item->viewIndex == pos->viewIndex)) {
			return true;
		} else if ((item->subViewIndex != -1) && (item->subViewIndex == pos->subViewIndex)) {
			return true;
		}
	}
	return false;
}


Common::SharedPtr<Timer> StateTable_GetTimerByName(StateTable &state, const Common::String &name) {
	Common::SharedPtr<Timer> result;
	for (auto &it : state.timers) {
		if (it->name == name) {
			result = it;
			break;
		}
	}
	return result;
}

Common::String StateTable_GetTimerStatus(StateTable &state, const Common::String &name) {
	Common::String result;
	Common::SharedPtr<Timer> timer = StateTable_GetTimerByName(state, name);
	if (!timer) {
		result = Common::String("BadTimer");
	} else {
		result = name;
		if (!timer->enabled) {
			result += Common::String(" Inactive ");
		} else {
			result += Common::String(" Active ");
			int ticks = (int)timer->startTicks + (int)timer->duration - (int)TickCount();
			if (ticks < 0) {
				result += Common::String(" Expired ");
			} else {
				result += Common::String::format(" Time Left: %d", ticks);
			}
		}
		if (!timer->hasRange) {
			result += Common::String(" Standard ");
		} else {
			result += Common::String(" Random ");
		}
	}
	return result;
}

short StateTable_ReadLevel(StateTable &state, short levelId) {
	Common::String rawPath = Common::String::format("%s%sLVL%d.HNR", state.gamePath.c_str(), state.suffix.c_str(), levelId);
	Common::Path path = Director::findPath(rawPath);
	Common::SeekableReadStream *stream = Common::MacResManager::openFileOrDataFork(path);
	if (!stream) {
		warning("HenryXObj: StateTable_ReadLevel: couldn't read file %s", rawPath.c_str());
		return -1006;
	}
	uint32 size = stream->size();
	debugC(4, Director::kDebugXObj, "HenryXObj: StateTable_ReadLevel: opening %s", rawPath.c_str());
	stream->hexdump(size);
	if (!CheckKey(stream)) {
		warning("HenryXObj: StateTable_ReadLevel: invalid file");
		delete stream;
		return -1002;
	}

	state.rooms.clear();
	for (int i = 0; i < state.roomCount; i++) {
		state.rooms.push_back(Room::read(stream));
	}
	for (auto &it : state.rooms) {
		Room_Read(stream, it);
	}
	for (int i = 0; i < state.levelActiveSize; i++) {
		state.levelActive[i] = 0;
	}
	state.levelActive[levelId] = 1;
	return 0;
}

void StateTable_LoadRoom(StateTable &state, Common::SharedPtr<Room> &room) {
	if (state.levelActive[room->levelId] == 0) {
		StateTable_ReadLevel(state, room->levelId);
	}
}

short StateTable_Read(StateTable &state, const Common::String &gamePath, const Common::String &suffix) {
	short result = GameFile_Read(state, gamePath, suffix);
	if (result == 0) {
		state.gamePath = gamePath;
		Common::String filename = Common::String::format("%sSTATE.%s", suffix.c_str(), suffix.c_str());
		Common::String saveInfo;
		result = GameState_Read(state, gamePath, filename, saveInfo);
		if (result == 0) {
			result = GlobalActions_Read(state);
			if (result == 0) {
				Common::SharedPtr<Position> pos = GetCurPosition(state);
				result = StateTable_ReadLevel(state, pos->levelId);
			}
		}
	}
	return result;
}

Common::SharedPtr<Timer> StateTable_GetTimer(StateTable &state, short index) {
	Common::SharedPtr<Timer> timer;
	if ((index >= 0) && (index < (short)state.timers.size()))
		timer = state.timers[index];
	return timer;
}

Common::String CheckTimers(StateTable &state) {
	uint32 ticks = TickCount();
	Common::String result;
	for (short i = 0; i < (short)state.timers.size(); i++) {
		Common::SharedPtr<Timer> timer = StateTable_GetTimer(state, i);
		if (timer->enabled && (timer->duration + timer->startTicks) < ticks) {
			if (!result.empty())
				result += Common::String("\r");
			result += Common::String::format("Timer %s", timer->name.c_str());
			timer->enabled = false;
		}
	}
	return result;
}

bool LocalPtInRect(const Common::Point &point, const Common::Rect &rect) {
	return rect.contains(point);
}

bool PtInAction(Common::SharedPtr<Action> action, const Common::Point &point) {
	for (short i = 0; i < (short)action->rects.size(); i++) {
		Common::Rect rect = Action_GetRect(action, i);
		if (LocalPtInRect(point, rect))
			return true;
	}
	return false;
}

Common::String MouseOverRollOverActions(StateTable &state, short xPos, short yPos) {
	Common::String result;
	Common::SharedPtr<View> view = GetCurrentView(state);
	Common::Point loc(xPos, yPos);

	if (view) {
		state.mouseScan = 1;
		for (short i = 0; i < (short)view->actions.size(); i++) {
			if (state.mouseScan != 1)
				break;
			Common::SharedPtr<Action> action = view->actions[i];
			if ((action->unk == '?') && PtInAction(action, loc)) {
				GetCurPosition(state);
				if (i == state.mouseOverActionIndex) {
					result = Common::String("Same");
				} else {
					Response_AddAction(state, 0, result, action);
				}
				state.mouseOverActionIndex = i;
				return result;
			}
		}
		if (state.mouseOverActionIndex != -1) {
			result = Common::String("Off");
			state.mouseOverActionIndex = -1;
		}
	}
	return result;
}

Common::String MouseOverMouseActions(StateTable &state, short xPos, short yPos) {
	Common::String result;
	Common::String local;
	Common::SharedPtr<View> view = GetCurrentView(state);
	if (!view)
		return result;

	Common::Point loc(xPos, yPos);
	state.mouseScan = 1;
	for (short i = 0; i < (short)view->actions.size(); i++) {
		if (!state.mouseScan)
			return result;
		Common::SharedPtr<Action> action = view->actions[i];
		if (((action->unk == '>') || (action->unk == '=')) && PtInAction(action, loc)) {
			Response_AddAction(state, 1, local, action);
			if (!local.contains("OnCursor")) {
				if (local.contains("NotPresent"))
					return result;
				if (local.contains("InHand"))
					return result;
				if (local.contains("NoCursor"))
					return result;

			}
			if (!local.empty()) {
				result += Common::String("Action Cursor: ");
				result += action->cursor;
				return result;
			}
		}
	}
	return result;
}

void StartNewPositionCommon(StateTable &state, Common::SharedPtr<Position> &pos, const Common::String &roomName) {
	state.mouseOverActionIndex = -1;
	Common::SharedPtr<Position> prev = GetPreviousPosition(state);
	*prev = *pos;

	pos->roomIndex = -1;
	pos->cameraIndex = -1;
	pos->viewIndex = -1;
	pos->subViewIndex = -1;
	pos->levelId = -1;
	pos->roomName = roomName;
	state.usePrevPosition = 1;
}

void StartNewPosition(StateTable &state, const Common::String &roomName, const Common::String &cameraName, const Common::String &viewName) {
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	StartNewPositionCommon(state, pos, roomName);
	pos->cameraName = cameraName;
	pos->viewName = viewName;
	pos->subViewName.clear();
}

void StartNewPositionSubView(StateTable &state, const Common::String &roomName, const Common::String &subViewName) {
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	StartNewPositionCommon(state, pos, roomName);
	pos->cameraName.clear();
	pos->viewName.clear();
	pos->subViewName = subViewName;
}

Common::String ReturnAView(Common::SharedPtr<View> view, StateTable &state) {
	Common::String result;
	FactorResult local;
	if (!view)
		return result;
	Expression_Evaluate(state, view->imageNameExpr, local);
	result += Common::String::format("%s %s", view->name.c_str(), local.str.c_str());
	return result;
}

Common::SharedPtr<View> DoLeftTurn(StateTable &state) {
	Common::SharedPtr<View> view;
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	Common::SharedPtr<Camera> cam = GetCurrentCamera(state);
	short index = pos->viewIndex - 1;
	if (!((pos->viewIndex == -1) || (pos->cameraIndex == -1) || (pos->roomIndex == -1))) {
		if (index < 0)
			index = cam->views.size() - 1;
		view = Camera_GetView(cam, index);
		StartNewPosition(state, pos->roomName, pos->cameraName, view->name);
	}
	return view;
}

Common::SharedPtr<View> DoRightTurn(StateTable &state) {
	Common::SharedPtr<View> view;
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	Common::SharedPtr<Camera> cam = GetCurrentCamera(state);
	short index = pos->viewIndex + 1;
	if (!((pos->viewIndex == -1) || (pos->cameraIndex == -1) || (pos->roomIndex == -1))) {
		if (index >= (short)cam->views.size())
			index = 0;
		view = Camera_GetView(cam, index);
		StartNewPosition(state, pos->roomName, pos->cameraName, view->name);
	}
	return view;
}

void SetHandFull(StateTable &state, bool isFull) {
	Common::SharedPtr<StateVariable> var = StateTable_GetStateVariableByName(state, Common::String("HandFull"));
	if (!var) {
		error("HenryXObj::SetHandFull: missing variable HandFull");
		return;
	}
	StateVariable_SetNumValue(var, (int)isFull);
}

Common::SharedPtr<Item> PlayerDropsItem(StateTable &state, const Common::String &itemName) {
	Common::SharedPtr<Item> item = StateTable_GetItemByName(state, itemName);
	if (item) {
		item->where = kItemInEnvironment;
		if (item->name == state.itemNameInHand) {
			state.itemNameInHand.clear();
			SetHandFull(state, false);
		}
	}
	return item;
}

Common::SharedPtr<Item> PlayerDumpsItem(StateTable &state, const Common::String &itemName) {
	Common::SharedPtr<Item> item = PlayerDropsItem(state, itemName);
	if (item) {
		item->where = kItemDumped;
	}
	return item;
}

void PlayerPlacesItem(StateTable &state, Common::SharedPtr<Item> &item, const Common::String &itemName) {
	Common::SharedPtr<Position> pos = GetCurPosition(state);
	Common::SharedPtr<Item> it = item;
	if (!it) {
		it = StateTable_GetItemByName(state, itemName);
	}
	state.itemNameInHand.clear();
	if (it) {
		it->where = kItemInEnvironment;
		// copy 0x20 bytes
		item->levelId = pos->levelId;
		item->roomIndex = pos->roomIndex;
		item->cameraIndex = pos->cameraIndex;
		item->viewIndex = pos->viewIndex;
		item->subViewIndex = pos->subViewIndex;
		item->roomName = pos->roomName;
		item->cameraName = pos->cameraName;
		item->viewName = pos->viewName;
		item->subViewName = pos->subViewName;
		SetHandFull(state, false);
	}
}

void PlayerTakesItem(StateTable &state, Common::SharedPtr<Item> &item, const Common::String &itemName) {
	Common::SharedPtr<Item> it = item;
	if (!it) {
		it = StateTable_GetItemByName(state, itemName);
	}
	if (it) {
		state.itemNameInHand = it->name;
		it->where = kItemInHand;
		SetHandFull(state, true);
	}
}

void PlayerBagsItem(StateTable &state, const Common::String &itemName) {
	Common::SharedPtr<Item> item = StateTable_GetItemByName(state, itemName);
	if (item) {
		item->where = kItemInBag;
		state.itemNameInHand.clear();
		SetHandFull(state, false);
	}
}

Common::String GetMouseResponse(StateTable &state, short x, short y) {
	Common::String result;
	Common::SharedPtr<View> view = GetCurrentView(state);
	if (view) {
		state.mouseScan = 1;
		for (short i = 0; (i < (short)view->actions.size()) && (state.mouseScan == 1); i++) {
			Common::SharedPtr<Action> &action = view->actions[i];
			if ((action->unk == '>') || (action->unk == '=')) {
				if (PtInAction(action, Common::Point(x, y))) {
					Response_AddAction(state, 0, result, action);
				}
			}
		}

	}
	return result;
}

Common::String GetRoomList(StateTable &state) {
	Common::String result("Menu: Room");
	for (auto &it : state.rooms) {
		result += Common::String::format("\r%s \xc5 HandleRoomHit\"%s\"", it->levelName.c_str(), it->levelName.c_str());
	}
	return result;
}

Common::String GetItemList(StateTable &state, char unk) {
	Common::String result;
	if (unk != 0) {
		result += Common::String::format("Menu: Items\rIn Hand: ");
		if (state.itemNameInHand.empty()) {
			result += Common::String("Nothing");
		} else {
			result += state.itemNameInHand;
		}
		result += Common::String("\r");
	}
	for (auto &it : state.items) {
		if (unk == 0) {
			if (it->kind == kItemKindCanBag) {
				if (!it->name.equals("Bag")) {
					result += it->name;
					if (it->where == kItemInBag) {
						result += Common::String("  InBag");
					} else {
						result += Common::String("  NotInBag");
					}
					result += Common::String("\r");
				}
			}
		} else {
			result += it->name;
			switch (it->where) {
			case kItemInBag:
				result += Common::String(" In Bag ");
				break;
			case kItemInHand:
				result += Common::String(" In Hand ");
				break;
			case kItemInEnvironment:
				result += Common::String(" In Location ");
				break;
			case kItemDumped:
				result += Common::String(" Dumped ");
				break;
			case kItemUnknown:
			default:
				result += Common::String::format(" Unkown Item Location %d", it->where); // sic
				break;
			}
			result += Common::String::format(" \xc5 HandleItemHit \"%s\"\r", it->name.c_str());
		}
	}
	return result;
}

Common::String GetVariableList(StateTable &state) {
	// guess the original programmer gave up partway through??
	Common::String result;
	result += Common::String("Menu: Variables\rToo Many");
	return result;
}

Common::String GetTimerActionsForTimer(StateTable &state, const Common::String &name) {
	Common::String result;
	GetRoutineActions(state, 0xff, 1, 0, name, result);
	if (!result.empty()) {
		result.chop(1);
	}
	return result;
}

} // end of namespace HenryInternal

const char *const HenryXObj::xlibName = "Henry";
const XlibFileDesc HenryXObj::fileNames[] = {
	{ "HENRY",   nullptr },
	{ nullptr,        nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				HenryXObj::m_new,		 2, 2,	400 },
	{ "dispose",				HenryXObj::m_dispose,		 0, 0,	400 },
	{ "name",				HenryXObj::m_name,		 0, 0,	400 },
	{ "userHitMouse",				HenryXObj::m_userHitMouse,		 3, 3,	400 },
	{ "startNewPosition",				HenryXObj::m_startNewPosition,		 3, 3,	400 },
	{ "startNewPositionSubView",				HenryXObj::m_startNewPositionSubView,		 2, 2,	400 },
	{ "committNewPosition",				HenryXObj::m_committNewPosition,		 0, 0,	400 },
	{ "doLeftTurn",				HenryXObj::m_doLeftTurn,		 0, 0,	400 },
	{ "doRightTurn",				HenryXObj::m_doRightTurn,		 0, 0,	400 },
	{ "checkCursor",				HenryXObj::m_checkCursor,		 2, 2,	400 },
	{ "getRollOverActions",				HenryXObj::m_getRollOverActions,		 2, 2,	400 },
	{ "getEntryActions",				HenryXObj::m_getEntryActions,		 0, 0,	400 },
	{ "peekEntryActions",				HenryXObj::m_peekEntryActions,		 0, 0,	400 },
	{ "getExitActions",				HenryXObj::m_getExitActions,		 0, 0,	400 },
	{ "getStateVariable",				HenryXObj::m_getStateVariable,		 1, 1,	400 },
	{ "setStateVariable",				HenryXObj::m_setStateVariable,		 2, 2,	400 },
	{ "getStringVariable",				HenryXObj::m_getStringVariable,		 1, 1,	400 },
	{ "setStringVariable",				HenryXObj::m_setStringVariable,		 2, 2,	400 },
	{ "startTimer",				HenryXObj::m_startTimer,		 2, 2,	400 },
	{ "abortTimer",				HenryXObj::m_abortTimer,		 1, 1,	400 },
	{ "checkTimers",				HenryXObj::m_checkTimers,		 0, 0,	400 },
	{ "getTimerStatus",				HenryXObj::m_getTimerStatus,		 1, 1,	400 },
	{ "dropItem",				HenryXObj::m_dropItem,		 1, 1,	400 },
	{ "dumpItem",				HenryXObj::m_dumpItem,		 1, 1,	400 },
	{ "getCurrentPosition",				HenryXObj::m_getCurrentPosition,		 0, 0,	400 },
	{ "showCursor",				HenryXObj::m_showCursor,		 1, 1,	400 },
	{ "releaseCursor",				HenryXObj::m_releaseCursor,		 0, 0,	400 },
	{ "getRoomList",				HenryXObj::m_getRoomList,		 0, 0,	400 },
	{ "getItemList",				HenryXObj::m_getItemList,		 1, 1,	400 },
	{ "getItemLocation",				HenryXObj::m_getItemLocation,		 1, 1,	400 },

	// Functions for Mummy
	{ "setSavedPosition",				HenryXObj::m_setSavedPosition,		 0, 0,	400 },
	{ "pickUpItem",				HenryXObj::m_pickUpItem,		 1, 1,	400 },
	{ "returnItem",				HenryXObj::m_returnItem,		 1, 1,	400 },
	{ "ingestItem",				HenryXObj::m_ingestItem,		 1, 1,	400 },
	{ "putItemInContainer",				HenryXObj::m_putItemInContainer,		 2, 2,	400 },
	{ "putItemAtLocation",				HenryXObj::m_putItemAtLocation,		 4, 4,	400 },
	{ "getPlayerProperties",				HenryXObj::m_getPlayerProperties,		 0, 0,	400 },
	{ "saveGame",				HenryXObj::m_saveGame,		 2, 2,	400 },
	{ "loadGame",				HenryXObj::m_loadGame,		 1, 1,	400 },
	{ "getCurrentItem",				HenryXObj::m_getCurrentItem,		 0, 0,	400 },
	{ "getCurrentContainer",				HenryXObj::m_getCurrentContainer,		 0, 0,	400 },
	{ "getCurrentInteraction",				HenryXObj::m_getCurrentInteraction,		 0, 0,	400 },
	{ "getContainerContents",				HenryXObj::m_getContainerContents,		 1, 1,	400 },
	{ "pauseGame",				HenryXObj::m_pauseGame,		 0, 0,	400 },
	{ "resumeGame",				HenryXObj::m_resumeGame,		 0, 0,	400 },

	// Functions for Frankenstein
	{ "putItemInHand",				HenryXObj::m_putItemInHand,				1, 1,	400 },
	{ "putItemInEnvironment",		HenryXObj::m_putItemInEnvironment,		1, 1,	400 },
	{ "putItemInBag",				HenryXObj::m_putItemInBag,				1, 1,	400 },
	{ "getVariableList",			HenryXObj::m_getVariableList,           0, 0,	400 },
	{ "getTimerActionsForTimer",	HenryXObj::m_getTimerActionsForTimer,   1, 1,	400 },
	{ "saveGameState",				HenryXObj::m_saveGameState,				2, 2,	400 },
	{ "loadGameState",				HenryXObj::m_loadGameState,				1, 1,	400 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {

	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};



HenryXObject::HenryXObject(ObjectType ObjectType) :Object<HenryXObject>("Henry") {
	_objType = ObjectType;
	_state = new HenryInternal::StateTable;
}

HenryXObject::HenryXObject(const HenryXObject &other) : Object<HenryXObject>(other) {
	_state = new HenryInternal::StateTable(*other._state);
}

HenryXObject::~HenryXObject() {
	if (_state) {
		delete _state;
		_state = nullptr;
	}
}

// The Mac demo of Frankenstein has the first version of Henry, which
// reads an older file format. The full Mac release uses this one.
static bool isHenry10 = false;

void HenryXObj::open(ObjectType type, const Common::Path &path) {
	isHenry10 = Henry10XObj::isVersion10(path);
	if (isHenry10) {
		Henry10XObj::open(type, path);
		return;
	}
    HenryXObject::initMethods(xlibMethods);
    HenryXObject *xobj = new HenryXObject(type);
    if (type == kXtraObj)
        g_lingo->_openXtras.push_back(xlibName);
    g_lingo->exposeXObject(xlibName, xobj);
    g_lingo->initBuiltIns(xlibBuiltins);
}

void HenryXObj::close(ObjectType type) {
	if (isHenry10) {
		Henry10XObj::close(type);
		return;
	}
    HenryXObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();

}

void HenryXObj::m_new(int nargs) {
	ARGNUMCHECK(2);
	Datum suffix = g_lingo->pop();
	Datum gamePath = g_lingo->pop();
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	HenryInternal::StateTable_Read(*xobj->_state, gamePath.asString(), suffix.asString());
	g_lingo->push(g_lingo->_state->me);
}

XOBJSTUBNR(HenryXObj::m_dispose)
XOBJSTUB(HenryXObj::m_name, "")

void HenryXObj::m_userHitMouse(int nargs) {
	ARGNUMCHECK(3);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Datum status = g_lingo->pop();
	Datum y = g_lingo->pop();
	Datum x = g_lingo->pop();
	Common::String result = HenryInternal::GetMouseResponse(*xobj->_state, (short)x.asInt(), (short)y.asInt());
	debugC(5, kDebugXObj, "HenryXObj::m_userHitMouse: %d, %d, %d -> \"%s\"", x.asInt(), y.asInt(), status.asInt(), formatStringForDump(result).c_str());
	g_lingo->push(result);
}

void HenryXObj::m_startNewPosition(int nargs) {
	ARGNUMCHECK(3);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String viewName = g_lingo->pop().asString();
	Common::String cameraName = g_lingo->pop().asString();
	Common::String roomName = g_lingo->pop().asString();
	HenryInternal::StartNewPosition(*xobj->_state, roomName, cameraName, viewName);
	debugC(5, kDebugXObj, "HenryXObj::m_startNewPosition: %s, %s, %s", roomName.c_str(), cameraName.c_str(), viewName.c_str());
}

void HenryXObj::m_startNewPositionSubView(int nargs) {
	ARGNUMCHECK(2);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String subViewName = g_lingo->pop().asString();
	Common::String roomName = g_lingo->pop().asString();
	HenryInternal::StartNewPositionSubView(*xobj->_state, roomName, subViewName);
	debugC(5, kDebugXObj, "HenryXObj::m_startNewPositionSubView: %s, %s", roomName.c_str(), subViewName.c_str());
}

void HenryXObj::m_committNewPosition(int nargs) {
	ARGNUMCHECK(0);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String result = HenryInternal::CommittNewPosition(*xobj->_state);
	debugC(5, kDebugXObj, "HenryXObj::m_committNewPosition: \"%s\"", formatStringForDump(result).c_str());
	g_lingo->push(result);
}

void HenryXObj::m_doLeftTurn(int nargs) {
	ARGNUMCHECK(0);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::SharedPtr<HenryInternal::View> view = HenryInternal::DoLeftTurn(*xobj->_state);
	Common::String result = ReturnAView(view, *xobj->_state);
	debugC(5, kDebugXObj, "HenryXObj::m_doLeftTurn: \"%s\"", result.c_str());
	g_lingo->push(result);
}

void HenryXObj::m_doRightTurn(int nargs) {
	ARGNUMCHECK(0);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::SharedPtr<HenryInternal::View> view = HenryInternal::DoRightTurn(*xobj->_state);
	Common::String result = ReturnAView(view, *xobj->_state);
	debugC(5, kDebugXObj, "HenryXObj::m_doRightTurn: \"%s\"", result.c_str());
	g_lingo->push(result);
}

void HenryXObj::m_checkCursor(int nargs) {
	ARGNUMCHECK(2);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	int yPos = g_lingo->pop().asInt();
	int xPos = g_lingo->pop().asInt();
	Common::String result = HenryInternal::MouseOverMouseActions(*xobj->_state, xPos, yPos);
	debugC(5, kDebugXObj, "HenryXObj::m_checkCursor: %d, %d -> \"%s\"", xPos, yPos, result.c_str());
	g_lingo->push(result);
}

void HenryXObj::m_getRollOverActions(int nargs) {
	ARGNUMCHECK(2);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	int yPos = g_lingo->pop().asInt();
	int xPos = g_lingo->pop().asInt();
	Common::String result = HenryInternal::MouseOverRollOverActions(*xobj->_state, xPos, yPos);
	debugC(5, kDebugXObj, "HenryXObj::m_getRollOverActions: %d, %d -> \"%s\"", xPos, yPos, result.c_str());
	g_lingo->push(result);
}

void HenryXObj::m_getEntryActions(int nargs) {
	ARGNUMCHECK(0);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String result = HenryInternal::GetEntryActions(*xobj->_state, 0);
	debugC(5, kDebugXObj, "HenryXObj::m_getEntryActions: \"%s\"", formatStringForDump(result).c_str());
	g_lingo->push(result);
}

void HenryXObj::m_peekEntryActions(int nargs) {
	ARGNUMCHECK(0);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String result = HenryInternal::GetEntryActions(*xobj->_state, 1);
	debugC(5, kDebugXObj, "HenryXObj::m_peekEntryActions: \"%s\"", formatStringForDump(result).c_str());
	g_lingo->push(result);
}

void HenryXObj::m_getExitActions(int nargs) {
	ARGNUMCHECK(0);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String result = HenryInternal::GetExitActions(*xobj->_state);
	debugC(5, kDebugXObj, "HenryXObj::m_getExitActions: \"%s\"", formatStringForDump(result).c_str());
	g_lingo->push(result);
}

void HenryXObj::m_getStateVariable(int nargs) {
	ARGNUMCHECK(1);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String name = g_lingo->pop().asString();
	int result = HenryInternal::StateTable_GetStateVariableValue(*xobj->_state, name);
	debugC(5, kDebugXObj, "HenryXObj::m_getStateVariable: [%s] -> %d", name.c_str(), result);
	g_lingo->push(result);
}

void HenryXObj::m_setStateVariable(int nargs) {
	ARGNUMCHECK(2);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	int value = g_lingo->pop().asInt();
	Common::String name = g_lingo->pop().asString();
	HenryInternal::StateTable_SetStateVariableValue(*xobj->_state, name, value);
	debugC(5, kDebugXObj, "HenryXObj::m_setStateVariable: %d -> [%s]", value, name.c_str());
}

void HenryXObj::m_getStringVariable(int nargs) {
	ARGNUMCHECK(1);
	Common::String name = g_lingo->pop().asString();
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String value = HenryInternal::StateTable_GetStateVariableString(*xobj->_state, name);
	debugC(5, kDebugXObj, "HenryXObj::m_getStringVariable: [%s] -> \"%s\"", name.c_str(), value.c_str());
	g_lingo->push(value);
}

void HenryXObj::m_setStringVariable(int nargs) {
	ARGNUMCHECK(2);
	Common::String value = g_lingo->pop().asString();
	Common::String name = g_lingo->pop().asString();
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	HenryInternal::StateTable_SetStateVariableString(*xobj->_state, name, value);
	debugC(5, kDebugXObj, "HenryXObj::m_setStringVariable: \"%s\" -> [%s]", value.c_str(), name.c_str());
}

void HenryXObj::m_startTimer(int nargs) {
	// The game passes the duration in ticks, or 0 to use the stored one
	ARGNUMCHECK(2);
	int32 duration = g_lingo->pop().asInt();
	Common::String timerName = g_lingo->pop().asString();
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	HenryInternal::Timer_Start(*xobj->_state, timerName, duration);
	debugC(5, kDebugXObj, "HenryXObj::m_startTimer: %s, %d", timerName.c_str(), duration);
}

void HenryXObj::m_abortTimer(int nargs) {
	ARGNUMCHECK(1);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String timerName = g_lingo->pop().asString();
	HenryInternal::Timer_Abort(*xobj->_state, timerName);
	debugC(5, kDebugXObj, "HenryXObj::m_abortTimer: %s", timerName.c_str());
}

void HenryXObj::m_checkTimers(int nargs) {
	ARGNUMCHECK(0);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String result = HenryInternal::CheckTimers(*xobj->_state);
	debugC(5, kDebugXObj, "HenryXObj::m_checkTimers: \"%s\"", result.c_str());
	g_lingo->push(result);
}

void HenryXObj::m_getTimerStatus(int nargs) {
	ARGNUMCHECK(1);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String timerName = g_lingo->pop().asString();
	Common::String result = HenryInternal::StateTable_GetTimerStatus(*xobj->_state, timerName);
	debugC(5, kDebugXObj, "HenryXObj::m_getTimerStatus: %s -> \"%s\"", timerName.c_str(), result.c_str());
	g_lingo->push(result);
}

void HenryXObj::m_dropItem(int nargs) {
	ARGNUMCHECK(1);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String itemName = g_lingo->pop().asString();
	HenryInternal::PlayerDropsItem(*xobj->_state, itemName);
	debugC(5, kDebugXObj, "HenryXObj::m_dropItem: %s", itemName.c_str());
}

void HenryXObj::m_dumpItem(int nargs) {
	ARGNUMCHECK(1);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String itemName = g_lingo->pop().asString();
	HenryInternal::PlayerDumpsItem(*xobj->_state, itemName);
	debugC(5, kDebugXObj, "HenryXObj::m_dumpItem: %s", itemName.c_str());
}

void HenryXObj::m_getCurrentPosition(int nargs) {
	ARGNUMCHECK(0);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String result = HenryInternal::StateTable_GetCurrentPositionString(*xobj->_state);
	debugC(5, kDebugXObj, "HenryXObj::m_getCurrentPosition: \"%s\"", result.c_str());
	g_lingo->push(result);
}

XOBJSTUBNR(HenryXObj::m_showCursor)
XOBJSTUBNR(HenryXObj::m_releaseCursor)

void HenryXObj::m_getRoomList(int nargs) {
	ARGNUMCHECK(0);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String result = HenryInternal::GetRoomList(*xobj->_state);
	debugC(5, kDebugXObj, "HenryXObj::m_getRoomList: \"%s\"", result.c_str());
	g_lingo->push(result);
}

void HenryXObj::m_getItemList(int nargs) {
	ARGNUMCHECK(1);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	int unk = g_lingo->pop().asInt();
	Common::String result = HenryInternal::GetItemList(*xobj->_state, (char)unk);
	debugC(5, kDebugXObj, "HenryXObj::m_getItemList: %d -> \"%s\"", unk, result.c_str());
	g_lingo->push(result);
}

void HenryXObj::m_getItemLocation(int nargs) {
	ARGNUMCHECK(1);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String name = g_lingo->pop().asString();
	Common::String result = HenryInternal::GetItemLocation(*xobj->_state, name);
	debugC(5, kDebugXObj, "HenryXObj::m_getItemLocation: [%s] -> \"%s\"", name.c_str(), result.c_str());
	g_lingo->push(result);
}

// Functions for Mummy
XOBJSTUB(HenryXObj::m_setSavedPosition, "")
XOBJSTUB(HenryXObj::m_pickUpItem, "")
XOBJSTUB(HenryXObj::m_returnItem, "")
XOBJSTUB(HenryXObj::m_ingestItem, "")
XOBJSTUB(HenryXObj::m_putItemInContainer, "")
XOBJSTUB(HenryXObj::m_putItemAtLocation, "")
XOBJSTUB(HenryXObj::m_getPlayerProperties, "")
XOBJSTUB(HenryXObj::m_saveGame, "")
XOBJSTUB(HenryXObj::m_loadGame, "")
XOBJSTUB(HenryXObj::m_getCurrentItem, "")
XOBJSTUB(HenryXObj::m_getCurrentContainer, "")
XOBJSTUB(HenryXObj::m_getCurrentInteraction, "")
XOBJSTUB(HenryXObj::m_getContainerContents, "")
XOBJSTUBNR(HenryXObj::m_pauseGame)
XOBJSTUBNR(HenryXObj::m_resumeGame)

// Functions for Frankenstein
void HenryXObj::m_putItemInHand(int nargs) {
	ARGNUMCHECK(1);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String name = g_lingo->pop().asString();
	Common::SharedPtr<HenryInternal::Item> nullItem;
	HenryInternal::PlayerTakesItem(*xobj->_state, nullItem, name);
	debugC(5, kDebugXObj, "HenryXObj::m_putItemInHand: [%s]", name.c_str());
}

void HenryXObj::m_putItemInEnvironment(int nargs) {
	ARGNUMCHECK(1);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String name = g_lingo->pop().asString();
	Common::SharedPtr<HenryInternal::Item> nullItem;
	HenryInternal::PlayerPlacesItem(*xobj->_state, nullItem, name);
	debugC(5, kDebugXObj, "HenryXObj::m_putItemInEnvironment: [%s]", name.c_str());
}

void HenryXObj::m_putItemInBag(int nargs) {
	ARGNUMCHECK(1);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String name = g_lingo->pop().asString();
	Common::SharedPtr<HenryInternal::Item> nullItem;
	HenryInternal::PlayerBagsItem(*xobj->_state, name);
	debugC(5, kDebugXObj, "HenryXObj::m_putItemInBag: [%s]", name.c_str());
}

void HenryXObj::m_getVariableList(int nargs) {
	ARGNUMCHECK(0);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String result = HenryInternal::GetVariableList(*xobj->_state);
	debugC(5, kDebugXObj, "HenryXObj::m_getVariableList: \"%s\"", result.c_str());
	g_lingo->push(result);
}

void HenryXObj::m_getTimerActionsForTimer(int nargs) {
	ARGNUMCHECK(1);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String name = g_lingo->pop().asString();
	Common::String result = HenryInternal::GetTimerActionsForTimer(*xobj->_state, name);
	debugC(5, kDebugXObj, "HenryXObj::m_getTimerActionsForTimer: %s -> \"%s\"", name.c_str(), result.c_str());
	g_lingo->push(result);
}


void HenryXObj::m_saveGameState(int nargs) {
	ARGNUMCHECK(2);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String unk = g_lingo->pop().asString();
	Common::String fileName = g_lingo->pop().asString();
	short code = HenryInternal::GameState_Write(*xobj->_state, fileName, unk);
	Common::String result(code == 0 ? "Success": "Disk Error");
	debugC(5, kDebugXObj, "HenryXObj::m_saveGameState: %s, %s -> \"%s\"", fileName.c_str(), unk.c_str(), result.c_str());
	g_lingo->push(result);
}

void HenryXObj::m_loadGameState(int nargs) {
	ARGNUMCHECK(1);
	HenryXObject *xobj = (HenryXObject *)g_lingo->_state->me.u.obj;
	Common::String fileName = g_lingo->pop().asString();
	Common::String saveInfo;
	short code = HenryInternal::GameState_Read(*xobj->_state, Common::String(), fileName, saveInfo);
	if (code != 0) {
		warning("HenryXObj::m_loadGameState: failed to open file %s (%d)", fileName.c_str(), code);
		g_lingo->push(Common::String(""));
		return;
	}
	Common::SharedPtr<HenryInternal::Position> pos = xobj->_state->curPosition;
	if (pos->subViewName.empty()) {
		HenryInternal::StartNewPosition(*xobj->_state, pos->roomName, pos->cameraName, pos->viewName);
	} else {
		HenryInternal::StartNewPositionSubView(*xobj->_state, pos->roomName, pos->subViewName);
	}
	Common::String result = HenryInternal::CommittNewPosition(*xobj->_state);
	debugC(5, kDebugXObj, "HenryXObj::m_loadGameState: %s -> \"%s\"", fileName.c_str(), result.c_str());
	g_lingo->push(result);
}

}
