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

#ifndef DIRECTOR_LINGO_XLIBS_POPUPMENUXOBJ_H
#define DIRECTOR_LINGO_XLIBS_POPUPMENUXOBJ_H

namespace Graphics {
class MacPopUp;
}

namespace Director {

class PopUpMenuXObject : public Object<PopUpMenuXObject> {
public:
	int _menuId;
	int _mark;		// mark character, 0x12 = check mark, 0 = none
	bool _smart;	// item 0 opens at and marks the last chosen item
	int _lastItem;
	Graphics::MacPopUp *_popup;	// owned; registered with the window manager under _menuId
	PopUpMenuXObject(ObjectType objType);
	PopUpMenuXObject(const PopUpMenuXObject &obj);
	~PopUpMenuXObject() override;

	void dispose() override;
	void freePopUp();
};

namespace PopUpMenuXObj {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_appendMenu(int nargs);
void m_disableItem(int nargs);
void m_enableItem(int nargs);
void m_getItem(int nargs);
void m_getMenuID(int nargs);
void m_popNum(int nargs);
void m_popText(int nargs);
void m_setItem(int nargs);
void m_setItemMark(int nargs);
void m_smart(int nargs);
void m_setItemIcon(int nargs);

} // End of namespace PopUpMenuXObj

} // End of namespace Director

#endif
