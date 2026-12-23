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

#include "common/endian.h"
#include "common/file.h"
#include "common/hashmap.h"

#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/mactext.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/movie.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/xtras-cast/textxtra.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/util.h"
#include "director/window.h"
#include "director/lingo/lingo.h"

namespace Director {

namespace TextXtra {

static bool isHexDigit(byte c) {
	return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
}

static uint hexValue(byte c) {
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return c - 'a' + 10;
}

// Fallback: find the first counted byte string, 0x00 <hex length> ',' <text>
static bool findXMEDText(const Common::Array<byte> &data, Common::String &text) {
	uint32 size = data.size();
	for (uint32 i = 0; i + 2 < size; i++) {
		if (data[i] != 0x00)
			continue;

		uint32 j = i + 1;
		uint32 len = 0;
		int digits = 0;
		while (j < size && isHexDigit(data[j]) && digits < 6) {
			len = len * 16 + hexValue(data[j]);
			j++;
			digits++;
		}

		if (digits == 0 || len == 0 || j >= size || data[j] != ',')
			continue;
		j++;

		if (j + len > size)
			continue;

		uint32 printable = 0;
		for (uint32 k = 0; k < len; k++) {
			byte c = data[j + k];
			if ((c >= 0x20 && c <= 0x7e) || c >= 0x80 || c == '\r' || c == '\n' || c == '\t')
				printable++;
		}

		if (printable * 5 < len * 4)
			continue;

		text = Common::String((const char *)&data[j], len);
		return true;
	}
	return false;
}

// Walker over Paige packed data (PGREAD.C pgUnpackNum/pgUnpackBytes).
// Every item starts with a code byte: low nibble 0 = counted bytes
// (<hex length> ',' <bytes>), 1 = short, 2 = long (ASCII hex, optional
// '-'), 3 = terminator. Bit 0x80 repeats the last number, with 0x40 the
// next byte holds the repeat count.
class PackWalker {
public:
	enum { kByteData = 0, kShortData = 1, kLongData = 2, kTerminator = 3 };

	PackWalker(const byte *data, uint32 size) : _p(data), _end(data + size) {}

	int nextCode() const {
		if (_repeat)
			return _lastCode;
		if (_p >= _end)
			return kTerminator;
		return *_p & 0x0F;
	}

	bool atEnd() const {
		int code = nextCode();
		return code != kByteData && code != kShortData && code != kLongData;
	}

	// Reads the next item; size gets its unpacked byte size. Counted
	// bytes come back in ptr/len with value 0.
	bool next(int32 &value, uint32 &size, const byte **ptr = nullptr, uint32 *len = nullptr) {
		value = 0;
		size = 0;
		if (ptr)
			*ptr = nullptr;
		if (len)
			*len = 0;

		if (_repeat) {
			_repeat--;
			value = _last;
			size = (_lastCode == kShortData) ? 2 : 4;
			return true;
		}
		if (atEnd())
			return false;

		byte code = *_p++;
		if ((code & 0x0F) == kByteData) {
			uint32 n = (uint32)hex();
			if (_p < _end && *_p == ',')
				_p++;
			if (n > (uint32)(_end - _p))
				n = _end - _p;
			if (ptr)
				*ptr = _p;
			if (len)
				*len = n;
			_p += n;
			size = n;
			return true;
		}

		_lastCode = code & 0x0F;
		size = (_lastCode == kShortData) ? 2 : 4;
		if (code & 0x80) {
			value = _last;
			if ((code & 0x40) && _p < _end) {
				byte count = *_p++;
				_repeat = count ? count - 1 : 0;
			}
			return true;
		}
		_last = value = hex();
		return true;
	}

	int32 num() {
		int32 v;
		uint32 size;
		next(v, size);
		return v;
	}

	// Unpacked byte size of everything up to the terminator
	uint32 unpackedSize() const {
		PackWalker w = *this;
		uint32 total = 0, size;
		int32 v;
		while (w.next(v, size))
			total += size;
		return total;
	}

private:
	int32 hex() {
		bool negative = false;
		if (_p < _end && *_p == '-') {
			negative = true;
			_p++;
		}
		uint32 result = 0;
		// Like pgUnpackHex: any byte in '0'..'F' is a digit
		while (_p < _end && *_p >= '0' && *_p <= 'F') {
			byte c = *_p++;
			result = (result << 4) | (c <= '9' ? c - '0' : c - 'A' + 10);
		}
		return negative ? -(int32)result : (int32)result;
	}

