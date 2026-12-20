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

#ifndef DIRECTOR_LINGO_XTRAS_K_KEYBUFF_H
#define DIRECTOR_LINGO_XTRAS_K_KEYBUFF_H

namespace Common {
struct KeyState;
}

namespace Director {

class KeyBuffXtraObject : public Object<KeyBuffXtraObject> {
public:
	KeyBuffXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
};

namespace KeyBuffXtra {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

// Takes a key press while the Xtra has the keyboard. Returns false if the
// movie should handle it.
bool handleKeyDown(const Common::KeyState &kbd);

void m_new(int nargs);
void m_Init(int nargs);
void m_Resteal(int nargs);
void m_GetKey(int nargs);
void m_GetChunk(int nargs);
void m_Release(int nargs);

} // End of namespace KeyBuffXtra

} // End of namespace Director

#endif
