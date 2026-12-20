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

/*************************************
*
* USED IN:
* Dracula's Secret
* The Interactive Alphabet
*
*************************************/

/*
 * -- FEIMasks External Factory.
 * FEIMasks
 * IPIIII mNew                --Creates a new instance of the XObject
 * X      mDispose            --Disposes of XObject instance
 * S      mName               --Returns the XObject name (FEIMask)
 * III    mMaskID             -- h,v
 *
 * Reversed from FEIMASKS.DLL: mNew(picture, top, left, bottom, right)
 * unpacks the 8-bit picture (a mask whose colour indices name the hot
 * spots) and keeps the stage rect it covers. mMaskID(h, v) returns the
 * mask's colour index under that stage point, or 0 outside the rect. The
 * DLL indexes the mask by its row bytes and checks the column against
 * left + rowBytes - 1. It refuses a picture whose size differs from the
 * rect ("Pict cast member has been scaled!"), and then every lookup gives 0.
 */

#include "director/director.h"
#include "director/picture.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/xlibs/f/feimasks.h"


namespace Director {

const char *const FEIMasksXObj::xlibName = "FEIMasks";
const XlibFileDesc FEIMasksXObj::fileNames[] = {
	{ "FEIMasks",	nullptr },
	{ "IntroMask",	nullptr },
	{ "CastleMask",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",   FEIMasksXObj::m_new,					5,	5,	400 },	// D4
	{ "MaskID",   FEIMasksXObj::m_MaskID,			2,	2,	400 },	// D4
	{ nullptr, nullptr, 0, 0, 0 }
};

void FEIMasksXObj::open(ObjectType type, const Common::Path &path) {
   if (type == kXObj) {
		FEIMasksXObject::initMethods(xlibMethods);
		FEIMasksXObject *xobj = new FEIMasksXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
   }
}

void FEIMasksXObj::close(ObjectType type) {
   if (type == kXObj) {
		FEIMasksXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
   }
}

FEIMasksXObject::FEIMasksXObject(ObjectType ObjectType) : Object<FEIMasksXObject>("FEIMasks") {
	_objType = ObjectType;
}

void FEIMasksXObj::m_new(int nargs) {
	Datum right = g_lingo->pop();
	Datum bottom = g_lingo->pop();
	Datum left = g_lingo->pop();
	Datum top = g_lingo->pop();
	Datum pic = g_lingo->pop();

	FEIMasksXObject *me = static_cast<FEIMasksXObject *>(g_lingo->_state->me.u.obj);
	me->_mask.clear();
	me->_top = top.asInt();
	me->_left = left.asInt();
	me->_bottom = bottom.asInt();
	me->_right = right.asInt();
	me->_rowBytes = 0;

	if (pic.type != PICTUREREF || !pic.u.picture || !pic.u.picture->_picture) {
		warning("FEIMasksXObj::m_new(): expected a picture, got %s", pic.type2str());
	} else {
		const Graphics::Surface &surf = pic.u.picture->_picture->_surface;
		if (surf.format.bytesPerPixel != 1) {
			warning("FEIMasksXObj::m_new(): mask is not 8-bit");
		} else if (surf.w != me->_right - me->_left || surf.h != me->_bottom - me->_top) {
			// The DLL shows a message box and makes no mask
			warning("FEIMasksXObj::m_new(): Pict cast member has been scaled! (%dx%d, rect %d,%d,%d,%d)",
				surf.w, surf.h, me->_left, me->_top, me->_right, me->_bottom);
		} else {
			me->_rowBytes = (surf.w + 1) & ~1;
			me->_mask.resize(me->_rowBytes * surf.h, 0);
			for (int y = 0; y < surf.h; y++)
				memcpy(&me->_mask[y * me->_rowBytes], surf.getBasePtr(0, y), surf.w);
		}
	}

	g_lingo->push(g_lingo->_state->me);
}

void FEIMasksXObj::m_MaskID(int nargs) {
	int v = g_lingo->pop().asInt();
	int h = g_lingo->pop().asInt();
	FEIMasksXObject *me = static_cast<FEIMasksXObject *>(g_lingo->_state->me.u.obj);

	int result = 0;
	if (!me->_mask.empty() && v >= me->_top && v < me->_bottom &&
			h >= me->_left && h < me->_left + me->_rowBytes - 1) {
		uint idx = (v - me->_top) * me->_rowBytes + (h - me->_left);
		if (idx < me->_mask.size())
			result = me->_mask[idx];
	}
	g_lingo->push(Datum(result));
}

} // End of namespace Director