	const byte *_p, *_end;
	int32 _last = 0;
	int _lastCode = kShortData;
	int _repeat = 0;
};

// Paige file keys (PAIGE.H)
enum {
	kPaigeDocKey = 0,
	kPaigeTextKey = 2,
	kPaigeStyleRunKey = 4,
	kPaigeParRunKey = 5,
	kPaigeStyleInfoKey = 6,
	kPaigeParInfoKey = 7,
	kPaigeFontInfoKey = 8
};

struct PaigeStyle {
	int fontIndex = 0;
	uint16 r = 0, g = 0, b = 0;
	uint16 bkR = 0xffff, bkG = 0xffff, bkB = 0xffff;
	uint16 point = 12;
	byte slant = 0;
	int16 charSpacing = 0;
};

// Font names are FONT_SIZE (64) byte buffers holding a Pascal string
static Common::String fontNameFromBytes(const byte *ptr, uint32 len) {
	if (!ptr || !len)
		return Common::String();
	if (ptr[0] < len && ptr[0] > 0 && ptr[1] >= 0x20)
		return Common::String((const char *)ptr + 1, ptr[0]);
	uint32 n = 0;
	while (n < len && ptr[n])
		n++;
	return Common::String((const char *)ptr, n);
}

// XMED payload is an ASCII-hex serialized Hermes-Paige document
// (pgSaveDoc): records of a 4-digit hex key, 8-digit hex data size and
// 8-digit hex element count, followed by packed data. The first record
// is the "FFFF" signature.
bool decodeXMED(const Common::Array<byte> &data, XMEDDocument &doc) {
	uint32 size = data.size();
	if (size < 4 || memcmp(data.data(), "FFFF", 4) != 0)
		return false;

	Common::Array<PaigeStyle> styles;
	Common::Array<Common::String> fonts;
	Common::Array<uint32> runOffsets, runStyles;
	Common::Array<uint32> parRunOffsets, parRunInfos;
	Common::Array<ParagraphRun> parInfos;
	bool hasText = false;

	uint32 pos = 0;
	while (pos + 20 <= size) {
		bool valid = true;
		for (uint32 k = 0; k < 20; k++)
			valid = valid && isHexDigit(data[pos + k]);
		if (!valid)
			break;

		uint32 v[3] = {0, 0, 0};
		const uint32 widths[3] = {4, 8, 8};
		uint32 p = pos;
		for (int f = 0; f < 3; f++)
			for (uint32 k = 0; k < widths[f]; k++)
				v[f] = (v[f] << 4) | hexValue(data[p++]);
		int16 key = (int16)v[0];
		uint32 dataSize = v[1];
		uint32 elements = v[2];
		if (dataSize > size - p)
			break;

		PackWalker w(&data[p], dataSize);
		int32 value;
		uint32 itemSize;
		const byte *ptr;
		uint32 len;

		switch (key) {
		case kPaigeDocKey: {
			// paige_rec: version, platform, flags, flags2, pg_type,
			// hdr_ftr_loc[2], resolution, tab_base, doc_top, doc_bottom,
			// unit_h/v, append_h/v, scroll_align_h/v, first/last_word,
			// logical_scroll_pos, scale origin, real_scaling, doc_bounds,
			// then bk_color: the member's background colour
			Common::Array<int32> fields;
			while (fields.size() < 34 && w.next(value, itemSize))
				fields.push_back(value);
			if (fields.size() == 34) {
				doc.bkR = fields[30];
				doc.bkG = fields[31];
				doc.bkB = fields[32];
			}
			break;
		}
		case kPaigeTextKey:
			if (w.next(value, itemSize, &ptr, &len) && ptr) {
				// A long text comes in blocks of a few KB, a record for each
				doc.text += Common::String((const char *)ptr, len);
				hasText = true;
			}
			break;
		case kPaigeStyleRunKey:
			for (uint32 i = 0; i < elements && !w.atEnd(); i++) {
				runOffsets.push_back(w.num());
				runStyles.push_back(w.num());
			}
			break;
		case kPaigeStyleInfoKey: {
			w.num();	// insert_style
			if (!elements)
				break;
			// Each style_info is a fixed-size record (pgReadHandlerProc):
			// read it field by field, up to its unpacked size
			uint32 perStyle = w.unpackedSize() / elements;
			for (uint32 i = 0; i < elements && !w.atEnd(); i++) {
				Common::Array<int32> fields;
				uint32 acc = 0;
				while (acc < perStyle && w.next(value, itemSize)) {
					fields.push_back(value);
					acc += itemSize;
				}
				// font_index, char_bytes, max_chars, ascent, descent, leading,
				// shift_verb, class_bits, style_sheet_id, fg_color(4),
				// bk_color(4), char_width, point (16.16), left/right_overhang,
				// top/bot_extra, space_extra, char_extra (16.16), 5 longs, time_stamp,
				// refcon, used_ctr, future[8], styles[32]
				PaigeStyle st;
				if (fields.size() > 45) {
					st.fontIndex = fields[0];
					st.r = fields[9];
					st.g = fields[10];
					st.b = fields[11];
					st.bkR = fields[13];
					st.bkG = fields[14];
					st.bkB = fields[15];
					st.point = (uint16)(fields[18] >> 16);
					st.charSpacing = (int16)(fields[24] >> 16);
					// styles[]: bold, italic, underline, outline, shadow,
					// condense, extend, as the Mac style bits
					for (int s = 0; s < 7; s++)
						if (fields[39 + s])
							st.slant |= (1 << s);
				}
				styles.push_back(st);
			}
			break;
		}
		case kPaigeParRunKey:
			// offset, par_info index pairs
			for (uint32 i = 0; i < elements && !w.atEnd(); i++) {
				parRunOffsets.push_back(w.num());
				parRunInfos.push_back(w.num());
			}
			break;
		case kPaigeParInfoKey: {
			// par_info records whose first field is the justification; the
			// paragraph runs say which one applies (Sly Cooper's centred
			// minigame scores use the second). Tab stops, four longs each,
			// make a record longer (the S.T.A.L.K.E.R. press kit has some).
			// Field 8 is the fixed line spacing, 10 and 11 the space before
			// and after. Each tab stop has a type and a position, and the
			// default distance follows the last. A table row, marked seven
			// fields later, has the widths of its cells there instead
			if (!elements)
				break;
			const uint32 kParInfoSize = 198, kLineSpaceField = 8, kSpaceBeforeField = 10, kSpaceAfterField = 11, kNumTabsField = 29, kTabSize = 16;
			// Records of another size, like those encodeXMED writes, have
			// no tab stops
			const uint32 total = w.unpackedSize();
			const bool hasTabs = total >= elements * kParInfoSize;
			for (uint32 i = 0; i < elements && !w.atEnd(); i++) {
				uint32 perPar = hasTabs ? kParInfoSize : total / elements;
				uint32 acc = 0;
				ParagraphRun info;
				uint32 numTabs = 0;
				bool isRow = false;
				for (uint32 field = 0; acc < perPar && w.next(value, itemSize); field++) {
					if (field == 0)
						info.justification = value;
					else if (field == kLineSpaceField)
						info.lineSpace = CLIP<int32>(value, 0, 0x7fff);
					else if (field == kSpaceBeforeField)
						info.spaceBefore = CLIP<int32>(value, 0, 0x7fff);
					else if (field == kSpaceAfterField)
						info.spaceAfter = CLIP<int32>(value, 0, 0x7fff);
					else if (hasTabs && field > kNumTabsField && field <= kNumTabsField + numTabs * 4) {
						if ((field - kNumTabsField) % 4 == 2)
							info.tabs.push_back(CLIP<int32>(value, 0, 0x7fff));
					} else if (hasTabs && field == kNumTabsField + numTabs * 4 + 1)
						info.defaultTab = CLIP<int32>(value, 0, 0x7fff);
					else if (hasTabs && field == kNumTabsField + numTabs * 4 + 8)
						isRow = value != 0;
					if (hasTabs && field == kNumTabsField) {
						numTabs = CLIP<int32>(value, 0, 32);
						perPar += numTabs * kTabSize;
					}
					acc += itemSize;
				}
				for (uint32 t = 1; isRow && t < info.tabs.size(); t++)
					info.tabs[t] += info.tabs[t - 1];
				parInfos.push_back(info);
			}
			break;
		}
		case kPaigeFontInfoKey: {
			// font_info: name, alternate name, then numbers
			Common::Array<Common::String> names;
			while (w.next(value, itemSize, &ptr, &len)) {
				if (ptr)
					names.push_back(fontNameFromBytes(ptr, len));
			}
			uint32 step = (elements && names.size() >= elements * 2) ? 2 : 1;
			for (uint32 i = 0; i < elements && i * step < names.size(); i++)
				fonts.push_back(names[i * step]);
			break;
		}
		default:
			break;
		}

		pos = p + dataSize;
		if (key == -2)	// pg_eof_key
			break;
	}

	// An empty member has no text record, only the styles
	if (!hasText && styles.empty() && !findXMEDText(data, doc.text))
		return false;

	if (!parInfos.empty()) {
		if (parRunInfos.empty()) {
			parRunOffsets.push_back(0);
			parRunInfos.push_back(0);
		}
		for (uint32 i = 0; i < parRunInfos.size(); i++) {
			ParagraphRun run = parInfos[parRunInfos[i] < parInfos.size() ? parRunInfos[i] : 0];
			run.offset = i ? parRunOffsets[i] : 0;
			if (i && (run.offset >= doc.text.size() || run.offset <= doc.parRuns.back().offset))
				break;
			doc.parRuns.push_back(run);
		}
	}

	doc.runs.clear();
	for (uint32 i = 0; i < runOffsets.size(); i++) {
		if (runOffsets[i] >= doc.text.size() && !doc.runs.empty())
			break;
		StyleRun run;
		run.offset = runOffsets[i];
		if (runStyles[i] < styles.size()) {
			const PaigeStyle &st = styles[runStyles[i]];
			if (st.fontIndex >= 0 && (uint)st.fontIndex < fonts.size())
				run.fontName = fonts[st.fontIndex];
			if (st.point)
				run.fontSize = st.point;
			run.slant = st.slant;
			run.charSpacing = st.charSpacing;
			run.r = st.r;
			run.g = st.g;
			run.b = st.b;
			run.bkR = st.bkR;
			run.bkG = st.bkG;
			run.bkB = st.bkB;
		}
		doc.runs.push_back(run);
	}
	if (!doc.runs.empty())
		doc.runs[0].offset = 0;
	return true;
}

static void addBytes(Common::Array<byte> &data, const Common::String &str) {
	for (uint i = 0; i < str.size(); i++)
		data.push_back((byte)str[i]);
}

// Packs numbers and bytes for PackWalker
class PackWriter {
public:
	void num(int32 value) {
		_data.push_back(0x02);
		addBytes(_data, value < 0 ? Common::String::format("-%X", 0 - (uint32)value) : Common::String::format("%X", (uint32)value));
	}
	void nums(int32 value, int count) {
		while (count-- > 0)
			num(value);
	}
	void bytes(const Common::String &str) {
		_data.push_back(0x00);
		addBytes(_data, Common::String::format("%X,", str.size()));
		addBytes(_data, str);
	}
	// A Pascal string in a buffer of 64 bytes
	void fontName(const Common::String &name) {
		uint size = MIN<uint>(name.size(), 62);
		_data.push_back(0x00);
		addBytes(_data, "40,");
		_data.push_back(size);
		for (uint i = 0; i < 63; i++)
			_data.push_back(i < size ? (byte)name[i] : 0);
	}
	// Append as a record: key, data size, element count, data
	void writeRecord(Common::Array<byte> &out, int key, uint32 elements) const {
		addBytes(out, Common::String::format("%04X%08X%08X", key & 0xffff, _data.size() + 1, elements));
		out.push_back(_data);
		out.push_back(0x03);
	}

private:
	Common::Array<byte> _data;
};

// The records decodeXMED() reads. Fields it skips are left 0.
Common::Array<byte> encodeXMED(const XMEDDocument &doc) {
	Common::Array<byte> res;

	PackWriter signature;
	signature.num(0x77AA);
	signature.writeRecord(res, -1, 4);

	PackWriter head;
	head.nums(0, 30);
	head.num(doc.bkR);
	head.num(doc.bkG);
	head.num(doc.bkB);
	head.num(0);
	head.writeRecord(res, kPaigeDocKey, 1);

	if (!doc.text.empty()) {
		PackWriter text;
		text.bytes(doc.text);
		text.writeRecord(res, kPaigeTextKey, 0);
	}

	Common::Array<StyleRun> runs = doc.runs;
	if (runs.empty())
		runs.push_back(StyleRun());

	PackWriter styleRuns, styles, fonts;
	styles.num(0);	// insert_style
	for (uint i = 0; i < runs.size(); i++) {
		const StyleRun &run = runs[i];
		styleRuns.num(run.offset);
		styleRuns.num(i);

		styles.num(i);	// font_index
		styles.nums(0, 8);
		styles.num(run.r);
		styles.num(run.g);
		styles.num(run.b);
		styles.num(0);
		styles.num(run.bkR);
		styles.num(run.bkG);
		styles.num(run.bkB);
		styles.num(0);
		styles.num(0);	// char_width
		styles.num(run.fontSize << 16);
		styles.nums(0, 4);
		styles.nums((int32)run.charSpacing * 0x10000, 2);
		styles.nums(0, 14);
		for (int s = 0; s < 32; s++)
			styles.num(s < 7 && (run.slant & (1 << s)) ? -1 : 0);

		fonts.fontName(run.fontName);
		fonts.fontName(Common::String());
	}
	styleRuns.writeRecord(res, kPaigeStyleRunKey, runs.size());

	PackWriter parRuns, pars;
	Common::Array<ParagraphRun> paragraphs = doc.parRuns;
	if (paragraphs.empty())
		paragraphs.push_back(ParagraphRun());
	for (uint i = 0; i < paragraphs.size(); i++) {
		parRuns.num(paragraphs[i].offset);
		parRuns.num(i);
	}
	parRuns.writeRecord(res, kPaigeParRunKey, paragraphs.size());
	styles.writeRecord(res, kPaigeStyleInfoKey, runs.size());
	for (auto &paragraph : paragraphs) {
		pars.num(paragraph.justification);
		for (int field = 1; field < 8; field++)
			pars.num(0);
		pars.num(paragraph.lineSpace);
		pars.num(0);
		pars.num(paragraph.spaceBefore);
		pars.num(paragraph.spaceAfter);
	}
	pars.writeRecord(res, kPaigeParInfoKey, paragraphs.size());
	fonts.writeRecord(res, kPaigeFontInfoKey, runs.size());

	PackWriter().writeRecord(res, -2, 0);	// pg_eof_key
	return res;
}

// 76-byte "text" payload observed in Physikus (D7): BE32 height at
// offset 36, width at offset 40, mirroring the authored xtraRect.
bool parseXtraData(const Common::Array<byte> &data, Common::Rect &rect) {
	if (data.size() < 44)
		return false;

	int32 h = READ_BE_INT32(&data[36]);
	int32 w = READ_BE_INT32(&data[40]);
	if (w <= 0 || h <= 0 || w > 0x4000 || h > 0x4000)
		return false;

	rect = Common::Rect((int16)w, (int16)h);
	return true;
}

int getBoxType(const Common::Array<byte> &data) {
	return data.size() < 44 ? (int)kBoxAdjust : (int)READ_BE_INT32(&data[4]);
}

// The scroll bar of a scrolling member as Windows draws it (the pixels are
// those of the projector in Wine), with the text to its left. It scrolls by
// a click on an arrow or the track, by dragging the thumb and by the wheel
class ScrollingText : public Graphics::MacText {
public:
	static const int kBarWidth = 16;

	ScrollingText(Graphics::MacWidget *parent, const Common::Rect &bbox, const Common::U32String &text, const Graphics::MacFont *font,
			uint32 fgColor, uint32 bgColor, int maxWidth, Graphics::TextAlign align, int fixedLineSpace) :
		MacText(parent, bbox.left, bbox.top, bbox.width(), bbox.height(), g_director->_wm, text, font, fgColor, bgColor, maxWidth, align, fixedLineSpace) {}

	TextXtraCastMember *_member = nullptr;	// that shows this and keeps its scrollTop

