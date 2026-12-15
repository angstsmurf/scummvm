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

#include "common/system.h"

#include "director/director.h"
#include "director/picture.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/s/stagetocast.h"

/**************************************************
 *
 * USED IN:
 * frankenstein-mac
 * ironhelix
 *
 **************************************************/

/*
-- StageToCast.XObj vers. 1.0.1
--             Returns a handle to a bitmap of a
--             particular region of the active screen,
--             so you can assign it to a CastMember.
--
IIIII mNew  -- creates the object in RAM,
--             and is used to specify the region
--             of the screen. Four integers are in
--             order of: Top, Left, Bottom, Right.
--             Example of Lingo syntax:
-- set myObj =  StageToCast( mNew, 65, 86, 65+128, 86+240 )
--
P mGetHandle -- returns a handle to the bitmap.
--              Example of Lingo syntax:
-- set the picture of cast A11 = myObj( mGetHandle )
 */

namespace Director {

const char *StageToCastXObj::xlibName = "StageToCast";
const XlibFileDesc StageToCastXObj::fileNames[] = {
	{ "StageToCast",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				StageToCastXObj::m_new,		 4, 4,	300 },
	{ "getHandle",				StageToCastXObj::m_getHandle,		 0, 0,	300 },
	{ "dispose",				StageToCastXObj::m_dispose,		 0, 0,	300 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {

	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

StageToCastXObject::StageToCastXObject(ObjectType ObjectType) :Object<StageToCastXObject>("StageToCast") {
	_objType = ObjectType;
}

void StageToCastXObj::open(ObjectType type, const Common::Path &path) {
    StageToCastXObject::initMethods(xlibMethods);
    StageToCastXObject *xobj = new StageToCastXObject(type);
    if (type == kXtraObj) {
        g_lingo->_openXtras.push_back(xlibName);
        g_lingo->_openXtraObjects.push_back(xobj);
    }
    g_lingo->exposeXObject(xlibName, xobj);
    g_lingo->initBuiltIns(xlibBuiltins);
}

void StageToCastXObj::close(ObjectType type) {
    StageToCastXObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();

}

void StageToCastXObj::m_new(int nargs) {
	StageToCastXObject *me = static_cast<StageToCastXObject *>(g_lingo->_state->me.u.obj);

	int right = g_lingo->pop().asInt();
	int bottom = g_lingo->pop().asInt();
	int left = g_lingo->pop().asInt();
	int top = g_lingo->pop().asInt();
	me->_rect = Common::Rect(left, top, right, bottom);

	g_lingo->push(g_lingo->_state->me);
}

// Returns a picture of the stage inside the rectangle given to mNew,
// for "set the picture of cast"
void StageToCastXObj::m_getHandle(int nargs) {
	StageToCastXObject *me = static_cast<StageToCastXObject *>(g_lingo->_state->me.u.obj);

	Graphics::ManagedSurface *stage = g_director->getStage()->getSurface();
	Common::Rect rect = me->_rect;
	rect.clip(Common::Rect(stage->w, stage->h));
	if (rect.isEmpty()) {
		warning("StageToCastXObj::m_getHandle(): Empty rect %d,%d,%d,%d", me->_rect.left, me->_rect.top, me->_rect.right, me->_rect.bottom);
		g_lingo->push(Datum(0));
		return;
	}

	Picture *picture = new Picture();
	picture->_surface.create(rect.width(), rect.height(), stage->format);
	picture->_surface.copyRectToSurface(*stage, 0, 0, rect);
	if (stage->format.bytesPerPixel == 1)
		picture->copyPalette(g_director->getPalette(), g_director->getPaletteColorCount());

	Datum d;
	d.type = PICTUREREF;
	d.u.picture = new PictureReference;
	d.u.picture->_picture = picture;
	g_lingo->push(d);
}

XOBJSTUB(StageToCastXObj::m_dispose, 0)

}
