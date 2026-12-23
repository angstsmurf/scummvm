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
 * Bob the Builder: Teamwork (trailer)
 * The Legend of Lotus Spring
 * Löwenzahn 2&3
 * Oscar the Balloonist Drops into the Countryside
 * Physicus / Physikus (l'Espresso, Italian; Ruske & Pühretmaier)
 *
 *************************************/

/*
* From "Director in a Nutshell":
+----------------------------------------------------------------------------------------------------------+--------+--------+--------+
| Command                                                                                                  | System | Member | Sprite |
+==========================================================================================================+========+========+========+
| canUseQuicktimeStreaming()                                                                               | ✓      |        |        |
| isUsingQuicktimeStreaming()                                                                              | ✓      |        |        |
| interface (xtra "QuickTimeSupport")                                                                      | ✓      |        |        |
| mMessageList (xtra "QuickTimeSupport")                                                                   | ✓      |        |        |
| new (#quickTimeMedia)                                                                                    | ✓      |        |        |
| qtRegisterAccessKey (category, key)                                                                      | ✓      |        |        |
| qtUnRegisterAccessKey (category, key)                                                                    | ✓      |        |        |
| quickTimeVersion()                                                                                       | ✓      |        |        |
| setTrackEnabled (sprite qtSprite, track)                                                                 |        |        | ✓      |
| trackCount (member qtMember); trackCount (sprite qtSprite)                                               |        | ✓      | ✓      |
| trackEnabled (sprite qtSprite, track)                                                                    |        |        | ✓      |
| trackText (sprite qtSprite, track)                                                                       |        |        | ✓      |
| trackType (member qtMember, track); trackType (sprite qtSprite, track)                                   |        | ✓      | ✓      |
| useQuickTimeStreaming (TRUE | FALSE)                                                                     | ✓      |        |        |
| VREnableHotSpot (sprite qtvrSprite, hotSpotID, TRUE | FALSE)                                             |        |        | ✓      |
| VRGetHotSpotRect (sprite qtvrSprite, hotSpotID)                                                          |        |        | ✓      |
| VRNudge (sprite qtvrSprite, #left | #upLeft | #up | #upRight | #right | #downRight | #down | #downLeft)  |        |        | ✓      |
| VRPtToHotSpotID (sprite qtvrSprite, point(the mouseH, the mouseV))                                       |        |        | ✓      |
| VRswing (sprite qtvrSprite, pan, tilt, fieldOfView)                                                      |        |        | ✓      |
+----------------------------------------------------------------------------------------------------------+--------+--------+--------+
*/

#include "image/codecs/svq3_crypt.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/q/qtsupport.h"


namespace Director {

const char *QTSupport::xlibName = "QuickTimeSupport";
const XlibFileDesc QTSupport::fileNames[] = {
	{ "QuickTime Asset",	nullptr },
	{ "QuickTime Asset PPC", nullptr },	// Mean City: Learn Spanish or Die! (Mac)
	{ "QTASSET",			nullptr },
	{ "QT3Asset",			nullptr },	// QuickTime 3 Asset Xtra
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",						QTSupport::m_new,						1, 1,  600 },
	{ "CanUseQuickTimeStreaming",	QTSupport::m_canUseQuicktimeStreaming,	0, 0,  600 },
	{ "UseQuickTimeStreaming",		QTSupport::m_useQuickTimeStreaming,		1, 1,  600 },
	{ "IsUsingQuickTimeStreaming",	QTSupport::m_isUsingQuicktimeStreaming,	0, 0,  600 },
	// { "interface",					QTSupport::m_interface,					1, 1,  600 },
	// { "mMessageList",				QTSupport::m_mMessageList,				1, 1,  600 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "QuickTimeVersion",			QTSupport::m_quickTimeVersion,			0, 0,  600, HBLTIN },
	{ "qtRegisterAccessKey",		QTSupport::m_qtRegisterAccessKey,		2, 2,  600, HBLTIN },
	{ "qtUnRegisterAccessKey",		QTSupport::m_qtUnRegisterAccessKey,		2, 2,  600, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

QTSupportXObject::QTSupportXObject(ObjectType ObjectType) :Object<QTSupportXObject>("RegistryReader") {
	_objType = ObjectType;
}

bool QTSupportXObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum QTSupportXObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(QTSupport::xlibName);
	warning("QTSupport::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void QTSupport::open(ObjectType type, const Common::Path &path) {
    QTSupportXObject::initMethods(xlibMethods);
    QTSupportXObject *xobj = new QTSupportXObject(type);
    if (type == kXtraObj) {
        g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
    g_lingo->exposeXObject(xlibName, xobj);
    g_lingo->initBuiltIns(xlibBuiltins);
}

void QTSupport::close(ObjectType type) {
    QTSupportXObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();
}


XOBJSTUB(QTSupport::m_new, "")
XOBJSTUB(QTSupport::m_canUseQuicktimeStreaming, "")
XOBJSTUB(QTSupport::m_isUsingQuicktimeStreaming, "")
XOBJSTUB(QTSupport::m_interface, "")
XOBJSTUB(QTSupport::m_mMessageList, "")

#ifdef USE_SVQ1
// Only the video decoder uses access keys, and only those of this category
static bool isSorensonCategory(const Common::String &category) {
	if (category.equalsIgnoreCase("Sorenson Media"))
		return true;

	warning("QTSupport: Access keys of the category '%s' are not supported", category.c_str());
	return false;
}
#endif

void QTSupport::m_qtRegisterAccessKey(int nargs) {
	const Common::String key = g_lingo->pop().asString();
	const Common::String category = g_lingo->pop().asString();

#ifdef USE_SVQ1
	if (isSorensonCategory(category))
		Image::SVQ3AccessKeys::instance().add(key);
#endif
	g_lingo->push(Datum());
}

void QTSupport::m_qtUnRegisterAccessKey(int nargs) {
	const Common::String key = g_lingo->pop().asString();
	const Common::String category = g_lingo->pop().asString();

#ifdef USE_SVQ1
	if (isSorensonCategory(category))
		Image::SVQ3AccessKeys::instance().remove(key);
#endif
	g_lingo->push(Datum());
}

void QTSupport::m_quickTimeVersion(int nargs) {
	// Same as the builtin. Bob the Builder: Teamwork asks for 5 or later.
	g_lingo->push(Datum(5.0));
}

XOBJSTUB(QTSupport::m_useQuickTimeStreaming, "")
} // End of namespace Director
