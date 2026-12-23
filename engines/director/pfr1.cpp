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

/*
 * PFR1 fonts, as the Director 7 Font Xtra embeds them in font cast members.
 *
 * PFR1 is a variant of Bitstream's Portable Font Resource (PFR0, RFC 3073).
 * The headers, logical and physical fonts are laid out as in PFR0, but the
 * character table is packed, and glyph programs use a different encoding.
 * The decoder below follows the Font Xtra's own (Font Xtra.x32: outline
 * commands at 0x6a118134, points at 0x6a1187c4, control value lookup at
 * 0x6a11898c, simple glyphs at 0x6a117ad8, compound glyphs at 0x6a117f5a).
 *
 * Outlines are cubic, so they are converted to a TrueType font for FreeType.
 */

#include "common/array.h"
#include "common/memstream.h"
#include "common/str.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "director/pfr1.h"

namespace Director {

namespace {

struct PFRPoint {
	double x, y;
};

enum PFRSegType {
	kSegMove,
	kSegLine,
	kSegCurve
};

struct PFRSeg {
	PFRSegType type;
	PFRPoint p[3];	// line/move: p[0]; curve: control 1, control 2, end
};

typedef Common::Array<PFRSeg> PFRContour;

struct PFRChar {
	uint32 code;
	int width;
	uint32 gpsSize;
	uint32 gpsOffset;
};

class PFR1Decoder {
public:
	PFR1Decoder(const byte *data, uint32 size) : _data(data), _size(size), _error(false) {}

	bool parse();
	bool glyph(const PFRChar &c, Common::Array<PFRContour> &contours);

	Common::String _name;
	int _outlineRes = 0;
	int _metricsRes = 0;
	int _bbox[4] = { 0, 0, 0, 0 };
	int _ascent = 0;
	int _descent = 0;
	int _lineGap = 0;
	bool _fixedPitch = false;
	Common::Array<PFRChar> _chars;

private:
	// The glyph program: a stream of nibbles, high nibble first
	struct Nibbles {
		PFR1Decoder *dec;
		uint32 pos;	// in nibbles
		uint32 end;

		int nib() {
			byte b = dec->u8(pos >> 1);
			int v = (pos & 1) ? (b & 0x0f) : (b >> 4);
			pos++;
			return v;
		}
		int readByte() {
			int hi = nib();
			return (hi << 4) | nib();
		}
		int left() const { return (int)end - (int)pos; }
		void align() { pos = (pos + 1) & ~1; }
	};

	// The state of an outline program: current and previous point
	struct Outline {
		Nibbles *s;
		Common::Array<int> xs, ys;	// control values ("orus")
		int x = 0, y = 0, px = 0, py = 0;
	};

	byte u8(uint32 pos) {
		if (pos >= _size) {
			_error = true;
			return 0;
		}
		return _data[pos];
	}
	uint32 u16(uint32 pos) { return (u8(pos) << 8) | u8(pos + 1); }
	uint32 u24(uint32 pos) { return (u8(pos) << 16) | (u8(pos + 1) << 8) | u8(pos + 2); }
	int s16(uint32 pos) { return (int16)u16(pos); }

	static int signedByte(int v) { return (v & 0x80) ? v - 0x100 : v; }
	static int wrap16(int v) { return (int16)(uint16)v; }

	bool simpleGlyph(uint32 start, uint32 size, double xScale, double xOffset, double yScale, double yOffset, Common::Array<PFRContour> &contours);
	void outline(Outline &o, double xScale, double xOffset, double yScale, double yOffset, Common::Array<PFRContour> &contours);

	int orus(Outline &o, int axis, int step);
	int coord(Outline &o, int enc, int axis, int cur, bool &set);
	void point(Outline &o, int enc, int defX, int defY);
	int readLong(Nibbles &s);

