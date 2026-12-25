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

// VideoWorks II movies (type VWZP). Their cast list, score and actions are in
// the data fork, and the resource fork has the pictures, texts and markers.
// They are converted here to the resources of a Director 2 movie. The format
// was read from MacroMind's "Touring Engine Ver 1.00"; the addresses are
// those of its disassembly, or of version 2.2 where that is said. Version 2.2
// has a longer action language (0x11cf4) and keeps macros in text casts.
//
// Movies of the first VideoWorks, from 1985 (type VWSC), have the same layout,
// but most of the header is unset, sprites have a rectangle instead of a size,
// and there are no actions. This was read from the player of MacroMind's
// "BigSound" disk; its addresses are marked "1985".

#include "common/memstream.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/sound.h"

namespace Director {

enum {
	kVWHeaderSize = 0x2a,
	kVWCastRecordSize = 0x26,
	kVWChannelSize = 16,
	// Version 2.2 has 24 sprites, and version 3.8 (Apple's tour of the
	// Macintosh Portable) 31 (0xbf40). The movies don't tell which it is.
	kVWNumSprites = 31,
	kVWFrameSize = kVWChannelSize * (kVWNumSprites + 1),
	kVWMainSizeD2 = 32,
	kVWFrameSizeD2 = kVWMainSizeD2 + kVWChannelSize * kVWNumSprites,
	kVWResourceOffset = 1024,

	kVWNumTransitions = 24,

	kVWCastBitmap = 1,
	kVWCastFilmLoop = 2,
	kVWCastText = 3,

	kVWActionContinue = 1,

	kVWVersion1985 = 0x3e8,		// not in the files, which have garbage there
	kVWVersionInkFlags = 0x3f0,
	kVWActionEditable = 7,
	kVWActionMoveable = 8,
	kVWActionWindow = 9,		// version 3.8, 0x136c6
	kVWNumBuiltins = 15,

	// Cast members that are made here, after those that a movie can have
	kVWPaletteCast16 = 510,		// the colors of 4-bit bitmaps
	kVWPaletteCast256,			// the same colors, for the screen
	kVWMenuCast,
	kVWNumMenus = 12,
	kVWNumMenuItems = 20
};

// What the built-in actions do (0xa63c). The rest have no counterpart.
static const char *const videoWorksBuiltins[kVWNumBuiltins + 1] = {
	"",
	"continue",
	"play done",
	"quit",
	"play done",
	"quit",
	"",
	"editableText",
	"moveableSprite",
	"",
	"videoWorksWindow \"hide\"",		// version 3.8, 0x11468
	"",
	"go to marker(0)",
	"go to marker(1)",
	"",
	""
};

static bool isNumber(const Common::String &s) {
	uint i = (!s.empty() && (s[0] == '-' || s[0] == '+')) ? 1 : 0;
	if (i == s.size())
		return false;
	for (; i < s.size(); i++) {
		if (!Common::isDigit(s[i]))
			return false;
	}
	return true;
}

static Common::String nextWord(Common::String &line) {
	line.trim();
	uint end = 0;
	while (end < line.size() && !Common::isSpace(line[end]))
		end++;
	Common::String word = line.substr(0, end);
	line = line.substr(end);
	line.trim();
	return word;
}

// Translates expressions to Lingo (version 2.2, 0x10338). There is no order of
// operations: everything to the right of an operator is its second operand.
class VideoWorksExpression {
public:
	VideoWorksExpression(const Common::String &text) : _text(text), _pos(0) { skipSpaces(); }

	// Translates as much as is part of one expression. False if it is not valid.
	bool parse(Common::String &result, bool &isString, bool arithmeticOnly = false);
	bool parse(Common::String &result) {
		bool isString;
		return parse(result, isString);
	}

	// The name of a variable, "&A" to "&DA" for numbers and "$A" to "$F" for texts
	bool parseVariable(Common::String &result, bool &isString);
	// A value of a sprite, as in "spriteH[5]" (0xfe1c)
	bool parseSpriteField(Common::String &result);
	// Skips a word. What follows doesn't matter, so there can be no space.
	bool match(const char *word);
	bool atEnd() const { return _pos >= _text.size(); }
	Common::String rest() const { return _text.substr(_pos); }

private:
	bool parseTerm(Common::String &result, bool &isString);
	void skipSpaces() {
		while (_pos < _text.size() && _text[_pos] == ' ')
			_pos++;
	}
	char peek(uint offset = 0) const { return _pos + offset < _text.size() ? _text[_pos + offset] : 0; }

