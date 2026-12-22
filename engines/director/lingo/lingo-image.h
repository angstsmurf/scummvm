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

#ifndef DIRECTOR_LINGO_LINGO_IMAGE_H
#define DIRECTOR_LINGO_LINGO_IMAGE_H

#include "director/types.h"

namespace Director {

struct Datum;
struct Picture;
struct PictureReference;
class BitmapCastMember;

// The pixels behind an image object (D8), which is either on its own or the
// image of a bitmap member.
class LingoImage {
public:
	struct Pixel {
		byte c[3] = { 0, 0, 0 };
		byte a = 0xff;
	};

	LingoImage(const Datum &d);

	bool isValid() const { return _picture != nullptr; }
	int width() const;
	int height() const;
	bool contains(int x, int y) const { return x >= 0 && y >= 0 && x < width() && y < height(); }
	bool useAlpha() const;

	bool getProp(const Common::String &propName, Datum &result) const;
	bool setProp(const Common::String &propName, const Datum &value);

	// The number getPixel(x, y, #integer) gives
	uint32 getRaw(int x, int y) const;
	void setRaw(int x, int y, uint32 value);
	Pixel getPixel(int x, int y) const;
	void setPixel(int x, int y, const Pixel &pixel);
	// A colour object or a number as a raw value
	uint32 toRaw(const Datum &color, byte alpha) const;
	uint32 toRaw(const Pixel &pixel) const;
	// The palette entries copyPixels uses, by the upper 5 bits of the channels
	void buildInverseTable(Common::Array<byte> &table) const;
	bool equals(const LingoImage &other) const;

	void changed();		// to be called after changing pixels

	Datum duplicate() const;
	static Datum create(int width, int height, int depth, const CastMemberID &clut);

	Picture *_picture = nullptr;
	int _depth = 0;
	CastMemberID _clut;

private:
	PictureReference *_ref = nullptr;
	BitmapCastMember *_member = nullptr;
	const byte *_palette = nullptr;
	int _paletteColors = 0;
};

} // End of namespace Director

#endif
