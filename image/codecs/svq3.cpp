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

// Sorenson Video 3 Codec
// Based off FFmpeg's SVQ3 decoder (written by The FFmpeg Project,
// Copyright (c) 2003 The FFmpeg Project) and the H.264 prediction, half
// pel and third pel routines it uses

#include "image/codecs/svq3.h"
#include "image/codecs/svq3_crypt.h"

#include "common/compression/deflate.h"
#include "common/endian.h"
#include "common/stream.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "graphics/surface.h"
#include "graphics/yuv_to_rgb.h"

namespace Image {

namespace {

enum {
	kPictP = 0,
	kPictB = 1,
	kPictI = 2
};

enum {
	kMBSkip,
	kMBInter,
	kMBIntra4x4,
	kMBIntra16x16
};

enum {
	kFullPelMode  = 1,
	kHalfPelMode  = 2,
	kThirdPelMode = 3,
	kPredictMode  = 4
};

// Intra prediction modes
enum {
	kPredVert      = 0,
	kPredHor       = 1,
	kPredDC        = 2,
	kPredDownLeft  = 3,
	kPredDownRight = 4,
	kPredLeftDC    = 9,
	kPredTopDC     = 10,
	kPredDC128     = 11
};

enum {
	kPred8x8DC     = 0,
	kPred8x8Hor    = 1,
	kPred8x8Vert   = 2,
	kPred8x8Plane  = 3,
	kPred8x8LeftDC = 4,
	kPred8x8TopDC  = 5,
	kPred8x8DC128  = 6
};

const int kPartNotAvailable = -2;

// Position of each 4x4 luma block in the 8 entries wide caches
const byte kScan8[16] = {
	4 + 1 * 8, 5 + 1 * 8, 4 + 2 * 8, 5 + 2 * 8,
	6 + 1 * 8, 7 + 1 * 8, 6 + 2 * 8, 7 + 2 * 8,
	4 + 3 * 8, 5 + 3 * 8, 4 + 4 * 8, 5 + 4 * 8,
	6 + 3 * 8, 7 + 3 * 8, 6 + 4 * 8, 7 + 4 * 8
};

const byte kZigzagScan[16] = {
	0 + 0 * 4, 1 + 0 * 4, 0 + 1 * 4, 0 + 2 * 4,
	1 + 1 * 4, 2 + 0 * 4, 3 + 0 * 4, 2 + 1 * 4,
	1 + 2 * 4, 0 + 3 * 4, 1 + 3 * 4, 2 + 2 * 4,
	3 + 1 * 4, 3 + 2 * 4, 2 + 3 * 4, 3 + 3 * 4
};

// Dual scan, from an early H.264 draft
const byte kSVQ3Scan[16] = {
	0 + 0 * 4, 1 + 0 * 4, 2 + 0 * 4, 2 + 1 * 4,
	2 + 2 * 4, 3 + 0 * 4, 3 + 1 * 4, 3 + 2 * 4,
	0 + 1 * 4, 0 + 2 * 4, 1 + 1 * 4, 1 + 2 * 4,
	0 + 3 * 4, 1 + 3 * 4, 2 + 3 * 4, 3 + 3 * 4
};

const byte kChromaDCScan[4] = {
	0 * 16, 1 * 16, 2 * 16, 3 * 16
};

const byte kPred0[25][2] = {
	{ 0, 0 },
	{ 1, 0 }, { 0, 1 },
	{ 0, 2 }, { 1, 1 }, { 2, 0 },
	{ 3, 0 }, { 2, 1 }, { 1, 2 }, { 0, 3 },
	{ 0, 4 }, { 1, 3 }, { 2, 2 }, { 3, 1 }, { 4, 0 },
	{ 4, 1 }, { 3, 2 }, { 2, 3 }, { 1, 4 },
	{ 2, 4 }, { 3, 3 }, { 4, 2 },
	{ 4, 3 }, { 3, 4 },
	{ 4, 4 }
};

const int8 kPred1[6][6][5] = {
	{ { 2, -1, -1, -1, -1 }, { 2, 1, -1, -1, -1 }, { 1, 2, -1, -1, -1 },
	  { 2,  1, -1, -1, -1 }, { 1, 2, -1, -1, -1 }, { 1, 2, -1, -1, -1 } },
	{ { 0,  2, -1, -1, -1 }, { 0, 2,  1,  4,  3 }, { 0, 1,  2,  4,  3 },
	  { 0,  2,  1,  4,  3 }, { 2, 0,  1,  3,  4 }, { 0, 4,  2,  1,  3 } },
	{ { 2,  0, -1, -1, -1 }, { 2, 1,  0,  4,  3 }, { 1, 2,  4,  0,  3 },
	  { 2,  1,  0,  4,  3 }, { 2, 1,  4,  3,  0 }, { 1, 2,  4,  0,  3 } },
	{ { 2,  0, -1, -1, -1 }, { 2, 0,  1,  4,  3 }, { 1, 2,  0,  4,  3 },
	  { 2,  1,  0,  4,  3 }, { 2, 1,  3,  4,  0 }, { 2, 4,  1,  0,  3 } },
	{ { 0,  2, -1, -1, -1 }, { 0, 2,  1,  3,  4 }, { 1, 2,  3,  0,  4 },
	  { 2,  0,  1,  3,  4 }, { 2, 1,  3,  0,  4 }, { 2, 0,  4,  3,  1 } },
	{ { 0,  2, -1, -1, -1 }, { 0, 2,  4,  1,  3 }, { 1, 4,  2,  0,  3 },
	  { 4,  2,  0,  1,  3 }, { 2, 0,  1,  4,  3 }, { 4, 2,  1,  0,  3 } }
};

const struct {
	byte run;
	byte level;
} kDCTTables[2][16] = {
	{ { 0, 0 }, { 0, 1 }, { 1, 1 }, { 2, 1 }, { 0, 2 }, { 3, 1 }, { 4, 1 }, { 5, 1 },
	  { 0, 3 }, { 1, 2 }, { 2, 2 }, { 6, 1 }, { 7, 1 }, { 8, 1 }, { 9, 1 }, { 0, 4 } },
	{ { 0, 0 }, { 0, 1 }, { 1, 1 }, { 0, 2 }, { 2, 1 }, { 0, 3 }, { 0, 4 }, { 0, 5 },
	  { 3, 1 }, { 4, 1 }, { 1, 2 }, { 1, 3 }, { 0, 6 }, { 0, 7 }, { 0, 8 }, { 0, 9 } }
};

const uint32 kDequantCoeff[32] = {
	 3881,  4351,  4890,  5481,   6154,   6914,   7761,   8718,
	 9781, 10987, 12339, 13828,  15523,  17435,  19561,  21873,
	24552, 27656, 30847, 34870,  38807,  43747,  49103,  54683,
	61694, 68745, 77615, 89113, 100253, 109366, 126635, 141533
};

// The quantiser of the chroma planes for each luma quantiser
const byte kChromaQP[32] = {
	 0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15,
	16, 17, 17, 18, 19, 20, 20, 21, 22, 22, 23, 23, 24, 24, 25, 25
};

const byte kGolombToIntra4x4CBP[48] = {
	47, 31, 15, 0,  23, 27, 29, 30, 7,  11, 13, 14, 39, 43, 45, 46,
	16, 3,  5,  10, 12, 19, 21, 26, 28, 35, 37, 42, 44, 1,  2,  4,
	8,  17, 18, 20, 24, 6,  9,  22, 25, 32, 33, 34, 36, 40, 38, 41
};

const byte kGolombToInterCBP[48] = {
	0,  16, 1,  2,  4,  8,  32, 3,  5,  10, 12, 15, 47, 7,  11, 13,
	14, 6,  9,  31, 35, 37, 42, 44, 33, 34, 36, 40, 39, 43, 45, 46,
	17, 18, 20, 24, 19, 21, 26, 28, 23, 27, 29, 30, 22, 25, 38, 41
};

struct BitReader {
	const byte *_buf;
	int _size;
	int _pos;

	BitReader() : _buf(nullptr), _size(0), _pos(0) {}

	void init(const byte *buf, int bits) {
		_buf = buf;
		_size = bits;
		_pos = 0;
	}

	int left() const { return _size - _pos; }

	// The next 32 bits. The buffers are padded, and the bits after the
	// end read as zero
	uint32 peek() const {
		if (_pos < 0 || _pos >= _size)
			return 0;

		const byte *p = _buf + (_pos >> 3);
		const int shift = _pos & 7;
		uint32 v = READ_BE_UINT32(p);

		if (shift)
			v = (v << shift) | (p[4] >> (8 - shift));

		if (_size - _pos < 32)
			v &= 0xFFFFFFFF << (32 - (_size - _pos));

		return v;
	}