	const byte *_data;
	uint32 _size;
	bool _error;
	uint32 _gpsOffset = 0;
};

bool PFR1Decoder::parse() {
	if (_size < 64 || memcmp(_data, "PFR1", 4) != 0)
		return false;

	uint32 logDir = u16(12);
	_gpsOffset = u24(35);

	// The first logical font, and the physical font it refers to
	uint32 logFont = u24(logDir + 4);
	uint32 p = logFont + 12 + 1;	// matrix, flags
	uint32 physSize = u16(p);
	uint32 phys = u24(p + 2);

	_outlineRes = u16(phys + 2);
	_metricsRes = u16(phys + 4);
	for (int i = 0; i < 4; i++)
		_bbox[i] = s16(phys + 6 + 2 * i);
	byte flags = u8(phys + 14);
	p = phys + 15;

	int stdAdvance = 0;
	if (!(flags & 0x04)) {
		stdAdvance = s16(p);
		p += 2;
		_fixedPitch = true;
	}
	if (flags & 0x80) {
		uint count = u8(p++);
		for (uint i = 0; i < count; i++)
			p += 2 + u8(p);
	}

	// Auxiliary data: records of size (which counts itself), type and data
	uint32 auxSize = u24(p);
	p += 3;
	uint32 auxEnd = p + auxSize;
	_ascent = _bbox[3];
	_descent = -_bbox[1];
	for (uint32 a = p; a + 4 <= auxEnd;) {
		uint32 len = u16(a);
		uint32 type = u16(a + 2);
		if (len < 4 || a + len > auxEnd)
			break;
		if (type == 1) {
			_name.clear();
			for (uint32 i = a + 4; i < a + len && u8(i); i++)
				_name += (char)u8(i);
		} else if (type == 2 && len >= 4 + 10 + 10) {
			// Ten bytes, then ascent, descent, their sum, an unknown
			// value and the line gap
			_ascent = s16(a + 14);
			_descent = s16(a + 16);
			_lineGap = s16(a + 22);
		}
		a += len;
	}
	p = auxEnd;

	uint32 blues = u8(p++);
	p += 2 * blues;
	p += 6;	// blue fuzz, blue scale, standard vertical and horizontal stems

	// The character table: each record changes the previous one
	uint32 numChars = u16(p);
	p += 2;
	int code = -1;
	int width = stdAdvance;
	uint32 gpsSize = 0, gpsOffset = 0;
	for (uint32 i = 0; i < numChars && !_error; i++) {
		byte f = u8(p++);
		uint32 next = gpsOffset + gpsSize;

		code++;
		switch (f & 3) {
		case 1: code += u8(p); p += 1; break;
		case 2: code += u16(p); p += 2; break;
		default: break;
		}
		switch ((f >> 2) & 3) {
		case 1: width += u8(p); p += 1; break;
		case 2: width -= u8(p); p += 1; break;
		case 3: width = s16(p); p += 2; break;
		default: break;
		}
		if (((f >> 4) & 3) == 3) {
			gpsSize = u16(p);
			p += 2;
		} else {
			gpsSize = u8(p) + 256 * ((f >> 4) & 3);
			p += 1;
		}
		switch ((f >> 6) & 3) {
		case 0: gpsOffset = next; break;
		case 1: gpsOffset = next + u8(p); p += 1; break;
		case 2: gpsOffset = u16(p); p += 2; break;
		default: gpsOffset = u24(p); p += 3; break;
		}

		PFRChar c;
		c.code = code;
		c.width = width;
		c.gpsSize = gpsSize;
		c.gpsOffset = gpsOffset;
		_chars.push_back(c);
	}

	// A fixed-width font can still store a width for each character, since
	// the ones it lacks have another. The letters and digits tell.
	int letterWidth = -1, numLetters = 0;
	bool sameWidth = true;
	for (auto &c : _chars) {
		if (c.code >= 128 || !Common::isAlnum(c.code))
			continue;
		if (numLetters++ == 0)
			letterWidth = c.width;
		sameWidth = sameWidth && c.width == letterWidth;
	}
	if (sameWidth && numLetters > 1)
		_fixedPitch = true;

	if (p > phys + physSize)
		_error = true;

	return !_error && _outlineRes >= 16 && _outlineRes <= 16384 && _metricsRes > 0 && !_chars.empty();
}

bool PFR1Decoder::glyph(const PFRChar &c, Common::Array<PFRContour> &contours) {
	_error = false;
	uint32 start = _gpsOffset + c.gpsOffset;
	byte f = u8(start);

	if (!(f & 0x80))
		return simpleGlyph(start, c.gpsSize, 1.0, 0.0, 1.0, 0.0, contours) && !_error;

	// A compound glyph: simple glyphs, each scaled and moved
	uint32 p = start + 1;
	if (f & 0x40) {
		uint count = u8(p++);
		for (uint i = 0; i < count; i++)
			p += u8(p) + 2;
	}

	int32 acc = c.gpsOffset;
	for (uint i = 0; i < (uint)(f & 0x3f) && !_error; i++) {
		byte fb = u8(p++);
		int formats[2] = { fb % 6, (fb / 6) % 6 };
		double scale[2], offset[2];
		for (int axis = 0; axis < 2; axis++) {
			int fmt = formats[axis];
			scale[axis] = 1.0;
			if (fmt == 3 || fmt == 4) {
				scale[axis] = u16(p) / 4096.0;
				p += 2;
			}
			// Format 5 maps through the control values in the Font Xtra
			// (0x6a118a3d). No font seen uses it, so it stays unscaled
			offset[axis] = 0;
			if (fmt == 1 || fmt == 3) {
				offset[axis] = signedByte(u8(p));
				p += 1;
			} else if (fmt == 2 || fmt == 4) {
				offset[axis] = s16(p);
				p += 2;
			}
		}

		uint32 size, off;
		int of = fb / 36;
		if (of <= 2) {
			if (of == 0) {
				size = u8(p);
				p += 1;
			} else if (of == 1) {
				size = u8(p) + 256;
				p += 1;
			} else {
				size = u16(p);
				p += 2;
			}
			acc -= size;
			off = acc;
		} else if (of == 3 || of == 4) {
			uint32 v = u24(p);
			p += 3;
			size = v >> 15;
			off = (of == 3) ? acc - (v & 0x7fff) : (v & 0x7fff);
		} else if (of == 5) {
			uint32 v = (u16(p) << 16) | u16(p + 2);
			p += 4;
			size = (v >> 23) & 0x1ff;
			off = v & 0x7fffff;
		} else {
			size = u16(p);
			off = u24(p + 2);
			p += 5;
		}

		uint32 sub = _gpsOffset + off;
		if (u8(sub) & 0x80)
			return false;
		if (!simpleGlyph(sub, size, scale[0], offset[0], scale[1], offset[1], contours))
			return false;
	}
	return !_error;
}

bool PFR1Decoder::simpleGlyph(uint32 start, uint32 size, double xScale, double xOffset, double yScale, double yOffset, Common::Array<PFRContour> &contours) {
	byte f = u8(start);
	uint32 p = start + 1;
	uint nx = 0, ny = 0;
	if ((f & 3) == 1) {
		nx = u8(p) & 0x0f;
		ny = u8(p) >> 4;
		p += 1;
	} else if ((f & 3) >= 2) {
		nx = u8(p);
		ny = u8(p + 1);
		p += 2;
	}

	Nibbles s;
	s.dec = this;
	s.pos = p * 2;
	s.end = (start + size) * 2;

	Outline o;
	o.s = &s;

	// Control values, x then y, each a running sum. After the first,
	// flag 0x40 gives each a "long" bit; the bits come four to a nibble
	int bits = 0, bitsLeft = 0;
	for (int axis = 0; axis < 2; axis++) {
		Common::Array<int> &vals = axis ? o.ys : o.xs;
		uint count = axis ? ny : nx;
		int sum = 0;
		for (uint i = 0; i < count; i++) {
			int isLong;
			if (i == 0) {
				isLong = (f >> (4 + axis)) & 1;
			} else if (f & 0x40) {
				if (!bitsLeft) {
					bits = s.nib();
					bitsLeft = 4;
				}
				isLong = bits & 1;
				bits >>= 1;
				bitsLeft--;
			} else {
				isLong = 0;
			}

			int v;
			if (!isLong) {
				v = s.readByte();
			} else if ((f & 3) == 3) {
				v = s.readByte() << 8;
				v = wrap16(v | s.readByte());
			} else {
				v = signedByte(s.readByte()) << 4;
				v |= s.nib();
			}
			sum += v;
			vals.push_back(sum);
		}
	}
	if ((f & 0x04) && !o.ys.empty())
		o.ys.insert_at(0, o.ys[0]);
	if (o.ys.size() & 1)
		o.ys.push_back(o.ys.back());

	s.align();
	if (f & 0x08) {
		uint count = u8(s.pos >> 1);
		s.pos += 2;
		for (uint i = 0; i < count; i++)
			s.pos += 2 * (u8(s.pos >> 1) + 2);
	}

	if (_error)
		return false;
	outline(o, xScale, xOffset, yScale, yOffset, contours);
	return !_error;
}

// Find the control value step places past the current coordinate, in the
// direction of travel when step is 0
int PFR1Decoder::orus(Outline &o, int axis, int step) {
	const Common::Array<int> &vals = axis ? o.ys : o.xs;
	int cur = axis ? o.y : o.x;
	int prev = axis ? o.py : o.px;
	int n = vals.size();

	if (step == 0) {
		if (prev < cur)
			step = 1;
		else if (prev > cur)
			step = -1;
		else
			return cur;
	}

	if (step < 0) {
		int i = n - 1;
		while (i >= 0 && cur <= vals[i])
			i--;
		if (i < 0)
			return cur;
		return vals[MAX(i + 1 + step, 0)];
	}

	for (int i = 0; i < n; i++) {
		if (cur < vals[i])
			return vals[MIN(i - 1 + step, n - 1)];
	}
	return cur;
}

// A 12-bit value, or a 20-bit one when the first 12 bits are small
int PFR1Decoder::readLong(Nibbles &s) {
	int v = signedByte(s.readByte()) << 4;
	v |= s.nib();
	if (v >= -128 && v < 128) {
		v = (v << 8) | s.readByte();
	}
	return v;
}

int PFR1Decoder::coord(Outline &o, int enc, int axis, int cur, bool &set) {
	set = true;
	switch (enc) {
	case 1:
		return cur + o.s->nib() - 8;
	case 2: {
		int b = signedByte(o.s->readByte());
		if (b >= -8 && b < 8)
			return orus(o, axis, b >= 0 ? b + 1 : b);
		return cur + b;
	}
	case 3:
		return wrap16(cur + readLong(*o.s));
	default:
		set = false;
		return cur;
	}
}

// Read a point: two bits of encoding for each axis, x first. Each axis
// read moves its coordinate to previous before setting the new one
void PFR1Decoder::point(Outline &o, int enc, int defX, int defY) {
	bool set;
	int v = coord(o, enc & 3, 0, o.x, set);
	o.px = o.x;
	o.x = set ? v : defX;
	v = coord(o, (enc >> 2) & 3, 1, o.y, set);
	o.py = o.y;
	o.y = set ? v : defY;
}

static const uint16 kCurveHV[16] = {
	0x451, 0x452, 0x461, 0x462, 0x491, 0x492, 0x4A1, 0x4A2,
	0x851, 0x852, 0x861, 0x862, 0x891, 0x892, 0x8A1, 0x8A2
};
static const uint16 kCurveVH[16] = {
	0x154, 0x158, 0x164, 0x168, 0x194, 0x198, 0x1A4, 0x1A8,
	0x254, 0x258, 0x264, 0x268, 0x294, 0x298, 0x2A4, 0x2A8
};
static const uint16 kCurveSmooth[16] = {
	0xFFF, 0x3AA, 0xCAA, 0xAA3, 0xAAC, 0xAAA, 0x2AA, 0x8AA,
	0xAA2, 0xAA8, 0x0AA, 0x555, 0x155, 0x455, 0x551, 0x554
};
static const byte kCurveA[8] = { 1, 2, 4, 5, 6, 8, 9, 10 };
static const byte kCurveB[4] = { 5, 6, 9, 10 };

enum CurvePath {
	kPathHV,
	kPathVH,
	kPathSmooth
};

void PFR1Decoder::outline(Outline &o, double xScale, double xOffset, double yScale, double yOffset, Common::Array<PFRContour> &contours) {
	Nibbles &s = *o.s;
	PFRContour *cur = nullptr;
	bool first = true;

	auto pt = [&](int x, int y) {
		PFRPoint r;
		r.x = x * xScale + xOffset;
		r.y = y * yScale + yOffset;
		return r;
	};
	auto addSeg = [&](PFRSegType type, PFRPoint a, PFRPoint b, PFRPoint c) {
		if (!cur) {
			// Drawing without a move: start at the origin
			contours.push_back(PFRContour());
			cur = &contours.back();
			PFRSeg m;
			m.type = kSegMove;
			m.p[0] = pt(0, 0);
			cur->push_back(m);
		}
		PFRSeg seg;
		seg.type = type;
		seg.p[0] = a;
		seg.p[1] = b;
		seg.p[2] = c;
		cur->push_back(seg);
	};

	while (s.left() >= 2 && !_error) {
		int c;
		if (first) {
			c = 6;	// a glyph starts with a move
			first = false;
		} else {
			c = s.nib();
		}

		int bx = o.x, by = o.y;
		if (c <= 4) {
			int nx = bx, ny = by;
			if (c == 0) {
				int n = s.nib();
				int step = (n & 4) ? (n & 7) - 8 : (n & 7) + 1;
				if (n & 8)
					ny = orus(o, 1, step);
				else
					nx = orus(o, 0, step);
			} else if (c == 1 || c == 2) {
				int v = signedByte(s.readByte());
				if (c == 1)
					nx = bx + v;
				else
					ny = by + v;
			} else {
				int v = readLong(s);
				if (c == 3)
					nx = wrap16(bx + v);
				else
					ny = wrap16(by + v);
			}
			o.px = bx;
			o.py = by;
			o.x = nx;
			o.y = ny;
			addSeg(kSegLine, pt(nx, ny), PFRPoint(), PFRPoint());
		} else if (c == 5 || c == 6) {
			point(o, s.nib(), bx, by);
			if (c == 6) {
				contours.push_back(PFRContour());
				cur = &contours.back();
				PFRSeg m;
				m.type = kSegMove;
				m.p[0] = pt(o.x, o.y);
				cur->push_back(m);
			} else {
				addSeg(kSegLine, pt(o.x, o.y), PFRPoint(), PFRPoint());
			}
		} else {
			int enc;
			CurvePath path;
			switch (c) {
			case 7:
				enc = 0x8A2;
				path = kPathHV;
				break;
			case 8:
				enc = 0x2A8;
				path = kPathVH;
				break;
			case 9:
				enc = kCurveHV[s.nib()];
				path = kPathHV;
				break;
			case 10:
				enc = kCurveVH[s.nib()];
				path = kPathVH;
				break;
			case 11: {
				int b = s.readByte();
				enc = (b & 3) + 4 * ((b & 0x3c) + 4 * (b & 0xc0));
				path = kPathHV;
				break;
			}
			case 12:
				enc = s.readByte() * 4;
				path = kPathVH;
				break;
			case 13:
				enc = kCurveSmooth[s.nib()];
				path = kPathSmooth;
				break;
			case 14: {
				int b = s.readByte();
				enc = kCurveA[b & 7] + 16 * (kCurveB[(b >> 3) & 3] + 16 * kCurveA[(b >> 5) & 7]);
				path = kPathSmooth;
				break;
			}
			default: {
				int n = s.nib();
				enc = (n << 8) | s.readByte();
				path = kPathSmooth;
				break;
			}
			}

			// Each default is worked out just before its point is read
			int c1x, c1y, c2x, c2y;
			if (path == kPathSmooth) {
				point(o, enc & 15, 2 * bx - o.px, 2 * by - o.py);
				c1x = o.x;
				c1y = o.y;
				point(o, (enc >> 4) & 15, c1x, c1y);
				c2x = o.x;
				c2y = o.y;
				point(o, (enc >> 8) & 15, c2x, c2y);
			} else if (path == kPathHV) {
				point(o, enc & 15, bx, by);
				c1x = o.x;
				c1y = o.y;
				point(o, (enc >> 4) & 15, orus(o, 0, 0), c1y);
				c2x = o.x;
				c2y = o.y;
				point(o, (enc >> 8) & 15, c2x, orus(o, 1, 0));
			} else {
				point(o, enc & 15, bx, by);
				c1x = o.x;
				c1y = o.y;
				point(o, (enc >> 4) & 15, c1x, orus(o, 1, 0));
				c2x = o.x;
				c2y = o.y;
				point(o, (enc >> 8) & 15, orus(o, 0, 0), c2y);
			}
			addSeg(kSegCurve, pt(c1x, c1y), pt(c2x, c2y), pt(o.x, o.y));
		}
	}
}

// TrueType output

struct TTPoint {
	int x, y;
	bool on;
};

class ByteBuffer : public Common::Array<byte> {
public:
	void u8(uint v) { push_back(v & 0xff); }
	void u16(uint v) { u8(v >> 8); u8(v); }
	void s16(int v) { u16((uint16)v); }
	void u32(uint32 v) { u16(v >> 16); u16(v & 0xffff); }
	void pad4() { while (size() & 3) u8(0); }
	void append(const Common::Array<byte> &other) { push_back(other); }
};

static void cubicToQuads(const PFRPoint &p0, const PFRPoint &c1, const PFRPoint &c2, const PFRPoint &p3, int depth, Common::Array<PFRPoint> &out) {
	double dx = p3.x - 3 * c2.x + 3 * c1.x - p0.x;
	double dy = p3.y - 3 * c2.y + 3 * c1.y - p0.y;
	// Distance between the cubic and the quadratic with the control point
	// below is at most sqrt(3)/36 of this
	double err = 0.0481125 * sqrt(dx * dx + dy * dy);
	if (err <= 0.5 || depth >= 8) {
		PFRPoint q;
		q.x = (3 * (c1.x + c2.x) - p0.x - p3.x) / 4;
		q.y = (3 * (c1.y + c2.y) - p0.y - p3.y) / 4;
		out.push_back(q);
		out.push_back(p3);
		return;
	}

	PFRPoint a, b, c, ab, bc, m;
	a.x = (p0.x + c1.x) / 2; a.y = (p0.y + c1.y) / 2;
	b.x = (c1.x + c2.x) / 2; b.y = (c1.y + c2.y) / 2;
	c.x = (c2.x + p3.x) / 2; c.y = (c2.y + p3.y) / 2;
	ab.x = (a.x + b.x) / 2; ab.y = (a.y + b.y) / 2;
	bc.x = (b.x + c.x) / 2; bc.y = (b.y + c.y) / 2;
	m.x = (ab.x + bc.x) / 2; m.y = (ab.y + bc.y) / 2;
	cubicToQuads(p0, a, ab, m, depth + 1, out);
	cubicToQuads(m, bc, c, p3, depth + 1, out);
}

static int roundCoord(double v) {
	return (int)floor(v + 0.5);
}

// One TrueType contour from a PFR one. PFR outer contours run
// anticlockwise and holes clockwise, the other way round from TrueType,
// so the points are reversed
static void convertContour(const PFRContour &contour, Common::Array<TTPoint> &out) {
	Common::Array<TTPoint> pts;
	PFRPoint last = { 0, 0 };
	auto add = [&](const PFRPoint &p, bool on) {
		TTPoint t;
		t.x = roundCoord(p.x);
		t.y = roundCoord(p.y);
		t.on = on;
		// Skip a repeated point on the curve
		if (on && !pts.empty() && pts.back().on && pts.back().x == t.x && pts.back().y == t.y)
			return;
		pts.push_back(t);
	};

	for (auto &seg : contour) {
		switch (seg.type) {
		case kSegMove:
		case kSegLine:
			add(seg.p[0], true);
			last = seg.p[0];
			break;
		case kSegCurve: {
			Common::Array<PFRPoint> quads;
			cubicToQuads(last, seg.p[0], seg.p[1], seg.p[2], 0, quads);
			for (uint i = 0; i < quads.size(); i += 2) {
				add(quads[i], false);
				add(quads[i + 1], true);
			}
			last = seg.p[2];
			break;
		}
		}
	}

	// Contours close themselves
	while (pts.size() > 1 && pts.back().on && pts.back().x == pts[0].x && pts.back().y == pts[0].y)
		pts.pop_back();
	if (pts.size() < 3)
		return;

	out.push_back(pts[0]);
	for (uint i = pts.size() - 1; i > 0; i--)
		out.push_back(pts[i]);
}

struct TTGlyph {
	ByteBuffer data;
	int xMin = 0, yMin = 0, xMax = 0, yMax = 0;
	int advance = 0;
	uint numPoints = 0, numContours = 0;
};

static void buildGlyph(const Common::Array<PFRContour> &contours, TTGlyph &g) {
	Common::Array<Common::Array<TTPoint> > tt;
	for (auto &c : contours) {
		Common::Array<TTPoint> pts;
		convertContour(c, pts);
		if (!pts.empty())
			tt.push_back(pts);
	}
	if (tt.empty())
		return;

	bool firstPoint = true;
	for (auto &c : tt) {
		for (auto &p : c) {
			if (firstPoint) {
				g.xMin = g.xMax = p.x;
				g.yMin = g.yMax = p.y;
				firstPoint = false;
			}
			g.xMin = MIN(g.xMin, p.x);
			g.xMax = MAX(g.xMax, p.x);
			g.yMin = MIN(g.yMin, p.y);
			g.yMax = MAX(g.yMax, p.y);
		}
		g.numPoints += c.size();
	}
	g.numContours = tt.size();

	ByteBuffer &d = g.data;
	d.s16(tt.size());
	d.s16(g.xMin);
	d.s16(g.yMin);
	d.s16(g.xMax);
	d.s16(g.yMax);
	uint end = 0;
	for (auto &c : tt) {
		end += c.size();
		d.u16(end - 1);
	}
	d.u16(0);	// no instructions
	for (auto &c : tt)
		for (auto &p : c)
			d.u8(p.on ? 1 : 0);
	int prev = 0;
	for (auto &c : tt)
		for (auto &p : c) {
			d.s16(p.x - prev);
			prev = p.x;
		}
	prev = 0;
	for (auto &c : tt)
		for (auto &p : c) {
			d.s16(p.y - prev);
			prev = p.y;
		}
	d.pad4();
}

static uint32 tableChecksum(const Common::Array<byte> &t) {
	uint32 sum = 0;
	for (uint i = 0; i < t.size(); i += 4) {
		uint32 v = 0;
		for (uint j = 0; j < 4; j++)
			v = (v << 8) | (i + j < t.size() ? t[i + j] : 0);
		sum += v;
	}
	return sum;
}

static void nameRecord(ByteBuffer &records, ByteBuffer &strings, uint id, const Common::String &s) {
	records.u16(3);	// Windows
	records.u16(1);	// Unicode BMP
	records.u16(0x409);
	records.u16(id);
	records.u16(s.size() * 2);
	records.u16(strings.size());
	for (uint i = 0; i < s.size(); i++)
		strings.u16((byte)s[i]);
}

} // End of anonymous namespace

Common::SeekableReadStream *convertPFR1ToTTF(const byte *data, uint32 size, Common::String &name) {
	PFR1Decoder pfr(data, size);
	if (!pfr.parse())
		return nullptr;
	name = pfr._name;

	// Glyph 0 is .notdef, then one glyph for each PFR character
	Common::Array<TTGlyph> glyphs;
	glyphs.resize(pfr._chars.size() + 1);
	glyphs[0].advance = pfr._outlineRes / 2;
	int bad = 0;
	for (uint i = 0; i < pfr._chars.size(); i++) {
		const PFRChar &c = pfr._chars[i];
		TTGlyph &g = glyphs[i + 1];
		g.advance = (int)((int64)c.width * pfr._outlineRes / pfr._metricsRes);
		Common::Array<PFRContour> contours;
		if (!pfr.glyph(c, contours)) {
			bad++;
			continue;
		}
		buildGlyph(contours, g);
	}
	if (bad)
		warning("convertPFR1ToTTF: '%s': %d of %d glyphs could not be read", name.c_str(), bad, pfr._chars.size());

	int xMin = 0, yMin = 0, xMax = 0, yMax = 0;
	int advanceMax = 0, minLsb = 0, minRsb = 0, maxExtent = 0;
	uint maxPoints = 0, maxContours = 0;
	bool any = false;
	for (auto &g : glyphs) {
		advanceMax = MAX(advanceMax, g.advance);
		if (!g.numContours)
			continue;
		if (!any) {
			xMin = g.xMin; yMin = g.yMin; xMax = g.xMax; yMax = g.yMax;
			minLsb = g.xMin;
			minRsb = g.advance - g.xMax;
			maxExtent = g.xMax;
			any = true;
		}
		xMin = MIN(xMin, g.xMin);
		yMin = MIN(yMin, g.yMin);
		xMax = MAX(xMax, g.xMax);
		yMax = MAX(yMax, g.yMax);
		minLsb = MIN(minLsb, g.xMin);
		minRsb = MIN(minRsb, g.advance - g.xMax);
		maxExtent = MAX(maxExtent, g.xMax);
		maxPoints = MAX(maxPoints, g.numPoints);
		maxContours = MAX(maxContours, g.numContours);
	}

	ByteBuffer glyf, loca;
	for (auto &g : glyphs) {
		loca.u32(glyf.size());
		glyf.append(g.data);
	}
	loca.u32(glyf.size());

	ByteBuffer hmtx;
	for (auto &g : glyphs) {
		hmtx.u16(MAX(g.advance, 0));
		hmtx.s16(g.numContours ? g.xMin : 0);
	}

	// cmap: a format 4 subtable for Unicode
	Common::Array<uint16> segStart, segEnd, segDelta;
	int prevCode = -2, prevGlyph = -2;
	for (uint i = 0; i < pfr._chars.size(); i++) {
		uint32 code = pfr._chars[i].code;
		int gid = i + 1;
		if (code >= 0xffff || (int)code <= prevCode)
			continue;
		if ((int)code == prevCode + 1 && gid == prevGlyph + 1) {
			segEnd.back() = code;
		} else {
			segStart.push_back(code);
			segEnd.push_back(code);
			segDelta.push_back((uint16)(gid - code));
		}
		prevCode = code;
		prevGlyph = gid;
	}
	segStart.push_back(0xffff);
	segEnd.push_back(0xffff);
	segDelta.push_back(1);

	uint segCount = segStart.size();
	uint searchRange = 1, entrySelector = 0;
	while (searchRange * 2 <= segCount) {
		searchRange *= 2;
		entrySelector++;
	}
	searchRange *= 2;

	ByteBuffer cmap;
	cmap.u16(0);	// version
	cmap.u16(1);	// one subtable
	cmap.u16(3);	// Windows
	cmap.u16(1);	// Unicode BMP
	cmap.u32(12);
	cmap.u16(4);
	cmap.u16(16 + 8 * segCount);
	cmap.u16(0);
	cmap.u16(segCount * 2);
	cmap.u16(searchRange);
	cmap.u16(entrySelector);
	cmap.u16(segCount * 2 - searchRange);
	for (auto v : segEnd)
		cmap.u16(v);
	cmap.u16(0);
	for (auto v : segStart)
		cmap.u16(v);
	for (auto v : segDelta)
		cmap.u16(v);
	for (uint i = 0; i < segCount; i++)
		cmap.u16(0);

	ByteBuffer head;
	head.u32(0x00010000);
	head.u32(0x00010000);
	head.u32(0);	// checksum adjustment
	head.u32(0x5F0F3CF5);
	head.u16(0x0001);	// baseline at y = 0
	head.u16(pfr._outlineRes);
	for (int i = 0; i < 4; i++)
		head.u32(0);	// created, modified
	head.s16(xMin);
	head.s16(yMin);
	head.s16(xMax);
	head.s16(yMax);
	head.u16(0);	// mac style
	head.u16(6);	// smallest readable size
	head.s16(2);
	head.s16(1);	// long loca offsets
	head.s16(0);

	double metricsScale = (double)pfr._outlineRes / pfr._metricsRes;
	ByteBuffer hhea;
	hhea.u32(0x00010000);
	hhea.s16(roundCoord(pfr._ascent * metricsScale));
	hhea.s16(-roundCoord(pfr._descent * metricsScale));
	hhea.s16(roundCoord(pfr._lineGap * metricsScale));
	hhea.u16(advanceMax);
	hhea.s16(minLsb);
	hhea.s16(minRsb);
	hhea.s16(maxExtent);
	hhea.s16(1);	// caret slope rise
	hhea.s16(0);
	hhea.s16(0);
	for (int i = 0; i < 4; i++)
		hhea.s16(0);
	hhea.s16(0);
	hhea.u16(glyphs.size());

	ByteBuffer maxp;
	maxp.u32(0x00010000);
	maxp.u16(glyphs.size());
	maxp.u16(maxPoints);
	maxp.u16(maxContours);
	maxp.u16(0);	// composite points
	maxp.u16(0);	// composite contours
	maxp.u16(2);	// zones
	for (int i = 0; i < 8; i++)
		maxp.u16(0);

	ByteBuffer post;
	post.u32(0x00030000);
	post.u32(0);	// italic angle
	post.s16(-pfr._outlineRes / 10);
	post.s16(pfr._outlineRes / 20);
	post.u32(pfr._fixedPitch ? 1 : 0);
	for (int i = 0; i < 4; i++)
		post.u32(0);

	Common::String family;
	for (uint i = 0; i < name.size(); i++)
		family += (name[i] >= 0x20 && name[i] < 0x7f) ? name[i] : '_';
	Common::String psName;
	for (uint i = 0; i < family.size(); i++)
		if (Common::isAlnum(family[i]))
			psName += family[i];
	if (psName.empty())
		psName = "PFRFont";
	ByteBuffer records, strings;
	nameRecord(records, strings, 1, family);
	nameRecord(records, strings, 2, "Regular");
	nameRecord(records, strings, 4, family);
	nameRecord(records, strings, 6, psName);
	ByteBuffer nameTable;
	nameTable.u16(0);
	nameTable.u16(4);
	nameTable.u16(6 + records.size());
	nameTable.append(records);
	nameTable.append(strings);

	struct Table {
		uint32 tag;
		const ByteBuffer *data;
	};
	// Sorted by tag
	const Table tables[] = {
		{ MKTAG('c', 'm', 'a', 'p'), &cmap },
		{ MKTAG('g', 'l', 'y', 'f'), &glyf },
		{ MKTAG('h', 'e', 'a', 'd'), &head },
		{ MKTAG('h', 'h', 'e', 'a'), &hhea },
		{ MKTAG('h', 'm', 't', 'x'), &hmtx },
		{ MKTAG('l', 'o', 'c', 'a'), &loca },
		{ MKTAG('m', 'a', 'x', 'p'), &maxp },
		{ MKTAG('n', 'a', 'm', 'e'), &nameTable },
		{ MKTAG('p', 'o', 's', 't'), &post },
	};
	const uint numTables = ARRAYSIZE(tables);

	uint tableSearch = 1, tableSelector = 0;
	while (tableSearch * 2 <= numTables) {
		tableSearch *= 2;
		tableSelector++;
	}

	ByteBuffer font;
	font.u32(0x00010000);
	font.u16(numTables);
	font.u16(tableSearch * 16);
	font.u16(tableSelector);
	font.u16(numTables * 16 - tableSearch * 16);
	uint32 offset = 12 + 16 * numTables;
	for (uint i = 0; i < numTables; i++) {
		font.u32(tables[i].tag);
		font.u32(tableChecksum(*tables[i].data));
		font.u32(offset);
		font.u32(tables[i].data->size());
		offset += (tables[i].data->size() + 3) & ~3;
	}
	for (uint i = 0; i < numTables; i++) {
		font.append(*tables[i].data);
		font.pad4();
	}

	byte *buf = (byte *)malloc(font.size());
	if (!buf)
		return nullptr;
	memcpy(buf, font.data(), font.size());
	return new Common::MemoryReadStream(buf, font.size(), DisposeAfterUse::YES);
}

} // End of namespace Director