	bool isTrackingClick() const override { return _part != kPartNone || MacText::isTrackingClick(); }
	bool wheelNeedsFocus() const override { return false; }
	bool needsRedraw() override;
	bool draw(bool forceRedraw = false) override;
	bool draw(Graphics::ManagedSurface *g, bool forceRedraw = false) override { return MacText::draw(g, forceRedraw); }
	bool processEvent(Common::Event &event) override;

private:
	enum Part { kPartNone, kPartUp, kPartDown, kPartPageUp, kPartPageDown, kPartThumb };
	enum { kButtonHeight = 17, kArrowStep = 4, kPageOverlap = 16, kWheelStep = 48, kRepeatDelay = 400, kRepeatInterval = 50 };

	int maxScroll() { return MAX<int>(0, (_member ? _member->getFullHeight(this) : getTextHeight()) - _dims.height()); }
	int thumbRange() const { return _dims.height() - 3 * kButtonHeight; }
	int thumbTop() { return kButtonHeight + (maxScroll() ? (int)((int64)_scrollPos * thumbRange() / maxScroll()) : 0); }
	bool hasThumb() { return maxScroll() > 0 && thumbRange() > 0; }
	void scrollTo(int pos);
	void scrollPart();
	Part partAt(int y);
	void drawButton(int y, int arrow);

	Part _part = kPartNone;
	int _mouseY = 0;	// relative to the widget
	int _grabOffset = 0;	// of the mouse in the thumb
	uint32 _nextRepeat = 0;
};

void ScrollingText::scrollTo(int pos) {
	setScrollPos(CLIP<int>(pos, 0, maxScroll()));
	if (_member)
		_member->_scrollTop = _scrollPos;
}

ScrollingText::Part ScrollingText::partAt(int y) {
	if (y < kButtonHeight)
		return kPartUp;
	if (y >= _dims.height() - kButtonHeight)
		return kPartDown;
	if (!hasThumb())
		return kPartNone;
	if (y < thumbTop())
		return kPartPageUp;
	return y < thumbTop() + kButtonHeight ? kPartThumb : kPartPageDown;
}

void ScrollingText::scrollPart() {
	const int page = MAX<int>(kPageOverlap, _dims.height() - kPageOverlap);
	switch (_part) {
	case kPartUp:
		scrollTo(_scrollPos - kArrowStep);
		break;
	case kPartDown:
		scrollTo(_scrollPos + kArrowStep);
		break;
	case kPartPageUp:
		scrollTo(_scrollPos - page);
		break;
	case kPartPageDown:
		scrollTo(_scrollPos + page);
		break;
	default:
		break;
	}
}

// Asked for each frame, so this also repeats the scrolling while the button is held
bool ScrollingText::needsRedraw() {
	if (_part != kPartNone && _part != kPartThumb && g_system->getMillis() >= _nextRepeat) {
		// The track stops once the thumb is under the mouse
		if (partAt(_mouseY) == _part)
			scrollPart();
		_nextRepeat = g_system->getMillis() + kRepeatInterval;
	}
	return MacText::needsRedraw();
}

bool ScrollingText::processEvent(Common::Event &event) {
	const int x = event.mouse.x - _dims.left, y = event.mouse.y - _dims.top;
	switch (event.type) {
	case Common::EVENT_WHEELUP:
		scrollTo(_scrollPos - kWheelStep);
		return true;
	case Common::EVENT_WHEELDOWN:
		scrollTo(_scrollPos + kWheelStep);
		return true;
	case Common::EVENT_LBUTTONDOWN:
		if (x < _dims.width() - kBarWidth || x >= _dims.width() || y < 0 || y >= _dims.height())
			break;
		_part = partAt(y);
		_mouseY = y;
		_grabOffset = y - thumbTop();
		_nextRepeat = g_system->getMillis() + kRepeatDelay;
		scrollPart();
		// The active widget gets the mouse until the release
		if (_part != kPartNone)
			_wm->setActiveWidget(this);
		return true;
	case Common::EVENT_MOUSEMOVE:
		if (_part == kPartNone)
			break;
		_mouseY = y;
		if (_part == kPartThumb && thumbRange() > 0)
			scrollTo((int)(((int64)(y - _grabOffset - kButtonHeight) * maxScroll() + thumbRange() / 2) / thumbRange()));
		return true;
	case Common::EVENT_LBUTTONUP:
		if (_part == kPartNone)
			break;
		_part = kPartNone;
		if (!_editable && _wm->getActiveWidget() == this)
			_wm->setActiveWidget(nullptr);
		return true;
	default:
		break;
	}
	return MacText::processEvent(event);
}

// arrow: -1 up, 1 down, 0 none (the thumb)
void ScrollingText::drawButton(int y, int arrow) {
	// The grey levels of the top left corner; the others mirror it
	static const byte corner[3][3] = { { 0xf4, 0xc2, 0xaf }, { 0xc2, 0xd7, 0xfc }, { 0xaf, 0xfc, 0xfe } };
	static const byte chevron[5][11] = {
		{ 0xfe, 0xfe, 0xfe, 0xfe, 0xfd, 0x88, 0xfe, 0xfe, 0xfe, 0xfe, 0xfe },
		{ 0xfe, 0xfe, 0xfe, 0xf8, 0x5d, 0x46, 0x61, 0xf9, 0xfe, 0xfe, 0xfe },
		{ 0xfe, 0xfe, 0xec, 0x49, 0xa3, 0xfe, 0x9e, 0x4a, 0xef, 0xfe, 0xfe },
		{ 0xfe, 0xe2, 0x42, 0xbe, 0xfe, 0xfe, 0xfe, 0xba, 0x3e, 0xe0, 0xfe },
		{ 0xfe, 0xe5, 0xd6, 0xfe, 0xfe, 0xfe, 0xfe, 0xfe, 0xd1, 0xe0, 0xfe }
	};
	const int left = _composeSurface->w - kBarWidth;
	for (int j = 0; j < kButtonHeight; j++) {
		for (int i = 0; i < kBarWidth; i++) {
			const int cx = MIN<int>(i, kBarWidth - 1 - i), cy = MIN<int>(j, kButtonHeight - 1 - j);
			byte grey = 0xfe;
			if (cx < 3 && cy < 3)
				grey = corner[cy][cx];
			else if (!cx || !cy)
				grey = 0xad;
			const int row = arrow < 0 ? j - 6 : kButtonHeight - 1 - j - 6;
			if (arrow && row >= 0 && row < 5 && i >= 2 && i < 13)
				grey = chevron[row][i - 2];
			if (y + j >= 0 && y + j < _composeSurface->h && left + i >= 0)
				_composeSurface->setPixel(left + i, y + j, _wm->findBestColor(grey, grey, grey));
		}
	}
}

bool ScrollingText::draw(bool forceRedraw) {
	if (!MacText::draw(forceRedraw))
		return false;

	Common::Rect bar(_composeSurface->w - kBarWidth, 0, _composeSurface->w, _composeSurface->h);
	bar.clip(_composeSurface->getBounds());
	const uint32 light = _wm->findBestColor(0xff, 0xff, 0xff), dark = _wm->findBestColor(0xf5, 0xf5, 0xf5);
	for (int y = bar.top; y < bar.bottom; y++)
		for (int x = bar.left; x < bar.right; x++)
			_composeSurface->setPixel(x, y, ((x - bar.left + y) & 1) ? dark : light);
	if (hasThumb())
		drawButton(thumbTop(), 0);
	drawButton(0, -1);
	drawButton(_composeSurface->h - kButtonHeight, 1);

	// It stays in the inks that leave out the background
	for (Graphics::ManagedSurface *mask : { getGlyphMask(), getCharBoxMask() })
		if (mask && mask->w == _composeSurface->w && mask->h == _composeSurface->h)
			mask->fillRect(bar, kMaskFrame);
	return true;
}

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new TextXtraCastMember(cast, castId, *xtra);
}

CastMember *createEmptyCastMember(Cast *cast, uint16 castId) {
	return new TextXtraCastMember(cast, castId);
}

} // End of namespace TextXtra

// As new(#text) makes it in Director 8.5: 500 x 15, plain Arial 12
TextXtraCastMember::TextXtraCastMember(Cast *cast, uint16 castId)
		: CastMember(cast, castId) {
	_type = kCastXtra;
	_initialRect = Common::Rect(500, 15);
	TextXtra::StyleRun run;
	run.fontName = "Arial";
	_runs.push_back(run);
	_xtraData.resize(76);
	_loaded = true;
}

TextXtraCastMember::TextXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: CastMember(cast, castId) {
	// Not kCastText: the engine casts kCastText members to TextCastMember
	_type = kCastXtra;

	Common::Rect rect;
	_xtraData = source.getXtraData();
	if (TextXtra::parseXtraData(_xtraData, rect))
		_initialRect = rect;
}

TextXtraCastMember::TextXtraCastMember(Cast *cast, uint16 castId, TextXtraCastMember &source)
		: CastMember(cast, castId) {
	_type = kCastXtra;
	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	_text = source._text;
	_runs = source._runs;
	_parRuns = source._parRuns;
	_bkR = source._bkR;
	_bkG = source._bkG;
	_bkB = source._bkB;
	_color = source._color.clone();
	_useHypertextStyles = source._useHypertextStyles;
	_editable = source._editable;
	_fixedLineSpace = source._fixedLineSpace;
	_html = source._html;
	_xtraData = source._xtraData;
	_loaded = source._loaded;
	if (cast == source._cast)
		_children = source._children;
}

void TextXtraCastMember::load() {
	if (_loaded)
		return;

	for (auto &it : _children) {
		if (it.tag != MKTAG('X', 'M', 'E', 'D'))
			continue;

		if (!_cast->getArchive()->hasResource(it.tag, it.index)) {
			warning("TextXtraCastMember::load(): XMED %d not found", it.index);
			break;
		}
		Common::SeekableReadStreamEndian *r = _cast->getArchive()->getResource(it.tag, it.index);
		Common::Array<byte> data(r->size());
		r->read(data.data(), r->size());
		delete r;

		TextXtra::XMEDDocument doc;
		if (TextXtra::decodeXMED(data, doc)) {
			// Paige keeps the authoring machine's charset: Egypt's Windows
			// release has Mac Roman titles ("Nasser’s", 0xD5)
			_text = Common::U32String(doc.text, _cast->getFileEncoding());
			_runs = doc.runs;
			_parRuns = doc.parRuns;
			_bkR = doc.bkR;
			_bkG = doc.bkG;
			_bkB = doc.bkB;
			debugC(3, kDebugText, "TextXtraCastMember::load(): XMED %d: '%s' bk %04x %04x %04x", it.index, doc.text.c_str(), _bkR, _bkG, _bkB);
			for (auto &run : _runs)
				debugC(3, kDebugText, "  run at %d: '%s' %d slant %d color %04x %04x %04x bk %04x %04x %04x",
					run.offset, run.fontName.c_str(), run.fontSize, run.slant, run.r, run.g, run.b, run.bkR, run.bkG, run.bkB);
		} else {
			warning("TextXtraCastMember::load(): XMED %d not decoded", it.index);
		}
		break;
	}

	_loaded = true;

	// An adjusting text box gets the height of its text again when the member
	// is loaded, as the fonts can differ from those of the authoring machine.
	// Measured in Director 8.0: 126 for a stored 119 and 273 for 234 in
	// Unwrap the Magic, whose last lines were cut off. No sprite has the
	// member's old size yet, so there is no widget to replace.
	if (g_director->getVersion() >= 800 && !_text.empty())
		updateHeight();
}

