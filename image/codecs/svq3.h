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

#ifndef IMAGE_CODECS_SVQ3_H
#define IMAGE_CODECS_SVQ3_H

#include "common/scummsys.h"

#include "image/codecs/codec.h"

namespace Image {

/**
 * Sorenson Video 3 decoder.
 *
 * Used by QuickTime.
 */
class SVQ3Decoder : public Codec {
public:
	SVQ3Decoder(uint16 width, uint16 height, Common::SeekableReadStream *extraData);
	~SVQ3Decoder() override;

	const Graphics::Surface *decodeFrame(Common::SeekableReadStream &stream) override;
	Graphics::PixelFormat getPixelFormat() const override { return _pixelFormat; }
	bool setOutputPixelFormat(const Graphics::PixelFormat &format) override {
		if (format.bytesPerPixel != 2 && format.bytesPerPixel != 4)
			return false;
		_pixelFormat = format;
		return true;
	}

private:
	struct State;

	Graphics::PixelFormat _pixelFormat;
	Graphics::Surface *_surface;
	State *_s;
};

} // End of namespace Image

#endif
