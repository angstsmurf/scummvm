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
	Common::Array<int32> parJustifications;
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
				doc.text = Common::String((const char *)ptr, len);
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
				// bk_color(4), char_width, point (16.16), 11 longs, time_stamp,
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
			// Fixed-size par_info records whose first field is the
			// justification; the paragraph runs say which one applies
			// (Sly Cooper's centred minigame scores use the second)
			if (!elements)
				break;
			uint32 perPar = w.unpackedSize() / elements;
			for (uint32 i = 0; i < elements && !w.atEnd(); i++) {
				uint32 acc = 0;
				bool first = true;
				while (acc < perPar && w.next(value, itemSize)) {
					if (first)
						parJustifications.push_back(value);
					first = false;
					acc += itemSize;
				}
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

	if (!parJustifications.empty()) {
		uint32 parInfo = parRunInfos.empty() ? 0 : parRunInfos[0];
		if (parInfo >= parJustifications.size())
			parInfo = 0;
		doc.justification = parJustifications[parInfo];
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
		styles.nums(0, 20);
		for (int s = 0; s < 32; s++)
			styles.num(s < 7 && (run.slant & (1 << s)) ? -1 : 0);

		fonts.fontName(run.fontName);
		fonts.fontName(Common::String());
	}
	styleRuns.writeRecord(res, kPaigeStyleRunKey, runs.size());

	PackWriter parRuns, pars;
	parRuns.nums(0, 2);
	parRuns.writeRecord(res, kPaigeParRunKey, 1);
	styles.writeRecord(res, kPaigeStyleInfoKey, runs.size());
	pars.num(doc.justification);
	pars.writeRecord(res, kPaigeParInfoKey, 1);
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
	_justification = source._justification;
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
			_justification = doc.justification;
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
	int id = fontMan->getFontIdByName(name);
	// getFontIdByName answers 1 for unknown names too
	if (id == 1 && !fontMan->getFontName(1).equalsIgnoreCase(name))
		id = fontMan->registerFontName(name);
	return id;
}

// Text with MacText format codes, one per style run
Common::U32String TextXtraCastMember::getFormattedText(uint32 spriteColor) {
	firstRun();

	byte sr, sg, sb;
	if (g_director->_wm->_pixelformat.isCLUT8())
		g_director->_wm->getPaletteEntry(spriteColor, sr, sg, sb);
	else
		g_director->_wm->_pixelformat.colorToRGB(spriteColor, sr, sg, sb);

	Common::U32String result;
	for (uint i = 0; i < _runs.size(); i++) {
		const TextXtra::StyleRun &run = _runs[i];
		uint32 start = MIN<uint32>(run.offset, _text.size());
		uint32 end = (i + 1 < _runs.size()) ? MIN<uint32>(_runs[i + 1].offset, _text.size()) : _text.size();
		if (i > 0 && start >= end)
			continue;

		uint16 r = run.r, g = run.g, b = run.b;
		if (_color.type == COLORREF) {
			// the color of member, set from Lingo, colours the whole text
			byte cr, cg, cb;
			_color.u.color->getRGB(cr, cg, cb);
			r = cr * 0x101;
			g = cg * 0x101;
			b = cb * 0x101;
		} else if (!r && !g && !b && !run.ownColor) {
			// Black text takes the sprite's foreground colour
			// (Bad Milk's grey "skip intro")
			r = sr * 0x101;
			g = sg * 0x101;
			b = sb * 0x101;
		}

		byte slant = run.slant;
		if (!run.link.empty() && _useHypertextStyles) {
			// Hypertext styles draw links blue and underlined
			r = g = 0;
			b = 0xffff;
			slant |= 4;
		}
		result += Common::U32String(Common::String::format("\001\016%04x%02x%04x%04x%04x%04x",
			fontIdForName(_cast, run.fontName), slant, run.fontSize, r, g, b));
		// MacText carries a link on to the next chunks until another one
		Common::String link = run.link.substr(0, 255);
		if (!link.empty() || (i > 0 && !_runs[i - 1].link.empty()))
			result += Common::U32String(Common::String::format("\001\016l%02x", link.size()) + link);
		if (start < end)
			result += Common::U32String(_text.begin() + start, _text.begin() + end);
	}
	return result;
}

