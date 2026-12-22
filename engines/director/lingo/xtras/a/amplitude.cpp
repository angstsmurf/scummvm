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

#include "common/ptr.h"
#include "audio/audiostream.h"
#include "director/director.h"
#include "director/movie.h"
#include "director/sound.h"
#include "director/window.h"
#include "director/castmember/sound.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/a/amplitude.h"

/**************************************************
 *
 * USED IN:
 * tokimemotypegs-demo-win-ja
 *
 **************************************************/

/*
-- xtra Amplitude
new object me
* ampRegister string userName, string regString -- enter user name and registration string.
ampSetSound object me, integer soundChannel, any srcCMem -- define a sound to be scanned for amplitude data, the sound channel will be polled during payback.
ampGetCurve object me -- returns a list of amplitude values for the current sound defined by SetSound(). Returns a stereo or mon list depending on the sound source.
ampGetMonoCurve object meo -- returns a list of mono amplitude values for the current sound defined by SetSound(). Always returns a mono list.
ampSetCurve object me, any ampList, integer soundChannel, integer loopStart, integer loopEnd, integer stereo -- sends a list (ampList) of values to the xtra.
ampSetLoopPoints object me, integer loopStart, integer loopEnd -- set loop points (in whole milliseconds) for Windows playback.
ampGetError object me -- returns the current error status for the Amplitude xtra.
 */