	const Common::String _text;
	uint _pos;
};

bool VideoWorksExpression::match(const char *word) {
	const uint len = strlen(word);
	if (_pos + len > _text.size() || !_text.substr(_pos, len).equalsIgnoreCase(word))
		return false;
	_pos += len;
	skipSpaces();
	return true;
}

bool VideoWorksExpression::parseVariable(Common::String &result, bool &isString) {
	if ((peek() != '&' && peek() != '$') || !Common::isAlpha(peek(1)))
		return false;

	int number = toupper(peek(1)) - 'A';
	isString = peek() == '$';
	if (isString) {
		if (number > 5)
			return false;
		_pos += 2;
	} else {
		const bool twoLetters = Common::isAlpha(peek(2));
		if (twoLetters)
			number = (number + 1) * 26 + toupper(peek(2)) - 'A';
		if (number > 104)
			return false;
		_pos += twoLetters ? 3 : 2;
	}
	skipSpaces();
	result = Common::String::format(isString ? "videoWorksText%d" : "videoWorksNumber%d", number);
	return true;
}

bool VideoWorksExpression::parseSpriteField(Common::String &result) {
	static const char *const fields[][2] = {
		{ "h", "locH" }, { "v", "locV" }, { "id", "castNum" }, { "sizeh", "width" }, { "sizev", "height" },
		{ "actor", "type" }, { "thick", "lineSize" }, { "ink", "ink" }
	};
	const uint start = _pos;
	if (match("sprite")) {
		for (uint i = 0; i < ARRAYSIZE(fields); i++) {
			if (!match(fields[i][0]))
				continue;
			Common::String sprite;
			if (match("[") && parse(sprite) && match("]")) {
				result = Common::String::format("the %s of sprite (%s)", fields[i][1], sprite.c_str());
				return true;
			}
			break;
		}
	}
	_pos = start;
	return false;
}

bool VideoWorksExpression::parseTerm(Common::String &result, bool &isString) {
	static const struct {
		const char *name;
		const char *lingo;
		bool isString;
	} words[] = {
		{ "button", "the mouseDown", false },
		{ "clickon", "the clickOn", false },
		{ "commanddown", "the commandDown", false },
		{ "backspace", "BACKSPACE", true },
		{ "colormode", "(the colorDepth > 1)", false },
		{ "doubleclick", "the doubleClick", false },
		{ "frame", "the frame", false },
		{ "false", "0", false },
		{ "enter", "ENTER", true },
		{ "mouseh", "the mouseH", false },
		{ "mousev", "the mouseV", false },
		// These count whole seconds
		{ "lastkey", "(the lastKey / 60)", false },
		{ "lastroll", "(the lastRoll / 60)", false },
		{ "lastclick", "(the lastClick / 60)", false },
		{ "lastevent", "(the lastEvent / 60)", false },
		{ "timer", "(the timer / 60)", false },
		{ "optiondown", "the optionDown", false },
		{ "return", "RETURN", true },
		{ "stilldown", "the stillDown", false },
		{ "shiftdown", "the shiftDown", false },
		{ "screent", "the stageTop", false },
		{ "screenl", "the stageLeft", false },
		{ "screenb", "the stageBottom", false },
		{ "screenr", "the stageRight", false },
		{ "sound", "the soundEnabled", false },
		{ "true", "1", false },
		{ "tab", "TAB", true },
		{ "thechar", "the key", true },
		// Version 3.8 (0xf7fc)
		{ "downarrow", "numToChar(31)", true },
		{ "leftarrow", "numToChar(28)", true },
		{ "rightarrow", "numToChar(29)", true },
		{ "uparrow", "numToChar(30)", true }
	};
	static const struct {
		const char *name;
		int numArgs;
		const char *lingo;
		bool isString;
	} functions[] = {
		{ "abs", 1, "abs(%s)", false },
		{ "constrainh", 2, "constrainH(%s, %s)", false },
		{ "constrainv", 2, "constrainV(%s, %s)", false },
		{ "cast", 1, "(the text of cast (%s))", true },
		{ "check", 1, "(the hilite of cast (%s))", false },
		{ "concat", 2, "(%s & %s)", true },
		{ "length", 1, "length(%s)", false },
		{ "numtostring", 1, "string(%s)", true },
		{ "position", 2, "offset(%s, %s)", false },
		{ "rnd", 1, "random(%s)", false },
		// The part selected in the active field
		{ "selcast", 1, "chars(the text of cast (%s), the selStart + 1, the selEnd)", true },
		{ "stringtonum", 1, "value(%s)", false }
	};

	isString = false;
	const char c = peek();
	if (Common::isDigit(c) || ((c == '-' || c == '+') && Common::isDigit(peek(1)))) {
		result = c == '+' ? "" : Common::String(c);
		for (_pos++; Common::isDigit(peek()); _pos++)
			result += peek();
		skipSpaces();
		return true;
	}

	if (parseVariable(result, isString))
		return true;

	// A cast like "A11", with digits from 1 to 8, is its number
	const char upper = toupper(c);
	if (upper >= 'A' && upper <= 'H' && Common::isDigit(peek(1)) && Common::isDigit(peek(2))) {
		const int id = (upper - 'A') * 64 + (peek(1) - '1') * 8 + peek(2) - '0';
		if (id >= 1 && id <= 512) {
			_pos += 3;
			skipSpaces();
			result = Common::String::format("%d", id);
			return true;
		}
	}

	if (match("(")) {
		Common::String inner;
		if (!parse(inner, isString) || !match(")"))
			return false;
		result = "(" + inner + ")";
		return true;
	}

	if (c == '\'') {
		result = "\"";
		for (_pos++; !atEnd() && peek() != '\''; _pos++)
			result += peek();
		result += "\"";
		if (!atEnd())
			_pos++;
		skipSpaces();
		isString = true;
		return true;
	}

	if (match("not")) {
		Common::String operand;
		if (!parse(operand))
			return false;
		result = "(not (" + operand + "))";
		return true;
	}

	if (match("rollover")) {
		Common::String sprite;
		if (!parse(sprite))
			return false;
		result = "rollOver(" + sprite + ")";
		return true;
	}

	if (match("sprite ")) {
		Common::String first, second;
		if (!parse(first))
			return false;
		const bool within = match("within");
		if ((!within && !match("intersects")) || !parse(second))
			return false;
		result = "(sprite " + first + (within ? " within " : " intersects ") + second + ")";
		return true;
	}

	if (parseSpriteField(result)) {
		result = "(" + result + ")";
		return true;
	}

	for (uint i = 0; i < ARRAYSIZE(functions); i++) {
		if (!match(functions[i].name))
			continue;
		Common::String first, second;
		if (!match("(") || !parse(first))
			return false;
		if (functions[i].numArgs > 1 && (!match(",") || !parse(second)))
			return false;
		if (!match(")"))
			return false;
		result = Common::String::format(functions[i].lingo, first.c_str(), second.c_str());
		isString = functions[i].isString;
		return true;
	}

	for (uint i = 0; i < ARRAYSIZE(words); i++) {
		if (match(words[i].name)) {
			result = words[i].lingo;
			isString = words[i].isString;
			return true;
		}
	}
	return false;
}

bool VideoWorksExpression::parse(Common::String &result, bool &isString, bool arithmeticOnly) {
	static const char *const numberOperators[] = { "=", "<>", ">=", "<=", "<", ">", "and", "or" };
	static const char *const stringOperators[] = { "=", "<>", "contains", "starts" };

	if (!parseTerm(result, isString))
		return false;

	Common::String op, operand;
	const char c = peek();
	if (!isString && (c == '+' || c == '-' || c == '*' || c == '/')) {
		op = c;
		_pos++;
		skipSpaces();
	} else if (!arithmeticOnly) {
		const char *const *operators = isString ? stringOperators : numberOperators;
		const uint numOperators = isString ? ARRAYSIZE(stringOperators) : ARRAYSIZE(numberOperators);
		for (uint i = 0; i < numOperators && op.empty(); i++) {
			if (match(operators[i]))
				op = operators[i];
		}
	}
	if (op.empty())
		return true;

	bool operandIsString;
	if (!parse(operand, operandIsString, arithmeticOnly))
		return false;
	result = "(" + result + " " + op + " " + operand + ")";
	isString = false;
	return true;
}

// The variables keep their values in other movies, so they are globals
static Common::String declareVideoWorksVariables(const Common::String &action) {
	static const char *const prefixes[] = { "videoWorksText", "videoWorksNumber" };
	Common::String names;
	for (int i = 0; i < 2; i++) {
		for (int number = 0; number < 105; number++) {
			const Common::String name = Common::String::format("%s%d", prefixes[i], number);
			for (uint pos = action.find(name); pos != Common::String::npos; pos = action.find(name, pos + 1)) {
				const uint end = pos + name.size();
				if (end < action.size() && Common::isDigit(action[end]))
					continue;
				names += (names.empty() ? "global " : ", ") + name;
				break;
			}
		}
	}
	return names.empty() ? names : names + "\r";
}

// Casts are named by a letter and two digits from 1 to 8, or by their number
static int parseVideoWorksCast(const Common::String &s) {
	if (s.size() == 3 && Common::isAlpha(s[0]) && s[1] >= '1' && s[1] <= '8' && s[2] >= '1' && s[2] <= '8')
		return (toupper(s[0]) - 'A') * 64 + (s[1] - '1') * 8 + (s[2] - '1') + 1;
	return isNumber(s) ? atoi(s.c_str()) : 0;
}

static Common::String videoWorksMacroName(int id) {
	return Common::String::format("videoWorksCall%d", id);
}

// The colors of a screen with 16 colors ("clut" 1004 of version 2.2)
static const byte kVWColors16[16][3] = {
	{ 0xff, 0xff, 0xff }, { 0xbe, 0xbe, 0xbe }, { 0xff, 0xe6, 0x00 }, { 0x80, 0x80, 0x80 },
	{ 0x9f, 0xd8, 0xff }, { 0x7c, 0x60, 0x1b }, { 0x00, 0x9e, 0x00 }, { 0x8e, 0xd2, 0x00 },
	{ 0xde, 0x00, 0xbf }, { 0x8d, 0x00, 0xa3 }, { 0xfa, 0x00, 0x39 }, { 0xff, 0x8c, 0x32 },
	{ 0x00, 0x00, 0xea }, { 0x00, 0xf0, 0xdb }, { 0x64, 0x64, 0x64 }, { 0x00, 0x00, 0x00 }
};

// The number of bits per pixel of a bitmap
static int getVideoWorksDepth(const byte *rec) {
	return rec[0] == kVWCastBitmap && (rec[0x0e] & 0x80) ? READ_BE_UINT16(rec + 0x24) : 1;
}

// Movies have text for menu bars, named by "installmenu", after their actions
struct VideoWorksMenuBar {
	Common::String name;
	Common::String text;
};

// Translates one line of the action language to Lingo. Lines of a macro have
// a number, counted from 1.
static Common::String translateVideoWorksAction(Common::String line, const Common::Array<VideoWorksMenuBar> &menuBars, int lineNumber = 0) {
	const uint comment = line.findFirstOf('#');
	if (comment != Common::String::npos)
		line = line.substr(0, comment);
	line.trim();
	if (line.empty())
		return Common::String();

	const Common::String original = line;
	Common::String word = nextWord(line);

	// Only the start of a line is compared to the names of the actions, so the
	// space after one can be missing, as in "marker-1" (version 2.2, 0xd9fa)
	uint letters = 0;
	while (letters < word.size() && Common::isAlpha(word[letters]))
		letters++;
	if (letters && letters < word.size() && !word.equalsIgnoreCase("return+1")) {
		line = word.substr(letters) + " " + line;
		line.trim();
		word = word.substr(0, letters);
	}

	// A number on its own is a frame to go to (0xd252)
	if (isNumber(word))
		return Common::String::format("go to frame %d", atoi(word.c_str()));

	// "gosub" is a "goto" that "return" comes back from (version 2.2, 0xfa48)
	if (word.equalsIgnoreCase("goto") || word.equalsIgnoreCase("gosub")) {
		const Common::String command = word.equalsIgnoreCase("gosub") ? "play" : "go to";
		int frame = 0;
		Common::String rest = line;
		Common::String first = nextWord(rest);
		if (isNumber(first)) {
			frame = atoi(first.c_str());
			line = rest;
		}
		if (line.empty())
			return Common::String::format("%s frame %d", command.c_str(), MAX(frame, 1));
		if (frame > 0)
			return Common::String::format("%s frame %d of movie \"%s\"", command.c_str(), frame, line.c_str());
		return Common::String::format("%s movie \"%s\"", command.c_str(), line.c_str());
	}

	// The same with expressions
	if (word.equalsIgnoreCase("govar")) {
		VideoWorksExpression expr(line);
		Common::String frame, movie;
		bool isString;
		if (expr.parse(frame, isString)) {
			if (isString)
				return "go to movie " + frame;
			if (expr.atEnd())
				return "go to frame " + frame;
			if (expr.parse(movie))
				return "go to frame " + frame + " of movie " + movie;
		}
	}

	Common::String value;
	const bool hasValue = VideoWorksExpression(line).parse(value);

	if (word.equalsIgnoreCase("marker") && hasValue)
		return "go to marker(" + value + ")";

	// Without a number, or with 0, a frame lasts one tick (version 2.2,
	// 0x12b40; version 3.8, 0x12b98)
	if (word.equalsIgnoreCase("tempo") && (line.empty() || isNumber(line))) {
		const int tempo = atoi(line.c_str());
		return Common::String::format("puppetTempo %d", tempo <= 0 ? 60 : MIN(tempo, 60));
	}

	if (word.equalsIgnoreCase("tempo") && hasValue)
		return "puppetTempo " + value;

	if (word.equalsIgnoreCase("delay") && hasValue)
		return "delay (" + value + ") * 60";

	if (word.equalsIgnoreCase("delay") && line.empty())
		return Common::String();

	if (word.equalsIgnoreCase("start") && line.equalsIgnoreCase("timer"))
		return "startTimer";

	// With 0 or 1 this sets something else (version 2.2, 0x12a7c)
	if (word.equalsIgnoreCase("sysbeep"))
		return line == "0" || line == "1" ? "" : "beep";

	if (word.equalsIgnoreCase("return") || word.equalsIgnoreCase("return+1"))
		return "play done";

	if (word.equalsIgnoreCase("shutdown") || word.equalsIgnoreCase("quit"))
		return "quit";

	// Leaves the player for another program, mostly the Finder (version 2.2, 0xf14e)
	if (word.equalsIgnoreCase("launch"))
		return "quit";

	// Restarts the computer (version 3.8, 0x12b72)
	if (word.equalsIgnoreCase("restart"))
		return "quit";

	// These two keep the variables while another program runs (version 3.8,
	// 0xd3e2 and 0xd4b6), and "safety" turns off keys that quit the player
	// and turn off the sound (0x12b22)
	if (word.equalsIgnoreCase("savevars") || word.equalsIgnoreCase("loadvars") || word.equalsIgnoreCase("safety"))
		return Common::String();

	if (word.equalsIgnoreCase("continue") || word.equalsIgnoreCase("pause"))
		return word;

	if (word.equalsIgnoreCase("cursor")) {
		const int cursor = atoi(nextWord(line).c_str());
		const int sprite = atoi(line.c_str());
		if (sprite >= 1 && sprite <= kVWNumSprites)
			return Common::String::format("set the cursor of sprite %d to %d", sprite, cursor);
		// Channel 0 is the cursor outside of these sprites (version 2.2, 0x4008)
		if (sprite == 0)
			return Common::String::format("cursor %d", cursor);
	}

	// Version 3.8, 0x12364
	if (word.equalsIgnoreCase("immediate") && nextWord(line).equalsIgnoreCase("sprite")) {
		VideoWorksExpression expr(line);
		Common::String sprite, on;
		bool isString;
		if (expr.parse(sprite, isString, true) && expr.parse(on))
			return "set the immediate of sprite " + sprite + " to " + on;
	}

	// The next frames change nothing but the script of such a sprite (version
	// 3.8, 0x12524 and 0x88d2)
	if (word.equalsIgnoreCase("puppet") && nextWord(line).equalsIgnoreCase("sprite")) {
		VideoWorksExpression expr(line);
		Common::String sprite, on;
		bool isString;
		if (expr.parse(sprite, isString, true) && expr.parse(on))
			return "puppetSprite " + sprite + ", " + on;
	}

	// The first number tells if clicks change a check box (version 3.8,
	// 0x1348a). Nothing in the player reads the second one.
	if (word.equalsIgnoreCase("checkboxstyle"))
		return Common::String::format("set the checkBoxAccess to %d", atoi(nextWord(line).c_str()));

	// If keys go to the field that is edited, if it has a frame, and what is
	// selected in it (version 3.8, 0x121aa)
	if (word.equalsIgnoreCase("dialogstyle")) {
		VideoWorksExpression expr(line);
		Common::String keys, frame, start, end;
		if (expr.parse(keys) && expr.parse(frame) && expr.parse(start) && expr.parse(end)) {
			return "videoWorksWindow \"field\", " + keys + ", " + frame + "\rset the selStart to " + start + "\rset the selEnd to " + end;
		}
	}

	// The window above the stage (version 3.8, 0x145d8 and 0x1208c)
	if (word.equalsIgnoreCase("windowtitle") && hasValue)
		return "videoWorksWindow \"title\", " + value;

	if (word.equalsIgnoreCase("windowstyle")) {
		VideoWorksExpression expr(line);
		Common::String result = "videoWorksWindow \"style\"", argument;
		int count = 0;
		bool isString;
		for (; count < 6 && expr.parse(argument, isString, true); count++)
			result += ", " + argument;
		if (count == 6)
			return result;
	}

	if (word.equalsIgnoreCase("display")) {
		VideoWorksExpression expr(line);
		if (expr.match("cast")) {
			const int id = parseVideoWorksCast(expr.rest());
			if (id > 0)
				return Common::String::format("videoWorksWindow \"cast\", %d", id);
		}
	}

	if (word.equalsIgnoreCase("zoombox")) {
		const int start = atoi(nextWord(line).c_str());
		const int end = atoi(line.c_str());
		// Other numbers do nothing (version 2.2, 0xdf12)
		if (start < 1 || start > kVWNumSprites || end < 1 || end > kVWNumSprites)
			return Common::String();
		return Common::String::format("zoomBox %d, %d", start, end);
	}

	if (word.equalsIgnoreCase("call")) {
		const int id = parseVideoWorksCast(line);
		if (id > 0)
			return videoWorksMacroName(id);
	}

	if (lineNumber > 0) {
		if (word.equalsIgnoreCase("exit"))
			return "exit";

		// "skip 1" is the next line (version 2.2, 0x11c14). A negative number
		// goes back that many lines, and the macro ends if there are not that
		// many (version 3.8, 0x10fb4).
		if (word.equalsIgnoreCase("skip")) {
			const bool back = line.hasPrefix("-");
			const Common::String count = back ? line.substr(1) : line;
			if (isNumber(count)) {
				const int target = lineNumber + (back ? -1 : 1) * atoi(count.c_str());
				if (target > lineNumber)
					return Common::String::format("put %d into videoWorksLine", target);
				if (target < 1)
					return "exit";
				return Common::String::format("put %d into videoWorksLine\rnext repeat", target);
			}
		}
	}

	// The action is kept as text, and an empty one removes it (version 2.2, 0x119d6)
	if (word.equalsIgnoreCase("when")) {
		const Common::String event = nextWord(line);
		if ((event.equalsIgnoreCase("mousedown") || event.equalsIgnoreCase("mouseup") || event.equalsIgnoreCase("keydown")) &&
				nextWord(line).equalsIgnoreCase("then")) {
			const Common::String action = translateVideoWorksAction(line, menuBars);
			return "when " + event + " then " + (action.empty() ? "nothing" : action);
		}
	}

	// Version 2.2, 0x11600
	if (word.equalsIgnoreCase("set")) {
		VideoWorksExpression expr(line);
		Common::String target, id;
		bool isString, isSeconds = false, isAction = false, valid = true;
		if (expr.parseVariable(target, isString) || expr.parseSpriteField(target)) {
			// Nothing more
		} else if (expr.match("cast")) {
			valid = expr.parse(id, isString, true);
			target = "the text of cast (" + id + ")";
		} else if (expr.match("check")) {
			valid = expr.parse(id, isString, true);
			target = "the hilite of cast (" + id + ")";
		} else if (expr.match("sound")) {
			target = "the soundEnabled";
		} else if (expr.match("timeoutlength")) {
			target = "the timeoutLength";
			isSeconds = true;
		} else if (expr.match("timeoutaction")) {
			isAction = true;
		} else {
			valid = false;
		}
		if (valid && expr.match("=") && expr.parse(value, isString)) {
			if (isAction && isString && value.size() >= 2 && value.hasPrefix("\"")) {
				const Common::String action = translateVideoWorksAction(value.substr(1, value.size() - 2), menuBars);
				return "when timeOut then " + (action.empty() ? "nothing" : action);
			}
			if (!isAction)
				return "set " + target + " to " + value + (isSeconds ? " * 60" : "");
		}
	}

	// Version 2.2, 0x124ea
	if (word.equalsIgnoreCase("if")) {
		VideoWorksExpression expr(line);
		Common::String condition;
		if (expr.parse(condition) && expr.match("then")) {
			const Common::String action = translateVideoWorksAction(expr.rest(), menuBars, lineNumber);
			if (action.contains('\r'))
				return "if " + condition + " then\r" + action + "\rend if";
			return action.empty() ? action : "if " + condition + " then " + action;
		}
	}

	// A name that no menu bar has removes the menus (version 2.2, 0x12550).
	// There can be no space before the name: "installmenubar" in the Macintosh
	// Portable tour looks for a menu bar called "bar" (version 3.8, 0xcf4c).
	if (word.hasPrefixIgnoreCase("installmenu")) {
		if (word.size() > 11)
			line = word.substr(11) + (line.empty() ? "" : " " + line);
		for (uint i = 0; i < menuBars.size(); i++) {
			if (!line.empty() && menuBars[i].name.equalsIgnoreCase(line))
				return Common::String::format("installMenu %d", kVWMenuCast + i);
		}
		return "installMenu 0";
	}

	// Desk accessories don't exist here
	if (!word.equalsIgnoreCase("da"))
		warning("VideoWorks: Unhandled action '%s'", original.c_str());
	return Common::String();
}

// Makes a Director 2 macro of a text cast for "call" (version 2.2, 0x11b82).
// Each line runs unless a "skip" went past it.
static Common::String translateVideoWorksMacro(const Common::String &text, int id, const Common::Array<VideoWorksMenuBar> &menuBars) {
	Common::String result;
	uint start = 0;
	for (int number = 1; start < text.size(); number++) {
		uint end = start;
		while (end < text.size() && text[end] != '\r')
			end++;
		const Common::String action = translateVideoWorksAction(text.substr(start, end - start), menuBars, number);
		start = end + 1;
		if (!action.empty())
			result += Common::String::format("if videoWorksLine <= %d then\r", number) + action + "\rend if\r";
	}
	const Common::String variables = declareVideoWorksVariables(result);
	// Only a "skip" that goes back needs a loop
	if (result.contains("next repeat"))
		result = "repeat while TRUE\r" + result + "exit repeat\rend repeat\r";
	return "--\rmacro " + videoWorksMacroName(id) + "\r" + variables + "put 0 into videoWorksLine\r" + result;
}

// Finds the menu bars, and makes the menu text of Director 2 from each. The
// format is almost the same (version 2.2, 0xe9ac and 0xec4a), but the items
// only have the numbers of their lines, counted from 1. The player looks for
// the action in the movie that runs when an item is chosen (0x4562), and
// that can be another one than the menu came from. In the PSpice demo, this
// makes some items of the menu do what the next one should.
static void parseVideoWorksMenuBars(const Common::String &text, Common::Array<VideoWorksMenuBar> &menuBars, Common::StringArray &lineActions) {
	lineActions.clear();
	// The names have to be known before the actions are translated
	for (int pass = 0; pass < 2; pass++) {
		int bar = -1, menu = 0, item = 0, lineNumber = 0;
		uint start = 0;
		while (start < text.size()) {
			uint end = start;
			while (end < text.size() && text[end] != '\r')
				end++;
			Common::String line = text.substr(start, end - start);
			start = end + 1;
			lineNumber++;

			const uint separator = line.findFirstOf('\xC5');
			if (pass == 1) {
				lineActions.resize(lineNumber + 1);
				if (separator != Common::String::npos) {
					const Common::String action = translateVideoWorksAction(line.substr(separator + 1), menuBars);
					lineActions[lineNumber] = declareVideoWorksVariables(action) + action;
				}
			}

			if (line.hasPrefixIgnoreCase("USER MENUBAR:")) {
				bar++;
				menu = 0;
				if (pass == 0) {
					VideoWorksMenuBar menuBar;
					menuBar.name = line.substr(13);
					menuBar.name.trim();
					menuBars.push_back(menuBar);
				}
				continue;
			}
			if (pass == 0 || bar < 0)
				continue;

			if (line.hasPrefixIgnoreCase("USER MENU:")) {
				line = line.substr(10);
				line.trim();
				item = 0;
				if (++menu <= kVWNumMenus)
					menuBars[bar].text += "menu: " + line + "\r";
				continue;
			}
			if (menu < 1 || menu > kVWNumMenus || ++item > kVWNumMenuItems)
				continue;

			Common::String title = line.substr(0, separator);
			if (title.empty())
				title = " ";
			menuBars[bar].text += title + Common::String::format("\xC5%d\r", lineNumber);
		}
	}
}

// Action numbers are 16 * menu + line, counted from the "MENU:" lines (0xa63c)
static void parseVideoWorksActions(const Common::String &text, const Common::Array<VideoWorksMenuBar> &menuBars, Common::StringArray &actions) {
	actions.clear();
	for (int i = 0; i <= kVWNumBuiltins; i++)
		actions.push_back(videoWorksBuiltins[i]);

	int menu = 0, item = 0;
	uint start = 0;
	while (start < text.size()) {
		uint end = start;
		while (end < text.size() && text[end] != '\r')
			end++;
		const Common::String line = text.substr(start, end - start);
		start = end + 1;

		if (line.hasPrefixIgnoreCase("USER MENUBAR:"))
			break;
		if (line.hasPrefixIgnoreCase("MENU:")) {
			if (++menu > 15)
				break;
			item = 0;
			continue;
		}
		if (!menu || item > 15)
			continue;

		const uint number = menu * 16 + item++;
		while (actions.size() <= number)
			actions.push_back("");
		actions[number] = translateVideoWorksAction(line, menuBars);
		actions[number] = declareVideoWorksVariables(actions[number]) + actions[number];
	}
}

// Gives the number of a frame action that ends with a pause. The player does
// the action first and then looks if the current frame waits, so an action
// that jumps does not pause the frame it jumps to (version 3.8, 0x139ee).
static byte addVideoWorksPause(Common::StringArray &actions, byte number) {
	Common::String action = "pause";
	if (number != kVWActionContinue && number < actions.size() && !actions[number].empty())
		action = "put the frame into videoWorksWaitFrame\r" + actions[number] + "\rif the frame = videoWorksWaitFrame then pause";

	for (uint i = kVWNumBuiltins + 1; i < actions.size(); i++) {
		if (actions[i] == action)
			return i;
	}
	if (actions.size() < 256) {
		actions.push_back(action);
		return actions.size() - 1;
	}
	warning("VideoWorks: No room for a pause");
	return number;
}

// The rectangle of a picture in a cast list that starts at 1
static Common::Rect getVideoWorksBounds(const Common::Array<byte> &cast, uint id) {
	const uint32 offset = (id - 1) * kVWCastRecordSize;
	if (!id || offset + kVWCastRecordSize > cast.size() || cast[offset] != kVWCastBitmap)
		return Common::Rect();
	const int16 top = READ_BE_INT16(&cast[offset + 0x10]), left = READ_BE_INT16(&cast[offset + 0x12]);
	const int16 bottom = READ_BE_INT16(&cast[offset + 0x14]), right = READ_BE_INT16(&cast[offset + 0x16]);
	if (bottom <= top || right <= left)
		return Common::Rect();
	return Common::Rect(left, top, right, bottom);
}

// Gives a sprite of a 1985 movie the position and size that later files have
static void convertVideoWorks1985Sprite(byte *sprite, const Common::Array<byte> &cast) {
	int top = READ_BE_INT16(sprite + 8), left = READ_BE_INT16(sprite + 10);
	int bottom = READ_BE_INT16(sprite + 12), right = READ_BE_INT16(sprite + 14);

	// A bitmap that isn't stretched keeps its own size, in the middle of the
	// sprite (1985, 0x505c). The mask in the next cast member counts too.
	if (sprite[1] == kBitmapSprite && !(sprite[3] & 4)) {
		const uint id = READ_BE_UINT16(sprite + 6);
		const Common::Rect bounds = getVideoWorksBounds(cast, id);
		if (!bounds.isEmpty()) {
			Common::Rect whole = bounds;
			if ((sprite[5] & 0x3f) == kInkTypeMask) {
				const Common::Rect mask = getVideoWorksBounds(cast, id + 1);
				if (!mask.isEmpty())
					whole.extend(mask);
			}
			if (bottom - top != whole.height() || right - left != whole.width()) {
				top = ((top + bottom) >> 1) - ((whole.top + whole.bottom) >> 1) + bounds.top;
				left = ((left + right) >> 1) - ((whole.left + whole.right) >> 1) + bounds.left;
			} else {
				top += bounds.top - whole.top;
				left += bounds.left - whole.left;
			}
			bottom = top + bounds.height();
			right = left + bounds.width();
		}
	}

	WRITE_BE_UINT16(sprite + 12, MAX(bottom - top, 0));
	WRITE_BE_UINT16(sprite + 14, MAX(right - left, 0));
	WRITE_BE_UINT16(sprite + 8, top);
	WRITE_BE_UINT16(sprite + 10, left);
	sprite[0] = 0;
}

// What is needed for the colors of the sprites, in a movie for 16 colors
struct VideoWorksColors {
	const Common::Array<byte> *cast;
	uint castStart;
};

// The value in Director's format of a color number. The player takes the last
// color for higher numbers (version 2.2, 0x66e4).
static byte convertVideoWorksColor(byte color) {
	return MIN<int>((byte)(color + 128), 15) * 17 - 128;
}

// Converts the frames of a score, or of a film loop, which has no actions.
// The cast is only needed for 1985 movies.
static void convertVideoWorksFrames(const Common::Array<byte> &frames, Common::MemoryWriteStreamDynamic &out, uint16 version, Common::StringArray *actions, const Common::Array<byte> *cast1985 = nullptr, const VideoWorksColors *colors = nullptr) {
	byte frame[kVWFrameSize];
	byte prev[kVWFrameSizeD2], next[kVWFrameSizeD2];
	memset(frame, 0, sizeof(frame));
	memset(prev, 0, sizeof(prev));

	out.writeUint32BE(0);

	uint32 pos = 0;
	while (pos + 2 <= frames.size()) {
		const uint16 frameSize = READ_BE_UINT16(&frames[pos]);
		if (frameSize < 2 || pos + frameSize > frames.size()) {
			warning("convertVideoWorksFrames(): Bad frame size %d", frameSize);
			break;
		}
		const uint32 end = pos + frameSize;
		pos += 2;
		while (pos + 2 <= end) {
			const uint len = frames[pos] * 2, offset = frames[pos + 1] * 2;
			pos += 2;
			if (pos + len > end || offset + len > kVWFrameSize) {
				warning("convertVideoWorksFrames(): Bad run in frame");
				break;
			}
			memcpy(frame + offset, &frames[pos], len);
			pos += len;
		}
		pos = end;

		memset(next, 0, sizeof(next));
		memcpy(next, frame, 8);
		memcpy(next + kVWMainSizeD2, frame + kVWChannelSize, kVWChannelSize * kVWNumSprites);

		if (cast1985) {
			// Only the sound is set, the rest is the same in all frames
			memset(next, 0, 8);
			next[1] = frame[1];
			next[7] = frame[7];
		}

		// Any sound is number item of CSND 0x200 + menu in the Sounds file
		// (0x620c), never a cast member, as low menus are in Director
		if (next[1] < kMinSampledMenu) {
			next[1] = 0;
			next[7] = 0;
		}

		// Unknown transitions, like the 0x83 in the menu of the Music
		// Publisher tour, show the new picture at once (version 2.2, 0xa1a2)
		if (next[5] > kVWNumTransitions)
			next[5] = 0;

		if (colors)
			WRITE_BE_UINT16(next + 16, kVWPaletteCast256);

		bool waits = next[0] == kVWActionContinue;
		for (int i = 0; i < kVWNumSprites; i++) {
			byte *sprite = next + kVWMainSizeD2 + i * kVWChannelSize;
			if (!sprite[1])
				continue;

			if (cast1985)
				convertVideoWorks1985Sprite(sprite, *cast1985);

			if (sprite[0] == kVWActionContinue && READ_BE_UINT16(sprite + 12) && READ_BE_UINT16(sprite + 14))
				waits = true;

			// Bit 1 leaves the old picture on the stage (0x7538), and
			// bit 2 stretches a bitmap to the sprite's size (0x6f76).
			// Later files have these in the ink like Director 2, and
			// colors here (version 2.2, 0xb44e).
			const bool inkFlags = version >= kVWVersionInkFlags;
			const bool trails = inkFlags ? sprite[5] & 0x40 : sprite[3] & 2;
			const bool stretch = inkFlags ? sprite[5] & 0x80 : sprite[3] & 4;

			// The player draws black on white on a black and white screen
			// (version 2.2, 0x7776). In color, only shapes and 1-bit bitmaps
			// have the colors of the sprite (0x77be and 0x8170).
			const bool isText = sprite[1] == kTextSprite || isButtonSprite((SpriteType)sprite[1]);
			bool colored = colors && !isText;
			if (colored && sprite[1] == kBitmapSprite) {
				const uint id = READ_BE_UINT16(sprite + 6) - colors->castStart;
				if ((id + 1) * kVWCastRecordSize <= colors->cast->size())
					colored = getVideoWorksDepth(&(*colors->cast)[id * kVWCastRecordSize]) == 1;
			}
			sprite[2] = colored ? convertVideoWorksColor(sprite[2]) : 0x7f;
			sprite[3] = colored ? convertVideoWorksColor(sprite[3]) : 0x80;
			if (sprite[1] == kBitmapSprite) {
				sprite[5] = (sprite[5] & 0x3f) | (stretch ? 0x80 : 0);
				sprite[4] = 0;
			} else if (isText) {
				// TextEdit erases the box and draws the text
				sprite[4] = 0;
				sprite[5] = 0;
			}
			sprite[5] = (sprite[5] & ~0x40) | (trails ? 0x40 : 0);
		}

		// The movie stops at a frame with the action "continue", in the frame
		// or on a sprite, until something continues it (0xe7aa)
		if (waits && actions)
			next[0] = addVideoWorksPause(*actions, next[0]);

		// Runs of changed words
		Common::MemoryWriteStreamDynamic runs(DisposeAfterUse::YES);
		for (int i = 0; i < kVWFrameSizeD2; ) {
			if (READ_UINT16(next + i) == READ_UINT16(prev + i)) {
				i += 2;
				continue;
			}
			// A run can't start in the last sprite, which is past the
			// largest offset
			i = MIN(i, 255 * 2);
			int j = i;
			if (i == 255 * 2)
				j = kVWFrameSizeD2;
			while (j < kVWFrameSizeD2 && j < i + 255 * 2 && READ_UINT16(next + j) != READ_UINT16(prev + j))
				j += 2;
			runs.writeByte((j - i) / 2);
			runs.writeByte(i / 2);
			runs.write(next + i, j - i);
			i = j;
		}
		out.writeUint16BE(runs.size() + 2);
		out.write(runs.getData(), runs.size());
		memcpy(prev, next, sizeof(prev));
	}
	WRITE_BE_UINT32(out.getData(), out.size());
}

void MacArchive::addConvertedResource(uint32 tag, uint32 id, Common::MemoryWriteStreamDynamic &data) {
	Common::Array<byte> &dest = _converted[tag][id];
	dest.resize(data.size());
	if (data.size())
		memcpy(&dest[0], data.getData(), data.size());

	Resource &res = _types[tag][id];
	res.offset = 0;
	res.size = data.size();
	res.tag = tag;
	res.index = id;
	res.accessed = false;
}

static void writeVideoWorksText(Common::MemoryWriteStreamDynamic &stxt, const Common::String &text, const Common::Array<Common::Pair<uint16, byte> > &styles, uint16 font, uint16 fontSize) {
	stxt.writeUint32BE(12);
	stxt.writeUint32BE(text.size());
	stxt.writeUint32BE(2 + 20 * styles.size());
	stxt.write(text.c_str(), text.size());
	stxt.writeUint16BE(styles.size());
	for (const auto &run : styles) {
		stxt.writeUint32BE(run.first);
		stxt.writeUint16BE(fontSize);	// height, ascent
		stxt.writeUint16BE(fontSize);
		stxt.writeUint16BE(font);
		stxt.writeByte(run.second);
		stxt.writeByte(0);
		stxt.writeUint16BE(fontSize);
		for (int i = 0; i < 3; i++)
			stxt.writeUint16BE(0);
	}
}

static void writeVideoWorksTextMember(Common::MemoryWriteStreamDynamic &out, uint16 align, const byte *rect) {
	out.writeByte(30);
	out.writeByte(3);
	out.writeByte(0);
	out.writeUint32BE(0);			// border, gutter, shadow, type
	out.writeUint16BE(align);
	for (int i = 0; i < 3; i++)
		out.writeUint16BE(0xffff);
	out.writeUint16BE(0);
	out.write(rect, 8);
	out.writeUint16BE(0);
	out.writeUint16BE(0);			// text shadow, flags
	out.writeUint16BE(0);
}

bool MacArchive::convertVideoWorks(Common::SeekableReadStream &stream, bool is1985) {
	const int64 size = stream.size();
	if (size < kVWHeaderSize + 12)
		return false;

	stream.seek(0x0e);
	const uint16 version = is1985 ? (uint16)kVWVersion1985 : stream.readUint16BE();
	stream.seek(0x20);
	uint16 stageHeight = stream.readUint16BE();
	uint16 stageWidth = stream.readUint16BE();
	uint16 castStart = stream.readUint16BE();
	const uint16 castEnd = stream.readUint16BE();
	const uint16 actionSize = is1985 ? 0 : stream.readUint16BE();
	const bool oldFormat = version < 0x3eb || version > 0x44b;
	if (oldFormat || version < 0x3ec)
		castStart = 1;
	if (castEnd < castStart || castEnd > 1024)
		return false;

	const uint32 castSize = (castEnd - castStart + 1) * kVWCastRecordSize;
	const int64 scorePos = kVWHeaderSize + castSize + 4;
	if (scorePos + 8 > size)
		return false;
	stream.seek(scorePos);
	if (stream.readUint32BE() != 0xa55ac33c)
		return false;
	const uint32 scoreSize = stream.readUint32BE();
	if (scoreSize > size - scorePos - 4)
		return false;

	debugC(1, kDebugLoading, "MacArchive::convertVideoWorks(): version 0x%x, cast %d-%d, score %d bytes, actions %d bytes",
		version, castStart, castEnd, scoreSize, actionSize);

	_videoWorksVersion = version;

	stream.seek(kVWHeaderSize);
	Common::Array<byte> cast(castSize);
	stream.read(&cast[0], castSize);
	const uint16 speed = stream.readUint16BE();
	const bool blackStage = is1985 && stream.readByte();

	// The size of the screen that the movie was made on. Older files don't have it.
	if (is1985 || !stageHeight || !stageWidth) {
		stageHeight = g_director->_videoWorksHeight;
		stageWidth = g_director->_videoWorksWidth;
	}

	stream.seek(scorePos + 4 + scoreSize);
	const Common::String actionText = stream.readString(0, MIN<int64>(actionSize, size - stream.pos()));
	Common::Array<VideoWorksMenuBar> menuBars;
	bool has16Colors = false;
	uint lastCast = castEnd;
	if (castEnd < kVWPaletteCast16) {
		parseVideoWorksMenuBars(actionText, menuBars, _menuActions);
		for (uint i = 0; i < castSize && !is1985; i += kVWCastRecordSize)
			has16Colors = has16Colors || getVideoWorksDepth(&cast[i]) == 4;
		if (!menuBars.empty())
			lastCast = kVWMenuCast + menuBars.size() - 1;
		else if (has16Colors)
			lastCast = kVWPaletteCast256;
	}
	const VideoWorksColors colors = { &cast, castStart };

	// Config
	{
		Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
		out.writeUint16BE(28);
		out.writeUint16BE(kFileVer020);
		out.writeUint16BE(0);
		out.writeUint16BE(0);
		out.writeUint16BE(stageHeight);
		out.writeUint16BE(stageWidth);
		out.writeUint16BE(castStart);
		out.writeUint16BE(lastCast);
		out.writeByte(MIN<uint16>(speed, 15));
		for (int i = 0; i < 9; i++)
			out.writeByte(0);
		out.writeUint16BE(blackStage ? 0xff : 0);
		addConvertedResource(MKTAG('V', 'W', 'C', 'F'), kVWResourceOffset, out);
	}

	// Cast
	Common::MemoryWriteStreamDynamic vwcr(DisposeAfterUse::YES);
	for (uint id = castStart; id <= castEnd; id++) {
		const byte *rec = &cast[(id - castStart) * kVWCastRecordSize];
		const uint32 resId = id + kVWResourceOffset;

		if (rec[0] == kVWCastBitmap && hasResource(MKTAG('B', 'I', 'T', 'D'), resId)) {
			// rowBytes, rect, canvas rect and registration point
			// Later also the depth, which Director has at the end
			const int depth = is1985 ? 1 : getVideoWorksDepth(rec);
			const bool hasDepth = !is1985 && (rec[0x0e] & 0x80);
			vwcr.writeByte(hasDepth ? 28 : 24);
			vwcr.writeByte(1);
			vwcr.writeByte(0);
			vwcr.write(rec + 0x0e, 0x12);

			// The player puts the point in the centre of the picture (0x57a8)
			const int16 top = READ_BE_INT16(rec + 0x10), left = READ_BE_INT16(rec + 0x12);
			const int16 bottom = READ_BE_INT16(rec + 0x14), right = READ_BE_INT16(rec + 0x16);
			if (is1985) {
				// The sprites have the place of the top left corner
				vwcr.writeSint16BE(top);
				vwcr.writeSint16BE(left);
			} else if (rec[1] & 1) {
				vwcr.writeSint16BE((top + bottom) >> 1);
				vwcr.writeSint16BE((left + right) >> 1);
			} else {
				vwcr.write(rec + 0x20, 4);
			}
			if (hasDepth) {
				vwcr.writeUint16BE(depth);
				vwcr.writeUint16BE(depth == 4 && has16Colors ? kVWPaletteCast16 : 0);
			}
		} else if (rec[0] == kVWCastText && hasResource(MKTAG('T', 'E', 'X', 'T'), resId)) {
			Common::ScopedPtr<Common::SeekableReadStreamEndian> text(getResource(MKTAG('T', 'E', 'X', 'T'), resId));
			// Files of the older format keep the font in the sprites
			const uint16 font = oldFormat ? 0 : READ_BE_UINT16(rec + 0x0a);
			const uint16 fontSize = oldFormat ? 12 : READ_BE_UINT16(rec + 0x0c);
			const uint16 align = oldFormat ? 0 : READ_BE_UINT16(rec + 0x0e);
			uint32 textLen = 0;
			if (text->size() >= 8) {
				textLen = text->readUint32();
				text->skip(4);
				textLen = MIN<uint32>(textLen, text->size() - 8);
			}

			// Macros begin with a comment
			Common::String string = text->readString(0, textLen);
			// Position and style of each run of characters. The list follows
			// the text, and position 0x7fff ends it (version 2.2, 0xcd60)
			Common::Array<Common::Pair<uint16, byte> > styles;
			if (string.hasPrefix("#")) {
				string = translateVideoWorksMacro(string, id, menuBars);
			} else {
				while (text->pos() + 4 <= text->size()) {
					const uint16 start = text->readUint16();
					const byte style = text->readByte();
					text->skip(1);
					if (start >= textLen || (!styles.empty() && start <= styles.back().first))
						break;
					styles.push_back(Common::Pair<uint16, byte>(start, style));
				}
			}
			if (styles.empty() || styles[0].first != 0)
				styles.insert_at(0, Common::Pair<uint16, byte>(0, 0));

			Common::MemoryWriteStreamDynamic stxt(DisposeAfterUse::YES);
			writeVideoWorksText(stxt, string, styles, font, fontSize);
			addConvertedResource(MKTAG('S', 'T', 'X', 'T'), resId, stxt);
			writeVideoWorksTextMember(vwcr, align, rec + 0x18);
		} else if (rec[0] == kVWCastFilmLoop && hasResource(MKTAG('S', 'C', 'V', 'W'), resId)) {
			Common::ScopedPtr<Common::SeekableReadStreamEndian> loop(getResource(MKTAG('S', 'C', 'V', 'W'), resId));
			const uint32 loopSize = loop->size() >= 4 ? MIN<uint32>(loop->readUint32(), loop->size()) : 0;
			Common::Array<byte> frames(loopSize > 4 ? loopSize - 4 : 0);
			if (!frames.empty())
				loop->read(&frames[0], frames.size());

			Common::MemoryWriteStreamDynamic scvw(DisposeAfterUse::YES);
			convertVideoWorksFrames(frames, scvw, version, nullptr, nullptr, has16Colors ? &colors : nullptr);
			addConvertedResource(MKTAG('S', 'C', 'V', 'W'), resId, scvw);

			vwcr.writeByte(2);
			vwcr.writeByte(kVWCastFilmLoop);
			vwcr.writeByte(0);
		} else {
			vwcr.writeByte(0);
		}
	}
	if (lastCast > castEnd) {
		for (int id = castEnd + 1; id < kVWPaletteCast16; id++)
			vwcr.writeByte(0);

		// Color n of the 16 is number n * 17 of the 256
		for (int id = kVWPaletteCast16; id <= kVWPaletteCast256; id++) {
			if (!has16Colors) {
				vwcr.writeByte(0);
				continue;
			}
			vwcr.writeByte(2);
			vwcr.writeByte(kCastPalette);
			vwcr.writeByte(0);
			Common::MemoryWriteStreamDynamic clut(DisposeAfterUse::YES);
			const int step = id == kVWPaletteCast16 ? 1 : 17;
			for (int i = 0; i <= 15 * step; i++) {
				for (int c = 0; c < 3; c++) {
					const byte value = kVWColors16[i / step][c];
					clut.writeByte(value);
					clut.writeByte(value);
				}
			}
			addConvertedResource(MKTAG('C', 'L', 'U', 'T'), id + kVWResourceOffset, clut);
		}

		// The menu bars become text members, for "installMenu"
		const byte rect[8] = { 0, 0, 0, 0, 0, 16, 0, 16 };
		Common::Array<Common::Pair<uint16, byte> > plain;
		plain.push_back(Common::Pair<uint16, byte>(0, 0));
		for (uint i = 0; i < menuBars.size(); i++) {
			Common::MemoryWriteStreamDynamic stxt(DisposeAfterUse::YES);
			writeVideoWorksText(stxt, menuBars[i].text, plain, 0, 12);
			addConvertedResource(MKTAG('S', 'T', 'X', 'T'), kVWMenuCast + i + kVWResourceOffset, stxt);
			writeVideoWorksTextMember(vwcr, 0, rect);
		}
	}
	addConvertedResource(MKTAG('V', 'W', 'C', 'R'), kVWResourceOffset, vwcr);

	Common::StringArray actions;
	parseVideoWorksActions(actionText, menuBars, actions);

	// Score. A shared cast has none.
	stream.seek(scorePos + 8);
	const uint32 framesSize = scoreSize > 4 ? scoreSize - 4 : 0;
	if (framesSize) {
		Common::Array<byte> frames(framesSize);
		stream.read(&frames[0], framesSize);

		Common::MemoryWriteStreamDynamic vwsc(DisposeAfterUse::YES);
		convertVideoWorksFrames(frames, vwsc, version, &actions, is1985 ? &cast : nullptr, has16Colors ? &colors : nullptr);
		addConvertedResource(MKTAG('V', 'W', 'S', 'C'), kVWResourceOffset, vwsc);
	}

	// Actions
	{
		Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES), text(DisposeAfterUse::YES);
		out.writeUint16BE(actions.size() - 1);
		for (uint i = 1; i <= actions.size(); i++) {
			out.writeByte(i < actions.size() ? i : 0);
			out.writeByte(i == kVWActionEditable ? kActionEditableText : i == kVWActionMoveable ? kActionMoveableSprite :
				i == kVWActionWindow ? kActionVideoWorksWindow : 0);
			out.writeUint16BE(text.size());
			if (i < actions.size())
				text.writeString(actions[i]);
		}
		out.write(text.getData(), text.size());
		addConvertedResource(MKTAG('V', 'W', 'A', 'C'), kVWResourceOffset, out);
	}