TextXtra::StyleRun &TextXtraCastMember::firstRun() {
	load();
	if (_runs.empty())
		_runs.push_back(TextXtra::StyleRun());
	return _runs[0];
}

// Paige stores the authoring machine's font names. Windows names go
// through the movie's cross-platform font map (FXmp, "Arial => Helvetica"),
// like the score's font map does: we only have Mac fonts, and an unmapped
// Arial falls back to a Latin-1 font that draws Mac Roman ’ as Õ
static Common::String mapWindowsFont(Cast *cast, const Common::String &name) {
	Cast *casts[2] = { cast, nullptr };
	Movie *movie = g_director->getCurrentMovie();
	if (movie && movie->getCast() != cast)
		casts[1] = movie->getCast();
	for (Cast *c : casts) {
		if (!c)
			continue;
		for (auto &it : c->_fontXPlatformMap)
			if (it._key.equalsIgnoreCase(name))
				return it._value->toFont;
	}
	return name;
}

static uint16 fontIdForName(Cast *cast, const Common::String &fontName) {
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	if (fontName.empty())
		return 1;
	int japaneseFont = registerJapaneseWinFont(fontName);
	if (japaneseFont != -1)
		return japaneseFont;
	Common::String name = substituteFontMember(mapWindowsFont(cast, fontName));
	if (g_director->getPlatform() == Common::kPlatformWindows && !fontName.hasSuffix(" *") && !name.hasSuffix(" *"))
		return cast->getFontIdByName(fontName);
	int id = fontMan->getFontIdByName(name);
	// getFontIdByName answers 1 for unknown names too
	if (id == 1 && !fontMan->getFontName(1).equalsIgnoreCase(name))
		id = fontMan->registerFontName(name);
	return id;
}

// New text takes the alignment of the first paragraph
void TextXtraCastMember::keepFirstParagraphRun() {
	if (_parRuns.size() > 1)
		_parRuns.resize(1);
}

static int alignmentCode(int justification) {
	switch (justification) {
	case 1:		// center
	case 2:		// right
	case 3:		// full
		return justification;
	case 5:		// force right
		return 2;
	default:
		return 0;
	}
}

Graphics::TextAlign TextXtraCastMember::getAlign() {
	switch (_parRuns.empty() ? 0 : alignmentCode(_parRuns[0].justification)) {
	case 1:
		return Graphics::kTextAlignCenter;
	case 2:
		return Graphics::kTextAlignRight;
	default:
		return Graphics::kTextAlignLeft;
	}
}

int TextXtraCastMember::getScrollBarWidth() {
	return TextXtra::getBoxType(_xtraData) == TextXtra::kBoxScroll ? TextXtra::ScrollingText::kBarWidth : 0;
}

bool TextXtraCastMember::isAdjusting() const {
	return TextXtra::getBoxType(_xtraData) == TextXtra::kBoxAdjust;
}

// A line end at the end of the text starts one more line, which the layout
// has no row for but Director 8 counts
int TextXtraCastMember::getFullHeight(Graphics::MacText *layout) const {
	int height = layout->getTextHeight();
	if (!_text.empty() && (_text.lastChar() == '\r' || _text.lastChar() == '\n') && layout->getLineCount() > 0)
		height += height - layout->getLineTop(layout->getLineCount() - 1);
	return height;
}

int TextXtraCastMember::getMaxScroll(Graphics::MacText *layout) const {
	return MAX<int>(0, getFullHeight(layout) - _initialRect.height());
}

// Scrolls every sprite that shows the member
void TextXtraCastMember::setScrollTop(int pos) {
	_scrollTop = pos;
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie ? movie->getScore() : nullptr;
	if (!score || isAdjusting())
		return;
	for (auto &channel : score->_channels) {
		if (!channel || !channel->_sprite || channel->_sprite->_cast != this)
			continue;
		if (Graphics::MacText *text = dynamic_cast<Graphics::MacText *>(channel->_widget)) {
			text->setScrollPos(pos);
			channel->setNeedsDraw();
		}
	}
}

// The distance from an edge of the box to the line that scrolling goes by, or
// 0. This follows the text engine of the original (FUN_6a03d380 in the D8
// TextXtra.x32): only lines that reach at most an eighth of the box height
// inside it count. With half set, more than half of the line must be inside,
// and the result is the part inside; otherwise it is the part outside.
int TextXtraCastMember::getLineDistance(Graphics::MacText *text, int pos, bool atBottom, bool half) const {
	const int page = _initialRect.height();
	const int edge = atBottom ? pos + page : pos;
	const int lines = text->getLineCount(), textHeight = text->getTextHeight(), fullHeight = getFullHeight(text);
	int best = 0;

	for (int i = 0; i <= lines; i++) {
		// Text that ends in a Return has one more, empty line
		if (i == lines && fullHeight <= textHeight)
			break;
		const int top = i < lines ? text->getLineTop(i) : textHeight;
		const int bottom = i == lines ? fullHeight : i + 1 < lines ? text->getLineTop(i + 1) : textHeight;

		if (atBottom ? top < edge - page / 8 : bottom > edge + page / 8)
			continue;
		const int found = atBottom == half ? edge - top : bottom - edge;
		if (found > (half ? (bottom - top) / 2 : 0) && (!best || found < best))
			best = found;
	}
	return best;
}

// Down, the next line that is not all in the box comes to its bottom; up, the
// line before comes to its top (measured in Director 8.0 for Windows)
void TextXtraCastMember::scrollByUnits(int count, bool byPage) {
	load();
	if (isAdjusting()) {
		_scrollTop = 0;
		return;
	}

	Graphics::MacText *text = layOut(_initialRect.width(), g_director->_wm->_colorBlack);
	const int last = getMaxScroll(text), step = count < 0 ? -1 : 1;
	int pos = _scrollTop;
	for (; count; count -= step) {
		int distance = getLineDistance(text, pos, step > 0, byPage);
		if (byPage)
			distance = _initialRect.height() - distance;
		else if (!distance)
			distance = 16;
		const int next = CLIP(pos + step * distance, 0, last);
		if (next == pos)
			break;
		pos = next;
	}
	delete text;
	setScrollTop(pos);
}

void TextXtraCastMember::scrollByLine(int count) {
	scrollByUnits(count, false);
}

void TextXtraCastMember::scrollByPage(int count) {
	scrollByUnits(count, true);
}

CollisionTest TextXtraCastMember::isWithin(const Common::Rect &bbox, const Common::Point &pos, InkType ink) {
	if (!bbox.contains(pos))
		return kCollisionNo;
	return pos.x >= bbox.right - getScrollBarWidth() ? kCollisionHole : kCollisionYes;
}

// Add a part of the text in one format, with the width of each tab in front
// of it. x is where the text is in its line, from one call to the next
void TextXtraCastMember::appendTabbed(Common::U32String &result, uint32 start, uint32 end, int &x,
		const TextXtra::ParagraphRun *paragraph, const Common::U32String &format, Graphics::MacFontRun &fontRun) {
	const bool hasTabs = paragraph && (paragraph->defaultTab || !paragraph->tabs.empty());
	uint32 from = start;
	for (uint32 i = start; hasTabs && i < end; i++) {
		if (_text[i] == '\r' || _text[i] == '\n') {
			result += Common::U32String(_text.begin() + from, _text.begin() + i + 1);
			from = i + 1;
			x = 0;
		} else if (_text[i] == '\t') {
			Common::U32String before(_text.begin() + from, _text.begin() + i);
			result += before;
			x += Graphics::getStringWidth(fontRun, before);
			int stop = 0;
			for (uint t = 0; t < paragraph->tabs.size() && stop <= x; t++)
				stop = paragraph->tabs[t];
			if (stop <= x)
				stop = paragraph->defaultTab ? (x / paragraph->defaultTab + 1) * paragraph->defaultTab : x;
			const int width = MAX<int>(0, stop - x - Graphics::getStringWidth(fontRun, Common::U32String("\t")));
			result += Common::U32String(Common::String::format("\001\016w%04x\t", width)) + format;
			from = i + 1;
			x = stop;
		}
	}
	Common::U32String rest(_text.begin() + from, _text.begin() + end);
	result += rest;
	if (hasTabs)
		x += Graphics::getStringWidth(fontRun, rest);
}

void TextXtraCastMember::getRunColor(const TextXtra::StyleRun &run, uint32 spriteColor, uint16 &r, uint16 &g, uint16 &b) const {
	r = run.r;
	g = run.g;
	b = run.b;
	if (!run.link.empty() && _useHypertextStyles) {
		// Hypertext styles draw links blue and underlined
		r = g = 0;
		b = 0xffff;
	} else if (_color.type == COLORREF) {
		// the color of member, set from Lingo, colours the whole text
		byte cr, cg, cb;
		_color.u.color->getRGB(cr, cg, cb);
		r = cr * 0x101;
		g = cg * 0x101;
		b = cb * 0x101;
	} else if (!r && !g && !b && !run.ownColor) {
		// Black text takes the sprite's foreground colour
		// (Bad Milk's grey "skip intro")
		byte sr, sg, sb;
		if (g_director->_wm->_pixelformat.isCLUT8())
			g_director->_wm->getPaletteEntry(spriteColor, sr, sg, sb);
		else
			g_director->_wm->_pixelformat.colorToRGB(spriteColor, sr, sg, sb);
		r = sr * 0x101;
		g = sg * 0x101;
		b = sb * 0x101;
	}
}