	uint getBit() {
		uint r = 0;
		if (_pos >= 0 && _pos < _size)
			r = (_buf[_pos >> 3] >> (7 - (_pos & 7))) & 1;
		_pos++;
		return r;
	}

	uint getBits(int n) {
		uint r = showBits(n);
		_pos += n;
		return r;
	}

	uint showBits(int n) const {
		return n ? peek() >> (32 - n) : 0;
	}

	void skip(int n) { _pos += n; }

	// Exp-Golomb code with the data bits interleaved with the prefix
	uint32 getUE() {
		uint32 ret = 1;

		while (left() > 0) {
			uint32 bits = peek();

			for (int used = 0; used < 32; used += 2) {
				if (bits & 0x80000000) {
					_pos += used + 1;
					return ret - 1;
				}

				ret = (ret << 1) | ((bits >> 30) & 1);
				bits <<= 2;

				if (ret & 0x80000000) {
					_pos += used + 2;
					return 0xFFFFFFFF;
				}
			}

			_pos += 32;
		}

		return ret - 1;
	}

	int getSE() {
		uint32 v = getUE();
		if (v >= 0x20000)
			return 0x10000; // invalid
		return (v & 1) ? (int)((v + 1) >> 1) : -(int)(v >> 1);
	}

	bool skip1Stop8DataBits() {
		if (left() <= 0)
			return false;

		while (getBit()) {
			skip(8);
			if (left() <= 0)
				return false;
		}

		return true;
	}
};

inline int midPred(int a, int b, int c) {
	if (a > b)
		SWAP(a, b);
	if (b > c)
		b = c;
	return MAX(a, b);
}

inline byte clipUint8(int v) {
	return (v & ~0xFF) ? (byte)((~v) >> 31) : (byte)v;
}

void lumaDCDequantIDCT(int16 *output, const int16 *input, int qp) {
	const uint qmul = kDequantCoeff[qp];
	const int stride = 16;
	int temp[16];
	static const byte xOffset[4] = { 0, 1 * stride, 4 * stride, 5 * stride };

	for (int i = 0; i < 4; i++) {
		const int z0 = 13 * (input[4 * i + 0] +      input[4 * i + 2]);
		const int z1 = 13 * (input[4 * i + 0] -      input[4 * i + 2]);
		const int z2 =  7 *  input[4 * i + 1] - 17 * input[4 * i + 3];
		const int z3 = 17 *  input[4 * i + 1] +  7 * input[4 * i + 3];

		temp[4 * i + 0] = z0 + z3;
		temp[4 * i + 1] = z1 + z2;
		temp[4 * i + 2] = z1 - z2;
		temp[4 * i + 3] = z0 - z3;
	}

	for (int i = 0; i < 4; i++) {
		const int offset = xOffset[i];
		const int z0 = 13 * (temp[4 * 0 + i] +      temp[4 * 2 + i]);
		const int z1 = 13 * (temp[4 * 0 + i] -      temp[4 * 2 + i]);
		const int z2 =  7 *  temp[4 * 1 + i] - 17 * temp[4 * 3 + i];
		const int z3 = 17 *  temp[4 * 1 + i] +  7 * temp[4 * 3 + i];

		output[stride *  0 + offset] = (int)((uint)(z0 + z3) * qmul + 0x80000) >> 20;
		output[stride *  2 + offset] = (int)((uint)(z1 + z2) * qmul + 0x80000) >> 20;
		output[stride *  8 + offset] = (int)((uint)(z1 - z2) * qmul + 0x80000) >> 20;
		output[stride * 10 + offset] = (int)((uint)(z0 - z3) * qmul + 0x80000) >> 20;
	}
}

void addIDCT(byte *dst, int16 *block, int stride, int qp, int dc) {
	const int qmul = kDequantCoeff[qp];

	if (dc) {
		dc = (int)(169u * (dc == 1 ? 1538u * (uint)block[0]
		                           : (uint)(qmul * (block[0] >> 3) / 2)));
		block[0] = 0;
	}

	for (int i = 0; i < 4; i++) {
		const int z0 = 13 * (block[0 + 4 * i] +      block[2 + 4 * i]);
		const int z1 = 13 * (block[0 + 4 * i] -      block[2 + 4 * i]);
		const int z2 =  7 *  block[1 + 4 * i] - 17 * block[3 + 4 * i];
		const int z3 = 17 *  block[1 + 4 * i] +  7 * block[3 + 4 * i];

		block[0 + 4 * i] = z0 + z3;
		block[1 + 4 * i] = z1 + z2;
		block[2 + 4 * i] = z1 - z2;
		block[3 + 4 * i] = z0 - z3;
	}

	for (int i = 0; i < 4; i++) {
		const uint z0 = 13 * (block[i + 4 * 0] +      block[i + 4 * 2]);
		const uint z1 = 13 * (block[i + 4 * 0] -      block[i + 4 * 2]);
		const uint z2 =  7 *  block[i + 4 * 1] - 17 * block[i + 4 * 3];
		const uint z3 = 17 *  block[i + 4 * 1] +  7 * block[i + 4 * 3];
		const uint rr = (uint)dc + 0x80000u;

		dst[i + stride * 0] = clipUint8(dst[i + stride * 0] + ((int)((z0 + z3) * qmul + rr) >> 20));
		dst[i + stride * 1] = clipUint8(dst[i + stride * 1] + ((int)((z1 + z2) * qmul + rr) >> 20));
		dst[i + stride * 2] = clipUint8(dst[i + stride * 2] + ((int)((z1 - z2) * qmul + rr) >> 20));
		dst[i + stride * 3] = clipUint8(dst[i + stride * 3] + ((int)((z0 - z3) * qmul + rr) >> 20));
	}

	memset(block, 0, 16 * sizeof(int16));
}

void chromaDCDequantIDCT(int16 *block, int qmul) {
	const int stride = 16 * 2;
	const int xStride = 16;

	uint a = block[stride * 0 + xStride * 0];
	uint b = block[stride * 0 + xStride * 1];
	uint c = block[stride * 1 + xStride * 0];
	uint d = block[stride * 1 + xStride * 1];

	uint e = a - b;
	a = a + b;
	b = c - d;
	c = c + d;

	block[stride * 0 + xStride * 0] = (int)((a + c) * qmul) >> 7;
	block[stride * 0 + xStride * 1] = (int)((e + b) * qmul) >> 7;
	block[stride * 1 + xStride * 0] = (int)((a - c) * qmul) >> 7;
	block[stride * 1 + xStride * 1] = (int)((e - b) * qmul) >> 7;
}

bool decodeBlock(BitReader &gb, int16 *block, int index, const int type) {
	static const byte *const scanPatterns[4] = {
		kZigzagScan, kZigzagScan, kSVQ3Scan, kChromaDCScan
	};

	const int intra = (3 * type) >> 2;
	const byte *const scan = scanPatterns[type];

	for (int limit = (16 >> intra); index < 16; index = limit, limit += 8) {
		uint32 vlc;

		for (; (vlc = gb.getUE()) != 0; index++) {
			if ((int32)vlc < 0)
				return false;

			const int sign = (vlc & 1) ? 0 : -1;
			int run, level;
			vlc = (vlc + 1) >> 1;

			if (type == 3) {
				if (vlc < 3) {
					run   = 0;
					level = vlc;
				} else if (vlc < 4) {
					run   = 1;
					level = 1;
				} else {
					run   = vlc & 0x3;
					level = ((vlc + 9) >> 2) - run;
				}
			} else {
				if (vlc < 16U) {
					run   = kDCTTables[intra][vlc].run;
					level = kDCTTables[intra][vlc].level;
				} else if (intra) {
					run   = vlc & 0x7;
					level = (vlc >> 3) + ((run == 0) ? 8 : ((run < 2) ? 2 : ((run < 5) ? 0 : -1)));
				} else {
					run   = vlc & 0xF;
					level = (vlc >> 4) + ((run == 0) ? 4 : ((run < 3) ? 2 : ((run < 10) ? 1 : 0)));
				}
			}

			if ((index += run) >= limit)
				return false;

			block[scan[index]] = (level ^ sign) - sign;
		}

		if (type != 2)
			break;
	}

	return true;
}

// 4x4 intra prediction

void pred4x4(int mode, byte *src, int stride) {
	uint32 v;

	switch (mode) {
	case kPredVert:
		for (int y = 0; y < 4; y++)
			memcpy(src + y * stride, src - stride, 4);
		return;
	case kPredHor:
		for (int y = 0; y < 4; y++)
			memset(src + y * stride, src[-1 + y * stride], 4);
		return;
	case kPredDC:
		v = (src[-stride] + src[1 - stride] + src[2 - stride] + src[3 - stride] +
		     src[-1 + 0 * stride] + src[-1 + 1 * stride] + src[-1 + 2 * stride] + src[-1 + 3 * stride] + 4) >> 3;
		break;
	case kPredLeftDC:
		v = (src[-1 + 0 * stride] + src[-1 + 1 * stride] + src[-1 + 2 * stride] + src[-1 + 3 * stride] + 2) >> 2;
		break;
	case kPredTopDC:
		v = (src[-stride] + src[1 - stride] + src[2 - stride] + src[3 - stride] + 2) >> 2;
		break;
	case kPredDownLeft: {
		// The SVQ3 variant uses the left edge instead of the top right one
		const uint t1 = src[1 - stride], t2 = src[2 - stride], t3 = src[3 - stride];
		const uint l1 = src[-1 + 1 * stride], l2 = src[-1 + 2 * stride], l3 = src[-1 + 3 * stride];

		src[0 + 0 * stride] = (l1 + t1) >> 1;
		src[1 + 0 * stride] =
		src[0 + 1 * stride] = (l2 + t2) >> 1;
		src[2 + 0 * stride] =
		src[1 + 1 * stride] =
		src[0 + 2 * stride] =
		src[3 + 0 * stride] =
		src[2 + 1 * stride] =
		src[1 + 2 * stride] =
		src[0 + 3 * stride] =
		src[3 + 1 * stride] =
		src[2 + 2 * stride] =
		src[1 + 3 * stride] =
		src[3 + 2 * stride] =
		src[2 + 3 * stride] =
		src[3 + 3 * stride] = (l3 + t3) >> 1;
		return;
	}
	case kPredDownRight: {
		const int lt = src[-1 - 1 * stride];
		const uint t0 = src[0 - stride], t1 = src[1 - stride], t2 = src[2 - stride], t3 = src[3 - stride];
		const uint l0 = src[-1 + 0 * stride], l1 = src[-1 + 1 * stride];
		const uint l2 = src[-1 + 2 * stride], l3 = src[-1 + 3 * stride];

		src[0 + 3 * stride] = (l3 + 2 * l2 + l1 + 2) >> 2;
		src[0 + 2 * stride] =
		src[1 + 3 * stride] = (l2 + 2 * l1 + l0 + 2) >> 2;
		src[0 + 1 * stride] =
		src[1 + 2 * stride] =
		src[2 + 3 * stride] = (l1 + 2 * l0 + lt + 2) >> 2;
		src[0 + 0 * stride] =
		src[1 + 1 * stride] =
		src[2 + 2 * stride] =
		src[3 + 3 * stride] = (l0 + 2 * lt + t0 + 2) >> 2;
		src[1 + 0 * stride] =
		src[2 + 1 * stride] =
		src[3 + 2 * stride] = (lt + 2 * t0 + t1 + 2) >> 2;
		src[2 + 0 * stride] =
		src[3 + 1 * stride] = (t0 + 2 * t1 + t2 + 2) >> 2;
		src[3 + 0 * stride] = (t1 + 2 * t2 + t3 + 2) >> 2;
		return;
	}
	case kPredDC128:
	default:
		v = 128;
		break;
	}

	for (int y = 0; y < 4; y++)
		memset(src + y * stride, v, 4);
}

void pred16x16(int mode, byte *src, int stride) {
	int dc = 0;

	switch (mode) {
	case kPred8x8Vert:
		for (int y = 0; y < 16; y++)
			memcpy(src + y * stride, src - stride, 16);
		return;
	case kPred8x8Hor:
		for (int y = 0; y < 16; y++)
			memset(src + y * stride, src[-1 + y * stride], 16);
		return;
	case kPred8x8Plane: {
		const byte *const src0 = src + 7 - stride;
		const byte *src1 = src + 8 * stride - 1;
		const byte *src2 = src1 - 2 * stride;
		int h = src0[1] - src0[-1];
		int v = src1[0] - src2[0];

		for (int k = 2; k <= 8; ++k) {
			src1 += stride;
			src2 -= stride;
			h += k * (src0[k] - src0[-k]);
			v += k * (src1[0] - src2[0]);
		}

		h = (5 * (h / 4)) / 16;
		v = (5 * (v / 4)) / 16;

		// The two gradients are swapped in SVQ3
		SWAP(h, v);

		int a = 16 * (src1[0] + src2[16] + 1) - 7 * (v + h);

		for (int j = 16; j > 0; --j) {
			int b = a;
			a += v;

			for (int i = 0; i < 16; i++) {
				src[i] = clipUint8(b >> 5);
				b += h;
			}

			src += stride;
		}
		return;
	}
	case kPred8x8DC:
		for (int i = 0; i < 16; i++)
			dc += src[-1 + i * stride] + src[i - stride];
		dc = (dc + 16) >> 5;
		break;
	case kPred8x8LeftDC:
		for (int i = 0; i < 16; i++)
			dc += src[-1 + i * stride];
		dc = (dc + 8) >> 4;
		break;
	case kPred8x8TopDC:
		for (int i = 0; i < 16; i++)
			dc += src[i - stride];
		dc = (dc + 8) >> 4;
		break;
	case kPred8x8DC128:
	default:
		dc = 128;
		break;
	}

	for (int y = 0; y < 16; y++)
		memset(src + y * stride, dc, 16);
}

// Chroma prediction: only the DC modes are used
void pred8x8(int mode, byte *src, int stride) {
	int dc0 = 0, dc1 = 0, dc2 = 0;
	int q[4];

	switch (mode) {
	case kPred8x8DC:
		for (int i = 0; i < 4; i++) {
			dc0 += src[-1 + i * stride] + src[i - stride];
			dc1 += src[4 + i - stride];
			dc2 += src[-1 + (i + 4) * stride];
		}
		q[0] = (dc0 + 4) >> 3;
		q[1] = (dc1 + 2) >> 2;
		q[2] = (dc2 + 2) >> 2;
		q[3] = (dc1 + dc2 + 4) >> 3;
		break;
	case kPred8x8LeftDC:
		for (int i = 0; i < 4; i++) {
			dc0 += src[-1 + i * stride];
			dc2 += src[-1 + (i + 4) * stride];
		}
		q[0] = q[1] = (dc0 + 2) >> 2;
		q[2] = q[3] = (dc2 + 2) >> 2;
		break;
	case kPred8x8TopDC:
		for (int i = 0; i < 4; i++) {
			dc0 += src[i - stride];
			dc1 += src[4 + i - stride];
		}
		q[0] = q[2] = (dc0 + 2) >> 2;
		q[1] = q[3] = (dc1 + 2) >> 2;
		break;
	default:
		q[0] = q[1] = q[2] = q[3] = 128;
		break;
	}

	for (int y = 0; y < 8; y++) {
		memset(src + y * stride,     q[(y >> 2) * 2],     4);
		memset(src + y * stride + 4, q[(y >> 2) * 2 + 1], 4);
	}
}

// Check if the top and left blocks are available and change the DC mode
// so it only uses the available ones
int checkIntraPredMode(uint topAvailable, uint leftAvailable, int mode) {
	static const int8 top[4]  = { kPred8x8LeftDC, 1, -1, -1 };
	static const int8 left[5] = { kPred8x8TopDC, -1, 2, -1, kPred8x8DC128 };

	if (mode < 0 || mode > 3)
		return -1;

	if (!(topAvailable & 0x8000)) {
		mode = top[mode];
		if (mode < 0)
			return -1;
	}

	if ((leftAvailable & 0x8080) != 0x8080) {
		mode = left[mode];
		if (mode < 0)
			return -1;
	}

	return mode;
}

void checkIntra4x4PredMode(int8 *predModeCache, uint topAvailable, uint leftAvailable) {
	static const int8 top[12] = {
		-1, 0, kPredLeftDC, -1, -1, -1, -1, -1, 0, 0, 0, 0
	};
	static const int8 left[12] = {
		0, -1, kPredTopDC, 0, -1, -1, -1, 0, -1, kPredDC128, 0, 0
	};

	if (!(topAvailable & 0x8000)) {
		for (int i = 0; i < 4; i++) {
			int status = top[predModeCache[kScan8[0] + i]];
			if (status < 0)
				return;
			else if (status)
				predModeCache[kScan8[0] + i] = status;
		}
	}

	if ((leftAvailable & 0x8888) != 0x8888) {
		static const int mask[4] = { 0x8000, 0x2000, 0x80, 0x20 };

		for (int i = 0; i < 4; i++) {
			if (!(leftAvailable & mask[i])) {
				int status = left[predModeCache[kScan8[0] + 8 * i]];
				if (status < 0)
					return;
				else if (status)
					predModeCache[kScan8[0] + 8 * i] = status;
			}
		}
	}
}

// Motion compensation

#define MC_LOOP(EXPR) \
	for (int y = 0; y < h; y++) { \
		for (int x = 0; x < w; x++) { \
			const int v = (EXPR); \
			dst[x] = avg ? ((dst[x] + v + 1) >> 1) : v; \
		} \
		src += ss; \
		dst += ds; \
	}

void mcHalfPel(byte *dst, int ds, const byte *src, int ss, int w, int h, int dxy, bool avg) {
	switch (dxy) {
	case 0:
		if (!avg) {
			for (int y = 0; y < h; y++)
				memcpy(dst + y * ds, src + y * ss, w);
			return;
		}
		MC_LOOP(src[x])
		break;
	case 1:
		MC_LOOP((src[x] + src[x + 1] + 1) >> 1)
		break;
	case 2:
		MC_LOOP((src[x] + src[x + ss] + 1) >> 1)
		break;
	default:
		MC_LOOP((src[x] + src[x + 1] + src[x + ss] + src[x + ss + 1] + 2) >> 2)
		break;
	}
}

void mcThirdPel(byte *dst, int ds, const byte *src, int ss, int w, int h, int dxy, bool avg) {
	switch (dxy) {
	case 0:
		mcHalfPel(dst, ds, src, ss, w, h, 0, avg);
		break;
	case 1:
		MC_LOOP(((2 * src[x] + src[x + 1] + 1) * 683) >> 11)
		break;
	case 2:
		MC_LOOP(((src[x] + 2 * src[x + 1] + 1) * 683) >> 11)
		break;
	case 4:
		MC_LOOP(((2 * src[x] + src[x + ss] + 1) * 683) >> 11)
		break;
	case 5:
		MC_LOOP(((4 * src[x] + 3 * src[x + 1] + 3 * src[x + ss] + 2 * src[x + ss + 1] + 6) * 2731) >> 15)
		break;
	case 6:
		MC_LOOP(((3 * src[x] + 4 * src[x + 1] + 2 * src[x + ss] + 3 * src[x + ss + 1] + 6) * 2731) >> 15)
		break;
	case 8:
		MC_LOOP(((src[x] + 2 * src[x + ss] + 1) * 683) >> 11)
		break;
	case 9:
		MC_LOOP(((3 * src[x] + 2 * src[x + 1] + 4 * src[x + ss] + 3 * src[x + ss + 1] + 6) * 2731) >> 15)
		break;
	case 10:
		MC_LOOP(((2 * src[x] + 3 * src[x + 1] + 3 * src[x + ss] + 4 * src[x + ss + 1] + 6) * 2731) >> 15)
		break;
	default:
		break;
	}
}

#undef MC_LOOP

uint16 crc16CCITT(const byte *data, uint32 size) {
	uint16 crc = 0;

	while (size--) {
		crc ^= *data++ << 8;
		for (int i = 0; i < 8; i++)
			crc = (crc & 0x8000) ? ((crc << 1) ^ 0x1021) : (crc << 1);
	}

	return crc;
}

} // End of anonymous namespace

struct SVQ3Decoder::State {
	struct Frame {
		byte *buf[3];
		byte *data[3];
		int16 (*motionValBuf[2])[2];
		int16 (*motionVal[2])[2];
		int32 *mbType;
		bool valid;
	};

