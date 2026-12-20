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
 * -- FEIPrefs External Factory.
 * FEIPrefs
 * I      mNew                --Creates a new instance of the XObject
 * X      mDispose            --Disposes of XObject instance
 * S      mName               --Returns the XObject name (FEIPref)
 * ISS    mPrefAppName        -- GroupName,AppName
 * ISSS    mPrefWriteString    -- Section,Entry,String
 * ISSI    mPrefWriteInteger    -- Section,Entry,Integer
 * ISSI    mPrefReadInteger    -- Section,Entry,Default
 * SSSS    mPrefReadString    -- Section,Entry,Default
 */

#include "director/director.h"
#include "director/util.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/xlibs/f/feiprefs.h"


namespace Director {

const char *const FEIPrefsXObj::xlibName = "FEIPrefs";
const XlibFileDesc FEIPrefsXObj::fileNames[] = {
	{ "feiprefs",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",   FEIPrefsXObj::m_new,							0,	0,	400 },	// D4
	{ "PrefAppName",   FEIPrefsXObj::m_prefAppName,			2,	2,	400 },	// D4
	{ "PrefWriteString",   FEIPrefsXObj::m_prefWriteString,	3,	3,	400 },	// D4
	{ "PrefWriteInteger",   FEIPrefsXObj::m_prefWriteString,	3,	3,	400 },	// D4
	{ "PrefReadInteger",   FEIPrefsXObj::m_prefReadInteger,	3,	3,	400 },	// D4
	{ "PrefReadString",   FEIPrefsXObj::m_prefReadString,	3,	3,	400 },	// D4
	{ nullptr, nullptr, 0, 0, 0 }
};

void FEIPrefsXObj::open(ObjectType type, const Common::Path &path) {
   if (type == kXObj) {
		FEIPrefsXObject::initMethods(xlibMethods);
		FEIPrefsXObject *xobj = new FEIPrefsXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
   }
}

void FEIPrefsXObj::close(ObjectType type) {
   if (type == kXObj) {
		FEIPrefsXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
   }
}


FEIPrefsXObject::FEIPrefsXObject(ObjectType ObjectType) : Object<FEIPrefsXObject>("FEIPrefs") {
	_objType = ObjectType;
}

void FEIPrefsXObj::m_new(int nargs) {
	g_lingo->push(g_lingo->_state->me);
}

// The settings are in <AppName>.ini
void FEIPrefsXObj::m_prefAppName(int nargs) {
	Common::String appName = g_lingo->pop().asString();
	g_lingo->pop(); // GroupName
	FEIPrefsXObject *me = static_cast<FEIPrefsXObject *>(g_lingo->_state->me.u.obj);
	me->_fileName = appName + ".ini";
	g_lingo->push(Datum(1));
}

void FEIPrefsXObj::m_prefWriteString(int nargs) {
	Common::String value = g_lingo->pop().asString();
	Common::String entry = g_lingo->pop().asString();
	Common::String section = g_lingo->pop().asString();
	FEIPrefsXObject *me = static_cast<FEIPrefsXObject *>(g_lingo->_state->me.u.obj);
	g_lingo->push(Datum(writeIniSetting(me->_fileName, section, entry, value) ? 1 : 0));
}

void FEIPrefsXObj::m_prefReadInteger(int nargs) {
	int result = g_lingo->pop().asInt();
	Common::String entry = g_lingo->pop().asString();
	Common::String section = g_lingo->pop().asString();
	FEIPrefsXObject *me = static_cast<FEIPrefsXObject *>(g_lingo->_state->me.u.obj);
	Common::String value;
	if (readIniSetting(me->_fileName, section, entry, value))
		result = atoi(value.c_str());
	g_lingo->push(Datum(result));
}

void FEIPrefsXObj::m_prefReadString(int nargs) {
	Common::String value = g_lingo->pop().asString();
	Common::String entry = g_lingo->pop().asString();
	Common::String section = g_lingo->pop().asString();
	FEIPrefsXObject *me = static_cast<FEIPrefsXObject *>(g_lingo->_state->me.u.obj);
	readIniSetting(me->_fileName, section, entry, value);
	g_lingo->push(Datum(value));
}

} // End of namespace Director