// Text with MacText format codes, one per style run
Common::U32String TextXtraCastMember::getFormattedText(uint32 spriteColor) {
	firstRun();

	// Paragraphs that differ, or that MacText can't align as a whole
	const bool alignParagraphs = _parRuns.size() > 1 ||
		(_parRuns.size() == 1 && (alignmentCode(_parRuns[0].justification) == 3 ||
			_parRuns[0].lineSpace || _parRuns[0].spaceBefore || _parRuns[0].spaceAfter));
	uint par = 0;
	int x = 0;	// in the line, but for word wrap

	Common::U32String result;
	for (uint i = 0; i < _runs.size(); i++) {
		const TextXtra::StyleRun &run = _runs[i];
		uint32 start = MIN<uint32>(run.offset, _text.size());
		uint32 end = (i + 1 < _runs.size()) ? MIN<uint32>(_runs[i + 1].offset, _text.size()) : _text.size();
		if (i > 0 && start >= end)
			continue;

		uint16 r, g, b;
		getRunColor(run, spriteColor, r, g, b);

		byte slant = run.slant;
		if (!run.link.empty() && _useHypertextStyles)
			slant |= 4;
		const uint16 fontId = fontIdForName(_cast, run.fontName);
		Common::String format8(Common::String::format("\001\016%04x%02x%04x%04x%04x%04x",
			fontId, slant, run.fontSize, r, g, b));
		if (run.charSpacing)
			format8 += Common::String::format("\001\016k%04x", (uint16)run.charSpacing);
		const Common::U32String format(format8);
		result += format;
		Graphics::MacFontRun fontRun(g_director->_wm, fontId, slant, run.fontSize, r, g, b);
		fontRun.charSpacing = run.charSpacing;
		// MacText carries a link on to the next chunks until another one
		Common::String link = run.link.substr(0, 255);
		if (!link.empty() || (i > 0 && !_runs[i - 1].link.empty()))
			result += Common::U32String(Common::String::format("\001\016l%02x", link.size()) + link);
		while (alignParagraphs && par < _parRuns.size() && _parRuns[par].offset < end) {
			const uint32 offset = MAX<uint32>(start, _parRuns[par].offset);
			appendTabbed(result, start, offset, x, par ? &_parRuns[par - 1] : nullptr, format, fontRun);
			result += Common::U32String(Common::String::format("\001\016j%x%04x%04x%04x",
				alignmentCode(_parRuns[par].justification), _parRuns[par].lineSpace, _parRuns[par].spaceBefore, _parRuns[par].spaceAfter));
			if (offset == 0 || _text[offset - 1] == '\r' || _text[offset - 1] == '\n')
				x = 0;
			start = offset;
			par++;
		}
		if (start < end)
			appendTabbed(result, start, end, x, par ? &_parRuns[par - 1] : _parRuns.empty() ? nullptr : &_parRuns[0], format, fontRun);
	}
	return result;
}

bool TextXtraCastMember::getOwnBackColor(uint32 &color, Channel *channel) {
	load();
	if (channel && channel->_widget && channel->_widgetCastId == channel->_sprite->_castId)
		color = ((Graphics::MacText *)channel->_widget)->getBackgroundColor();	// see createWidget
	else
		color = g_director->_wm->findBestColor(_bkR >> 8, _bkG >> 8, _bkB >> 8);
	return true;
}

// The colour itself, or a similar one if there is text in that colour
uint32 TextXtraCastMember::getUnusedColor(uint32 color, uint32 spriteColor) {
	firstRun();
	Common::HashMap<uint32, bool> used;
	for (auto &run : _runs) {
		uint16 r, g, b;
		getRunColor(run, spriteColor, r, g, b);
		used[g_director->_wm->findBestColor(r >> 8, g >> 8, b >> 8)] = true;
	}

	const Graphics::PixelFormat &format = g_director->_wm->_pixelformat;
	uint32 unused = color;
	for (uint i = 0; i < 256 && used.contains(unused); i++) {
		if (format.isCLUT8()) {
			unused = 255 - i;
		} else {
			byte r, g, b;
			format.colorToRGB(color, r, g, b);
			unused = format.RGBToColor(r, g, b ^ i);
		}
	}
	return unused;
}

Graphics::MacText *TextXtraCastMember::layOut(int width, uint32 fgColor) {
	uint32 bgColor;
	getOwnBackColor(bgColor);

	Common::U32String text = getFormattedText(fgColor);
	const TextXtra::StyleRun &run = firstRun();
	Graphics::MacFont macFont(fontIdForName(_cast, run.fontName), run.fontSize, run.slant);
	Graphics::MacText *layout = new Graphics::MacText(text, g_director->_wm, &macFont, fgColor, bgColor, width, getAlign(), _fixedLineSpace);
	layout->setWrapAfterHyphens(true);
	return layout;
}

Graphics::MacWidget *TextXtraCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (!bbox.width() || !bbox.height())
		return nullptr;

	// The text is drawn on the member's own background (Egypt's black top
	// bar titles in copy ink); Background Transparent ink keys out that
	// colour, not the sprite's back colour, see getOwnBackColor (Egypt's
	// white chapter list on a white-backed sprite)
	uint32 fgColor = g_director->_wm->_colorBlack;
	uint32 bgColor;
	getOwnBackColor(bgColor);
	if (channel && channel->_sprite)
		fgColor = channel->_sprite->getForeColor();
	// Text in the colour of the background still shows when the ink leaves
	// the background out (white on white in Unwrap the Magic)
	if (channel && channel->_sprite && channel->_sprite->_ink != kInkTypeCopy)
		bgColor = getUnusedColor(bgColor, fgColor);

	Common::U32String text = getFormattedText(fgColor);
	const TextXtra::StyleRun &run = firstRun();
	Graphics::MacFont macFont(fontIdForName(_cast, run.fontName), run.fontSize, run.slant);
	Graphics::MacText *widget;
	TextXtra::ScrollingText *scrolling = nullptr;
	if (getScrollBarWidth())
		widget = scrolling = new TextXtra::ScrollingText(g_director->getCurrentWindow()->getMacWindow(), bbox, text, &macFont,
			fgColor, bgColor, _initialRect.width(), getAlign(), _fixedLineSpace);
	else
		widget = new Graphics::MacText(g_director->getCurrentWindow()->getMacWindow(),
			bbox.left, bbox.top, bbox.width(), bbox.height(), g_director->_wm, text, &macFont,
			fgColor, bgColor, _initialRect.width(), getAlign(), _fixedLineSpace);
	widget->setWrapAfterHyphens(true);
	if (scrolling)
		scrolling->_member = this;
	if (!isAdjusting() && _scrollTop) {
		// Shorter text leaves less to scroll
		_scrollTop = CLIP(_scrollTop, 0, getMaxScroll(widget));
		widget->setScrollPos(_scrollTop);
	}
	if (_editable || (channel && channel->_sprite && channel->_sprite->_editable)) {
		widget->setEditable(true);
		Graphics::MacWidget *activeWidget = g_director->_wm->getActiveWidget();
		if (!activeWidget || !activeWidget->isEditable())
			g_director->_wm->setActiveWidget(widget);
	}
	widget->draw();
	return widget;
}

void TextXtraCastMember::updateFromWidget(Graphics::MacWidget *widget, bool spriteEditable) {
	if (!widget || !(spriteEditable || _editable))
		return;

	Common::U32String content = ((Graphics::MacText *)widget)->getEditedString();
	for (uint i = 0; i < content.size(); i++) {
		if (content[i] == '\n')
			content.setChar('\r', i);
	}
	if (content == _text)
		return;

	// Not setModified(): the widget already shows the typed text
	TextXtra::StyleRun run = firstRun();
	_runs.clear();
	_runs.push_back(run);
	keepFirstParagraphRun();
	_text = content;
	_html.clear();
	_isChanged = true;
}

bool TextXtraCastMember::hasField(int field) {
	switch (field) {
	case kTheBoxType:
	case kTheColor:
	case kTheEditable:
	case kTheForeColor:
	case kThePageHeight:
	case kTheScrollTop:
	case kTheText:
	case kTheTextFont:
	case kTheTextSize:
	case kTheTextStyle:
		return true;
	default:
		break;
	}
	return CastMember::hasField(field);
}

static const char *const kSlantNames[] = {
	"bold", "italic", "underline", "outline", "shadow", "condense", "extend"
};

// In the order of TextXtra::BoxType. A #text member has no #limit: setting
// it is a script error in Director 8.
static const char *const kBoxTypeNames[] = { "adjust", "scroll", "fixed" };

static Datum slantToList(byte slant) {
	// D7 text members answer a list of symbols, [#plain] when unstyled
	Datum d;
	d.type = ARRAY;
	d.u.farr = new FArray;
	for (int i = 0; i < ARRAYSIZE(kSlantNames); i++) {
		if (slant & (1 << i)) {
			Datum s = Datum(Common::String(kSlantNames[i]));
			s.type = SYMBOL;
			d.u.farr->arr.push_back(s);
		}
	}
	if (d.u.farr->arr.empty()) {
		Datum s(Common::String("plain"));
		s.type = SYMBOL;
		d.u.farr->arr.push_back(s);
	}
	return d;
}

Datum TextXtraCastMember::getField(int field) {
	Datum d;

	switch (field) {
	case kTheCastType:
	case kTheType:
		d = Common::String("text");
		d.type = SYMBOL;
		break;
	case kTheBoxType: {
		load();
		const int type = TextXtra::getBoxType(_xtraData);
		d = Common::String(kBoxTypeNames[type >= 0 && type < ARRAYSIZE(kBoxTypeNames) ? type : 0]);
		d.type = SYMBOL;
		break;
	}
	case kTheColor:
		if (_color.type == COLORREF) {
			d = _color.clone();
		} else {
			const TextXtra::StyleRun &run = firstRun();
			d = Datum(ColorRef(run.r >> 8, run.g >> 8, run.b >> 8));
		}
		break;
	case kTheEditable:
		d = Datum(_editable ? 1 : 0);
		break;
	case kTheHeight:
	case kTheRect: {
		// Those of all the text, also when the box shows a part of it
		load();
		Common::Rect rect(_initialRect);
		if (!isAdjusting() && rect.width() > 0) {
			Graphics::MacText *text = layOut(rect.width(), g_director->_wm->_colorBlack);
			rect.setHeight(getFullHeight(text));
			delete text;
		}
		d = field == kTheRect ? Datum(rect) : Datum((int)rect.height());
		break;
	}
	case kThePageHeight:
		d = _initialRect.height();
		break;
	case kTheScrollTop:
		d = _scrollTop;
		break;
	case kTheText:
		load();
		d = _text.encode(Common::kUtf8);
		break;
	case kTheTextFont:
		d = firstRun().fontName;
		break;
	case kTheTextSize:
		d = firstRun().fontSize;
		break;
	case kTheForeColor:
		d = getChunkField(field, 0, 0);
		break;
	case kTheTextStyle:
		d = slantToList(firstRun().slant);
		break;
	default:
		d = CastMember::getField(field);
		break;
	}

	return d;
}

