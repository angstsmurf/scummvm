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

#include <cxxtest/TestSuite.h>

#include "common/str.h"
#include "image/codecs/svq3_crypt.h"

class SVQ3CryptTestSuite : public CxxTest::TestSuite {
public:
	void test_twofish_vector() {
#ifdef USE_SVQ1
		// 256-bit example of the Twofish paper
		static const byte key[32] = {
			0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF, 0xFE, 0xDC, 0xBA, 0x98, 0x76, 0x54, 0x32, 0x10,
			0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF
		};
		// One block, and a tail that has to stay as it is
		byte data[18] = {
			0x37, 0x52, 0x7B, 0xE0, 0x05, 0x23, 0x34, 0xB8, 0x9F, 0x0C, 0xFC, 0xCA, 0xE8, 0x7C, 0xFA, 0x20,
			0x12, 0x34
		};

		Image::SVQ3Cipher(key).decrypt(data, sizeof(data));

		for (int i = 0; i < 16; i++)
			TS_ASSERT_EQUALS(data[i], 0);
		TS_ASSERT_EQUALS(data[16], 0x12);
		TS_ASSERT_EQUALS(data[17], 0x34);
#endif
	}

	void test_access_key() {
#ifdef USE_SVQ1
		// A block of a video whose access key is known
		byte data[16] = {
			0xC4, 0x33, 0xBB, 0x04, 0x70, 0x00, 0xDE, 0x71, 0x6A, 0x8D, 0xA7, 0x63, 0x9A, 0xAD, 0xA8, 0x8E
		};

		Image::SVQ3Cipher(Common::String("Bob789")).decrypt(data, sizeof(data));

		for (int i = 0; i < 16; i++)
			TS_ASSERT_EQUALS(data[i], 0xFF);
#endif
	}
};