	enum {
		kEmuStride = 32
	};

	State(uint16 w, uint16 h, Common::SeekableReadStream *extraData);
	~State();

	bool decode(Common::SeekableReadStream &stream);
	const Frame *getOutput() const { return _output; }

	int _width, _height;
	int _mbWidth, _mbHeight, _mbStride, _mbNum, _bStride;
	int _hEdgePos, _vEdgePos;
	int _linesize, _uvLinesize;

private:
	int br(int mbXY) const { return 8 * (mbXY % (2 * _mbStride)); }

	bool decryptSlice(uint32 sliceLength);
	bool decodeSliceHeader();
	bool decodeMB(uint mbType);
	void hlDecodeMB();
	void predMotion(int n, int partWidth, int list, int ref, int &mx, int &my) const;
	void mcDirPart(int x, int y, int width, int height, int mx, int my, int dxy, bool thirdPel, int dir, bool avg);
	bool mcDir(int size, int mode, int dir, bool avg);
	void blankFrame(Frame *pic);

	Frame _frames[3];
	Frame *_curPic, *_nextPic, *_lastPic;
	const Frame *_output;

	BitReader _gb, _gbSlice;
	byte *_packet;
	uint32 _packetSize;
	byte *_sliceBuf;
	uint32 _sliceBufSize;

