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

#ifndef IMAGE_CODECS_SVQ3_CRYPT_H
#define IMAGE_CODECS_SVQ3_CRYPT_H

#include "common/array.h"
#include "common/singleton.h"
#include "common/str-array.h"

namespace Image {

/**
 * Decryption of Sorenson Video 3 streams that are protected with a media key.
 *
 * The cipher is Twofish with a 256-bit key, in ECB mode.
 */
class SVQ3Cipher {
public:
	/** Set up the cipher with a 32 byte key. */
	SVQ3Cipher(const byte *key);

	/** Set up the cipher with the key that QuickTime makes of an access key. */
	SVQ3Cipher(const Common::String &accessKey);

	/** Decrypt the whole 16 byte blocks of the data. The rest is not encrypted. */
	void decrypt(byte *data, uint32 size) const;

private:
	uint32 _subKeys[40];
	uint32 _sBox[4][256];

	void init(const byte *key);
	void decryptBlock(byte *data) const;
	uint32 g(uint32 x) const;
};

/**
 * The access keys that were registered for the category "Sorenson Media".
 */
class SVQ3AccessKeys : public Common::Singleton<SVQ3AccessKeys> {
public:
	void add(const Common::String &key);
	void remove(const Common::String &key);
	const Common::StringArray &getKeys() const { return _keys; }

private:
	Common::StringArray _keys;
};

} // End of namespace Image

#endif