namespace Director {

const char *AmplitudeXtra::xlibName = "Amplitude";
const XlibFileDesc AmplitudeXtra::fileNames[] = {
	{ "amplitude",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",	AmplitudeXtra::m_new,	0, 0,	800 },
	{ "ampSetSound",	AmplitudeXtra::m_ampSetSound,	2, 2,	800 },
	{ "ampGetCurve",	AmplitudeXtra::m_ampGetCurve,	0, 0,	800 },
	{ "ampGetMonoCurve",	AmplitudeXtra::m_ampGetMonoCurve,	0, 0,	800 },
	{ "ampSetCurve",	AmplitudeXtra::m_ampSetCurve,	5, 5,	800 },
	{ "ampSetLoopPoints",	AmplitudeXtra::m_ampSetLoopPoints,	2, 2,	800 },
	{ "ampGetError",	AmplitudeXtra::m_ampGetError,	0, 0,	800 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "ampRegister",	AmplitudeXtra::m_ampRegister,	2, 2,	800,	HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

AmplitudeXtraObject::AmplitudeXtraObject(ObjectType ObjectType) :Object<AmplitudeXtraObject>("Amplitude") {
	_objType = ObjectType;
}

bool AmplitudeXtraObject::hasProp(const Common::String &propName) {
	static const char *const props[] = {
		"name", "scale", "resolution", "use_dB", "normalize", "smoothed",
		"ampValue", "ampValueLeft", "ampValueRight", "ampIndex"
	};
	for (const char *prop : props) {
		if (propName.equalsIgnoreCase(prop))
			return true;
	}
	return false;
}

Datum AmplitudeXtraObject::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("name"))
		return Datum(AmplitudeXtra::xlibName);
	if (propName.equalsIgnoreCase("scale"))
		return Datum(_scale);
	if (propName.equalsIgnoreCase("resolution"))
		return Datum(_resolution);
	if (propName.equalsIgnoreCase("use_dB"))
		return Datum((int)_useDB);
	if (propName.equalsIgnoreCase("normalize"))
		return Datum((int)_normalize);
	if (propName.equalsIgnoreCase("smoothed"))
		return Datum((int)_smoothed);

	if (propName.equalsIgnoreCase("ampValue")) {
		update();
		return Datum(_stereo ? (_left + _right + 1) / 2 : _left);
	}
	if (propName.equalsIgnoreCase("ampValueLeft")) {
		update();
		return Datum(_left);
	}
	if (propName.equalsIgnoreCase("ampValueRight")) {
		update();
		return Datum(_right);
	}
	if (propName.equalsIgnoreCase("ampIndex")) {
		update();
		return Datum(_index);
	}
	warning("AmplitudeXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void AmplitudeXtraObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	int v = value.asInt();
	if (propName.equalsIgnoreCase("scale") || propName.equalsIgnoreCase("resolution")) {
		if (v < 1 || v > 0x7fff) {
			warning("AmplitudeXtra::setProp: %s out of range: %d", propName.c_str(), v);
			return;
		}
		if (propName.equalsIgnoreCase("scale"))
			_scale = v;
		else
			_resolution = v;
	} else if (propName.equalsIgnoreCase("use_dB")) {
		if (v)
			warning("STUB: AmplitudeXtra: use_dB");
		_useDB = v != 0;
	} else if (propName.equalsIgnoreCase("normalize")) {
		if (v)
			warning("STUB: AmplitudeXtra: normalize");
		_normalize = v != 0;
	} else if (propName.equalsIgnoreCase("smoothed")) {
		_smoothed = v != 0;
	} else {
		warning("AmplitudeXtra::setProp: can't set property '%s'", propName.c_str());
	}
}

// The average of each value and its neighbours. The value to the left is
// already averaged, like in the original.
static void smoothCurve(Common::Array<int> &curve) {
	for (int i = 1; i + 1 < (int)curve.size(); i++)
		curve[i] = (int)((curve[i - 1] + curve[i] + curve[i + 1]) / 3.0 + 0.5);
}

// Finds the peak of each stretch of the sound, 'resolution' of them a second
void AmplitudeXtraObject::setSound(int channel, const Datum &member) {
	_soundChannel = channel;
	_curveResolution = _resolution;
	_stereo = false;
	_curve[0].clear();
	_curve[1].clear();
	_index = _left = _right = 0;

	CastMember *cast = g_director->getCurrentMovie()->getCastMember(member.asMemberID());
	if (!cast || cast->_type != kCastSound) {
		warning("AmplitudeXtra: %s is not a sound", member.asString(true).c_str());
		return;
	}
	SoundCastMember *sound = static_cast<SoundCastMember *>(cast);
	sound->load();
	if (!sound->_audio)
		return;
	Common::ScopedPtr<Audio::AudioStream> stream(sound->_audio->getAudioStream(false, false, DisposeAfterUse::YES));
	if (!stream)
		return;

	_stereo = stream->isStereo();
	const int channels = _stereo ? 2 : 1;
	const int window = MAX<int>(1, (int)((double)stream->getRate() / _resolution + 0.5));
	const double divisor = 32768.0 / _scale;

	int peak[2] = { 0, 0 };
	int count = 0;
	int side = 0;
	int16 buffer[4096];
	int length;
	while ((length = stream->readBuffer(buffer, ARRAYSIZE(buffer))) > 0) {
		for (int i = 0; i < length; i++) {
			peak[side] = MAX<int>(peak[side], ABS<int>(buffer[i]));
			if (++side < channels)
				continue;
			side = 0;
			if (++count < window)
				continue;
			count = 0;
			for (int c = 0; c < channels; c++) {
				_curve[c].push_back((int)(peak[c] / divisor + 0.5));
				peak[c] = 0;
			}
		}
	}
	// The number of values is rounded to the nearest
	if (count * 2 >= window) {
		for (int c = 0; c < channels; c++)
			_curve[c].push_back((int)(peak[c] / divisor + 0.5));
	}

	if (_smoothed) {
		for (int c = 0; c < channels; c++)
			smoothCurve(_curve[c]);
	}
}

// Reads where the channel is in the sound. The last values stay until the
// sound has begun, and past the end of the curve.
void AmplitudeXtraObject::update() {
	DirectorSound *sound = g_director->getCurrentWindow()->getSoundManager();
	if (!_soundChannel || !sound->isChannelActive(_soundChannel)) {
		_left = _right = 0;
		return;
	}
	uint32 elapsed = sound->getChannelElapsedTime(_soundChannel);
	uint index = (uint)((double)elapsed * _curveResolution / 1000.0 + 0.5);
	if (!elapsed || index >= _curve[0].size())
		return;
	_index = index;
	_left = _curve[0][index];
	_right = _stereo ? _curve[1][index] : _left;
}

void AmplitudeXtra::open(ObjectType type, const Common::Path &path) {
	AmplitudeXtraObject::initMethods(xlibMethods);
	AmplitudeXtraObject *xobj = new AmplitudeXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void AmplitudeXtra::close(ObjectType type) {
	AmplitudeXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void AmplitudeXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Every serial number is accepted
void AmplitudeXtra::m_ampRegister(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(0));
}

void AmplitudeXtra::m_ampSetSound(int nargs) {
	ARGNUMCHECK(2);
	AmplitudeXtraObject *me = static_cast<AmplitudeXtraObject *>(g_lingo->_state->me.u.obj);
	Datum member = g_lingo->pop();
	int channel = g_lingo->pop().asInt();
	me->setSound(channel, member);
	g_lingo->push(Datum(0));
}

XOBJSTUB(AmplitudeXtra::m_ampGetCurve, 0)
XOBJSTUB(AmplitudeXtra::m_ampGetMonoCurve, 0)
XOBJSTUB(AmplitudeXtra::m_ampSetCurve, 0)
XOBJSTUB(AmplitudeXtra::m_ampSetLoopPoints, 0)
XOBJSTUB(AmplitudeXtra::m_ampGetError, 0)

} // End of namespace Director