	bool _halfPelFlag, _thirdPelFlag, _lowDelay, _hasWatermark;
	uint32 _watermarkKey;
	SVQ3Cipher *_cipher;
	bool _warnedMediaKey;

	int _pictType, _sliceType;
	int _sliceNum, _qscale, _cbp;
	bool _adaptiveQuant;
	int _frameNum, _frameNumOffset, _prevFrameNumOffset, _prevFrameNum;

	int _mbX, _mbY, _mbXY;
	int _mbClass;

	int _chromaPredMode, _intra16x16PredMode;
	int8 _intra4x4PredModeCache[5 * 8];
	int8 *_intra4x4PredMode;

	uint _topSamplesAvailable, _leftSamplesAvailable;

	byte _emuBuffer[kEmuStride * 18];

	int16 _mvCache[2][5 * 8][2];
	int8 _refCache[2][5 * 8];
	int16 _mb[16 * 48];
	int16 _mbLumaDC[16];
	byte _nonZeroCount[48];
};

SVQ3Decoder::State::State(uint16 w, uint16 h, Common::SeekableReadStream *extraData) {
	_width = w;
	_height = h;
	_halfPelFlag = true;
	_thirdPelFlag = true;
	_lowDelay = false;
	_hasWatermark = false;
	_watermarkKey = 0;
	_cipher = nullptr;
	_warnedMediaKey = false;
	_packet = nullptr;
	_packetSize = 0;
	_sliceBuf = nullptr;
	_sliceBufSize = 0;
	_output = nullptr;
	_pictType = _sliceType = kPictI;
	_sliceNum = _qscale = _cbp = 0;
	_adaptiveQuant = false;
	_frameNum = _frameNumOffset = _prevFrameNumOffset = _prevFrameNum = 0;
	_mbX = _mbY = _mbXY = 0;
	_mbClass = kMBSkip;
	_chromaPredMode = _intra16x16PredMode = 0;
	_topSamplesAvailable = _leftSamplesAvailable = 0;

	memset(_intra4x4PredModeCache, 0, sizeof(_intra4x4PredModeCache));
	memset(_emuBuffer, 0, sizeof(_emuBuffer));
	memset(_mvCache, 0, sizeof(_mvCache));
	memset(_refCache, 0, sizeof(_refCache));
	memset(_mb, 0, sizeof(_mb));
	memset(_mbLumaDC, 0, sizeof(_mbLumaDC));
	memset(_nonZeroCount, 0, sizeof(_nonZeroCount));

	// Look for the "SEQH" marker in the extra data
	if (extraData) {
		uint32 size = extraData->size();
		byte *data = new byte[size + 8];
		memset(data, 0, size + 8);
		extraData->seek(0);
		extraData->read(data, size);

		const byte *seqh = nullptr;
		for (uint32 m = 0; m + 8 < size; m++) {
			if (!memcmp(data + m, "SEQH", 4)) {
				seqh = data + m;
				break;
			}
		}

		if (seqh) {
			uint32 seqSize = READ_BE_UINT32(seqh + 4);
			if (seqSize > (uint32)(data + size - seqh - 8))
				seqSize = data + size - seqh - 8;

			BitReader gb;
			gb.init(seqh + 8, seqSize * 8);

			// Frame size code and optional width and height
			switch (gb.getBits(3)) {
			case 0:
				_width = 160;
				_height = 120;
				break;
			case 1:
				_width = 128;
				_height = 96;
				break;
			case 2:
				_width = 176;
				_height = 144;
				break;
			case 3:
				_width = 352;
				_height = 288;
				break;
			case 4:
				_width = 704;
				_height = 576;
				break;
			case 5:
				_width = 240;
				_height = 180;
				break;
			case 6:
				_width = 320;
				_height = 240;
				break;
			default:
				_width = gb.getBits(12);
				_height = gb.getBits(12);
				break;
			}

			_halfPelFlag = gb.getBit();
			_thirdPelFlag = gb.getBit();

			// Unknown fields
			gb.skip(4);

			_lowDelay = gb.getBit();

			// Unknown field
			gb.skip(1);

			if (gb.skip1Stop8DataBits()) {
				_hasWatermark = gb.getBit();

				if (_hasWatermark) {
					// The slices are scrambled with a checksum of the
					// watermark picture
					uint32 watermarkWidth = gb.getUE();
					uint32 watermarkHeight = gb.getUE();
					gb.getUE();
					gb.getBits(8);
					gb.getBits(2);
					gb.getUE();

					uint32 offset = (gb._pos + 7) >> 3;
					uint64 bufLen = (uint64)watermarkWidth * watermarkHeight * 4;

					if (bufLen > 0 && bufLen < 0x4000000 && offset < seqSize) {
						byte *buf = new byte[bufLen];
						unsigned long dstLen = bufLen;

						if (Common::inflateZlib(buf, &dstLen, seqh + 8 + offset, seqSize - offset)) {
							uint16 crc = crc16CCITT(buf, dstLen);
							_watermarkKey = SWAP_BYTES_16(crc);
							_watermarkKey = _watermarkKey << 16 | _watermarkKey;
						} else {
							warning("SVQ3: Could not uncompress the watermark logo");
						}

						delete[] buf;
					} else {
						warning("SVQ3: Invalid watermark");
					}
				}
			}
		}

		delete[] data;
	}

	if (_width <= 0 || _height <= 0) {
		_width = 16;
		_height = 16;
	}

	_mbWidth   = (_width + 15) / 16;
	_mbHeight  = (_height + 15) / 16;
	_mbStride  = _mbWidth + 1;
	_mbNum     = _mbWidth * _mbHeight;
	_bStride   = 4 * _mbWidth;
	_hEdgePos  = _mbWidth * 16;
	_vEdgePos  = _mbHeight * 16;
	_linesize  = _hEdgePos;
	_uvLinesize = _hEdgePos / 2;

	_intra4x4PredMode = new int8[_mbStride * 2 * 8];
	memset(_intra4x4PredMode, 0, _mbStride * 2 * 8);

	for (int i = 0; i < 3; i++) {
		Frame &f = _frames[i];

		for (int p = 0; p < 3; p++) {
			// Leave room around the planes: the intra prediction of
			// a damaged stream can read outside the picture
			int stride = p ? _uvLinesize : _linesize;
			int rows = p ? _vEdgePos / 2 : _vEdgePos;
			uint32 size = stride * (rows + 2) + 64;

			f.buf[p] = new byte[size];
			memset(f.buf[p], p ? 0x80 : 0, size);
			f.data[p] = f.buf[p] + stride + 32;
		}

		for (int d = 0; d < 2; d++) {
			uint32 count = _bStride * _mbHeight * 4 + 8;

			f.motionValBuf[d] = new int16[count][2];
			memset(f.motionValBuf[d], 0, count * 2 * sizeof(int16));
			f.motionVal[d] = f.motionValBuf[d] + 4;
		}

		f.mbType = new int32[_mbStride * (_mbHeight + 1)];
		memset(f.mbType, 0, _mbStride * (_mbHeight + 1) * sizeof(int32));
		f.valid = false;
	}

	_curPic  = &_frames[0];
	_lastPic = &_frames[1];
	_nextPic = &_frames[2];
}

SVQ3Decoder::State::~State() {
	for (int i = 0; i < 3; i++) {
		for (int p = 0; p < 3; p++)
			delete[] _frames[i].buf[p];
		for (int d = 0; d < 2; d++)
			delete[] _frames[i].motionValBuf[d];
		delete[] _frames[i].mbType;
	}

	delete[] _intra4x4PredMode;
	delete[] _packet;
	delete _cipher;
	delete[] _sliceBuf;
}

void SVQ3Decoder::State::blankFrame(Frame *pic) {
	memset(pic->data[0], 0, _linesize * _vEdgePos);
	memset(pic->data[1], 0x80, _uvLinesize * (_vEdgePos / 2));
	memset(pic->data[2], 0x80, _uvLinesize * (_vEdgePos / 2));
	pic->valid = true;
}

/**
 * Get the predicted motion vector.
 * @param n the block index
 * @param partWidth the width of the partition (4, 8, 16) -> (1, 2, 4)
 */
void SVQ3Decoder::State::predMotion(int n, int partWidth, int list, int ref, int &mx, int &my) const {
	const int index8      = kScan8[n];
	const int topRef      = _refCache[list][index8 - 8];
	const int leftRef     = _refCache[list][index8 - 1];
	const int16 *const a  = _mvCache[list][index8 - 1];
	const int16 *const b  = _mvCache[list][index8 - 8];
	const int16 *c;
	int diagonalRef = _refCache[list][index8 - 8 + partWidth];

	if (diagonalRef != kPartNotAvailable) {
		c = _mvCache[list][index8 - 8 + partWidth];
	} else {
		c = _mvCache[list][index8 - 8 - 1];
		diagonalRef = _refCache[list][index8 - 8 - 1];
	}

	const int matchCount = (diagonalRef == ref) + (topRef == ref) + (leftRef == ref);

	if (matchCount > 1) {
		mx = midPred(a[0], b[0], c[0]);
		my = midPred(a[1], b[1], c[1]);
	} else if (matchCount == 1) {
		if (leftRef == ref) {
			mx = a[0];
			my = a[1];
		} else if (topRef == ref) {
			mx = b[0];
			my = b[1];
		} else {
			mx = c[0];
			my = c[1];
		}
	} else {
		if (topRef == kPartNotAvailable && diagonalRef == kPartNotAvailable && leftRef != kPartNotAvailable) {
			mx = a[0];
			my = a[1];
		} else {
			mx = midPred(a[0], b[0], c[0]);
			my = midPred(a[1], b[1], c[1]);
		}
	}
}

void SVQ3Decoder::State::mcDirPart(int x, int y, int width, int height, int mx, int my, int dxy, bool thirdPel, int dir, bool avg) {
	const Frame *pic = (dir == 0) ? _lastPic : _nextPic;
	bool emu = false;

	mx += x;
	my += y;

	if (mx < 0 || mx >= _hEdgePos - width  - 1 ||
	    my < 0 || my >= _vEdgePos - height - 1) {
		emu = true;
		mx = CLIP(mx, -16, _hEdgePos - width  + 15);
		my = CLIP(my, -16, _vEdgePos - height + 15);
	}

	for (int plane = 0; plane < 3; plane++) {
		int stride = plane ? _uvLinesize : _linesize;
		int picW = plane ? _hEdgePos >> 1 : _hEdgePos;
		int picH = plane ? _vEdgePos >> 1 : _vEdgePos;
		int dx = x, dy = y;

		if (plane == 1) {
			mx     = (mx + (mx < x)) >> 1;
			my     = (my + (my < y)) >> 1;
			width  = width  >> 1;
			height = height >> 1;
		}

		if (plane) {
			dx >>= 1;
			dy >>= 1;
		}

		byte *dest = _curPic->data[plane] + dx + dy * stride;
		const byte *src = pic->data[plane] + mx + my * stride;
		int srcStride = stride;

		if (emu) {
			// Replicate the edges of the picture
			for (int j = 0; j < height + 1; j++) {
				const byte *row = pic->data[plane] + CLIP(my + j, 0, picH - 1) * stride;
				byte *out = _emuBuffer + j * kEmuStride;

				for (int i = 0; i < width + 1; i++)
					out[i] = row[CLIP(mx + i, 0, picW - 1)];
			}

			src = _emuBuffer;
			srcStride = kEmuStride;
		}

		if (thirdPel)
			mcThirdPel(dest, stride, src, srcStride, width, height, dxy, avg);
		else
			mcHalfPel(dest, stride, src, srcStride, width, height, dxy, avg);
	}
}

bool SVQ3Decoder::State::mcDir(int size, int mode, int dir, bool avg) {
	const int partWidth  = ((size & 5) == 4) ? 4 : 16 >> (size & 1);
	const int partHeight = 16 >> ((uint)(size + 1) / 3);
	const int extraWidth = (mode == kPredictMode) ? -16 * 6 : 0;
	const int hEdgePos   = 6 * (_hEdgePos - partWidth)  - extraWidth;
	const int vEdgePos   = 6 * (_vEdgePos - partHeight) - extraWidth;

	for (int i = 0; i < 16; i += partHeight) {
		for (int j = 0; j < 16; j += partWidth) {
			const int bXY = (4 * _mbX + (j >> 2)) + (4 * _mbY + (i >> 2)) * _bStride;
			const int x = 16 * _mbX + j;
			const int y = 16 * _mbY + i;
			const int k = ((j >> 2) & 1) + ((i >> 1) & 2) + ((j >> 1) & 4) + (i & 8);
			int mx, my, dx, dy;

			if (mode != kPredictMode) {
				predMotion(k, partWidth >> 2, dir, 1, mx, my);
			} else {
				mx = _nextPic->motionVal[0][bXY][0] * 2;
				my = _nextPic->motionVal[0][bXY][1] * 2;

				if (dir == 0) {
					mx = (mx * _frameNumOffset / _prevFrameNumOffset + 1) >> 1;
					my = (my * _frameNumOffset / _prevFrameNumOffset + 1) >> 1;
				} else {
					mx = (mx * (_frameNumOffset - _prevFrameNumOffset) / _prevFrameNumOffset + 1) >> 1;
					my = (my * (_frameNumOffset - _prevFrameNumOffset) / _prevFrameNumOffset + 1) >> 1;
				}
			}

			// Clip the motion vector prediction to the frame border
			mx = CLIP(mx, extraWidth - 6 * x, hEdgePos - 6 * x);
			my = CLIP(my, extraWidth - 6 * y, vEdgePos - 6 * y);

			// Get the (optional) motion vector differential
			if (mode == kPredictMode) {
				dx = dy = 0;
			} else {
				dy = _gbSlice.getSE();
				dx = _gbSlice.getSE();

				if (dx != (int16)dx || dy != (int16)dy)
					return false;
			}

			// Compute the motion vector
			if (mode == kThirdPelMode) {
				mx = ((mx + 1) >> 1) + dx;
				my = ((my + 1) >> 1) + dy;
				const int fx = (int)((uint)(mx + 0x30000) / 3) - 0x10000;
				const int fy = (int)((uint)(my + 0x30000) / 3) - 0x10000;
				const int dxy = (mx - 3 * fx) + 4 * (my - 3 * fy);

				mcDirPart(x, y, partWidth, partHeight, fx, fy, dxy, true, dir, avg);
				mx += mx;
				my += my;
			} else if (mode == kHalfPelMode || mode == kPredictMode) {
				mx = (int)((uint)(mx + 1 + 0x30000) / 3) + dx - 0x10000;
				my = (int)((uint)(my + 1 + 0x30000) / 3) + dy - 0x10000;
				const int dxy = (mx & 1) + 2 * (my & 1);

				mcDirPart(x, y, partWidth, partHeight, mx >> 1, my >> 1, dxy, false, dir, avg);
				mx *= 3;
				my *= 3;
			} else {
				mx = (int)((uint)(mx + 3 + 0x60000) / 6) + dx - 0x10000;
				my = (int)((uint)(my + 3 + 0x60000) / 6) + dy - 0x10000;

				mcDirPart(x, y, partWidth, partHeight, mx, my, 0, false, dir, avg);
				mx *= 6;
				my *= 6;
			}

			// Update the motion vector cache
			if (mode != kPredictMode) {
				int16 (*cache)[2] = _mvCache[dir];
				const int pos = kScan8[k];

#define SET_MV(P) \
	do { \
		cache[P][0] = mx; \
		cache[P][1] = my; \
	} while (0)

				if (partHeight == 8 && i < 8) {
					SET_MV(pos + 1 * 8);

					if (partWidth == 8 && j < 8)
						SET_MV(pos + 1 + 1 * 8);
				}
				if (partWidth == 8 && j < 8)
					SET_MV(pos + 1);
				if (partWidth == 4 || partHeight == 4)
					SET_MV(pos);

#undef SET_MV
			}

			// Write back the motion vectors
			for (int by = 0; by < (partHeight >> 2); by++) {
				int16 (*mv)[2] = _curPic->motionVal[dir] + bXY + by * _bStride;

				for (int bx = 0; bx < (partWidth >> 2); bx++) {
					mv[bx][0] = mx;
					mv[bx][1] = my;
				}
			}
		}
	}

	return true;
}

void SVQ3Decoder::State::hlDecodeMB() {
	byte *destY  = _curPic->data[0] + (_mbX + _mbY * _linesize) * 16;
	byte *destCb = _curPic->data[1] + _mbX * 8 + _mbY * _uvLinesize * 8;
	byte *destCr = _curPic->data[2] + _mbX * 8 + _mbY * _uvLinesize * 8;

#define BLOCK_OFFSET(I, STRIDE) \
	(4 * ((kScan8[I] - kScan8[0]) & 7) + 4 * (STRIDE) * ((kScan8[I] - kScan8[0]) >> 3))

	if (_mbClass == kMBIntra4x4 || _mbClass == kMBIntra16x16) {
		pred8x8(_chromaPredMode, destCb, _uvLinesize);
		pred8x8(_chromaPredMode, destCr, _uvLinesize);

		if (_mbClass == kMBIntra4x4) {
			for (int i = 0; i < 16; i++) {
				byte *const ptr = destY + BLOCK_OFFSET(i, _linesize);

				pred4x4(_intra4x4PredModeCache[kScan8[i]], ptr, _linesize);

				if (_nonZeroCount[i])
					addIDCT(ptr, _mb + i * 16, _linesize, _qscale, 0);
			}
		} else {
			pred16x16(_intra16x16PredMode, destY, _linesize);
			lumaDCDequantIDCT(_mb, _mbLumaDC, _qscale);
		}
	}

	if (_mbClass != kMBIntra4x4) {
		for (int i = 0; i < 16; i++) {
			if (_nonZeroCount[i] || _mb[i * 16]) {
				byte *const ptr = destY + BLOCK_OFFSET(i, _linesize);

				addIDCT(ptr, _mb + i * 16, _linesize, _qscale, (_mbClass == kMBIntra16x16) ? 1 : 0);
			}
		}
	}

	if (_cbp & 0x30) {
		byte *dest[2] = { destCb, destCr };

		chromaDCDequantIDCT(_mb + 16 * 16 * 1, 1024);
		chromaDCDequantIDCT(_mb + 16 * 16 * 2, 1024);

		for (int j = 1; j < 3; j++) {
			for (int i = j * 16; i < j * 16 + 4; i++) {
				if (_nonZeroCount[i] || _mb[i * 16]) {
					byte *const ptr = dest[j - 1] + BLOCK_OFFSET(i - j * 16, _uvLinesize);

					addIDCT(ptr, _mb + i * 16, _uvLinesize, kChromaQP[_qscale], 2);
				}
			}
		}
	}

#undef BLOCK_OFFSET
}

bool SVQ3Decoder::State::decodeMB(uint mbType) {
	int cbp = 0;
	const int mbXY = _mbXY;
	const int bXY  = 4 * _mbX + 4 * _mbY * _bStride;

	_topSamplesAvailable  = (_mbY == 0) ? 0x33FF : 0xFFFF;
	_leftSamplesAvailable = (_mbX == 0) ? 0x5F5F : 0xFFFF;

	if (mbType == 0) {           // Skip
		if (_pictType == kPictP || _nextPic->mbType[mbXY] == -1) {
			mcDirPart(16 * _mbX, 16 * _mbY, 16, 16, 0, 0, 0, false, 0, false);

			if (_pictType == kPictB)
				mcDirPart(16 * _mbX, 16 * _mbY, 16, 16, 0, 0, 0, false, 1, true);

			_mbClass = kMBSkip;
		} else {
			int size = MIN<int>(_nextPic->mbType[mbXY], 6);

			if (!mcDir(size, kPredictMode, 0, false))
				return false;
			if (!mcDir(size, kPredictMode, 1, true))
				return false;

			_mbClass = kMBInter;
		}
	} else if (mbType < 8) {     // Inter
		int mode;

		if (_thirdPelFlag && _halfPelFlag == !_gbSlice.getBit())
			mode = kThirdPelMode;
		else if (_halfPelFlag && _thirdPelFlag == !_gbSlice.getBit())
			mode = kHalfPelMode;
		else
			mode = kFullPelMode;

		// Fill the caches
		for (int m = 0; m < 2; m++) {
			int16 (*mv)[2] = _curPic->motionVal[m];

			if (_mbX > 0 && _intra4x4PredMode[br(mbXY - 1) + 6] != -1) {
				for (int i = 0; i < 4; i++) {
					_mvCache[m][kScan8[0] - 1 + i * 8][0] = mv[bXY - 1 + i * _bStride][0];
					_mvCache[m][kScan8[0] - 1 + i * 8][1] = mv[bXY - 1 + i * _bStride][1];
				}
			} else {
				for (int i = 0; i < 4; i++) {
					_mvCache[m][kScan8[0] - 1 + i * 8][0] = 0;
					_mvCache[m][kScan8[0] - 1 + i * 8][1] = 0;
				}
			}

			if (_mbY > 0) {
				memcpy(_mvCache[m][kScan8[0] - 1 * 8], mv[bXY - _bStride], 4 * 2 * sizeof(int16));
				memset(&_refCache[m][kScan8[0] - 1 * 8],
				       (_intra4x4PredMode[br(mbXY - _mbStride)] == -1) ? kPartNotAvailable : 1, 4);

				if (_mbX < _mbWidth - 1) {
					_mvCache[m][kScan8[0] + 4 - 1 * 8][0] = mv[bXY - _bStride + 4][0];
					_mvCache[m][kScan8[0] + 4 - 1 * 8][1] = mv[bXY - _bStride + 4][1];
					_refCache[m][kScan8[0] + 4 - 1 * 8] =
						(_intra4x4PredMode[br(mbXY - _mbStride + 1) + 6] == -1 ||
						 _intra4x4PredMode[br(mbXY - _mbStride)] == -1) ? kPartNotAvailable : 1;
				} else {
					_refCache[m][kScan8[0] + 4 - 1 * 8] = kPartNotAvailable;
				}

				if (_mbX > 0) {
					_mvCache[m][kScan8[0] - 1 - 1 * 8][0] = mv[bXY - _bStride - 1][0];
					_mvCache[m][kScan8[0] - 1 - 1 * 8][1] = mv[bXY - _bStride - 1][1];
					_refCache[m][kScan8[0] - 1 - 1 * 8] =
						(_intra4x4PredMode[br(mbXY - _mbStride - 1) + 3] == -1) ? kPartNotAvailable : 1;
				} else {
					_refCache[m][kScan8[0] - 1 - 1 * 8] = kPartNotAvailable;
				}
			} else {
				memset(&_refCache[m][kScan8[0] - 1 * 8 - 1], kPartNotAvailable, 8);
			}

			if (_pictType != kPictB)
				break;
		}

		// Decode the motion vector(s) and form the prediction(s)
		if (_pictType == kPictP) {
			if (!mcDir(mbType - 1, mode, 0, false))
				return false;
		} else {
			if (mbType != 2) {
				if (!mcDir(0, mode, 0, false))
					return false;
			} else {
				for (int i = 0; i < 4; i++)
					memset(_curPic->motionVal[0][bXY + i * _bStride], 0, 4 * 2 * sizeof(int16));
			}

			if (mbType != 1) {
				if (!mcDir(0, mode, 1, mbType == 3))
					return false;
			} else {
				for (int i = 0; i < 4; i++)
					memset(_curPic->motionVal[1][bXY + i * _bStride], 0, 4 * 2 * sizeof(int16));
			}
		}

		_mbClass = kMBInter;
	} else if (mbType == 8 || mbType == 33) {   // Intra 4x4
		int8 *i4x4 = _intra4x4PredMode + br(mbXY);
		int8 *i4x4Cache = _intra4x4PredModeCache;

		memset(_intra4x4PredModeCache, -1, sizeof(_intra4x4PredModeCache));

		if (mbType == 8) {
			if (_mbX > 0) {
				for (int i = 0; i < 4; i++)
					i4x4Cache[kScan8[0] - 1 + i * 8] = _intra4x4PredMode[br(mbXY - 1) + 6 - i];
				if (i4x4Cache[kScan8[0] - 1] == -1)
					_leftSamplesAvailable = 0x5F5F;
			}

			if (_mbY > 0) {
				i4x4Cache[4 + 8 * 0] = _intra4x4PredMode[br(mbXY - _mbStride) + 0];
				i4x4Cache[5 + 8 * 0] = _intra4x4PredMode[br(mbXY - _mbStride) + 1];
				i4x4Cache[6 + 8 * 0] = _intra4x4PredMode[br(mbXY - _mbStride) + 2];
				i4x4Cache[7 + 8 * 0] = _intra4x4PredMode[br(mbXY - _mbStride) + 3];

				if (i4x4Cache[4 + 8 * 0] == -1)
					_topSamplesAvailable = 0x33FF;
			}

			// Decode the prediction codes of the luma blocks
			for (int i = 0; i < 16; i += 2) {
				uint32 vlc = _gbSlice.getUE();

				if (vlc >= 25U)
					return false;

				int8 *left = &i4x4Cache[kScan8[i] - 1];
				int8 *top  = &i4x4Cache[kScan8[i] - 8];

				if (top[0] < -1 || top[0] > 4 || top[1] < -1 || top[1] > 4 || left[0] < -1 || left[0] > 4)
					return false;

				left[1] = kPred1[top[0] + 1][left[0] + 1][kPred0[vlc][0]];

				if (left[1] == -1)
					return false;

				left[2] = kPred1[top[1] + 1][left[1] + 1][kPred0[vlc][1]];

				if (left[2] == -1)
					return false;
			}
		} else {    // mbType == 33, DC 128 block type
			for (int i = 0; i < 4; i++)
				memset(&i4x4Cache[kScan8[0] + 8 * i], kPredDC, 4);
		}

		memcpy(i4x4, i4x4Cache + 4 + 8 * 4, 4);
		i4x4[4] = i4x4Cache[7 + 8 * 3];
		i4x4[5] = i4x4Cache[7 + 8 * 2];
		i4x4[6] = i4x4Cache[7 + 8 * 1];

		if (mbType == 8) {
			checkIntra4x4PredMode(i4x4Cache, _topSamplesAvailable, _leftSamplesAvailable);

			_topSamplesAvailable  = (_mbY == 0) ? 0x33FF : 0xFFFF;
			_leftSamplesAvailable = (_mbX == 0) ? 0x5F5F : 0xFFFF;
		} else {
			for (int i = 0; i < 4; i++)
				memset(&i4x4Cache[kScan8[0] + 8 * i], kPredDC128, 4);

			_topSamplesAvailable  = 0x33FF;
			_leftSamplesAvailable = 0x5F5F;
		}

		_mbClass = kMBIntra4x4;
	} else {                      // Intra 16x16
		static const byte predModes[4] = { 2, 1, 0, 3 };
		const int idx = mbType - 9;
		int dir = predModes[idx & 3];

		dir = (dir >> 1) ^ 3 * (dir & 1) ^ 1;

		_intra16x16PredMode = checkIntraPredMode(_topSamplesAvailable, _leftSamplesAvailable, dir);
		if (_intra16x16PredMode < 0)
			return false;

		cbp = ((idx / 4) % 3) * 16 + (idx >= 12 ? 15 : 0);
		_mbClass = kMBIntra16x16;
	}

	const bool isIntra = (_mbClass == kMBIntra4x4 || _mbClass == kMBIntra16x16);

	if (_mbClass != kMBInter && _pictType != kPictI) {
		for (int i = 0; i < 4; i++)
			memset(_curPic->motionVal[0][bXY + i * _bStride], 0, 4 * 2 * sizeof(int16));

		if (_pictType == kPictB) {
			for (int i = 0; i < 4; i++)
				memset(_curPic->motionVal[1][bXY + i * _bStride], 0, 4 * 2 * sizeof(int16));
		}
	}

	if (_mbClass != kMBIntra4x4)
		memset(_intra4x4PredMode + br(mbXY), kPredDC, 8);

	if (_mbClass != kMBSkip || _pictType == kPictB)
		memset(_nonZeroCount, 0, sizeof(_nonZeroCount));

	if (_mbClass != kMBIntra16x16 && (_mbClass != kMBSkip || _pictType == kPictB)) {
		uint32 vlc = _gbSlice.getUE();

		if (vlc >= 48U)
			return false;

		cbp = isIntra ? kGolombToIntra4x4CBP[vlc] : kGolombToInterCBP[vlc];
	}

	if (_mbClass == kMBIntra16x16 || (_pictType != kPictI && _adaptiveQuant && cbp)) {
		_qscale += _gbSlice.getSE();

		if ((uint)_qscale > 31u) {
			_qscale = 0;
			return false;
		}
	}

	if (_mbClass == kMBIntra16x16) {
		memset(_mbLumaDC, 0, sizeof(_mbLumaDC));

		if (!decodeBlock(_gbSlice, _mbLumaDC, 0, 1))
			return false;
	}

	if (cbp) {
		const int index = (_mbClass == kMBIntra16x16) ? 1 : 0;
		const int type  = ((_qscale < 24 && _mbClass == kMBIntra4x4) ? 2 : 1);

		for (int i = 0; i < 4; i++) {
			if ((cbp & (1 << i))) {
				for (int j = 0; j < 4; j++) {
					const int k = index ? (1 * (j & 1) + 2 * (i & 1) + 2 * (j & 2) + 4 * (i & 2))
					                    : (4 * i + j);
					_nonZeroCount[k] = 1;

					if (!decodeBlock(_gbSlice, &_mb[16 * k], index, type))
						return false;
				}
			}
		}

		if ((cbp & 0x30)) {
			for (int i = 1; i < 3; ++i) {
				if (!decodeBlock(_gbSlice, &_mb[16 * 16 * i], 0, 3))
					return false;
			}

			if ((cbp & 0x20)) {
				for (int i = 1; i < 3; i++) {
					for (int j = 0; j < 4; j++) {
						const int k = 16 * i + j;
						_nonZeroCount[k] = 1;

						if (!decodeBlock(_gbSlice, &_mb[16 * k], 1, 1))
							return false;
					}
				}
			}
		}
	}

	_cbp = cbp;

	if (isIntra) {
		_chromaPredMode = checkIntraPredMode(_topSamplesAvailable, _leftSamplesAvailable, kPred8x8DC);
		if (_chromaPredMode < 0)
			_chromaPredMode = kPred8x8DC128;
	}

	return true;
}

bool SVQ3Decoder::State::decryptSlice(uint32 sliceLength) {
	// The whole blocks from the next byte on are encrypted. They start with
	// three marker bytes that tell whether the key is the right one.
	const uint32 start = (_gbSlice._pos + 7) / 8;

	if (sliceLength < start + 16) {
		warning("SVQ3: Encrypted slice is too short");
		return false;
	}

	byte *data = _sliceBuf + start;
	const uint32 size = sliceLength - start;

	const Common::StringArray &keys = SVQ3AccessKeys::instance().getKeys();

	// Try the key of the previous slice first
	for (int i = _cipher ? -1 : 0; i < (int)keys.size(); i++) {
		if (i >= 0) {
			delete _cipher;
			_cipher = new SVQ3Cipher(keys[i]);
		}

		byte block[16];
		memcpy(block, data, 16);
		_cipher->decrypt(block, 16);

		if (block[0] == 0xCC && block[1] == 0xCC && block[2] == 0xCC) {
			_cipher->decrypt(data, size);
			_gbSlice.skip((start + 3) * 8 - _gbSlice._pos);
			return true;
		}
	}

	if (!_warnedMediaKey) {
		warning("SVQ3: The video is encrypted, and no matching access key was registered");
		_warnedMediaKey = true;
	}

	return false;
}

bool SVQ3Decoder::State::decodeSliceHeader() {
	const int mbXY = _mbXY;
	const uint header = _gb.getBits(8);

	if (((header & 0x9F) != 1 && (header & 0x9F) != 2) || (header & 0x60) == 0) {
		warning("SVQ3: Unsupported slice header (%02X)", header);
		return false;
	}

	const int length = (header >> 5) & 3;
	const int sliceLength = _gb.showBits(8 * length);
	const int sliceBits   = sliceLength * 8;
	const int sliceBytes  = sliceLength + length - 1;

	_gb.skip(8);

	if (sliceBytes * 8 > _gb.left() || sliceBytes < 0) {
		warning("SVQ3: Slice after bitstream end");
		return false;
	}

	if ((uint32)sliceBytes + 8 > _sliceBufSize) {
		delete[] _sliceBuf;
		_sliceBufSize = sliceBytes + 8;
		_sliceBuf = new byte[_sliceBufSize];
	}

	memcpy(_sliceBuf, _gb._buf + _gb._pos / 8, sliceBytes);
	memset(_sliceBuf + sliceBytes, 0, 8);

	if (_watermarkKey)
		WRITE_LE_UINT32(&_sliceBuf[1], READ_LE_UINT32(&_sliceBuf[1]) ^ _watermarkKey);

	_gbSlice.init(_sliceBuf, sliceBits);

	// The first bytes of the slice follow its end
	if (length > 0)
		memmove(_sliceBuf, &_sliceBuf[sliceLength], length - 1);

	_gb.skip(sliceBytes * 8);

	uint32 sliceId = _gbSlice.getUE();
	if (sliceId >= 3) {
		warning("SVQ3: Illegal slice type %u", sliceId);
		return false;
	}

	_sliceType = sliceId;

	if ((header & 0x9F) == 2) {
		int bits = 6;
		if (_mbNum >= 64) {
			bits = 1;
			for (uint v = _mbNum - 1; v > 1; v >>= 1)
				bits++;
		}
		_gbSlice.getBits(bits);
	} else if (_gbSlice.getBit()) {
		if (!decryptSlice(sliceLength))
			return false;
	}

	_sliceNum      = _gbSlice.getBits(8);
	_qscale        = _gbSlice.getBits(5);
	_adaptiveQuant = _gbSlice.getBit();

	// Unknown fields
	_gbSlice.skip(1);

	if (_hasWatermark)
		_gbSlice.skip(1);

	_gbSlice.skip(1);
	_gbSlice.skip(2);

	if (!_gbSlice.skip1Stop8DataBits())
		return false;

	// Reset the intra predictors and invalidate the motion vector references
	if (_mbX > 0) {
		memset(_intra4x4PredMode + br(mbXY - 1) + 3, -1, 4 * sizeof(int8));
		memset(_intra4x4PredMode + br(mbXY - _mbX), -1, 8 * sizeof(int8) * _mbX);
	}

	if (_mbY > 0) {
		memset(_intra4x4PredMode + br(mbXY - _mbStride), -1, 8 * sizeof(int8) * (_mbWidth - _mbX));

		if (_mbX > 0)
			_intra4x4PredMode[br(mbXY - _mbStride - 1) + 3] = -1;
	}

	return true;
}

bool SVQ3Decoder::State::decode(Common::SeekableReadStream &stream) {
	uint32 size = stream.size() - stream.pos();

	if (size == 0)
		return false;

	if (size + 8 > _packetSize) {
		delete[] _packet;
		_packetSize = size + 8;
		_packet = new byte[_packetSize];
	}

	size = stream.read(_packet, size);
	memset(_packet + size, 0, 8);

	_mbX = _mbY = _mbXY = 0;
	_gb.init(_packet, size * 8);

	if (!decodeSliceHeader())
		return false;

	_pictType = _sliceType;

	if (_pictType != kPictB)
		SWAP(_nextPic, _lastPic);

	if (_pictType != kPictI) {
		if (!_lastPic->valid) {
			warning("SVQ3: Missing reference frame");
			blankFrame(_lastPic);
		}

		if (_pictType == kPictB && !_nextPic->valid) {
			warning("SVQ3: Missing reference frame");
			blankFrame(_nextPic);
		}
	}

	if (_pictType == kPictB) {
		_frameNumOffset = _sliceNum - _prevFrameNum;

		if (_frameNumOffset < 0)
			_frameNumOffset += 256;

		if (_frameNumOffset == 0 || _frameNumOffset >= _prevFrameNumOffset) {
			warning("SVQ3: Error in B-frame picture id");
			return false;
		}
	} else {
		_prevFrameNum        = _frameNum;
		_frameNum            = _sliceNum;
		_prevFrameNumOffset  = _frameNum - _prevFrameNum;

		if (_prevFrameNumOffset < 0)
			_prevFrameNumOffset += 256;
	}

	for (int m = 0; m < 2; m++) {
		for (int i = 0; i < 4; i++) {
			for (int j = -1; j < 4; j++)
				_refCache[m][kScan8[0] + 8 * i + j] = 1;
			if (i < 3)
				_refCache[m][kScan8[0] + 8 * i + 4] = kPartNotAvailable;
		}
	}

	memset(_mb, 0, sizeof(_mb));

	bool ok = true;

	for (_mbY = 0; _mbY < _mbHeight && ok; _mbY++) {
		for (_mbX = 0; _mbX < _mbWidth; _mbX++) {
			_mbXY = _mbX + _mbY * _mbStride;

			if (_gbSlice.left() <= 7) {
				if ((_gbSlice._pos & 7) == 0 || _gbSlice.showBits(_gbSlice.left() & 7) == 0) {
					if (!decodeSliceHeader()) {
						ok = false;
						break;
					}
				}
			}

			uint mbType = _gbSlice.getUE();

			if (_pictType == kPictI)
				mbType += 8;
			else if (_pictType == kPictB && mbType >= 4)
				mbType += 4;

			if (mbType > 33 || !decodeMB(mbType)) {
				warning("SVQ3: Error while decoding MB %d %d", _mbX, _mbY);
				memset(_mb, 0, sizeof(_mb));
				ok = false;
				break;
			}

			if (mbType != 0 || _cbp)
				hlDecodeMB();

			if (_pictType != kPictB)
				_curPic->mbType[_mbXY] = (_pictType == kPictP && mbType < 8) ? (int32)mbType - 1 : -1;
		}
	}

	// The reference frames are shown after the B-frames that follow
	// them in the stream
	if (_pictType == kPictB || _lowDelay || !_lastPic->valid)
		_output = _curPic;
	else
		_output = _lastPic;

	if (_pictType != kPictB) {
		_curPic->valid = true;
		SWAP(_curPic, _nextPic);
	}

	return true;
}

SVQ3Decoder::SVQ3Decoder(uint16 width, uint16 height, Common::SeekableReadStream *extraData) {
	_pixelFormat = getDefaultYUVFormat();
	_surface = nullptr;
	_s = new State(width, height, extraData);
}

SVQ3Decoder::~SVQ3Decoder() {
	if (_surface) {
		_surface->free();
		delete _surface;
	}

	delete _s;
}

const Graphics::Surface *SVQ3Decoder::decodeFrame(Common::SeekableReadStream &stream) {
	if (!_s->decode(stream))
		return _surface;

	const State::Frame *frame = _s->getOutput();
	if (!frame)
		return _surface;

	if (!_surface) {
		_surface = new Graphics::Surface();
		_surface->create(_s->_hEdgePos, _s->_vEdgePos, _pixelFormat);
		_surface->w = _s->_width;
		_surface->h = _s->_height;
	}

	// The pictures use the full range
	YUVToRGBMan.convert420(_surface, Graphics::YUVToRGBManager::kScaleFull, frame->data[0], frame->data[1], frame->data[2],
			_s->_hEdgePos, _s->_vEdgePos, _s->_linesize, _s->_uvLinesize);

	return _surface;
}

} // End of namespace Image