	// Markers
	if (_types.contains(MKTAG('M', 'A', 'R', 'K'))) {
		Common::Array<uint32> ids = getResourceIDList(MKTAG('M', 'A', 'R', 'K'));
		Common::ScopedPtr<Common::SeekableReadStreamEndian> marks(getResource(MKTAG('M', 'A', 'R', 'K'), ids[0]));
		const uint count = MIN<uint>(marks->readUint16(), marks->size() / 2 - 1);

		Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
		out.writeUint16BE(count);
		_videoWorksMarkers.clear();
		for (uint i = 0; i < count; i++) {
			const uint16 mark = marks->readUint16();
			_videoWorksMarkers.push_back(mark);
			out.writeUint16BE(MAX<int16>(version == kVWVersionTour38 ? mark & 0x3fff : mark, 1));
			out.writeUint16BE(0);
		}
		out.writeUint32BE(0);
		if (count)
			addConvertedResource(MKTAG('V', 'W', 'L', 'B'), kVWResourceOffset, out);
	}

	// The player looks for its sounds in this file (0x620c)
	{
		Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
		out.writeString("Sounds");
		addConvertedResource(MKTAG('S', 'T', 'R', ' '), 0, out);
	}

	return true;
}

// Versions 1.00 (0xb240) and 2.2 (0xfb68) take the n-th marker after the one at
// or before the frame. Those that come from other places in the list have
// negative numbers. In version 3.8 (0xee90) the two highest bits are flags, and
// markers that have only the highest one set are left out when counting.
int MacArchive::getVideoWorksMarker(int n, int frame) const {
	const int count = _videoWorksMarkers.size();
	if (!count)
		return frame;

	const bool hasFlags = _videoWorksVersion == kVWVersionTour38;
	auto isHidden = [&](int i) { return hasFlags && (_videoWorksMarkers[i - 1] & 0xc000) == 0x8000; };
	auto getFrame = [&](int i) { return hasFlags ? _videoWorksMarkers[i - 1] & 0x3fff : (int)(int16)_videoWorksMarkers[i - 1]; };

	int marker = 1;
	while (marker <= count && (isHidden(marker) || getFrame(marker) < frame))
		marker++;
	if (marker > count || getFrame(marker) != frame) {
		do {
			marker--;
		} while (marker >= 1 && isHidden(marker));
	}

	if (hasFlags) {
		const int step = n > 0 ? 1 : -1;
		while (n && marker >= 1 && marker <= count) {
			marker += step;
			if (marker >= 1 && marker <= count && !isHidden(marker))
				n -= step;
		}
	} else {
		marker += n;
	}

	return MAX(getFrame(CLIP(marker, 1, count)), 1);
}

} // End of namespace Director
