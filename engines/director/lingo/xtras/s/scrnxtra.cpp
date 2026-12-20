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
#include "graphics/managed_surface.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/picture.h"
#include "director/score.h"
#include "director/window.h"
#include "director/castmember/bitmap.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/s/scrnxtra.h"

/**************************************************
 *
 * USED IN:
 * The Jolly Postman's Party
 *
 **************************************************/

/*
-- ScrnXtra v2.0.2 of 3-Apr-97 by Kent Kersten
-- Copyright (c) 1996-1997 Little Planet Publishing.  All rights reserved.
-- For updates see http://www.littleplanet.com/kent/kent.html
-- Contact the author at kent@littleplanet.com
-- This no-charge Xtra may be freely distributed as long as it is
-- accompanied by its documentation and sample movie.
-- Stage Capture Functions --
* StageToMember int left, int top, int right, int bottom, any memberNumOrName, *
* StageResizeToMember int left, int top, int right, int bottom, int newWidth, int newHeight, any memberNumOrName, *
* StageToClipboard int left, int top, int right, int bottom
* StageResizeToClipboard int left, int top, int right, int bottom, int newWidth, int newHeight
* StageToFile int left, int top, int right, int bottom, string filename
* StageResizeToFile int left, int top, int right, int bottom, int newWidth, int newHeight, string filename
-- Screen Capture Functions --
* ScreenToMember int left, int top, int right, int bottom, any memberNumOrName, *
* ScreenResizeToMember int left, int top, int right, int bottom, int newWidth, int newHeight, any memberNumOrName, *
* ScreenToClipboard int left, int top, int right, int bottom
* ScreenResizeToClipboard int left, int top, int right, int bottom, int newWidth, int newHeight
* ScreenToFile int left, int top, int right, int bottom, string filename
* ScreenResizeToFile int left, int top, int right, int bottom, int newWidth, int newHeight, string filename
 */

