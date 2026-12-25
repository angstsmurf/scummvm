/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.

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

#include "common/debug.h"
#include "common/tokenizer.h"
#include "common/unicode-bidi.h"

#include "graphics/macgui/mactext.h"

namespace Graphics {

#define DEBUG 0

#if DEBUG
#define D(...)  debug(__VA_ARGS__)
#define DN(...)  debugN(__VA_ARGS__)
#else
#define D(...)  ((void)0)
#define DN(...) ((void)0)
#endif

MacTextCanvas::~MacTextCanvas() {
	delete _surface;
	delete _glyphMask;
	delete _charBoxMask;

	for (auto &t : _text) {
		delete t.table;
		delete t.tableSurface;
	}
}

// Adds the given string to the end of the last line/chunk
// while observing the _canvas._maxWidth and keeping this chunk's
// formatting
void MacTextCanvas::chopChunk(const Common::U32String &str, int *curLinePtr, int indent, int maxWidth) {
	int curLine = *curLinePtr;
	int curChunk;
	MacFontRun *chunk;

	curChunk = _text[curLine].chunks.size() - 1;
	chunk = &_text[curLine].chunks[curChunk];

	// Check if there is nothing to add, then remove the last chunk
	// This happens when the previous run is finished only with
	// empty formatting, or when we were adding text for the first time
	if (chunk->text.empty() && str.empty() && (_text[curLine].chunks.size() > 1)) {
		D(9, "** chopChunk, replaced formatting, line %d", curLine);

		_text[curLine].chunks.pop_back();

		return;
	}

	// If maxWidth is not restricted (-1 means possibly invalid width), just append and return
	if (maxWidth == -1) {
		chunk->text += str;

		return;
	}

	if (!_wordWrap) {
		chunk->text += str;
		// Recalc dims
		getLineWidth(curLine, true);

		return;
	}

	// wordWrapText() keeps the last pixel free, as Mac TextEdit does. On
	// Windows, text as wide as the field still fits (T_TEXT10, real
	// Director 5).
	if (_windowsLayout)
		maxWidth++;

	Common::Array<Common::U32String> text;
	Common::Array<bool> lineContinuations;

	// Mac TextEdit and Windows never start a line with the spaces at a break
	uint32 wrapMode = kWordWrapOnExplicitNewLines | kWordWrapHangingSpaces | kWordWrapBetweenCJK;
	if (_wrapAfterHyphens)
		wrapMode |= kWordWrapAfterHyphens;
	if (!_windowsLayout)
		wrapMode |= kWordWrapRoundLongWords;

	int w = getLineWidth(curLine, true);
	D(9, "** chopChunk before wrap \"%s\"", Common::toPrintable(str.encode()).c_str());

	if (chunk->plainByteMode()) {
		// Wrap the bytes that render() draws. A character outside the font's
		// byte range, like U+201C for Mac Roman 0xD2, would otherwise be
		// measured with the missing glyph width.
		Common::CodePage encoding = chunk->getEncoding();
		Common::Array<Common::String> encodedText;
		chunk->getFont()->wordWrapText(Common::convertFromU32String(str, encoding), maxWidth, encodedText, lineContinuations, w, wrapMode);
		for (auto &line : encodedText)
			text.push_back(Common::U32String(line, encoding));
	} else {
		chunk->getFont()->wordWrapText(str, maxWidth, text, lineContinuations, w, wrapMode);
	}

	for (int i = 0; i < (int)text.size(); i++) {
		D(9, "Line Continuations [%d] : %d", i, lineContinuations[i]);
	}

	if (text.empty()) {
		D(5, "chopChunk: too narrow width, >%d", maxWidth);

		if (w < maxWidth) {
			chunk->text += str;	// Only append if within bounds
		}

		getLineCharWidth(curLine, true);

		return;
	}

	for (int i = 0; i < (int)text.size(); i++) {
		D(9, "** chopChunk result %d \"%s\"", i, toPrintable(text[i].encode()).c_str());
	}

	// The run did not fit behind the one before it: the line ends between two
	// runs, without a space or a return taken out of it
	if (text.size() > 1 && text[0].empty() && w > 0 && !Common::isSpace(str[0]) && !lineContinuations.empty())
		lineContinuations[0] = true;

	chunk->text += text[0];

	// Ensure line continuations is valid before accesing index 0
	if (!lineContinuations.empty()) {
		_text[curLine].wordContinuation = lineContinuations[0];
	}

	// Recalc dims
	getLineWidth(curLine, true);

	D(9, "** chopChunk, subchunk: \"%s\" (%d lines, maxW: %d)", toPrintable(text[0].encode()).c_str(), text.size(), maxWidth);

	// We do not overlap, so we're done
	if (text.size() == 1)
		return;

	// Now add rest of the chunks
	MacFontRun newchunk = *chunk;
	for (uint i = 1; i < text.size(); i++) {
		newchunk.text = text[i];

		curLine++;
		_text.insert_at(curLine, MacTextLine());
		_text[curLine].chunks.push_back(newchunk);
		_text[curLine].indent = indent;
		_text[curLine].firstLineIndent = 0;
		_text[curLine].align = _text[curLine - 1].align;
		_text[curLine].justify = _text[curLine - 1].justify;
		_text[curLine].pitch = _text[curLine - 1].pitch;
		_text[curLine].spaceBefore = _text[curLine - 1].spaceBefore;
		_text[curLine].spaceAfter = _text[curLine - 1].spaceAfter;
		_text[curLine].wordContinuation = lineContinuations[i];

		D(9, "** chopChunk, added line (firstIndent: %d): \"%s\"", _text[curLine].firstLineIndent, toPrintable(text[i].encode()).c_str());
	}

	*curLinePtr = curLine;
}

void MacTextCanvas::splitString(const Common::U32String &str, int curLine, MacFontRun &defaultFormatting) {
	D(9, "** splitString(\"%s\", %d)", toPrintable(str.encode()).c_str(), curLine);

	if (str.empty()) {
		D(9, "** splitString, empty line");
		return;
	}

	(void)splitString(str.c_str(), curLine, defaultFormatting);
}

Common::String preprocessImageExt(const char *ptr) {
	// w[idth]=WWWw  -- width in units 'w'
	// h[eight]=HHHh -- height in units 'h'
	// maxw[idth]=MMMm -- max-width in units 'maxw'
	//
	// units:
	//   % for percents of the text width  -> %
	//   em for font height as a unit      -> e
	//   px for actual pixels              -> p
	//
	// Translated into fixed format:
	// WWWWwHHHHhMMMMm -- 4 fixed hex numbers followed by units

	int w = 0, h = 0, maxw = 0;
	char wu = ' ', hu = ' ', maxwu = ' ';

	enum {
		kStateNone,
		kStateW,
		kStateH,
		kStateMaxW,
	};

	int state = kStateNone;

	while (*ptr) {
		if (*ptr == ' ' || *ptr == '\t' || *ptr == ',') {
			ptr++;
			continue;
		}

		if (*ptr == '=') {
			ptr++;
			continue;
		}

		if (Common::isAlpha(*ptr)) {
			if (*ptr == 'w') {
				state = kStateW;
			} else if (*ptr == 'h') {
				state = kStateH;
			} else if (scumm_strnicmp(ptr, "maxw", 4) == 0) {
				state = kStateMaxW;
			} else if (*ptr == '=') {
				ptr++;
				continue;
			} else {
				warning("MacTextCanvas: Malformatted image extension: unknown key at '%s'", ptr);
				return "";
			}

			while (*ptr && *ptr != '=')
				ptr++;

			if (*ptr != '=') {
				warning("MacTextCanvas: Malformatted image extension: '=' expected at '%s'", ptr);
				return "";
			}
		} else if (Common::isDigit(*ptr)) {
			int num = 0;

			if (state == kStateNone) {
				warning("MacTextCanvas: Malformatted image extension: unexpected digit at '%s'", ptr);
				return "";
			}

			while (*ptr && Common::isDigit(*ptr)) {
				num *= 10;
				num += *ptr - '0';

				ptr++;
			}

			if (*ptr == 'e' || *ptr == '%' || *ptr == 'p') {
				char unit = *ptr == 'e' ? 'm' : *ptr;
				if (state == kStateW) {
					w = num;
					wu = unit;
				} else if (state == kStateH) {
					h = num;
					hu = unit;
				} else {
					maxw = num;
					maxwu = unit;
				}

				state = kStateNone;

				while (*ptr && *ptr != ' ' && *ptr != '\t' && *ptr != ',')
					ptr++;
			} else {
				warning("MacTextCanvas: Malformatted image extension: %% or e[m] or p[x] expected at '%s'", ptr);
				return "";
			}
		} else {
			warning("MacTextCanvas: Malformatted image extension: w[idth], h[eight] or maxw[idth] expected at '%s'", ptr);
			return "";
		}
	}

	return Common::String::format("%04x%c%04x%c%04x%c", w, wu, h, hu, maxw, maxwu);
}

const Common::U32String::value_type *MacTextCanvas::splitString(const Common::U32String::value_type *s, int curLine, MacFontRun &defaultFormatting) {
	if (_text.empty()) {
		_text.resize(1);
		_text[0].chunks.push_back(defaultFormatting);
		D(9, "** splitString, added default formatting");
	} else {
		D(9, "** splitString, continuing, %d lines", _text.size());
	}

	_defaultFormatting = defaultFormatting;

	Common::U32String tmp;

	if (curLine == -1 || curLine >= (int)_text.size())
		curLine = _text.size() - 1;

	if (_text[curLine].chunks.empty())
		_text[curLine].chunks.push_back(_defaultFormatting);

	int curChunk = _text[curLine].chunks.size() - 1;
	MacFontRun chunk = _text[curLine].chunks[curChunk];
	int indentSize = 0;
	int firstLineIndent = 0;
	bool inTable = false;

	bool lineBreakOnLineEnd = false;

	while (*s) {
		firstLineIndent = 0;

		tmp.clear();

		MacTextLine *curTextLine = &_text[curLine];

		while (*s) {
			bool endOfLine = false;

			// Scan till next font change or end of line
			while (*s && *s != '\001') {
				if (*s == '\r') {
					s++;

					if (*s == '\n') { // Skip whole '\r\n'
						s++;

						if (!*s)
							lineBreakOnLineEnd = true;
					}

					endOfLine = true;

					break;
				}

				// deal with single \n
				if (*s == '\n') {
					s++;

					endOfLine = true;

					if (!*s)
						lineBreakOnLineEnd = true;

					break;
				}

				tmp += *s;

				s++;
			}

			if (*s == '\001')	// If it was \001, skip it
				s++;

			if (*s == '\001') { // \001\001 -> \001
				tmp += *s++;

				if (*s)	// Check we reached end of line
					continue;
			}

			D(9, "\n** splitString, chunk: \"%s\"", Common::toPrintable(tmp.encode()).c_str());

			// An empty line only has the run of the return which ends it, and
			// is as high as that
			bool emptyLine = endOfLine && !inTable && tmp.empty();
			for (uint i = 0; emptyLine && i < curTextLine->chunks.size(); i++) {
				if (!curTextLine->chunks[i].text.empty())
					emptyLine = false;
			}
			if (emptyLine) {
				curTextLine->chunks.clear();
				curTextLine->chunks.push_back(chunk);
			}

			// Okay, now we are either at the end of the line, or in the next
			// chunk definition. That means, that we have to store the previous chunk
			chopChunk(tmp, &curLine, indentSize, _maxWidth > 0 ? _maxWidth - indentSize : _maxWidth);

			curTextLine = &_text[curLine];

			firstLineIndent = curTextLine->firstLineIndent;

			tmp.clear();

			// If it is end of the line, we're done
			if (!*s) {
				D(9, "** splitString, end of line");

				break;
			}

			// get format (sync with stripFormat() )
			if (*s == '\016') {	// human-readable format
				s++;

				// First two digits is slant, third digit is Header number
				switch (*s) {
				case '+': { // \016+XXYZ  -- opening textSlant, H<Y>, indent<+Z>
					uint16 textSlant, headSize, indent;
					s++;

					s = readHex(&textSlant, s, 2);

					chunk.textSlant |= textSlant; // Setting the specified bit

					s = readHex(&headSize, s, 1);
					if (headSize >= 1 && headSize <= 6) { // set
						const float sizes[] = { 1, 2.0f, 1.41f, 1.155f, 1.0f, .894f, .816f };
						chunk.fontSize = defaultFormatting.fontSize * sizes[headSize];
					}

					s = readHex(&indent, s, 1);

					if (s)
						indentSize += indent * chunk.fontSize * 2;

					D(9, "** splitString+: fontId: %d, textSlant: %d, fontSize: %d, indent: %d",
							chunk.fontId, chunk.textSlant, chunk.fontSize,
							indent);

					break;
					}
				case '-': { // \016-XXYZ  -- closing textSlant, H<Y>, indent<+Z>
					uint16 textSlant, headSize, indent;
					s++;

					s = readHex(&textSlant, s, 2);

					chunk.textSlant &= ~textSlant; // Clearing the specified bit

					s = readHex(&headSize, s, 1);
					if (headSize == 0xf) // reset
						chunk.fontSize = _defaultFormatting.fontSize;

					s = readHex(&indent, s, 1);

					if (s)
						indentSize -= indent * chunk.fontSize * 2;

					D(9, "** splitString-: fontId: %d, textSlant: %d, fontSize: %d, indent: %d",
							chunk.fontId, chunk.textSlant, chunk.fontSize,
							indent);
					break;
					}

				case '[': { // \016[RRGGBB  -- setting color
					uint16 palinfo1, palinfo2, palinfo3;
					s++;

					s = readHex(&palinfo1, s, 4);
					s = readHex(&palinfo2, s, 4);
					s = readHex(&palinfo3, s, 4);

					// 8-bit values here, while a run keeps 16-bit ones
					chunk.palinfo1 = (palinfo1 & 0xff) * 0x101;
					chunk.palinfo2 = (palinfo2 & 0xff) * 0x101;
					chunk.palinfo3 = (palinfo3 & 0xff) * 0x101;
					chunk.fgcolor  = _wm->findTextColor(palinfo1 & 0xff, palinfo2 & 0xff, palinfo3 & 0xff);
					chunk.fgcolorFromRGB = true;

					D(9, "** splitString[: %08x", chunk.fgcolor);
					break;
					}

				case ']': { // \016]  -- setting default color
					s++;

					chunk.palinfo1 = _defaultFormatting.palinfo1;
					chunk.palinfo2 = _defaultFormatting.palinfo2;
					chunk.palinfo3 = _defaultFormatting.palinfo3;
					chunk.fgcolor  = _defaultFormatting.fgcolor;
					chunk.fgcolorFromRGB = _defaultFormatting.fgcolorFromRGB;

					D(9, "** splitString]: %08x", chunk.fgcolor);
					break;
					}

				case '*': { // \016*XXsssssss  -- negative indent, XX size, sssss is the string
					s++;

					uint16 len;

					s = readHex(&len, s, 2);

					Common::U32String bullet = Common::U32String(s, len);

					s += len;

					firstLineIndent = -chunk.getFont()->getStringWidth(bullet);

					D(9, "** splitString*: %02x '%s' (%d)", len, bullet.encode().c_str(), firstLineIndent);
					break;
					}

				case 'i': { // \016iXXNNnnnnAAaaaaTTttt -- image, XX% width,
										//          NN, nnnn -- filename len and text
										//          AA, aaaa -- alt len and text
										//          TT, tttt -- text (tooltip) len and text
					s++;

					uint16 len;

					s = readHex(&_text[curLine].picpercent, s, 2);
					s = readHex(&len, s, 2);
					_text[curLine].picfname = Common::U32String(s, len).encode();
					s += len;

					s = readHex(&len, s, 2);
					_text[curLine].picalt = Common::U32String(s, len);
					s += len;

					s = readHex(&len, s, 2);
					_text[curLine].pictitle = Common::U32String(s, len);
					s += len;

					s = readHex(&len, s, 2);
					_text[curLine].picext = preprocessImageExt(Common::U32String(s, len).encode().c_str());
					s += len;

					D(9, "** splitString[i]: %d%% fname: '%s'  alt: '%s'  title: '%s'  ext: '%s'",
						_text[curLine].picpercent,
						_text[curLine].picfname.toString().c_str(), _text[curLine].picalt.encode().c_str(),
						_text[curLine].pictitle.encode().c_str(), _text[curLine].picext.encode().c_str());
					break;
					}

				case 't': { // \016tXXXX -- switch to the requested font id
					s++;

					uint16 fontId;

					s = readHex(&fontId, s, 4);

					chunk.fontId = fontId == 0xffff ? _defaultFormatting.fontId : fontId;

					D(9, "** splitString[t]: fontId: %d", fontId);
					break;
					}

				case 'l': { // \016lLLllll -- link len and text
					s++;

					uint16 len;

					s = readHex(&len, s, 2);
					chunk.link = Common::U32String(s, len);
					s += len;

					D(9, "** splitString[l]: link: %s", chunk.link.c_str());
					break;
					}

				case 'j': { // \016jXPPPPBBBBAAAA -- alignment of the paragraph: 0 left, 1 center, 2 right, 3 full; line pitch or 0; space before and after
					s++;

					uint16 justification, pitch, before, after;

					s = readHex(&justification, s, 1);
					s = readHex(&pitch, s, 4);
					s = readHex(&before, s, 4);
					s = readHex(&after, s, 4);
					curTextLine->pitch = pitch;
					curTextLine->spaceBefore = before;
					curTextLine->spaceAfter = after;
					curTextLine->align = justification == 1 ? kTextAlignCenter : justification == 2 ? kTextAlignRight : kTextAlignLeft;
					curTextLine->justify = justification == 3;

					D(9, "** splitString[j]: %d pitch: %d", justification, pitch);
					break;
					}

				case 'w': { // \016wWWWW -- the run is a tab this wide; the next format ends it
					s++;

					s = readHex(&chunk.tabWidth, s, 4);

					D(9, "** splitString[w]: %d", chunk.tabWidth);
					break;
					}

				case 'k': { // \016kSSSS -- character spacing in pixels, signed; the next format ends it
					s++;

					uint16 spacing;
					s = readHex(&spacing, s, 4);
					chunk.charSpacing = (int16)spacing;

					D(9, "** splitString[k]: %d", chunk.charSpacing);
					break;
					}

				case 'T': { // \016T -- table
					s++;

					char cmd = *s++;

					if (cmd == 'h') { // Header, beginning of the table
						curTextLine->table = new Common::Array<MacTextTableRow>();
						inTable = true;

						D(9, "** splitString[table header]");
					} else if (cmd == 'b') { // Body start
						D(9, "** splitString[body start]");
					} else if (cmd == 'B') { // Body end
						inTable = false;

						D(9, "** splitString[body end]");
						processTable(curLine, _maxWidth);

						continue;
					} else if (cmd == 'r') { // Row
						curTextLine->table->push_back(MacTextTableRow());
						D(9, "** splitString[row]");
					} else if (cmd == 'c') { // Cell start
						uint16 align;
						s = readHex(&align, s, 2);

						curTextLine->table->back().cells.push_back(MacTextCanvas());

						MacTextCanvas *cellCanvas = &curTextLine->table->back().cells.back();
						cellCanvas->_textAlignment = (TextAlign)align;
						cellCanvas->_wm = _wm;
						cellCanvas->_macText = _macText;
						cellCanvas->_maxWidth = -1;
						cellCanvas->_macFontMode = _macFontMode;
						cellCanvas->_tfgcolor = _tfgcolor;
						cellCanvas->_tbgcolor = _tbgcolor;

						D(9, "** splitString[cell start]: align: %d", align);

						D(9, "** splitString[RECURSION start]");

						s = cellCanvas->splitString(s, curLine, _defaultFormatting);

						D(9, "** splitString[RECURSION end]");
					} else if (cmd == 'C') { // Cell end
						D(9, "** splitString[cell end]");

						return s;
					} else {
						error("MacText: Unknown table subcommand (%c)", cmd);
					}
					break;
					}

				default: {
					uint16 fontId, textSlant, fontSize, palinfo1, palinfo2, palinfo3;

					s = readHex(&fontId, s, 4);
					s = readHex(&textSlant, s, 2);
					s = readHex(&fontSize, s, 4);
					s = readHex(&palinfo1, s, 4);
					s = readHex(&palinfo2, s, 4);
					s = readHex(&palinfo3, s, 4);

					chunk.setValues(_wm, fontId, textSlant, fontSize, palinfo1, palinfo2, palinfo3);
					chunk.tabWidth = 0;
					chunk.charSpacing = 0;

					D(9, "** splitString: fontId: %d, textSlant: %d, fontSize: %d, fg: %04x (from %04x %04x %04x)",
							fontId, textSlant, fontSize, chunk.fgcolor, palinfo1, palinfo2, palinfo3);

					// So far, we enforce single font here, though in the future, font size could be altered
					if (!_macFontMode)
						chunk.font = _defaultFormatting.font;
					}
				}
			}

			D(9, "*** splitString: text[%d] indent: %d, fi: %d", curLine, indentSize, firstLineIndent);

			curTextLine->indent = indentSize;
			curTextLine->firstLineIndent = firstLineIndent;

			// Push new formatting
			if (!emptyLine)
				curTextLine->chunks.push_back(chunk);

			// If we reached end of paragraph, go to outer loop
			if (endOfLine)
				break;
		}

		// We avoid adding new lines while in table. Recursive cell rendering
		// has this flag as false (obviously)
		if (inTable)
			continue;

		curTextLine->paragraphEnd = true;
		// if the chunks is empty, which means the line will not be rendered properly
		// so we add a empty string here
		if (curTextLine->chunks.empty()) {
			curTextLine->chunks.push_back(_defaultFormatting);
		}

		if (*s || lineBreakOnLineEnd) {
			// Add new line
			D(9, "** splitString: new line");

			curLine++;

			_text.insert_at(curLine, MacTextLine());
			_text[curLine].chunks.push_back(chunk);
			_text[curLine].align = _text[curLine - 1].align;
			_text[curLine].justify = _text[curLine - 1].justify;
			_text[curLine].pitch = _text[curLine - 1].pitch;
			_text[curLine].spaceBefore = _text[curLine - 1].spaceBefore;
			_text[curLine].spaceAfter = _text[curLine - 1].spaceAfter;

			curTextLine = &_text[curLine];

			curTextLine->indent = indentSize;
			curTextLine->firstLineIndent = firstLineIndent;
		}
	}

#if DEBUG
	debugPrint("** splitString");
#endif

	return s;
}


// The outline and the shadow of the letters in the last line can go below it.
// QuickDraw draws them there if the field has room
int MacTextCanvas::getInkHeight() {
	int height = _textMaxHeight;
	if (_text.empty())
		return height;

	MacTextLine &last = _text.back();
	for (auto &chunk : last.chunks) {
		if (!chunk.text.empty() && (chunk.textSlant & (kMacFontOutline | kMacFontShadow)))
			height = MAX(height, last.y + last.extraAbove + chunk.getFont()->getFontHeight());
	}
	return height;
}

// The value that stands for a text color in _charBoxMask. The numbers stay
// below MacText::kMaskFrame
byte MacTextCanvas::getCharBoxIndex(uint32 color) {
	for (uint i = 0; i < _charBoxColors.size(); i++) {
		if (_charBoxColors[i] == color)
			return i + 1;
	}
	if (_charBoxColors.size() >= MacText::kMaskFrame - 1)
		return 0xff;
	_charBoxColors.push_back(color);
	return _charBoxColors.size();
}

void MacTextCanvas::reallocSurface() {
	// round to closest 10
	//TODO: work out why this rounding doesn't correctly fill the entire width
	//int requiredH = (_text.size() + (_text.size() * 10 + 9) / 10) * lineH

	int height = getInkHeight();

	if (!_surface) {
		_surface = new ManagedSurface(_maxWidth, height, _wm->_pixelformat);
		_charBoxMask = new ManagedSurface(_maxWidth, height, Graphics::PixelFormat::createFormatCLUT8());
		_glyphMask = new ManagedSurface(_maxWidth, height, Graphics::PixelFormat::createFormatCLUT8());

		_charBoxMask->clear(0);
		_glyphMask->clear(0);
		_surface->clear(_tbgcolor);

		return;
	}

	if (_surface->w < _maxWidth || _surface->h < height) {
		// realloc surface and copy old content
		ManagedSurface *n = new ManagedSurface(_maxWidth, height, _wm->_pixelformat);
		n->clear(_tbgcolor);
		n->blitFrom(*_surface, Common::Point(0, 0));

		delete _surface;
		_surface = n;
	}
}

void MacTextCanvas::render(int from, int to, ManagedSurface *target, uint32 fillColor, bool bboxesOnly) {
	int w = MIN(_maxWidth, _textMaxWidth);
	ManagedSurface *surface = target ? target : _surface;

	int myFrom = from, myTo = to + 1, delta = 1;

	if (_wm->_language == Common::HE_ISR) {
		myFrom = to;
		myTo = from - 1;
		delta = -1;
	}

	for (int i = myFrom; i != myTo; i += delta) {
		if (!_text[i].picfname.empty()) {
			_imageArchive.setFiltering(false);
			const Surface *image = _imageArchive.getImageSurface(_text[i].picfname, _text[i].charwidth, _text[i].height);
			_imageArchive.setFiltering(true);

			if (image) {
				int xOffset = (_text[i].width - _text[i].charwidth) / 2;
				surface->blitFrom(*image, Common::Point(xOffset, _text[i].y));

				Common::Rect bbox(xOffset, _text[i].y, xOffset + image->w, _text[i].y + image->h);

				D(9, "MacTextCanvas::render: Image %d x %d bbox: %d, %d, %d, %d", image->w, image->h, bbox.left, bbox.top,
						bbox.right, bbox.bottom);
			}

			continue;
		}

		if (_text[i].tableSurface) {
			surface->blitFrom(*_text[i].tableSurface, Common::Point(0, _text[i].y));

			D(9, "MacTextCanvas::render: Table %d x %d at: %d, %d", _text[i].tableSurface->w, _text[i].tableSurface->h, 0, _text[i].y);

			continue;
		}

		int xOffset = getAlignOffset(i) + _text[i].indent + _text[i].firstLineIndent;
		// Mac TextEdit starts the text one pixel into its rect
		if (!_windowsLayout)
			xOffset++;

		// The words of a justified line are drawn one by one, with the space
		// left over spread between them
		Common::Array<MacFontRun> words;
		Common::Array<int> gaps;
		if (getJustifyWidth(i)) {
			int col = 0;
			for (auto &chunk : _text[i].chunks) {
				uint from_ = 0;
				for (uint k = 0; k < chunk.text.size(); k++) {
					if (chunk.text[k] != ' ' && k + 1 < chunk.text.size())
						continue;
					MacFontRun word = chunk;
					word.text = chunk.text.substr(from_, k + 1 - from_);
					words.push_back(word);
					gaps.push_back(getJustifyWidth(i, col + k + 1) - getJustifyWidth(i, col + from_));
					from_ = k + 1;
				}
				col += chunk.text.size();
			}
		}
		Common::Array<MacFontRun> &chunks = words.empty() ? _text[i].chunks : words;

		int start = 0, end = chunks.size();
		if (_wm->_language == Common::HE_ISR) {
			start = chunks.size() - 1;
			end = -1;
		}

		// A font can stand its text lower than its own ascent, as the font
		// of another system it stands in for does. As for the height of the
		// row, runs with no text do not count: one left in a larger font
		// would push the text out of its row
		int maxAscentForRow = 0;
		for (int j = start; j != end; j += delta) {
			const MacFontRun &chunk = chunks[j];
			if (chunk.text.empty())
				continue;
			int ascent = _wm->_fontMan->getLineAscent(chunk.fontId, chunk.fontSize, chunk.textSlant);
			if (!ascent)
				ascent = chunk.font->getFontAscent();
			if (ascent > maxAscentForRow)
				maxAscentForRow = ascent;
		}

		// The boxes stop at the last character that is not a space: a line's
		// trailing spaces, and a line of nothing but spaces, get none (seen
		// in Director 4 for Windows with Matte ink)
		int lastInk = -1;
		if (bboxesOnly) {
			for (int j = 0; j < (int)chunks.size(); j++) {
				const Common::U32String &t = chunks[j].text;
				for (uint k = 0; k < t.size(); k++) {
					if (!Common::isSpace(t[k])) {
						lastInk = j;
						break;
					}
				}
			}
		}

		// TODO: _canvas._textMaxWidth, when -1, was not rendering ANY text.
		for (int j = start; j != end; j += delta) {
			D(9, "MacTextCanvas::render: line %d[%d] h:%d at %d,%d (%s) fontid: %d fontsize: %d on %dx%d, fgcolor: %08x bgcolor: %08x",
				  i, j, _text[i].height, xOffset, _text[i].y, chunks[j].text.encode().c_str(),
				  chunks[j].fontId, chunks[j].fontSize, _surface->w, _surface->h, chunks[j].fgcolor, _tbgcolor);

			if (chunks[j].text.empty())
				continue;

			int yOffset = _text[i].extraAbove;
			if (chunks[j].font->getFontAscent() < maxAscentForRow) {
				yOffset += maxAscentForRow - chunks[j].font->getFontAscent();
			}

			int x1 = xOffset;

			// The surface clips the text. An italic letter at the end can lean
			// over the width of the line and would be left out otherwise. The
			// spaces at the end of a wrapped line can go over it too.

			if (chunks[j].plainByteMode()) {
				Common::String str = chunks[j].getEncodedText();

				if (!bboxesOnly)
					chunks[j].getFont()->drawString(surface, str, xOffset, _text[i].y + yOffset, w, target ? fillColor : chunks[j].fgcolor, kTextAlignLeft, 0, false, true);

				xOffset += chunks[j].getFont()->getStringWidth(str);
			} else {
				if (!bboxesOnly) {
					if (_wm->_language == Common::HE_ISR)
						chunks[j].getFont()->drawString(surface, convertBiDiU32String(chunks[j].text, Common::BIDI_PAR_RTL), xOffset, _text[i].y + yOffset, w, target ? fillColor : chunks[j].fgcolor, kTextAlignLeft, 0, false, true);
					else
						chunks[j].getFont()->drawString(surface, convertBiDiU32String(chunks[j].text), xOffset, _text[i].y + yOffset, w, target ? fillColor : chunks[j].fgcolor, kTextAlignLeft, 0, false, true);
				}
				xOffset += chunks[j].getFont()->getStringWidth(chunks[j].text);
			}
			xOffset += chunks[j].tabWidth;
			if (!gaps.empty())
				xOffset += gaps[j];

			if (bboxesOnly && j <= lastInk) {
				int x2 = xOffset;
				if (j == lastInk) {
					if (chunks[j].plainByteMode()) {
						Common::String t = chunks[j].getEncodedText();
						uint len = t.size();
						while (len > 0 && Common::isSpace(t[len - 1]))
							len--;
						x2 = x1 + chunks[j].getFont()->getStringWidth(Common::String(t.c_str(), len));
					} else {
						const Common::U32String &t = chunks[j].text;
						uint len = t.size();
						while (len > 0 && Common::isSpace(t[len - 1]))
							len--;
						x2 = x1 + chunks[j].getFont()->getStringWidth(Common::U32String(t.c_str(), len));
					}
				}
				// QuickDraw's box is as high as the font's ascent and descent,
				// the leading is not part of it
				Common::Rect bbox(x1, _text[i].y + yOffset, x2,
					_text[i].y + yOffset + chunks[j].font->getFontHeight() - MAX(0, chunks[j].font->getFontLeading()));
				// Windows fills the whole height of the line, and a pixel
				// more at both ends (measured in Director 4)
				if (_windowsLayout) {
					bbox.left = MAX(0, x1 - 1);
					bbox.right = x2 + 1;
					bbox.top = _text[i].y;
					bbox.bottom = _text[i].y + MAX<int>(_text[i].height, yOffset + chunks[j].font->getFontHeight());
				}
				surface->fillRect(bbox, getCharBoxIndex(chunks[j].fgcolor));
			}
		}
	}
}

void MacTextCanvas::render(int from, int to) {
	if (_text.empty())
		return;

	reallocSurface();

	from = MAX<int>(0, from);
	to = MIN<int>(to, _text.size() - 1);

	// Clear the screen
	int bottom = _text[to].y + getLineHeight(to);
	if (to == (int)_text.size() - 1)
		bottom = MAX<int>(bottom, _surface->h);
	_surface->fillRect(Common::Rect(0, _text[from].y, _surface->w, bottom), _tbgcolor);

	render(from, to, _glyphMask, 0xff);
	render(from, to, _charBoxMask, 0xff, true);
	render(from, to, nullptr);

	debugPrint("MacTextCanvas::render");
}

int getStringMaxWordWidth(MacFontRun &format, const Common::U32String &str) {
	if (str.empty())
		return 0;

	if (format.plainByteMode()) {
		Common::StringTokenizer tok(Common::convertFromU32String(str, format.getEncoding()));
		int maxW = 0;

		while (!tok.empty()) {
			int w = format.getFont()->getStringWidth(tok.nextToken());

			maxW = MAX(maxW, w);
		}

		return maxW;
	} else {
		Common::U32StringTokenizer tok(str);
		int maxW = 0;

		while (!tok.empty()) {
			int w = format.getFont()->getStringWidth(tok.nextToken());

			maxW = MAX(maxW, w);
		}

		return maxW;
	}
}

void MacTextCanvas::parsePicExt(const Common::U32String &ext, uint16 &wOut, uint16 &hOut, int defpercent) {
	const Common::U32String::value_type *s = ext.c_str();

	D(9, "P: %s", ext.encode().c_str());

	// wwwwWhhhhHmmmmM
	// 0123456789

	bool useDefault = false;

	if (ext.size() == 15 && s[4] != ' ' && s[9] != ' ' && s[4] != s[9])  {
		warning("MacTextCanvas: Non-matching dimension unitss in image extension: '%s'", ext.encode().c_str());

		useDefault = true;
	}

	// if it is empty or without dimensions, use default width percrent
	if (useDefault || ext.size() < 15 || (s[4] == ' ' && s[9] == ' ' && s[14] == ' ')) {
		float ratio = _maxWidth * defpercent / 100.0 / (float)wOut;

		wOut = wOut * ratio;
		hOut = hOut * ratio;

		return;
	}

	uint16 w;
	uint16 h;
	uint16 maxw;
	char maxwu;

	(void)readHex(&w, s, 4);
	(void)readHex(&h, &s[5], 4);
	(void)readHex(&maxw, &s[10], 4);
	maxwu = s[14];

	D(9, "w: %d%c h: %d%c maxw: %d%c", w, s[4], h, s[9], maxw, s[14]);

	if (s[9] == '%') {
		warning("MacTextCanvas: image height in %% is not supported");
		h = 0;
	}

	float ratio = 1.0;

	// Percent of the total width
	if (s[4] == '%' || s[5] == '%') {
		ratio = _maxWidth * w / 100.0 / (float)wOut;
		wOut = wOut * ratio;
    	hOut = hOut * ratio;

	// Size in em (font height) units
	} else if (s[4] == 'm' || s[5] == 'm') {
		int em = _defaultFormatting.fontSize;
		D(9, "em: %d", em);
		if (w != 0 && h != 0) {
			wOut = em * w;
			hOut = em * h;

		} else if (w != 0) {
			ratio = em * w / (float)wOut;
			wOut = wOut * ratio;
			hOut = hOut * ratio;

		} else {
			ratio = em * h / (float)hOut;
			wOut = wOut * ratio;
			hOut = hOut * ratio;
		}

	// Size in pixels
	} else if (s[4] == 'p' || s[5] == 'p') {
		if (w != 0 && h != 0) {
			wOut = w;
			hOut = h;

		} else if (w != 0) {
			ratio = w / (float)wOut;
			wOut = wOut * ratio;
			hOut = hOut * ratio;

		} else {
			ratio = h / (float)hOut;
			wOut = wOut * ratio;
			hOut = hOut * ratio;
		}

	} else {
		error("MacTextCanvas: malformed image extension '%s", ext.encode().c_str());
	}

	D(9, "ratio is %f", ratio);

	if (maxw > 0 && maxwu != ' ') {
		int maxWidthPixels = 0;

		if (maxwu == '%') {
			maxWidthPixels = _maxWidth * maxw / 100;

		} else if (maxwu == 'm') {
			int em = _defaultFormatting.fontSize;
			maxWidthPixels = em * maxw;

		} else if (maxwu == 'p') {
			maxWidthPixels = maxw;

		} else {
			warning("MacTextCanvas: unknown max width unit '%c' in image extension '%s'", maxwu, ext.encode().c_str());
		}

		if (maxWidthPixels > 0 && wOut > maxWidthPixels) {
			float clampRatio = maxWidthPixels / (float)wOut;

			D(9, "Clamping image width from %d to %d (ratio %f)", wOut, maxWidthPixels, clampRatio);

			wOut = maxWidthPixels;
			hOut = hOut * clampRatio;
		}
	}

	D(9, "Final dimensions: %d x %d", wOut, hOut);
}

int MacTextCanvas::getLineWidth(int lineNum, bool enforce, int col) {
	if ((uint)lineNum >= _text.size())
		return 0;

	MacTextLine *line = &_text[lineNum];

	if (line->width != -1 && !enforce && col == -1)
		return line->width;

	if (!line->picfname.empty()) {
		const Surface *image = _imageArchive.getImageSurface(line->picfname);

		if (image) {
			line->width = _maxWidth;

			uint16 w = image->w, h = image->h;

			parsePicExt(line->picext, w, h, line->picpercent);
			line->charwidth = w;
			line->height = h;
		} else {
			line->width = _maxWidth;
			line->height = 1;
			line->charwidth = 1;
		}

		return line->width;
	}

	if (line->table) {
		line->width = _maxWidth;
		line->height = line->tableSurface->h;
		line->charwidth = _maxWidth;

		return line->width;
	}

	int width = line->indent + line->firstLineIndent;
	int height = 0;
	int emptyHeight = 0; // of the runs with no text, for a line with none
	int charwidth = 0;
	const int column = col;
	int minWidth = 0;
	bool firstWord = true;

	for (uint i = 0; i < line->chunks.size(); i++) {
		if (enforce && _macFontMode)
			line->chunks[i].font = nullptr;

		if (col >= 0) {
			if (col >= (int)line->chunks[i].text.size()) {
				col -= line->chunks[i].text.size();
			} else {
				Common::U32String tmp = line->chunks[i].text.substr(0, col);

				width += getStringWidth(line->chunks[i], tmp);

				return width + getJustifyWidth(lineNum, column);
			}
		}

		if (!line->chunks[i].text.empty()) {
			int w = getStringWidth(line->chunks[i], line->chunks[i].text);
			int mW = getStringMaxWordWidth(line->chunks[i], line->chunks[i].text);

			if (firstWord) {
				minWidth = mW + width; // Take indent into account
				firstWord = false;
			} else {
				minWidth = MAX(minWidth, mW);
			}
			width += w;
			charwidth += line->chunks[i].text.size();
		}

		int chunkHeight = line->chunks[i].getFont()->getFontHeight();
		if (_wm) {
			int lineHeight = _wm->_fontMan->getLineHeight(line->chunks[i].fontId, line->chunks[i].fontSize, line->chunks[i].textSlant);
			if (lineHeight)
				chunkHeight = lineHeight;
		}
		// A run with no text, such as the one in the default font at the
		// start of a line, leaves the height to the runs that have text. In
		// an empty line the last run counts.
		if (line->chunks[i].text.empty())
			emptyHeight = chunkHeight;
		else
			height = MAX(height, chunkHeight);
	}

	line->width = width;
	line->minWidth = minWidth;
	line->height = height ? height : emptyHeight;
	line->extraAbove = line->pitch > 0 ? line->pitch - line->height : 0;
	// Nothing goes in front of the first paragraph
	if (lineNum > 0 && _text[lineNum - 1].paragraphEnd)
		line->extraAbove += line->spaceBefore;
	line->height += line->extraAbove;
	if (line->paragraphEnd)
		line->height += line->spaceAfter;
	line->charwidth = charwidth;

	return column < 0 ? width : width + getJustifyWidth(lineNum);
}

int MacTextCanvas::getLineCharWidth(int line, bool enforce) {
	if ((uint)line >= _text.size())
		return 0;

	if (_text[line].charwidth != -1 && !enforce)
		return _text[line].charwidth;

	int width = 0;

	for (uint i = 0; i < _text[line].chunks.size(); i++) {
		if (!_text[line].chunks[i].text.empty())
			width += _text[line].chunks[i].text.size();
	}

	_text[line].charwidth = width;

	return width;
}

int MacTextCanvas::getLineSpan(int line) {
	if ((uint)line >= _text.size())
		return 0;

	// A line ends in a newline or in the space the word wrap consumed,
	// unless the wrap had to split a word
	bool separator = (uint)line < _text.size() - 1 && (_text[line].paragraphEnd || !_text[line].wordContinuation);
	return getLineCharWidth(line) + (separator ? 1 : 0);
}

int MacTextCanvas::getLineHeight(int line) {
	if ((uint)line >= _text.size())
		return 0;

	(void)getLineWidth(line); // This calculates height also

	return _text[line].height;
}

void MacTextCanvas::recalcDims() {
	if (_text.empty())
		return;

	int y = 0;
	_textMaxWidth = 0;

	for (uint i = 0; i < _text.size(); i++) {
		_text[i].y = y;

		// We must calculate width first, because it enforces
		// the computation. Calling Height() will return cached value!
		_textMaxWidth = MAX(_textMaxWidth, getLineWidth(i, true));
		y += _fixedLineHeight > 0 ? _fixedLineHeight : MAX(getLineHeight(i), _interLinear);
	}

	_textMaxHeight = y;
}

int MacTextCanvas::getJustifyWidth(int row, int col) {
	if ((uint)row >= _text.size())
		return 0;

	MacTextLine &line = _text[row];
	if (!line.justify || line.paragraphEnd || row == (int)_text.size() - 1 || _maxWidth <= 0)
		return 0;

	// One pixel stays free at the left, see render()
	int extra = _maxWidth - getLineWidth(row) - 1;
	int spaces = 0, spacesBefore = 0, pos = 0;
	int trailing = 0, trailingBefore = 0, trailingWidth = 0;
	for (auto &chunk : line.chunks) {
		for (uint i = 0; i < chunk.text.size(); i++, pos++) {
			if (chunk.text[i] == ' ') {
				trailing++;
				trailingWidth += getStringWidth(chunk, Common::U32String(" "));
				if (pos < col)
					trailingBefore++;
			} else {
				spaces += trailing;
				spacesBefore += trailingBefore;
				trailing = trailingBefore = trailingWidth = 0;
			}
		}
	}
	// Spaces at the end of the line hang over the edge
	extra += trailingWidth;
	if (extra <= 0 || !spaces)
		return 0;

	return col < 0 ? extra : extra * spacesBefore / spaces;
}

int MacTextCanvas::getAlignOffset(int row) {
	MacTextLine &line = _text[row];
	const int align = line.align == -1 ? (int)_textAlignment : line.align;
	if (align != kTextAlignRight && align != kTextAlignCenter)
		return 0;

	int width = getLineWidth(row);

	// Mac TextEdit, as patched by System 6 and 7.5: a centered line is measured
	// up to the start of the next one, with the space or the return in between,
	// which are not part of our lines. A line aligned to the right is measured
	// without the blanks at its end. Windows does the same, but the return has
	// no width there and the text ends one pixel further right (measured in
	// Director 5).
	if (align == kTextAlignCenter) {
		if (row + 1 < (int)_text.size() && !line.chunks.empty()) {
			const Font *font = line.chunks.back().getFont();
			if (line.paragraphEnd)
				width += _windowsLayout ? 0 : font->getCharWidth('\r');
			else if (!line.wordContinuation)
				width += font->getCharWidth(' ');
		}
		return _windowsLayout ? (_maxWidth - width) / 2 : (_maxWidth - width - 1) >> 1;
	}

	for (int i = (int)line.chunks.size() - 1; i >= 0; i--) {
		MacFontRun &chunk = line.chunks[i];
		uint len = chunk.text.size();
		while (len > 0 && chunk.text[len - 1] <= ' ')
			len--;
		if (len < chunk.text.size())
			width -= getStringWidth(chunk, chunk.text.substr(len));
		if (len > 0)
			break;
	}
	// In Mac TextEdit, a line which is too wide starts left of the text's rect
	if (!_windowsLayout && _maxWidth > 0)
		return _maxWidth - width - 1;
	// Windows does that only without word wrap (T_WRAP01, real Director 5)
	if (!_wordWrap && _maxWidth > 0)
		return _maxWidth - width;
	return MAX<int>(0, _maxWidth - width - (_windowsLayout ? 0 : 1));
}

// If adjacent chunks have same format, then skip the format definition
// This happens when a long paragraph is split into several lines
#define ADDFORMATTING()                                                                      \
	if (formatted) {                                                                         \
		formatting = Common::U32String(_text[i].chunks[chunk].toString()); \
		if (formatting != prevformatting) {                                                  \
			res += formatting;                                                               \
			prevformatting = formatting;                                                     \
		}                                                                                    \
	}

Common::U32String MacTextCanvas::getTextChunk(int startRow, int startCol, int endRow, int endCol, bool formatted, bool newlines) {
	Common::U32String res("");

	if (endRow == -1)
		endRow = _text.size() - 1;

	if (endCol == -1)
		endCol = getLineCharWidth(endRow);
	if (_text.empty()) {
		return res;
	}

	startRow = CLIP(startRow, 0, (int)_text.size() - 1);
	endRow = CLIP(endRow, 0, (int)_text.size() - 1);

	Common::U32String formatting(""), prevformatting("");

	for (int i = startRow; i <= endRow; i++) {
		// We requested only part of one line
		if (i == startRow && i == endRow) {
			for (uint chunk = 0; chunk < _text[i].chunks.size(); chunk++) {
				if (_text[i].chunks[chunk].text.empty()) {
					// skip empty chunks, but keep them formatted,
					// a text input box needs to keep the formatting even when all text is removed.
					ADDFORMATTING();
					continue;
				}

				Common::U32String nextChunk;
				if (startCol <= 0) {
					if (endCol >= (int)_text[i].chunks[chunk].text.size()) {
						nextChunk = _text[i].chunks[chunk].text;
					} else {
						nextChunk = _text[i].chunks[chunk].text.substr(0, endCol);
					}
				} else if ((int)_text[i].chunks[chunk].text.size() > startCol) {
					nextChunk = _text[i].chunks[chunk].text.substr(startCol, endCol - startCol);
				}

				if (!nextChunk.empty()) {
					ADDFORMATTING();
					res += nextChunk;
					if (debugLevelSet(5)) {
						debugN(5, "MacTextCanvas::getTextChunk: row %d, startCol %d, endCol %d - %s\n", i, startCol, endCol, nextChunk.encode().c_str());
					}
				}

				startCol -= _text[i].chunks[chunk].text.size();
				endCol -= _text[i].chunks[chunk].text.size();

				if (endCol <= 0)
					break;
			}
		// We are at the top line and it is not completely requested
		} else if (i == startRow && startCol != 0) {
			for (uint chunk = 0; chunk < _text[i].chunks.size(); chunk++) {
				if (_text[i].chunks[chunk].text.empty()) // skip empty chunks
					continue;

				Common::U32String nextChunk;

				if (startCol <= 0) {
					nextChunk = _text[i].chunks[chunk].text;
				} else if ((int)_text[i].chunks[chunk].text.size() > startCol) {
					nextChunk = _text[i].chunks[chunk].text.substr(startCol);
				}

				if (!nextChunk.empty()) {
					ADDFORMATTING();
					res += nextChunk;
					if (debugLevelSet(5)) {
						debugN(5, "MacTextCanvas::getTextChunk: (topline) row %d, startCol %d, endCol %d - %s\n", i, startCol, endCol, nextChunk.encode().c_str());
					}
				}

				startCol -= _text[i].chunks[chunk].text.size();
			}
			if (newlines && _text[i].paragraphEnd)
				res += '\n';
			else if (!_text[i].paragraphEnd && !_text[i].wordContinuation)
				res += ' ';	// the space the word wrap consumed
		// We are at the end row, and it could be not completely requested
		} else if (i == endRow) {
			for (uint chunk = 0; chunk < _text[i].chunks.size(); chunk++) {
				if (_text[i].chunks[chunk].text.empty()) // skip empty chunks
					continue;

				Common::U32String nextChunk;

				if (endCol >= (int)_text[i].chunks[chunk].text.size()) {
					nextChunk = _text[i].chunks[chunk].text;
				} else {
					nextChunk = _text[i].chunks[chunk].text.substr(0, endCol);
				}

				if (!nextChunk.empty()) {
					ADDFORMATTING();
					res += nextChunk;
					if (debugLevelSet(5)) {
						debugN(5, "MacTextCanvas::getTextChunk: (endline) row %d, startCol %d, endCol %d - %s\n", i, startCol, endCol, nextChunk.encode().c_str());
					}
				}

				endCol -= _text[i].chunks[chunk].text.size();

				if (endCol <= 0)
					break;
			}
		// We are in the middle of requested range, pass whole line
		} else {
			for (uint chunk = 0; chunk < _text[i].chunks.size(); chunk++) {
				if (_text[i].chunks[chunk].text.empty()) // skip empty chunks
					continue;

				ADDFORMATTING();
				res += _text[i].chunks[chunk].text;
				if (debugLevelSet(5)) {
					debugN(5, "MacTextCanvas::getTextChunk: (midline) row %d, startCol %d, endCol %d - %s\n", i, startCol, endCol, _text[i].chunks[chunk].text.encode().c_str());
				}
			}

			if (newlines && _text[i].paragraphEnd)
				res += '\n';
			else if (!_text[i].paragraphEnd && !_text[i].wordContinuation)
				res += ' ';	// the space the word wrap consumed
		}
	}

	return res;
}

void MacTextCanvas::reshuffleParagraph(int *row, int *col, MacFontRun &defaultFormatting) {
	_defaultFormatting = defaultFormatting;

	// First, we looking for the paragraph start and end
	int start = *row, end = *row;

	// Since one previous line could be affected, compute it
	if (start && !_text[start - 1].paragraphEnd)
		start--;

	// Find end of the paragraph
	while (end < (int)_text.size() - 1 && !_text[end].paragraphEnd)
		end++;

	// Get character pos within paragraph
	int ppos = 0;

	for (int i = start; i < *row; i++)
		ppos += getLineCharWidth(i);

	ppos += *col;

	bool paragraphEnd = _text[end].paragraphEnd;

#if DEBUG
	D(9, "MacTextCanvas::reshuffleParagraph: ppos: %d, start: %d, end: %d", ppos, start, end);
	debugPrint("MacTextCanvas::reshuffleParagraph(1)");
#endif

	// Assemble all chunks to chop, combining the matching ones
	Common::Array<MacFontRun> chunks;

	for (int i = start; i <= end; i++) {
		for (auto &ch : _text[i].chunks) {
			if (!chunks.size()) {
				chunks.push_back(ch);
			} else {
				if (chunks.back().equals(ch))
					chunks.back().text += ch.text;
				else
					chunks.push_back(ch);
			}
		}

		if (i != end && !_text[i].wordContinuation)
			chunks.back().text += ' ';
	}

#if DEBUG
	D(9, "Chunks: ");
	for (auto &ch : chunks)
		ch.debugPrint();

	D(9, "");
#endif

	int curLine = start;
	int indent = _text[curLine].indent;
	int firstLineIndent = _text[curLine].firstLineIndent;
	const int align = _text[curLine].align;
	const bool justify = _text[curLine].justify;
	const int pitch = _text[curLine].pitch;
	const int spaceBefore = _text[curLine].spaceBefore;
	const int spaceAfter = _text[curLine].spaceAfter;

	// Remove paragraph from the text
	for (int i = start; i <= end; i++) {
		_text.remove_at(start);
	}

#if DEBUG
	debugPrint("MacTextCanvas::reshuffleParagraph(2)");
#endif

	// And now read it
	D(9, "start %d end %d", start, end);

	_text.insert_at(curLine, MacTextLine());
	_text[curLine].indent = indent;
	_text[curLine].firstLineIndent = firstLineIndent;
	_text[curLine].align = align;
	_text[curLine].justify = justify;
	_text[curLine].pitch = pitch;
	_text[curLine].spaceBefore = spaceBefore;
	_text[curLine].spaceAfter = spaceAfter;

	for (auto &ch : chunks) {
		_text[curLine].chunks.push_back(ch);
		_text[curLine].chunks.back().text.clear(); // We wil add it later
		chopChunk(ch.text, &curLine, indent, _maxWidth);
	}

#if DEBUG
	debugPrint("MacTextCanvas::reshuffleParagraph(3)");
	D(9, "Chunks: ");
	for (auto &ch : _text[curLine].chunks)
		ch.debugPrint();

	D(9, "");
#endif


	// Restore the paragraph marker
	_text[curLine].paragraphEnd = paragraphEnd;

	// Find new pos within paragraph after reshuffling
	*row = start;

	while (ppos > getLineCharWidth(*row, true)) {
		ppos -= getLineCharWidth(*row, true);

		if (*row == (int)_text.size() - 1)
			break;

		(*row)++;
	}
	*col = ppos;
}

void MacTextCanvas::setMaxWidth(int maxWidth, MacFontRun &defaultFormatting) {
	if (maxWidth == _maxWidth)
		return;

	if (maxWidth < 0) {
		warning("MacTextCanvas::setMaxWidth(): trying to set maxWidth to %d", maxWidth);
		return;
	}

	_defaultFormatting = defaultFormatting;

	_maxWidth = maxWidth;

	reflow();
}

void MacTextCanvas::reflow() {
	if (_maxWidth < 0)
		return;

	int row, col = 0;

	for (uint i = 0; i < _text.size(); i++) {
		row = i;

		if (_text[i].table) {
			processTable(i, _maxWidth);
			continue;
		}

		reshuffleParagraph(&row, &col, _defaultFormatting);

		while (i < _text.size() - 1 && !_text[i].paragraphEnd)
			i++;
	}
}

void MacTextCanvas::processTable(int line, int maxWidth) {
	Common::Array<MacTextTableRow> *table = _text[line].table;
	uint numCols = table->front().cells.size();
	uint numRows = table->size();
	Common::Array<int> maxW(numCols), maxL(numCols), colW(numCols), rowH(numRows);
	Common::Array<bool> flex(numCols), wrap(numCols);

	int width = maxWidth * 0.9;
	int gutter = 10;

	// Compute column widths, both minimal and maximal
	for (auto &row : *table) {
		int i = 0;
		for (auto &cell : row.cells) {
			int cW = 0, cL = 0;
			for (uint l = 0; l < cell._text.size(); l++) {
				(void)cell.getLineWidth(l); // calculate it

				cW = MAX(cW, cell._text[l].width);
				cL = MAX(cL, cell._text[l].minWidth);
			}

			maxW[i] = MAX(maxW[i], cW);
			maxL[i] = MAX(maxL[i], cL);

			i++;
		}
	}

	for (uint i = 0; i < numCols; i++) {
		D(8, "cell #%d: width range: %d - %d", i, maxL[i], maxW[i]);

		wrap[i] = (maxW[i] != maxL[i]);
	}

	int left = width - (numCols - 1) * gutter;
	int avg = left / numCols;
	int nflex = 0;

	// determine whether columns should be flexible and assign
	// width of non-flexible cells
	for (uint i = 0; i < numCols; i++) {
		flex[i] = (maxW[i] > 2 * avg);
		if (flex[i]) {
			nflex++;
		} else {
			colW[i] = maxW[i];
			left -= colW[i];
		}
	}

	// if there is not enough space, make columns that could
	// be word-wrapped flexible, too
	if (left < nflex * avg) {
		for (uint i = 0; i < numCols; i++) {
			if (!flex[i] && wrap[i]) {
				left += colW[i];
				colW[i] = 0;
				flex[i] = true;
				nflex += 1;
			}
		}
	}

	// Calculate weights for flexible columns. The max width
	// is capped at the page width to treat columns that have to
	// be wrapped more or less equal
	int tot = 0;
	for (uint i = 0; i < numCols; i++) {
		if (flex[i]) {
			maxW[i] = MIN(maxW[i], width);
			tot += maxW[i];
		}
	}

	// Now assign the actual width for flexible columns. Make
	// sure that it is at least as long as the longest word length
	for (uint i = 0; i < numCols; i++) {
		if (flex[i]) {
			colW[i] = left * maxW[i] / tot;
			colW[i] = MAX(colW[i], maxL[i]);
			left -= colW[i];
		}
	}

	for (uint i = 0; i < numCols; i++) {
		D(8, "Table cell #%d: width: %d", i, colW[i]);
	}

	int r = 0;
	for (auto &row : *table) {
		int c = 0;
		rowH[r] = 0;
		for (auto &cell : row.cells) {
			cell.setMaxWidth(colW[c], _defaultFormatting);

			cell.recalcDims();
			cell.reallocSurface();
			cell._surface->clear(_tbgcolor);
			cell.render(0, cell._text.size());

			rowH[r] = MAX(rowH[r], cell._textMaxHeight);

			c++;
		}

		r++;
	}

	int tW = 1, tH = 1;
	for (uint i = 0; i < table->size(); i++)
		tH += rowH[i] + gutter * 2 + 1;

	for (uint i = 0; i < table->front().cells.size(); i++)
		tW += colW[i] + gutter * 2 + 1;

	ManagedSurface *surf = new ManagedSurface(tW, tH, _wm->_pixelformat);
	_text[line].tableSurface = surf;
	_text[line].height = tH;
	_text[line].width = tW;
	surf->clear(_tbgcolor);

	surf->hLine(0, 0, tW, _tfgcolor);
	surf->vLine(0, 0, tH, _tfgcolor);

	int y = 1;
	for (uint i = 0; i < table->size(); i++) {
		y += gutter * 2 + rowH[i];
		surf->hLine(0, y, tW, _tfgcolor);
		y++;
	}

	int x = 1;
	for (uint i = 0; i < table->front().cells.size(); i++) {
		x += gutter * 2 + colW[i];
		surf->vLine(x, 0, tH, _tfgcolor);
		x++;
	}

	r = 0;
	y = 1 + gutter;
	for (auto &row : *table) {
		int c = 0;
		x = 1 + gutter;
		for (auto &cell : row.cells) {
			surf->blitFrom(*cell._surface, Common::Point(x, y));
			x += gutter * 2 + 1 + colW[c];
			c++;
		}
		y += gutter * 2 + 1 + rowH[r];
		r++;
	}
}

void MacFontRun::debugPrint() {
	DN(8, "{%d}[%d (%d)] \"%s\" ", text.size(), fontId, textSlant, Common::toPrintable(text.encode()).c_str());
}

void MacTextCanvas::debugPrint(const char *prefix) {
	for (uint i = 0; i < _text.size(); i++) {
		if (prefix)
			DN(8, "%s: ", prefix);
		DN(8, "%2d, %c %c fi: %d, i: %d ", i, _text[i].paragraphEnd ? '$' : '.', _text[i].table ? 'T' : ' ',
					_text[i].firstLineIndent, _text[i].indent);

		for (uint j = 0; j < _text[i].chunks.size(); j++)
			_text[i].chunks[j].debugPrint();

		DN(8, "\n");
	}

	if (prefix)
		DN(8, "%s: ", prefix);
	D(8, "[done]");
}

} // End of namespace Graphics