// Accepts a list of symbols ([#bold, #italic]) or a string ("bold,italic")
static byte parseSlant(const Datum &d) {
	Common::Array<Common::String> names;
	if (d.type == ARRAY) {
		for (auto &it : d.u.farr->arr)
			names.push_back(it.asString());
	} else {
		Common::String s = d.asString();
		Common::String cur;
		for (uint i = 0; i <= s.size(); i++) {
			if (i == s.size() || s[i] == ',' || s[i] == ' ') {
				if (!cur.empty())
					names.push_back(cur);
				cur.clear();
			} else if (s[i] != '#') {
				cur += s[i];
			}
		}
	}

	byte slant = 0;
	for (auto &name : names) {
		for (int i = 0; i < ARRAYSIZE(kSlantNames); i++)
			if (name.equalsIgnoreCase(kSlantNames[i]))
				slant |= (1 << i);
	}
	return slant;
}

void TextXtraCastMember::setField(int field, const Datum &d) {
	switch (field) {
	case kTheBoxType:
		load();
		for (int i = 0; i < ARRAYSIZE(kBoxTypeNames); i++) {
			if (!d.asString().equalsIgnoreCase(kBoxTypeNames[i]))
				continue;
			if (_xtraData.size() < 44)
				_xtraData.resize(76);
			WRITE_BE_UINT32(&_xtraData[4], i);
			setModified(true);
			return;
		}
		warning("TextXtraCastMember::setField(): Unknown boxType %s", d.asString(true).c_str());
		return;
	case kTheColor:
		if (d.type == COLORREF) {
			_color = d.clone();
		} else {
			// A plain number is a palette index
			_color = Datum(ColorRef(CLIP(d.asInt(), 0, 255)));
		}
		setModified(true);
		return;
	case kTheForeColor:
		// A palette index, for the whole text
		firstRun();
		_html.clear();
		setRunColor(Datum(ColorRef(CLIP(d.asInt(), 0, 255))), 0, _runs.size());
		return;
	case kTheWidth:
		// The text wraps again and the height follows it
		if (d.asInt() <= 0)
			return;
		load();
		_initialRect.setWidth(d.asInt());
		fitHeight();
		setModified(true);
		return;
	case kTheHeight:
		// Sets the box, not what the property reads. An adjusting member
		// ignores it (Director 8.0 for Windows).
		load();
		if (isAdjusting() || d.asInt() <= 0)
			return;
		_initialRect.setHeight(d.asInt());
		setModified(true);
		return;
	case kTheScrollTop: {
		// The low 16 bits count, and an adjusting box takes any number
		load();
		const int pos = (int16)d.asInt();
		if (isAdjusting()) {
			_scrollTop = d.asInt();
			return;
		}
		Graphics::MacText *text = layOut(_initialRect.width(), g_director->_wm->_colorBlack);
		const int last = getMaxScroll(text);
		delete text;
		setScrollTop(CLIP(pos, 0, last));
		return;
	}
	case kTheEditable:
		if (_editable != (d.asInt() != 0)) {
			_editable = !_editable;
			setModified(true);
		}
		return;
	case kTheText: {
		// The new text takes the style of the first character
		TextXtra::StyleRun run = firstRun();
		_runs.clear();
		_runs.push_back(run);
		keepFirstParagraphRun();
		_text = Common::U32String(d.asString(), Common::kUtf8);
		_html.clear();
		fitHeight();
		setModified(true);
		return;
	}
	case kTheBackColor: {
		// A palette index, the background of the whole member
		byte r, g, b;
		uint32 color = g_director->transformColor(d.asInt());
		if (g_director->_wm->_pixelformat.isCLUT8())
			g_director->_wm->getPaletteEntry(color, r, g, b);
		else
			g_director->_wm->_pixelformat.colorToRGB(color, r, g, b);
		_bkR = r * 0x101;
		_bkG = g * 0x101;
		_bkB = b * 0x101;
		setModified(true);
		return;
	}
	case kTheFileName: {
		// Linking an .htm file imports it, styles and hyperlinks. Other files
		// are plain text, with their line ends turned into returns.
		CastMember::setField(field, d);
		Common::String name = d.asString();
		Common::Path path = findPath(name);
		if (path.empty() && !name.contains('.'))
			path = findPath(name + ".htm");
		Common::File f;
		if (path.empty() || !f.open(path)) {
			warning("TextXtraCastMember::setField(): member %d: %s not found", _castId, name.c_str());
			g_lingo->_theResult = -43;
			return;
		}
		Common::String html = f.readString(0, f.size());
		debugC(3, kDebugLoading, "TextXtraCastMember: member %d: imported %s, %d bytes", _castId, name.c_str(), (int)f.size());
		Common::String start = html.substr(0, 256);
		start.trim();
		start.toLowercase();
		if (path.baseName().hasSuffixIgnoreCase(".htm") || path.baseName().hasSuffixIgnoreCase(".html") ||
				start.hasPrefix("<html") || start.hasPrefix("<!doctype html")) {
			setHtml(html);
		} else {
			Common::String text;
			for (uint i = 0; i < html.size(); i++) {
				if (html[i] != '\n')
					text += html[i];
				else if (i == 0 || html[i - 1] != '\r')
					text += '\r';
			}
			setField(kTheText, Datum(text.decode(g_director->getPlatformEncoding()).encode(Common::kUtf8)));
		}
		g_lingo->_theResult = 0;
		return;
	}
	case kTheTextFont:
	case kTheTextSize:
	case kTheTextStyle: {
		// Setting it on the member restyles the whole text
		firstRun();
		_html.clear();
		byte slant = (field == kTheTextStyle) ? parseSlant(d) : 0;
		for (auto &run : _runs) {
			if (field == kTheTextFont)
				run.fontName = d.asString();
			else if (field == kTheTextSize)
				run.fontSize = d.asInt();
			else
				run.slant = slant;
		}
		fitHeight();
		setModified(true);
		return;
	}
	default:
		break;
	}

	CastMember::setField(field, d);
}

// The number of the run that starts at a character, split off if need be
uint TextXtraCastMember::splitRunAt(uint32 offset) {
	for (uint i = 0; i < _runs.size(); i++) {
		if (_runs[i].offset == offset)
			return i;
		if (_runs[i].offset > offset) {
			TextXtra::StyleRun run = _runs[i - 1];
			run.offset = offset;
			_runs.insert_at(i, run);
			return i;
		}
	}
	TextXtra::StyleRun run = _runs.back();
	run.offset = offset;
	_runs.push_back(run);
	return _runs.size() - 1;
}

// Colour the runs from .. to - 1
void TextXtraCastMember::setRunColor(const Datum &color, uint from, uint to) {
	byte r, g, b;
	if (_color.type == COLORREF) {
		// The colour of the member so far becomes that of its runs
		_color.u.color->getRGB(r, g, b);
		for (auto &run : _runs) {
			run.r = r * 0x101;
			run.g = g * 0x101;
			run.b = b * 0x101;
			run.ownColor = true;
		}
		_color = Datum();
	}
	color.u.color->getRGB(r, g, b);
	for (uint i = from; i < to && i < _runs.size(); i++) {
		_runs[i].r = r * 0x101;
		_runs[i].g = g * 0x101;
		_runs[i].b = b * 0x101;
		_runs[i].ownColor = true;
	}
	setModified(true);
}

bool TextXtraCastMember::hasChunkField(int field) {
	switch (field) {
	case kTheColor:
	case kTheForeColor:
	case kTheTextFont:
	case kTheTextSize:
	case kTheTextStyle:
		return true;
	default:
		return false;
	}
}

// Answers the style of the first character
Datum TextXtraCastMember::getChunkField(int field, int start, int end) {
	firstRun();
	uint i = 0;
	while (i + 1 < _runs.size() && (int)_runs[i + 1].offset <= start)
		i++;
	const TextXtra::StyleRun &run = _runs[i];

	switch (field) {
	case kTheColor:
		if (_color.type == COLORREF)
			return _color.clone();
		return Datum(ColorRef(run.r >> 8, run.g >> 8, run.b >> 8));
	case kTheForeColor:
		if (_color.type == COLORREF)
			return Datum(_color.u.color->getPaletteIndex());
		return Datum(ColorRef(run.r >> 8, run.g >> 8, run.b >> 8).getPaletteIndex());
	case kTheTextFont:
		return Datum(run.fontName);
	case kTheTextSize:
		return Datum((int)run.fontSize);
	case kTheTextStyle:
		return slantToList(run.slant);
	default:
		return Datum();
	}
}

bool TextXtraCastMember::setChunkField(int field, int start, int end, const Datum &d) {
	firstRun();
	start = MAX(start, 0);
	end = MIN<int>(end, _text.size());
	if (!hasChunkField(field) || start >= end)
		return false;

	_html.clear();
	uint from = splitRunAt(start);
	uint to = ((uint32)end < _text.size()) ? splitRunAt(end) : _runs.size();

	if (field == kTheColor || field == kTheForeColor) {
		setRunColor(d.type == COLORREF ? d : Datum(ColorRef(CLIP(d.asInt(), 0, 255))), from, to);
		return true;
	}

	for (uint i = from; i < to; i++) {
		if (field == kTheTextFont)
			_runs[i].fontName = d.asString();
		else if (field == kTheTextSize)
			_runs[i].fontSize = d.asInt();
		else
			_runs[i].slant = parseSlant(d);
	}
	fitHeight();
	setModified(true);
	return true;
}

// HTML import and export, as the HTML property and linked .htm files do it
// (Egypt's encyclopaedia pages, written by Claris Home Page)

