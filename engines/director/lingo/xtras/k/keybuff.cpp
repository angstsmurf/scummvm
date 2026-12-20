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

#include "common/keyboard.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/k/keybuff.h"

/**************************************************
 *
 * USED IN:
 * Slam Dunk Typing
 *
 **************************************************/

/*
xtra KeyBuff
new object me
-- KeyBuffXtra --
+ KeyBuff_Init  object me -- xtra level version of above method
+ KeyBuff_Resteal  object me -- xtra level version of above method
+ KeyBuff_GetKey   object me -- xtra level version of above method
+ KeyBuff_GetChunk object me -- xtra level version of above method
+ KeyBuff_Release  object me -- xtra level version of above method
 */

// The original (KEYBUFF.X16) opens a hidden window and gives it the keyboard
// focus, so the movie gets no keys until the window is closed. The window
// collects what is typed in a buffer. KeyBuff_GetKey takes the first
// character out of it and KeyBuff_GetChunk all of them. Both return nothing:
// they put the text in the global KeyboardBrain and set the global
// KeysAreAvail to whether there was any.

namespace Director {

const char *const KeyBuffXtra::xlibName = "KeyBuff";
const XlibFileDesc KeyBuffXtra::fileNames[] = {
	{ "keybuff",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				KeyBuffXtra::m_new,			0, 0,	500 },
	{ "KeyBuff_Init",		KeyBuffXtra::m_Init,		0, 0,	500 },
	{ "KeyBuff_Resteal",	KeyBuffXtra::m_Resteal,		0, 0,	500 },
	{ "KeyBuff_GetKey",		KeyBuffXtra::m_GetKey,		0, 0,	500 },
	{ "KeyBuff_GetChunk",	KeyBuffXtra::m_GetChunk,	0, 0,	500 },
	{ "KeyBuff_Release",	KeyBuffXtra::m_Release,		0, 0,	500 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

// One window and one buffer are shared by all instances
static const uint kMaxBufferedKeys = 1000;
static bool keyboardTaken = false;
static bool brainFilled = false;
static Common::String keyBuffer;

KeyBuffXtraObject::KeyBuffXtraObject(ObjectType ObjectType) :Object<KeyBuffXtraObject>("KeyBuff") {
	_objType = ObjectType;
}

bool KeyBuffXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum KeyBuffXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(KeyBuffXtra::xlibName);
	warning("KeyBuffXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void KeyBuffXtra::open(ObjectType type, const Common::Path &path) {
	KeyBuffXtraObject::initMethods(xlibMethods);
	KeyBuffXtraObject *xobj = new KeyBuffXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);

	keyboardTaken = false;
	brainFilled = false;
	keyBuffer.clear();
}

void KeyBuffXtra::close(ObjectType type) {
	KeyBuffXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();

	keyboardTaken = false;
}

bool KeyBuffXtra::handleKeyDown(const Common::KeyState &kbd) {
	if (!keyboardTaken)
		return false;

	if (kbd.keycode == Common::KEYCODE_BACKSPACE) {
		// Takes back the last character if it is still in the buffer
		if (!keyBuffer.empty() && keyBuffer.lastChar() != '\b')
			keyBuffer.deleteLastChar();
		else
			keyBuffer += '\b';
		return true;
	}

	if (kbd.ascii > 0x7e || keyBuffer.size() >= kMaxBufferedKeys)
		return true;

	char c = (char)kbd.ascii;
	// Only the shift key makes capitals, not Caps Lock
	if (Common::isAlpha(c))
		c = (kbd.flags & Common::KBD_SHIFT) ? toupper(c) : tolower(c);

	if (Common::isPrint(c) || c == '\r')
		keyBuffer += c;

	return true;
}

static void setBrain(const Common::String &keys) {
	if (!keys.empty()) {
		g_lingo->_globalvars["KeyboardBrain"] = Datum(keys);
		g_lingo->_globalvars["KeysAreAvail"] = Datum(1);
		brainFilled = true;
	} else if (brainFilled) {
		g_lingo->_globalvars["KeyboardBrain"] = Datum("");
		g_lingo->_globalvars["KeysAreAvail"] = Datum(0);
		brainFilled = false;
	}
}

static void takeKeyboard() {
	if (!keyboardTaken) {
		keyboardTaken = true;
		keyBuffer.clear();
	}
}

void KeyBuffXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	takeKeyboard();
	g_lingo->push(g_lingo->_state->me);
}

// Does nothing in the original, only "new" opens the window
void KeyBuffXtra::m_Init(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

// Moves the keyboard focus back to the window, such as after a click on the
// stage. Here a click doesn't move it away.
void KeyBuffXtra::m_Resteal(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void KeyBuffXtra::m_GetKey(int nargs) {
	g_lingo->dropStack(nargs);
	Common::String key = keyBuffer.substr(0, 1);
	if (!key.empty())
		keyBuffer.deleteChar(0);
	setBrain(key);
	g_lingo->push(Datum());
}

void KeyBuffXtra::m_GetChunk(int nargs) {
	// A backspace comes alone
	if (!keyBuffer.empty() && keyBuffer[0] == '\b') {
		m_GetKey(nargs);
		return;
	}

	g_lingo->dropStack(nargs);
	Common::String keys = keyBuffer;
	keyBuffer.clear();
	setBrain(keys);
	g_lingo->push(Datum());
}

void KeyBuffXtra::m_Release(int nargs) {
	g_lingo->dropStack(nargs);
	keyboardTaken = false;
	g_lingo->push(Datum());
}

} // End of namespace Director
