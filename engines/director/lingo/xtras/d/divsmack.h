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

#ifndef DIRECTOR_LINGO_XTRAS_D_DIVSMACK_H
#define DIRECTOR_LINGO_XTRAS_D_DIVSMACK_H

#include "graphics/surface.h"

namespace Video {
class SmackerDecoder;
}

namespace Director {

class DIVSmackXtraObject : public Object<DIVSmackXtraObject> {
public:
	DIVSmackXtraObject(ObjectType objType);
	DIVSmackXtraObject(const DIVSmackXtraObject &obj);
	~DIVSmackXtraObject() override;

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;

	void closeVideo();
	int getFrameNum() const;
	void setRemapPalette(const byte *palette, uint count);
	void goToFrame(uint frame);
	void maintain();

	Video::SmackerDecoder *_video;
	Common::Point _pos;
	bool _transparent;
	byte _transparentIndex;

private:
	void updateRemap();
	void drawFrame(const Graphics::Surface &frame);
	void showPicture();

	Graphics::Surface _picture;	// What is shown, in the screen's format
	Common::Point _picturePos;	// Its place in the window
	byte _remapPalette[256 * 3];
	bool _hasRemapPalette;
	byte _remap[256];			// Video colour index to screen colour index
	bool _lastFrameShown;
	bool _done;
	uint32 _lastFrameTime;
};

namespace DIVSmackXtra {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_SmackRegister(int nargs);
void m_SmackOpen(int nargs);
void m_SmackClose(int nargs);
void m_SmackSetTransparent(int nargs);
void m_SmackSetTransparentColourIndex(int nargs);
void m_SmackSetPalette(int nargs);
void m_SmackSetPosition(int nargs);
void m_SmackGetNumFrames(int nargs);
void m_SmackGetFrameNum(int nargs);
void m_SmackGoFrame(int nargs);
void m_SmackSetVolume(int nargs);
void m_SmackMaintenance(int nargs);

} // End of namespace DIVSmackXtra

} // End of namespace Director

#endif