namespace Director {

const char *ScrnXtra::xlibName = "ScrnXtra";
const XlibFileDesc ScrnXtra::fileNames[] = {
	{ "scrnxtra",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				ScrnXtra::m_new,		 0, 0,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "StageToMember", ScrnXtra::m_StageToMember, 5, 6, 500, HBLTIN },
	{ "StageToClipboard", ScrnXtra::m_StageToClipboard, 4, 4, 500, HBLTIN },
	{ "StageToFile", ScrnXtra::m_StageToFile, 5, 5, 500, HBLTIN },
	{ "StageResizeToMember", ScrnXtra::m_StageResizeToMember, 7, 8, 500, HBLTIN },
	{ "StageResizeToClipboard", ScrnXtra::m_StageResizeToClipboard, 6, 6, 500, HBLTIN },
	{ "StageResizeToFile", ScrnXtra::m_StageResizeToFile, 7, 7, 500, HBLTIN },
	{ "ScreenToMember", ScrnXtra::m_ScreenToMember, 5, 6, 500, HBLTIN },
	{ "ScreenToClipboard", ScrnXtra::m_ScreenToClipboard, 4, 4, 500, HBLTIN },
	{ "ScreenToFile", ScrnXtra::m_ScreenToFile, 5, 5, 500, HBLTIN },
	{ "ScreenResizeToMember", ScrnXtra::m_ScreenResizeToMember, 7, 8, 500, HBLTIN },
	{ "ScreenResizeToClipboard", ScrnXtra::m_ScreenResizeToClipboard, 6, 6, 500, HBLTIN },
	{ "ScreenResizeToFile", ScrnXtra::m_ScreenResizeToFile, 7, 7, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

ScrnXtraObject::ScrnXtraObject(ObjectType ObjectType) :Object<ScrnXtraObject>("ScrnXtra") {
	_objType = ObjectType;
}

bool ScrnXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum ScrnXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(ScrnXtra::xlibName);
	warning("ScrnXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void ScrnXtra::open(ObjectType type, const Common::Path &path) {
	ScrnXtraObject::initMethods(xlibMethods);
	ScrnXtraObject *xobj = new ScrnXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void ScrnXtra::close(ObjectType type) {
	ScrnXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void ScrnXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Copies a part of the stage into a bitmap member
static void captureToMember(int nargs, bool resize) {
	int castLib = 0;
	// The castLib is an optional argument after the member
	if (nargs > (resize ? 7 : 5))
		castLib = g_lingo->pop().asInt();
	CastMemberID memberID = g_lingo->pop().asMemberID(kCastTypeAny, castLib);
	int newHeight = resize ? g_lingo->pop().asInt() : 0;
	int newWidth = resize ? g_lingo->pop().asInt() : 0;
	int bottom = g_lingo->pop().asInt();
	int right = g_lingo->pop().asInt();
	int top = g_lingo->pop().asInt();
	int left = g_lingo->pop().asInt();

	Movie *movie = g_director->getCurrentMovie();
	Cast *cast = movie->getCast(memberID);
	int width = right - left;
	int height = bottom - top;
	if (!cast || memberID.member <= 0 || width <= 0 || height <= 0) {
		warning("ScrnXtra: Can't copy %d,%d,%d,%d to %s", left, top, right, bottom, memberID.asString().c_str());
		g_lingo->push(Datum(-1));
		return;
	}
	if (newWidth < 1 || newHeight < 1) {
		newWidth = width;
		newHeight = height;
	}

	// Director has drawn the first frame of a movie when its startMovie
	// handler runs. ScummVM draws it later, so compose that frame here:
	// Jolly Postman's Party starts its card with a copy of the empty page.
	Window *window = g_director->getStage();
	Graphics::ManagedSurface *stage = window->getSurface();
	Graphics::ManagedSurface firstFrame;
	if (window->_newMovieFirstDraw) {
		firstFrame.create(stage->w, stage->h, stage->format);
		window->render(true, &firstFrame);
		window->_newMovieFirstDraw = true;
		stage = &firstFrame;
	}
	Graphics::Surface area;
	area.create(width, height, stage->format);
	Common::Rect src(left, top, right, bottom);
	src.clip(Common::Rect(stage->w, stage->h));
	if (!src.isEmpty())
		area.copyRectToSurface(*stage, src.left - left, src.top - top, src);

	Picture *picture = new Picture();
	if (newWidth != width || newHeight != height) {
		Graphics::Surface *scaled = area.scale(newWidth, newHeight);
		picture->_surface.copyFrom(*scaled);
		scaled->free();
		delete scaled;
	} else {
		picture->_surface.copyFrom(area);
	}
	area.free();
	if (stage->format.bytesPerPixel == 1)
		picture->copyPalette(g_director->getPalette(), g_director->getPaletteColorCount());

	Datum d;
	d.type = PICTUREREF;
	d.u.picture = new PictureReference;
	d.u.picture->_picture = picture;

	CastMember *member = movie->getCastMember(memberID);
	if (!member || member->_type != kCastBitmap) {
		member = new BitmapCastMember(cast, memberID.member);
		cast->createCastMember(memberID.member, member);
		movie->getScore()->refreshPointersForCastMemberID(memberID);
	}
	member->setField(kThePicture, d);
	movie->markModified(memberID);
	g_lingo->push(Datum(0));
}

void ScrnXtra::m_StageToMember(int nargs) {
	captureToMember(nargs, false);
}

void ScrnXtra::m_StageResizeToMember(int nargs) {
	captureToMember(nargs, true);
}

// The stage covers the whole screen
void ScrnXtra::m_ScreenToMember(int nargs) {
	captureToMember(nargs, false);
}

void ScrnXtra::m_ScreenResizeToMember(int nargs) {
	captureToMember(nargs, true);
}

XOBJSTUB(ScrnXtra::m_StageToClipboard, 0)
XOBJSTUB(ScrnXtra::m_StageResizeToClipboard, 0)
XOBJSTUB(ScrnXtra::m_StageToFile, 0)
XOBJSTUB(ScrnXtra::m_StageResizeToFile, 0)
XOBJSTUB(ScrnXtra::m_ScreenToClipboard, 0)
XOBJSTUB(ScrnXtra::m_ScreenResizeToClipboard, 0)
XOBJSTUB(ScrnXtra::m_ScreenToFile, 0)
XOBJSTUB(ScrnXtra::m_ScreenResizeToFile, 0)

} // End of namespace Director
