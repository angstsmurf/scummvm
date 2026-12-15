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

#ifndef DIRECTOR_PFR1_H
#define DIRECTOR_PFR1_H

namespace Common {
class SeekableReadStream;
class String;
}

namespace Director {

/**
 * Convert a font that a Director 7 font cast member embeds (the Font Xtra
 * stores it in the member's XMED chunk as a "PFR1" Portable Font Resource)
 * to a TrueType font in memory.
 *
 * @param data  the PFR1 data
 * @param size  its size
 * @param name  set to the font's name, e.g. "QuickType Mono *"
 * @return the TrueType font, or nullptr if the data can't be read
 */
Common::SeekableReadStream *convertPFR1ToTTF(const byte *data, uint32 size, Common::String &name);

} // End of namespace Director

#endif