bool TextXtraCastMember::getOwnBackColor(uint32 &color) {
	load();
	color = g_director->_wm->findBestColor(_bkR >> 8, _bkG >> 8, _bkB >> 8);
	return true;
}

Graphics::MacText *TextXtraCastMember::layOut(int width, uint32 fgColor) {
	uint32 bgColor;
	getOwnBackColor(bgColor);

	Graphics::TextAlign align = Graphics::kTextAlignLeft;
	switch (_justification) {
	case 1:
		align = Graphics::kTextAlignCenter;
		break;
	case 2:
	case 5:
		align = Graphics::kTextAlignRight;
		break;
	default:
		break;
	}

	Common::U32String text = getFormattedText(fgColor);
	const TextXtra::StyleRun &run = firstRun();
	Graphics::MacFont macFont(fontIdForName(_cast, run.fontName), run.fontSize, run.slant);
	return new Graphics::MacText(text, g_director->_wm, &macFont, fgColor, bgColor, width, align, _fixedLineSpace);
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

	Graphics::TextAlign align = Graphics::kTextAlignLeft;
	switch (_justification) {
	case 1:
		align = Graphics::kTextAlignCenter;
		break;
	case 2:
	case 5:
		align = Graphics::kTextAlignRight;
		break;
	default:
		break;
	}

	Common::U32String text = getFormattedText(fgColor);
	const TextXtra::StyleRun &run = firstRun();
	Graphics::MacFont macFont(fontIdForName(_cast, run.fontName), run.fontSize, run.slant);
	Graphics::MacText *widget = new Graphics::MacText(g_director->getCurrentWindow()->getMacWindow(),
			bbox.left, bbox.top, bbox.width(), bbox.height(), g_director->_wm, text, &macFont,
			fgColor, bgColor, _initialRect.width(), align, _fixedLineSpace);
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
	_text = content;
	_html.clear();
	_isChanged = true;
}

bool TextXtraCastMember::hasField(int field) {
	switch (field) {
	case kTheColor:
	case kTheEditable:
	case kTheForeColor:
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
		_text = Common::U32String(d.asString(), Common::kUtf8);
		_html.clear();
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
	return a.fontName == b.fontName && a.fontSize == b.fontSize && a.slant == b.slant &&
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
	int index = charNum - 1;
	if (index < 0 || index > (int)_text.size())
		index = _text.size();
	if (!text->getCharPos(index, loc))
		loc = Common::Point(0, 0);
	delete text;
	return true;
}

// Imported text resizes the member to all its lines, like an adjusting
// text box: Egypt pages a page through it 23 lines at a time
void TextXtraCastMember::fitHeight() {
	if (_initialRect.width() <= 0)
		return;
	Graphics::MacText *text = layOut(_initialRect.width(), g_director->_wm->_colorBlack);
	int height = text->getTextHeight();
	delete text;
	if (height <= 0 || height == _initialRect.height())
		return;
	_initialRect.bottom = _initialRect.top + height;
	debugC(3, kDebugText, "TextXtraCastMember::fitHeight(): member %d is %d high", _castId, height);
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
		propName.equalsIgnoreCase("fixedLineSpace") || CastMember::hasProp(propName);
}

Datum TextXtraCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("html")) {
		load();
		return Datum(_html.empty() ? toHtml() : _html);
	}
	if (propName.equalsIgnoreCase("useHypertextStyles"))
		return Datum(_useHypertextStyles ? 1 : 0);
	if (propName.equalsIgnoreCase("fixedLineSpace"))
		return Datum(_fixedLineSpace);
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
	if (propName.equalsIgnoreCase("fixedLineSpace")) {
		_fixedLineSpace = MAX(0, value.asInt());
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
	doc.justification = _justification;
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