static const struct {
	const char *name;
	uint32 ch;
} kHtmlEntities[] = {
	{ "amp", '&' }, { "lt", '<' }, { "gt", '>' }, { "quot", '"' }, { "apos", '\'' },
	{ "nbsp", 0xa0 }, { "iexcl", 0xa1 }, { "cent", 0xa2 }, { "pound", 0xa3 }, { "sect", 0xa7 },
	{ "copy", 0xa9 }, { "laquo", 0xab }, { "reg", 0xae }, { "deg", 0xb0 }, { "middot", 0xb7 },
	{ "raquo", 0xbb }, { "iquest", 0xbf }, { "szlig", 0xdf },
	{ "agrave", 0xe0 }, { "aacute", 0xe1 }, { "acirc", 0xe2 }, { "atilde", 0xe3 }, { "auml", 0xe4 },
	{ "aring", 0xe5 }, { "aelig", 0xe6 }, { "ccedil", 0xe7 }, { "egrave", 0xe8 }, { "eacute", 0xe9 },
	{ "ecirc", 0xea }, { "euml", 0xeb }, { "igrave", 0xec }, { "iacute", 0xed }, { "icirc", 0xee },
	{ "iuml", 0xef }, { "ntilde", 0xf1 }, { "ograve", 0xf2 }, { "oacute", 0xf3 }, { "ocirc", 0xf4 },
	{ "otilde", 0xf5 }, { "ouml", 0xf6 }, { "oslash", 0xf8 }, { "ugrave", 0xf9 }, { "uacute", 0xfa },
	{ "ucirc", 0xfb }, { "uuml", 0xfc }, { "yacute", 0xfd }, { "yuml", 0xff },
	{ "ndash", 0x2013 }, { "mdash", 0x2014 }, { "lsquo", 0x2018 }, { "rsquo", 0x2019 },
	{ "ldquo", 0x201c }, { "rdquo", 0x201d }, { "hellip", 0x2026 }, { "trade", 0x2122 },
};

// &name; or &#NNN; at html[pos] ('&'); 0 when it is none
static uint32 decodeHtmlEntity(const Common::String &html, uint &pos) {
	uint end = pos + 1;
	while (end < html.size() && end - pos < 10 && html[end] != ';' && html[end] != '&' && html[end] != '<' && !Common::isSpace(html[end]))
		end++;
	if (end >= html.size() || html[end] != ';')
		return 0;
	Common::String name(html.c_str() + pos + 1, end - pos - 1);
	uint32 ch = 0;
	if (name.hasPrefix("#")) {
		if (name.size() > 1 && (name[1] == 'x' || name[1] == 'X'))
			ch = strtol(name.c_str() + 2, nullptr, 16);
		else
			ch = atoi(name.c_str() + 1);
		// Numbers below 256 are Windows characters (&#133; is the ellipsis)
		if (ch >= 0x80 && ch < 0xa0) {
			Common::U32String u = Common::String((char)ch).decode(Common::kWindows1252);
			ch = u.empty() ? 0 : u[0];
		}
	} else {
		for (auto &e : kHtmlEntities) {
			if (name.equals(e.name)) {
				ch = e.ch;
				break;
			}
			// &Eacute; is the capital of &eacute;
			if (e.ch >= 0xe0 && e.ch <= 0xfe && e.ch != 0xf7 && name.equalsIgnoreCase(e.name) && Common::isUpper(name[0])) {
				ch = e.ch - 0x20;
				break;
			}
		}
	}
	if (ch)
		pos = end + 1;
	return ch;
}

static bool parseHtmlColor(const Common::String &value, uint16 &r, uint16 &g, uint16 &b) {
	static const struct {
		const char *name;
		uint32 rgb;
	} kColors[] = {
		{ "black", 0x000000 }, { "white", 0xffffff }, { "red", 0xff0000 }, { "green", 0x008000 },
		{ "blue", 0x0000ff }, { "yellow", 0xffff00 }, { "gray", 0x808080 }, { "grey", 0x808080 },
		{ "silver", 0xc0c0c0 }, { "maroon", 0x800000 }, { "navy", 0x000080 }, { "purple", 0x800080 },
		{ "teal", 0x008080 }, { "olive", 0x808000 }, { "lime", 0x00ff00 }, { "aqua", 0x00ffff },
		{ "fuchsia", 0xff00ff },
	};
	Common::String v = value;
	v.trim();
	uint32 rgb = 0;
	bool found = false;
	for (auto &c : kColors) {
		if (v.equalsIgnoreCase(c.name)) {
			rgb = c.rgb;
			found = true;
		}
	}
	if (!found) {
		if (v.hasPrefix("#"))
			v.deleteChar(0);
		if (v.size() != 6)
			return false;
		char *end;
		rgb = strtoul(v.c_str(), &end, 16);
		if (*end)
			return false;
	}
	r = ((rgb >> 16) & 0xff) * 0x101;
	g = ((rgb >> 8) & 0xff) * 0x101;
	b = (rgb & 0xff) * 0x101;
	return true;
}

static const uint16 kHtmlFontSizes[] = { 9, 10, 12, 14, 18, 24, 36 };

static bool sameStyle(const TextXtra::StyleRun &a, const TextXtra::StyleRun &b) {
	return a.fontName == b.fontName && a.fontSize == b.fontSize && a.charSpacing == b.charSpacing && a.slant == b.slant &&
		a.r == b.r && a.g == b.g && a.b == b.b && a.link == b.link;
}

void TextXtraCastMember::setHtml(const Common::String &html) {
	load();

	Common::U32String text;
	Common::Array<TextXtra::StyleRun> runs;

	// Text outside any FONT tag is Times 12 black
	TextXtra::StyleRun cur;
	cur.fontName = "Times";
	cur.fontSize = 12;
	cur.bkR = _bkR;
	cur.bkG = _bkG;
	cur.bkB = _bkB;
	Common::Array<TextXtra::StyleRun> fontStack;
	int bold = 0, italic = 0, underline = 0;
	Common::String link;
	int skip = 0;	// inside TITLE, SCRIPT or STYLE

	auto emit = [&](uint32 ch) {
		TextXtra::StyleRun st = cur;
		st.slant = (bold ? 1 : 0) | (italic ? 2 : 0) | (underline ? 4 : 0);
		st.link = link;
		st.offset = text.size();
		if (runs.empty() || !sameStyle(runs.back(), st)) {
			if (!runs.empty() && runs.back().offset == text.size())
				runs.back() = st;
			else
				runs.push_back(st);
		}
		text += ch;
	};
	auto endsWith = [&](const char *tail) {
		uint n = strlen(tail);
		if (text.size() < n)
			return false;
		for (uint i = 0; i < n; i++)
			if (text[text.size() - n + i] != (uint32)tail[i])
				return false;
		return true;
	};

	uint pos = 0;
	while (pos < html.size()) {
		char c = html[pos];
		if (c == '<') {
			if (html.substr(pos, 4) == "<!--") {
				size_t end = html.find("-->", pos + 4);
				pos = (end == Common::String::npos) ? html.size() : end + 3;
				continue;
			}
			size_t end = html.findFirstOf('>', pos);
			if (end == Common::String::npos)
				break;
			Common::String tag(html.c_str() + pos + 1, end - pos - 1);
			pos = end + 1;

			// The name, then NAME=value attributes
			uint i = 0;
			bool closing = false;
			if (i < tag.size() && tag[i] == '/') {
				closing = true;
				i++;
			}
			Common::String name;
			while (i < tag.size() && !Common::isSpace(tag[i]) && tag[i] != '/')
				name += tag[i++];
			name.toLowercase();
			Common::HashMap<Common::String, Common::String, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> attrs;
			while (i < tag.size()) {
				while (i < tag.size() && (Common::isSpace(tag[i]) || tag[i] == '/'))
					i++;
				Common::String key;
				while (i < tag.size() && !Common::isSpace(tag[i]) && tag[i] != '=')
					key += tag[i++];
				while (i < tag.size() && Common::isSpace(tag[i]))
					i++;
				Common::String value;
				if (i < tag.size() && tag[i] == '=') {
					i++;
					while (i < tag.size() && Common::isSpace(tag[i]))
						i++;
					if (i < tag.size() && (tag[i] == '"' || tag[i] == '\'')) {
						char q = tag[i++];
						while (i < tag.size() && tag[i] != q)
							value += tag[i++];
						i++;
					} else {
						while (i < tag.size() && !Common::isSpace(tag[i]))
							value += tag[i++];
					}
				}
				if (!key.empty())
					attrs[key] = value;
			}

			if (name == "title" || name == "script" || name == "style") {
				skip = MAX(0, skip + (closing ? -1 : 1));
			} else if (name == "body" && !closing) {
				if (attrs.contains("bgcolor"))
					parseHtmlColor(attrs["bgcolor"], _bkR, _bkG, _bkB);
			} else if (name == "font") {
				if (closing) {
					if (!fontStack.empty()) {
						cur = fontStack.back();
						fontStack.pop_back();
					}
				} else {
					fontStack.push_back(cur);
					if (attrs.contains("face")) {
						Common::String face = attrs["face"];
						size_t comma = face.findFirstOf(',');
						if (comma != Common::String::npos)
							face = face.substr(0, comma);
						face.trim();
						if (!face.empty())
							cur.fontName = face;
					}
					if (attrs.contains("color"))
						parseHtmlColor(attrs["color"], cur.r, cur.g, cur.b);
					if (attrs.contains("size")) {
						Common::String v = attrs["size"];
						int size = atoi(v.c_str() + ((v.hasPrefix("+")) ? 1 : 0));
						if (v.hasPrefix("+") || v.hasPrefix("-"))
							size += 3;
						cur.fontSize = kHtmlFontSizes[CLIP(size, 1, 7) - 1];
					}
				}
			} else if (name == "b" || name == "strong") {
				bold = MAX(0, bold + (closing ? -1 : 1));
			} else if (name == "i" || name == "em") {
				italic = MAX(0, italic + (closing ? -1 : 1));
			} else if (name == "u") {
				underline = MAX(0, underline + (closing ? -1 : 1));
			} else if (name == "a") {
				if (closing)
					link.clear();
				else if (attrs.contains("href"))
					link = attrs["href"];
			} else if (name == "br") {
				emit('\r');
			} else if (name == "p" || name == "div" || (name.size() == 2 && name[0] == 'h' && Common::isDigit(name[1]))) {
				// A paragraph stands apart from the text before it
				if (!text.empty() && !endsWith("\r"))
					emit('\r');
				if (!closing && !text.empty() && !endsWith("\r\r"))
					emit('\r');
			}
			continue;
		}

		if (skip) {
			pos++;
			continue;
		}

		if (Common::isSpace(c)) {
			// Runs of white space, line ends included, make one space
			if (!text.empty() && !endsWith(" ") && !endsWith("\r"))
				emit(' ');
			pos++;
			continue;
		}

		uint32 ch = 0;
		if (c == '&')
			ch = decodeHtmlEntity(html, pos);
		if (!ch) {
			ch = (byte)c;
			pos++;
			if (ch >= 0x80) {
				// Raw bytes in the authoring machine's charset
				Common::U32String u = Common::String((char)ch).decode(_cast->getFileEncoding());
				ch = u.empty() ? ch : u[0];
			}
		}
		emit(ch);
	}

	// No empty lines after the last one
	while (!text.empty() && (text[text.size() - 1] == '\r' || text[text.size() - 1] == ' ')) {
		text.deleteLastChar();
		while (!runs.empty() && runs.back().offset >= text.size() && runs.size() > 1)
			runs.pop_back();
	}
	if (runs.empty()) {
		runs.push_back(cur);
		runs.back().offset = 0;
	}
	runs[0].offset = 0;

	_text = text;
	_runs = runs;
	keepFirstParagraphRun();
	_html = html;
	fitHeight();
	setModified(true);
}

