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

#include "image/codecs/svq3_crypt.h"

#include "common/endian.h"
#include "common/util.h"

namespace Common {
DECLARE_SINGLETON(Image::SVQ3AccessKeys);
}

namespace Image {

namespace {

inline uint32 rotl(uint32 x, int n) {
	return (x << n) | (x >> (32 - n));
}

void sha1(const byte *data, uint32 size, byte *digest) {
	uint32 h[5] = { 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0 };

	// The data, a 0x80 byte, zeroes and the length in bits
	const uint32 total = (size + 9 + 63) / 64 * 64;
	Common::Array<byte> buf(total, 0);
	Common::copy(data, data + size, buf.begin());
	buf[size] = 0x80;
	WRITE_BE_UINT32(&buf[total - 4], size * 8);

	for (uint32 pos = 0; pos < total; pos += 64) {
		uint32 w[80];
		for (int i = 0; i < 16; i++)
			w[i] = READ_BE_UINT32(&buf[pos + i * 4]);
		for (int i = 16; i < 80; i++)
			w[i] = rotl(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

		uint32 a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
		for (int i = 0; i < 80; i++) {
			uint32 f;
			if (i < 20)
				f = ((b & c) | (~b & d)) + 0x5A827999;
			else if (i < 40)
				f = (b ^ c ^ d) + 0x6ED9EBA1;
			else if (i < 60)
				f = ((b & c) | (b & d) | (c & d)) + 0x8F1BBCDC;
			else
				f = (b ^ c ^ d) + 0xCA62C1D6;

			f += rotl(a, 5) + e + w[i];
			e = d;
			d = c;
			c = rotl(b, 30);
			b = a;
			a = f;
		}

		h[0] += a;
		h[1] += b;
		h[2] += c;
		h[3] += d;
		h[4] += e;
	}

	for (int i = 0; i < 5; i++)
		WRITE_BE_UINT32(digest + i * 4, h[i]);
}

// The 4-bit tables that make up the permutations q0 and q1 of Twofish
const byte kQ[2][4][16] = {
	{
		{ 0x8, 0x1, 0x7, 0xD, 0x6, 0xF, 0x3, 0x2, 0x0, 0xB, 0x5, 0x9, 0xE, 0xC, 0xA, 0x4 },
		{ 0xE, 0xC, 0xB, 0x8, 0x1, 0x2, 0x3, 0x5, 0xF, 0x4, 0xA, 0x6, 0x7, 0x0, 0x9, 0xD },
		{ 0xB, 0xA, 0x5, 0xE, 0x6, 0xD, 0x9, 0x0, 0xC, 0x8, 0xF, 0x3, 0x2, 0x4, 0x7, 0x1 },
		{ 0xD, 0x7, 0xF, 0x4, 0x1, 0x2, 0x6, 0xE, 0x9, 0xB, 0x3, 0x0, 0x8, 0x5, 0xC, 0xA }
	}, {
		{ 0x2, 0x8, 0xB, 0xD, 0xF, 0x7, 0x6, 0xE, 0x3, 0x1, 0x9, 0x4, 0x0, 0xA, 0xC, 0x5 },
		{ 0x1, 0xE, 0x2, 0xB, 0x4, 0xC, 0x3, 0x7, 0x6, 0xD, 0xA, 0x5, 0xF, 0x9, 0x0, 0x8 },
		{ 0x4, 0xC, 0x7, 0x5, 0x1, 0x6, 0x9, 0xA, 0x0, 0xE, 0xD, 0x8, 0x2, 0xB, 0x3, 0xF },
		{ 0xB, 0x9, 0x5, 0x1, 0xC, 0x3, 0xD, 0xE, 0x6, 0x4, 0x7, 0xF, 0x2, 0x0, 0x8, 0xA }
	}
};

// Which permutation each byte goes through, in the order they are applied
const byte kQOrder[4][5] = {
	{ 1, 1, 0, 0, 1 },
	{ 0, 1, 1, 0, 0 },
	{ 0, 0, 0, 1, 1 },
	{ 1, 0, 1, 1, 0 }
};

const byte kMDS[4][4] = {
	{ 0x01, 0xEF, 0x5B, 0x5B },
	{ 0x5B, 0xEF, 0xEF, 0x01 },
	{ 0xEF, 0x5B, 0x01, 0xEF },
	{ 0xEF, 0x01, 0xEF, 0x5B }
};

const byte kRS[4][8] = {
	{ 0x01, 0xA4, 0x55, 0x87, 0x5A, 0x58, 0xDB, 0x9E },
	{ 0xA4, 0x56, 0x82, 0xF3, 0x1E, 0xC6, 0x68, 0xE5 },
	{ 0x02, 0xA1, 0xFC, 0xC1, 0x47, 0xAE, 0x3D, 0x19 },
	{ 0xA4, 0x55, 0x87, 0x5A, 0x58, 0xDB, 0x9E, 0x03 }
};

byte permute(int q, byte x) {
	byte a = x >> 4, b = x & 15;

	for (int i = 0; i < 4; i += 2) {
		const byte a1 = a ^ b;
		const byte b1 = (a ^ (b >> 1) ^ (b << 3) ^ (a << 3)) & 15;
		a = kQ[q][i][a1];
		b = kQ[q][i + 1][b1];
	}

	return b << 4 | a;
}

// Multiplication in GF(2^8)
byte multiply(byte a, byte b, uint polynomial) {
	uint result = 0;

	for (uint x = a; b; b >>= 1) {
		if (b & 1)
			result ^= x;
		x <<= 1;
		if (x & 0x100)
			x ^= polynomial;
	}

	return result;
}

// One byte of the function h
uint32 mixByte(int column, byte x, const uint32 *list) {
	for (int i = 0; i < 4; i++)
		x = permute(kQOrder[column][i], x) ^ (byte)(list[3 - i] >> (8 * column));
	x = permute(kQOrder[column][4], x);

	uint32 result = 0;
	for (int row = 0; row < 4; row++)
		result |= (uint32)multiply(kMDS[row][column], x, 0x169) << (8 * row);
	return result;
}

// The function h of a value that has four equal bytes
uint32 mixWord(byte x, const uint32 *list) {
	return mixByte(0, x, list) ^ mixByte(1, x, list) ^ mixByte(2, x, list) ^ mixByte(3, x, list);
}

} // End of anonymous namespace

SVQ3Cipher::SVQ3Cipher(const byte *key) {
	init(key);
}

SVQ3Cipher::SVQ3Cipher(const Common::String &accessKey) {
	// SHA1(accessKey), then SHA1(accessKey + the first digest), cut to 32 bytes
	const uint32 size = accessKey.size();
	Common::Array<byte> buf(size + 20, 0);
	Common::copy(accessKey.begin(), accessKey.end(), buf.begin());

	byte key[40];
	sha1(buf.data(), size, key);
	Common::copy(key, key + 20, buf.begin() + size);
	sha1(buf.data(), size + 20, key + 20);

	init(key);
}

void SVQ3Cipher::init(const byte *key) {
	uint32 even[4], odd[4], s[4];

	for (int i = 0; i < 4; i++) {
		even[i] = READ_LE_UINT32(key + i * 8);
		odd[i] = READ_LE_UINT32(key + i * 8 + 4);

		uint32 word = 0;
		for (int row = 0; row < 4; row++) {
			byte sum = 0;
			for (int column = 0; column < 8; column++)
				sum ^= multiply(kRS[row][column], key[i * 8 + column], 0x14D);
			word |= (uint32)sum << (8 * row);
		}
		s[3 - i] = word;
	}

	for (int i = 0; i < 40; i += 2) {
		const uint32 a = mixWord(i, even);
		const uint32 b = rotl(mixWord(i + 1, odd), 8);
		_subKeys[i] = a + b;
		_subKeys[i + 1] = rotl(a + 2 * b, 9);
	}

	for (int column = 0; column < 4; column++) {
		for (int i = 0; i < 256; i++)
			_sBox[column][i] = mixByte(column, i, s);
	}
}

uint32 SVQ3Cipher::g(uint32 x) const {
	return _sBox[0][x & 0xFF] ^ _sBox[1][(x >> 8) & 0xFF] ^ _sBox[2][(x >> 16) & 0xFF] ^ _sBox[3][x >> 24];
}

void SVQ3Cipher::decryptBlock(byte *data) const {
	uint32 x[4];

	for (int i = 0; i < 4; i++)
		x[i] = READ_LE_UINT32(data + i * 4) ^ _subKeys[4 + i];

	for (int round = 15; round >= 0; round--) {
		const uint32 t0 = g(x[0]);
		const uint32 t1 = g(rotl(x[1], 8));

		x[2] = rotl(x[2], 1) ^ (t0 + t1 + _subKeys[8 + 2 * round]);
		x[3] = rotl(x[3] ^ (t0 + 2 * t1 + _subKeys[9 + 2 * round]), 31);

		if (round > 0) {
			SWAP(x[0], x[2]);
			SWAP(x[1], x[3]);
		}
	}

	for (int i = 0; i < 4; i++)
		WRITE_LE_UINT32(data + i * 4, x[i] ^ _subKeys[i]);
}

void SVQ3Cipher::decrypt(byte *data, uint32 size) const {
	for (; size >= 16; size -= 16, data += 16)
		decryptBlock(data);
}

void SVQ3AccessKeys::add(const Common::String &key) {
	remove(key);
	_keys.push_back(key);
}

void SVQ3AccessKeys::remove(const Common::String &key) {
	for (uint i = 0; i < _keys.size(); i++) {
		if (_keys[i] == key) {
			_keys.remove_at(i);
			return;
		}
	}
}

} // End of namespace Image