static Common::String escapeHtml(const Common::U32String &text) {
	Common::String result;
	for (uint i = 0; i < text.size(); i++) {
		uint32 ch = text[i];
		switch (ch) {
		case '&':
			result += "&amp;";
			break;
		case '<':
			result += "&lt;";
			break;
		case '>':
			result += "&gt;";
			break;
		case '"':
			result += "&quot;";
			break;
		case '\r':
		case '\n':
			result += "<br>\n";
			break;
		default:
			if (ch < 0x80)
				result += (char)ch;
			else
				result += Common::String::format("&#%d;", ch);
			break;
		}
	}
	return result;
}

Common::String TextXtraCastMember::toHtml() {
	firstRun();
	Common::String result = Common::String::format("<html>\n<head>\n<title>Untitled</title>\n</head>\n<body bgcolor=\"#%02X%02X%02X\">\n",
		_bkR >> 8, _bkG >> 8, _bkB >> 8);
	for (uint i = 0; i < _runs.size(); i++) {
		const TextXtra::StyleRun &run = _runs[i];
		uint32 start = MIN<uint32>(run.offset, _text.size());
		uint32 end = (i + 1 < _runs.size()) ? MIN<uint32>(_runs[i + 1].offset, _text.size()) : _text.size();
		if (start >= end)
			continue;
		int size = 3;
		for (int s = 0; s < ARRAYSIZE(kHtmlFontSizes); s++)
			if (run.fontSize >= kHtmlFontSizes[s])
				size = s + 1;
		Common::String open = Common::String::format("<font face=\"%s\" size=%d color=\"#%02X%02X%02X\">",
			run.fontName.c_str(), size, run.r >> 8, run.g >> 8, run.b >> 8);
		Common::String close = "</font>";
		if (!run.link.empty()) {
			open = Common::String::format("<a href=\"%s\">", run.link.c_str()) + open;
			close += "</a>";
		}
		if (run.slant & 1) {
			open += "<b>";
			close = "</b>" + close;
		}
		if (run.slant & 2) {
			open += "<i>";
			close = "</i>" + close;
		}
		if (run.slant & 4) {
			open += "<u>";
			close = "</u>" + close;
		}
		result += open + escapeHtml(Common::U32String(_text.begin() + start, _text.begin() + end)) + close;
	}
	result += "\n</body>\n</html>\n";
	return result;
}

// T_CPOS01 (real D7): the left edge of the character on its line's
// baseline, like a field, but a character number outside the text gives
// the place after its last character. F13's Evil Genius moves its typing
// cursor with it.
bool TextXtraCastMember::getCharLoc(int charNum, Common::Point &loc) {
	load();
	Graphics::MacText *text = layOut(_initialRect.width(), g_director->_wm->_colorBlack);
	// Director 8: 0 and numbers past the text give its end, negative ones its start
	int index = charNum - 1;
	if (charNum < 0)
		index = 0;
	else if (charNum == 0 || index > (int)_text.size())
		index = _text.size();
	if (!text->getCharPos(index, loc)) {
		// A line end at the end of the text starts one more line, which
		// the layout has no row for
		int row = text->getLineCount() - 1;
		if (text->getCharPos(index - 1, loc))
			loc = Common::Point(0, loc.y + text->getTextHeight() - text->getLineTop(row));
		else
			loc = Common::Point(0, 0);
	}
	delete text;
	return true;
}

// Imported text resizes the member to all its lines, like an adjusting
// text box: Egypt pages a page through it 23 lines at a time
// Returns whether the height changed
bool TextXtraCastMember::updateHeight() {
	if (_initialRect.width() <= 0 || !isAdjusting())
		return false;
	Graphics::MacText *text = layOut(_initialRect.width(), g_director->_wm->_colorBlack);
	int height = getFullHeight(text);
	delete text;
	if (height <= 0 || height == _initialRect.height())
		return false;
	debugC(3, kDebugText, "TextXtraCastMember::updateHeight(): member %d is %d high, was %d", _castId, height, _initialRect.height());
	_initialRect.bottom = _initialRect.top + height;
	return true;
}

void TextXtraCastMember::fitHeight() {
	if (!updateHeight())
		return;
	// The sprites showing the member grow with it, see Sprite::usesMemberSize
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie ? movie->getScore() : nullptr;
	if (!score)
		return;
	for (auto &channel : score->_channels) {
		if (!channel || !channel->_sprite || channel->_sprite->_cast != this)
			continue;
		debugC(3, kDebugText, "  sprite %dx%d stretch %d, member %dx%d", channel->_sprite->_width, channel->_sprite->_height,
			channel->_sprite->_stretch, _initialRect.width(), _initialRect.height());
		channel->replaceWidget(CastMemberID(), true);
		channel->setNeedsDraw();
	}
}

Common::String TextXtraCastMember::getHyperlinkAt(Channel *channel, Common::Point pos) {
	Graphics::MacText *text = channel ? dynamic_cast<Graphics::MacText *>(channel->_widget) : nullptr;
	if (!text || !text->getDimensions().contains(pos))
		return Common::String();
	return text->getMouseLink(pos.x, pos.y).encode(Common::kUtf8);
}

bool TextXtraCastMember::hasProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("html") || propName.equalsIgnoreCase("useHypertextStyles") ||
		propName.equalsIgnoreCase("fixedLineSpace") || propName.equalsIgnoreCase("charSpacing") || propName.equalsIgnoreCase("bgColor") || CastMember::hasProp(propName);
}

Datum TextXtraCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("html")) {
		load();
		return Datum(_html.empty() ? toHtml() : _html);
	}
	if (propName.equalsIgnoreCase("useHypertextStyles"))
		return Datum(_useHypertextStyles ? 1 : 0);
	if (propName.equalsIgnoreCase("fixedLineSpace"))
		return Datum(_fixedLineSpace || _parRuns.empty() ? _fixedLineSpace : _parRuns[0].lineSpace);
	if (propName.equalsIgnoreCase("charSpacing"))
		return Datum((int)firstRun().charSpacing);
	if (propName.equalsIgnoreCase("bgColor")) {
		load();
		return Datum(ColorRef(_bkR >> 8, _bkG >> 8, _bkB >> 8));
	}
	return CastMember::getProp(propName);
}

void TextXtraCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("html")) {
		setHtml(value.asString());
		return;
	}
	if (propName.equalsIgnoreCase("useHypertextStyles")) {
		_useHypertextStyles = value.asInt() != 0;
		setModified(true);
		return;
	}
	if (propName.equalsIgnoreCase("bgColor")) {
		if (value.type != COLORREF) {
			setField(kTheBackColor, value);
			return;
		}
		load();
		byte r, g, b;
		value.u.color->getRGB(r, g, b);
		_bkR = r * 0x101;
		_bkG = g * 0x101;
		_bkB = b * 0x101;
		setModified(true);
		return;
	}
	if (propName.equalsIgnoreCase("charSpacing")) {
		firstRun();
		_html.clear();
		for (auto &run : _runs)
			run.charSpacing = value.asInt();
		fitHeight();
		setModified(true);
		return;
	}
	if (propName.equalsIgnoreCase("fixedLineSpace")) {
		_fixedLineSpace = MAX(0, value.asInt());
		for (auto &paragraph : _parRuns)
			paragraph.lineSpace = 0;
		fitHeight();
		setModified(true);
		return;
	}
	CastMember::setProp(propName, value, force);
}

Common::String TextXtraCastMember::formatInfo() {
	return Common::String::format("initialRect: %dx%d, text: \"%s\"",
		_initialRect.width(), _initialRect.height(), Common::toPrintable(_text.encode()).c_str());
}

bool TextXtraCastMember::canWriteCastData() {
	// The payload of an external member is never parsed
	return _cast->_version >= kFileVer700 && _xtraData.size() >= 44;
}

uint32 TextXtraCastMember::getCastDataSize() {
	// symbol length, symbol, payload length, payload (see XtraCastMember)
	return 4 + 4 + 4 + _xtraData.size();
}

void TextXtraCastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	Common::Array<byte> data = _xtraData;
	WRITE_BE_UINT32(&data[36], _initialRect.height());
	WRITE_BE_UINT32(&data[40], _initialRect.width());

	writeStream->writeUint32BE(4);
	writeStream->writeString("text");
	writeStream->writeUint32BE(data.size());
	writeStream->write(data.data(), data.size());
}

Common::Array<byte> TextXtraCastMember::encode() {
	firstRun();
	TextXtra::XMEDDocument doc;
	doc.text = _text.encode(_cast->getFileEncoding());
	doc.runs = _runs;
	doc.parRuns = _parRuns;
	doc.bkR = _bkR;
	doc.bkG = _bkG;
	doc.bkB = _bkB;
	if (_color.type == COLORREF) {
		byte r, g, b;
		_color.u.color->getRGB(r, g, b);
		for (auto &run : doc.runs) {
			run.r = r * 0x101;
			run.g = g * 0x101;
			run.b = b * 0x101;
		}
	}
	return TextXtra::encodeXMED(doc);
}

uint32 TextXtraCastMember::getXMEDResourceSize() {
	return encode().size();
}

void TextXtraCastMember::writeXMEDResource(Common::SeekableWriteStream *writeStream, uint32 offset) {
	Common::Array<byte> data = encode();
	writeStream->seek(offset);
	writeStream->writeUint32LE(MKTAG('X', 'M', 'E', 'D'));
	writeStream->writeUint32LE(data.size());
	writeStream->write(data.data(), data.size());
}

} // End of namespace Director
