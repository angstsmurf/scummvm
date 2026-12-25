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


/*
 *  The MCI documentation is: https://learn.microsoft.com/en-us/windows/win32/multimedia/mci
 *  Based on sources from Wine: https://github.com/wine-mirror/wine/blob/master/dlls/winmm/mci.c
 *  Table structure and algorithms also described in: https://patentimages.storage.googleapis.com/ad/06/7a/48766ca9df6fbc/US6397263.pdf
 */

#include "audio/audiostream.h"
#include "audio/decoders/wave.h"
#include "audio/midiparser.h"
#include "audio/midiplayer.h"

#include "common/macresman.h"

#include "director/director.h"
#include "director/score.h"
#include "director/sound.h"
#include "director/util.h"
#include "director/window.h"

namespace Director {

/**
 * The MCI "sequencer" device. It holds the songs that are open, by alias, and
 * plays one of them at a time, as the MIDI port can only be used once.
 */
class MidiSequencer : public Audio::MidiPlayer {
public:
	MidiSequencer();
	~MidiSequencer() override;

	bool hasSong(const Common::String &alias) const { return _songs.contains(alias); }
	bool open(const Common::String &alias, Common::SeekableReadStream &file);
	void close(const Common::String &alias);
	// Positions are in sixteenth notes. A negative one means the place where
	// the song was stopped.
	bool play(const Common::String &alias, int from);
	void stopSong(const Common::String &alias);
	void pauseSong(const Common::String &alias);
	void resumeSong(const Common::String &alias);
	const char *getMode(const Common::String &alias);
	// For the pause of the whole engine
	void hold(bool on);

	void stop() override;

protected:
	void endOfTrack() override;
	void onTimer() override;
	void sendToChannel(byte ch, uint32 b) override;

private:
	struct Song {
		Common::Array<byte> data;
		uint ticksPerSixteenth = 1;
		uint32 tick = 0;
		bool paused = false;
		bool isDualMode = false;
	};

	static bool isDualMode(const Common::Array<byte> &data);
	bool isCurrent(const Common::String &alias) const { return _parser && _current.equalsIgnoreCase(alias); }

	Common::HashMap<Common::String, Song, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _songs;
	Common::String _current;
	bool _isHeld = false;
	bool _skipBaseLevel = false;
};

MidiSequencer::MidiSequencer() {
	createDriver();
	if (_driver->open() != 0)
		warning("MidiSequencer: Could not open the MIDI driver");
	_driver->setTimerCallback(this, &timerCallback);
	syncVolume();
}

MidiSequencer::~MidiSequencer() {
	stop();
}

bool MidiSequencer::open(const Common::String &alias, Common::SeekableReadStream &file) {
	Song song;
	song.data.resize(file.size());
	if (song.data.size() < 14 || file.read(song.data.data(), song.data.size()) != song.data.size())
		return false;

	// .rmi files wrap the song in a RIFF chunk
	uint header = 0;
	if (!memcmp(song.data.data(), "RIFF", 4))
		header = 20;
	if (song.data.size() < header + 14 || memcmp(song.data.data() + header, "MThd", 4))
		return false;
	song.data.erase(song.data.begin(), song.data.begin() + header);

	uint16 division = READ_BE_UINT16(song.data.data() + 12);
	if (!(division & 0x8000))
		song.ticksPerSixteenth = MAX(division / 4, 1);

	song.isDualMode = isDualMode(song.data);
	_songs[alias] = song;
	return true;
}

// Songs written by the Windows 3.1 guidelines hold the music twice: channels 1
// to 10 are for "extended" synthesizers and channels 13 to 16 have a simpler
// version for "base-level" ones, each with its drums on the last channel. The
// MIDI Mapper let only one of the two through. BODYPARK's MOUT.MID is one.
bool MidiSequencer::isDualMode(const Common::Array<byte> &data) {
	uint16 channels = 0;
	uint pos = 8 + READ_BE_UINT32(&data[4]);

	while (pos < data.size() && data.size() - pos >= 8) {
		const bool isTrack = !memcmp(&data[pos], "MTrk", 4);
		const uint32 size = READ_BE_UINT32(&data[pos + 4]);
		pos += 8;
		const uint end = pos + MIN<uint32>(size, data.size() - pos);
		byte status = 0;

		auto readVLQ = [&]() {
			uint32 value = 0;
			for (int i = 0; i < 4 && pos < end; i++) {
				const byte b = data[pos++];
				value = (value << 7) | (b & 0x7F);
				if (!(b & 0x80))
					break;
			}
			return value;
		};

		while (isTrack && pos < end) {
			readVLQ(); // delta time
			if (pos >= end)
				break;
			if (data[pos] & 0x80)
				status = data[pos++];

			if (status >= 0xF0) {
				if (status == 0xFF)
					pos++; // meta event type
				const uint32 length = readVLQ();
				if (pos >= end || length > end - pos)
					break;
				pos += length;
			} else if (status >= 0x80) {
				if ((status & 0xF0) == 0x90)
					channels |= 1 << (status & 0x0F);
				pos += ((status & 0xE0) == 0xC0) ? 1 : 2;
			} else {
				break;
			}
		}
		pos = end;
	}

	const uint16 bothDrums = (1 << 9) | (1 << 15);
	const uint16 unused = (1 << 10) | (1 << 11);
	return (channels & bothDrums) == bothDrums && !(channels & unused);
}

void MidiSequencer::close(const Common::String &alias) {
	stopSong(alias);
	_songs.erase(alias);
}

bool MidiSequencer::play(const Common::String &alias, int from) {
	// Another song has the MIDI port
	if (_isPlaying && !isCurrent(alias))
		return false;

	stopSong(alias);
	stop();

	Song &song = _songs[alias];
	if (from >= 0)
		song.tick = from * song.ticksPerSixteenth;

	Common::StackLock lock(_mutex);
	_parser = MidiParser::createParser_SMF();
	if (!_parser->loadMusic(song.data.data(), song.data.size())) {
		warning("MidiSequencer: Could not read the song %s", alias.c_str());
		delete _parser;
		_parser = nullptr;
		return false;
	}
	_parser->setMidiDriver(this);
	_parser->setTimerRate(_driver->getBaseTempo());
	_parser->setTrack(0);
	_current = alias;
	_skipBaseLevel = song.isDualMode;
	// Beyond the end there is nothing left to play
	_isPlaying = !song.tick || _parser->jumpToTick(song.tick, true, true, true);
	return true;
}

void MidiSequencer::stop() {
	Common::StackLock lock(_mutex);
	if (_parser && _songs.contains(_current) && _isPlaying)
		_songs[_current].tick = _parser->getTick();
	Audio::MidiPlayer::stop();
}

void MidiSequencer::stopSong(const Common::String &alias) {
	if (isCurrent(alias))
		stop();
	if (_songs.contains(alias))
		_songs[alias].paused = false;
}

void MidiSequencer::pauseSong(const Common::String &alias) {
	if (!isCurrent(alias) || !_isPlaying)
		return;
	stop();
	_songs[alias].paused = true;
}

void MidiSequencer::resumeSong(const Common::String &alias) {
	if (_songs[alias].paused)
		play(alias, -1);
}

const char *MidiSequencer::getMode(const Common::String &alias) {
	if (isCurrent(alias) && _isPlaying)
		return "playing";
	return _songs[alias].paused ? "paused" : "stopped";
}

void MidiSequencer::hold(bool on) {
	Common::StackLock lock(_mutex);
	_isHeld = on;
	if (!_parser || !_isPlaying)
		return;
	if (on)
		_parser->pausePlaying();
	else
		_parser->resumePlaying();
}

void MidiSequencer::endOfTrack() {
	// Called by the parser, which can't be deleted here
	if (_songs.contains(_current))
		_songs[_current].tick = _parser->getTick();
	_isPlaying = false;
}

void MidiSequencer::onTimer() {
	if (!_isHeld)
		Audio::MidiPlayer::onTimer();
}

void MidiSequencer::sendToChannel(byte ch, uint32 b) {
	if (_skipBaseLevel && ch >= 12)
		return;

	const bool isNew = !_channelsTable[ch];
	Audio::MidiPlayer::sendToChannel(ch, b);
	// Channels whose song sets no volume follow the volume setting as well
	if (isNew && _channelsTable[ch] && (b & 0xFFF0) != 0x07B0)
		_channelsTable[ch]->volume(_channelsVolume[ch] * _masterVolume / 255);
}

enum MCITokenType {
	MCI_PLAY,
	MCI_OPEN,
	MCI_CLOSE,
	MCI_STATUS,
	MCI_RECORD,
	MCI_SEEK,
	MCI_STOP,
	MCI_PAUSE,
	MCI_GETDEVCAPS,
	MCI_SYSINFO,
	MCI_BREAK,
	MCI_SOUND,
	MCI_SAVE,
	MCI_LOAD,
	MCI_RESUME,
	MCI_SET,
	MCI_INFO,
};


enum MCIDataType {
	MCI_COMMAND_HEAD,
	MCI_END_COMMAND,
	MCI_END_COMMAND_LIST,
	MCI_CONSTANT,
	MCI_END_CONSTANT,
	MCI_RETURN,

	MCI_FLAG,
	MCI_INTEGER,
	MCI_STRING,
	MCI_RECT,
	MCI_DWORD_PTR,
};

typedef struct MCITokenData {
	MCIDataType type;
	Common::String string;
	int integer = 0;
} MCITokenData;

typedef struct MCICommand {
	MCITokenType id;
	uint flags = 0;
	Common::String device; /* MCI device name */
	Common::HashMap<Common::String, MCITokenData> parameters;
} MCICommand;

enum MCIError {
	MCIERR_NO_ERROR,
	MCIERR_UNRECOGNISED_COMMAND,
	MCIERR_STRING_PARSE,
};

struct CmdTableRow {
	const char *keystr;
	int flag;
	int num;
	MCIDataType data_type;
};

static const CmdTableRow table[] = {
	{"open"			,MCI_OPEN		,0			,MCI_COMMAND_HEAD},
	{""				,MCI_INTEGER	,0			,MCI_RETURN},
	{"device"		,0x00000001L	,-1			,MCI_STRING},
	{"elementname"	,0x00000002L	,-1			,MCI_STRING},
	{"alias"		,0x00000400L	,-1			,MCI_STRING},
	{"type"			,0x00002000L	,-1			,MCI_STRING},
	{"shareable"	,0x00000100L	,-1			,MCI_FLAG},
	{"buffer"		,0x00020000L	,-1			,MCI_INTEGER},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{"type"			,0x00002000L	,-1			,MCI_STRING},
	{"element"		,0x00000200L	,-1			,MCI_STRING},
	{"alias"		,0x00000400L	,-1			,MCI_STRING},
	{"shareable"	,0x00000100L	,-1			,MCI_FLAG},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"close"		,MCI_CLOSE		,0			,MCI_COMMAND_HEAD},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"play"			,MCI_PLAY		,0			,MCI_COMMAND_HEAD},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{"from"			,0x00000004L	,-1			,MCI_INTEGER},
	{"to"			,0x00000008L	,-1			,MCI_INTEGER},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"status"		,MCI_STATUS		,0			,MCI_COMMAND_HEAD},
	{""				,MCI_DWORD_PTR	,0			,MCI_RETURN},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{""				,0x00000100L	,-1			,MCI_CONSTANT},
	{"position"		,0x00000002L	,-1			,MCI_INTEGER},
	{"length"		,0x00000001L	,-1			,MCI_INTEGER},
	{"number of tracks",-1			,0x00000003L,MCI_INTEGER},
	{"ready"		,0x00000007L	,-1			,MCI_INTEGER},
	{"mode"			,0x00000004L	,-1			,MCI_INTEGER},
	{"time format"	,-1				,0x00000006L,MCI_INTEGER},
	{"current track",-1				,0x00000008L,MCI_INTEGER},
	{""				,0x00000000L	,-1			,MCI_END_CONSTANT},
	{"track"		,0x00000010L	,-1			,MCI_INTEGER},
	{"start"		,0x00000200L	,-1			,MCI_FLAG},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"record"		,MCI_RECORD		,0			,MCI_COMMAND_HEAD},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{"from"			,0x00000004L	,-1			,MCI_INTEGER},
	{"to"			,0x00000008L	,-1			,MCI_INTEGER},
	{"insert"		,0x00000100L	,-1			,MCI_FLAG},
	{"overwrite"	,0x00000200L	,-1			,MCI_FLAG},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"seek"			,MCI_SEEK		,0			,MCI_COMMAND_HEAD},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{"to start"		,0x00000100L	,-1			,MCI_FLAG},
	{"to end"		,0x00000200L	,-1			,MCI_FLAG},
	{"to"			,0x00000008L	,-1			,MCI_INTEGER},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"stop"			,MCI_STOP		,0			,MCI_COMMAND_HEAD},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"pause"		,MCI_PAUSE		,0			,MCI_COMMAND_HEAD},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"capability"	,MCI_GETDEVCAPS	,0			,MCI_COMMAND_HEAD},
	{""				,MCI_INTEGER	,0			,MCI_RETURN},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{""				,0x00000100L	,-1			,MCI_CONSTANT},
	{"can record"	,0x00000001L	,-1			,MCI_INTEGER},
	{"has audio"	,0x00000002L	,-1			,MCI_INTEGER},
	{"has video"	,0x00000003L	,-1			,MCI_INTEGER},
	{"uses files"	,0x00000005L	,-1			,MCI_INTEGER},
	{"compound device",0x00000006L	,-1			,MCI_INTEGER},
	{"device type"	,0x00000004L	,-1			,MCI_INTEGER},
	{"can eject"	,0x00000007L	,-1			,MCI_INTEGER},
	{"can play"		,0x00000008L	,-1			,MCI_INTEGER},
	{"can save"		,0x00000009L	,-1			,MCI_INTEGER},
	{""				,0x00000000L	,-1			,MCI_END_CONSTANT},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"info"			,MCI_INFO		,0			,MCI_COMMAND_HEAD},
	{""				,MCI_STRING		,0			,MCI_RETURN},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{"product"		,0x00000100L	,-1			,MCI_FLAG},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"set"			,MCI_SET		,0		,MCI_COMMAND_HEAD},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{"time format"	,0x00000400L	,-1			,MCI_CONSTANT},
	{"milliseconds"	,0x00000000L	,-1			,MCI_INTEGER},
	{"ms"			,0x00000000L	,-1			,MCI_INTEGER},
	{""				,0x00000000L	,-1			,MCI_END_CONSTANT},
	{"door open"	,0x00000100L	,-1			,MCI_FLAG},
	{"door closed"	,0x00000200L	,-1			,MCI_FLAG},
	{"audio"		,0x00000800L	,-1			,MCI_CONSTANT},
	{"all"			,0x00000000L	,-1			,MCI_INTEGER},
	{"left"			,0x00000001L	,-1			,MCI_INTEGER},
	{"right"		,0x00000002L	,-1			,MCI_INTEGER},
	{""				,0x00000000L	,-1			,MCI_END_CONSTANT},
	{"video"		,0x00001000L	,-1			,MCI_FLAG},
	{"on"			,0x00002000L	,-1			,MCI_FLAG},
	{"off"			,0x00004000L	,-1			,MCI_FLAG},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"sysinfo"		,MCI_SYSINFO	,0			,MCI_COMMAND_HEAD},
	{""				,MCI_STRING		,0			,MCI_RETURN},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{"quantity"		,0x00000100L	,-1			,MCI_FLAG},
	{"open"			,0x00000200L	,-1			,MCI_FLAG},
	{"installname"	,0x00000800L	,-1			,MCI_FLAG},
	{"name"			,0x00000400L	,-1			,MCI_INTEGER},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"break"		,MCI_BREAK		,0			,MCI_COMMAND_HEAD},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{"on"			,0x00000100L	,-1			,MCI_INTEGER},
	{"off"			,0x00000400L	,-1			,MCI_FLAG},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"sound"		,MCI_SOUND		,0			,MCI_COMMAND_HEAD},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"save"			,MCI_SAVE		,0			,MCI_COMMAND_HEAD},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{""				,0x00000100L	,-1			,MCI_STRING},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"load"			,MCI_LOAD		,0			,MCI_COMMAND_HEAD},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{""				,0x00000100L	,-1			,MCI_STRING},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},

	{"resume"		,MCI_RESUME		,0			,MCI_COMMAND_HEAD},
	{"notify"		,0x00000001L	,-1			,MCI_FLAG},
	{"wait"			,0x00000002L	,-1			,MCI_FLAG},
	{""				,0x00000000L	,-1			,MCI_END_COMMAND},
};

static MCIError getString(const Common::String &name, uint &idx, Common::String &str) {
	uint i_end;

	if (name[idx] == '"' || name[idx] == '\'') { /* Quoted string */
		char quote = name[idx];
		i_end = name.findFirstOf(quote, idx + 1);
		if (i_end == Common::String::npos) {
			return MCIERR_STRING_PARSE; /* Unterminated string */
		}
		str = name.substr(idx + 1, i_end - idx - 1);
		idx = i_end + 2;
	} else { /* No quotes, so just find the next space */
		i_end = name.findFirstOf(' ', idx);
		if (i_end == Common::String::npos) {
			i_end = name.size();
		}

		str = name.substr(idx, i_end - idx);
		idx = i_end + 1;
	}

	debugC(5, kDebugLingoExec, "get_string(): Got string \"%s\"", str.c_str());
	return MCIERR_NO_ERROR;
}

static void createTokenList(Common::StringArray &tokenList, const Common::String &name) {
	uint idx = 0;

	while (idx < name.size()) {
		Common::String str;
		MCIError err = getString(name, idx, str);

		if (err != MCIERR_NO_ERROR) {
			break;
		}
		tokenList.push_back(str);
	}
}

static MCIError parseMCICommand(const Common::String &name, MCICommand &parsedCmd) {
	Common::StringArray token_list;
	createTokenList(token_list, name);

	uint i_token = 0;
	int i_table = 0;
	int tableStart = -1, tableEnd = -1;

	// Every command names a device
	if (token_list.size() < 2)
		return MCIERR_STRING_PARSE;

	Common::String &verb = token_list[0];

	/* Find the table section corresponding to the command's verb. */
	for (auto& cmd : table) {
		if ((tableStart < 0) && (cmd.data_type == MCI_COMMAND_HEAD) && verb.equalsIgnoreCase(cmd.keystr)) {
			tableStart = i_table;
		} else if ((tableStart >= 0) && (cmd.data_type == MCI_END_COMMAND)) {
			tableEnd = i_table;
			break;
		}
		i_table++;
	}

	debugC(5, kDebugLingoExec, "parseMCICommand(): tableStart: %d, tableEnd: %d", tableStart, tableEnd);
	if (tableStart == -1 || tableEnd == -1) {
		warning("parseMCICommand(): Verb %s not found in table", verb.c_str());
		return MCIERR_UNRECOGNISED_COMMAND;
	}

	auto cmd = table[tableStart];
	parsedCmd.id = (MCITokenType)cmd.flag;
	parsedCmd.flags = cmd.num;

	/* The MCI device will ALWAYS be the second token. */
	parsedCmd.device = token_list[1];

	/* Parse the rest of the arguments */
	i_token = 2;

	while (i_token < token_list.size()) {
		bool found = false;
		bool inConst = false;
		int flag, cflag = 0;
		const CmdTableRow *cmdtable, *c_cmdtable = nullptr;
		auto& token = token_list[i_token];

		for (i_table = tableStart; i_table < tableEnd; i_table++) {
			MCIDataType cmd_type = table[i_table].data_type;
			flag = table[i_table].flag;
			cmdtable = &table[i_table];

			switch (cmd_type) {
			case MCI_CONSTANT:
				c_cmdtable = cmdtable;
				inConst = true;
				cflag = flag;
				break;

			case MCI_END_CONSTANT:
				c_cmdtable = nullptr;
				inConst = false;
				cflag = 0;
				break;

			default:
				break;
			}

			if (!token.equalsIgnoreCase(table[i_table].keystr))
				continue;

			found = true;

			switch (cmd_type) {
			case MCI_COMMAND_HEAD:
			case MCI_RETURN:
			case MCI_END_COMMAND:
			case MCI_END_COMMAND_LIST:
			case MCI_CONSTANT:
			case MCI_END_CONSTANT:
				break;

			case MCI_FLAG:
				parsedCmd.flags |= flag;
				i_token++;
				break;

			case MCI_INTEGER: {
				if (inConst) { /* Handle the case where we've hit a MCI_INTEGER which is inside a MCI_CONSTANT block. */
					MCITokenData token_data;
					if (parsedCmd.parameters.tryGetVal(c_cmdtable->keystr, token_data)) {
						token_data.integer |= flag;
					} else {
						token_data.type = MCI_CONSTANT;
						token_data.integer |= flag;
						parsedCmd.parameters[c_cmdtable->keystr] = token_data;
					}
					parsedCmd.flags |= cflag;
					inConst = false;
				} else {
					parsedCmd.flags |= flag;

					MCITokenData token_data;
					token_data.type = MCI_INTEGER;
					token_data.integer = atoi(token_list[++i_token].c_str());
					parsedCmd.parameters[token] = token_data;
				}
				i_token++;
				break;
				}

			case MCI_STRING: {
				parsedCmd.flags |= flag;

				MCITokenData token_data;
				token_data.type = MCI_STRING;
				token_data.string = token_list[++i_token];
				parsedCmd.parameters[token] = token_data;
				i_token++;
				break;
				}

			default:
				warning("parseMCICommand(): Unhandled command type %d", cmd_type);
				return MCIERR_UNRECOGNISED_COMMAND;
			}
		}

		if (!found) {
			warning("parseMCICommand(): Parameter %s not found in table", token_list[i_token].c_str());
			return MCIERR_UNRECOGNISED_COMMAND;
		}
	}

	return MCIERR_NO_ERROR;
}

// The number of "status X mode" in the table above
static const int kMCIStatusMode = 4;

static void func_mciSequencer(MidiSequencer &sequencer, MCICommand &cmd) {
	switch (cmd.id) {
	case MCI_PLAY:
		if (cmd.parameters.contains("to"))
			warning("func_mciSequencer(): Playing up to a position is not supported");
		if (!sequencer.play(cmd.device, cmd.parameters.contains("from") ? cmd.parameters["from"].integer : -1))
			g_lingo->_theResult = Datum(Common::String::format("MCI Error: Could not play %s", cmd.device.c_str()));
		break;
	case MCI_STOP:
		sequencer.stopSong(cmd.device);
		break;
	case MCI_PAUSE:
		sequencer.pauseSong(cmd.device);
		break;
	case MCI_RESUME:
		sequencer.resumeSong(cmd.device);
		break;
	case MCI_CLOSE:
		sequencer.close(cmd.device);
		break;
	case MCI_STATUS:
		if (cmd.parameters.contains("") && cmd.parameters[""].integer == kMCIStatusMode)
			g_lingo->_theResult = Datum(sequencer.getMode(cmd.device));
		else
			warning("func_mciSequencer(): Unhandled status request for %s", cmd.device.c_str());
		break;
	default:
		warning("func_mciSequencer(): Unhandled MCI command: %d", cmd.id);
	}
}

void Lingo::closeAudioAlias(const Common::String &alias) {
	if (!_audioAliases.contains(alias))
		return;

	Audio::SeekableAudioStream *stream = _audioAliases[alias];
	_vm->getCurrentWindow()->getSoundManager()->stopMCI(stream);
	_audioAliases.erase(alias);
	delete stream;
}

void Lingo::closeMidiSequencer() {
	delete _midiSequencer;
	_midiSequencer = nullptr;
}

void Lingo::syncMidiVolume() {
	if (_midiSequencer)
		_midiSequencer->syncVolume();
}

void Lingo::pauseMidi(bool pause) {
	if (_midiSequencer)
		_midiSequencer->hold(pause);
}

void Lingo::func_mci(const Common::String &name) {

	MCICommand parsedCmd;
	MCIError err = parseMCICommand(name, parsedCmd);

	// b_mci() is a command that doesn't return anything, but it does set the value of
	// "the result" to any output string from the MCI driver.
	// this will be set to the empty string for anything that doesn't return a value,
	// a string representation of an integer for integer return types,
	// a string for string return types, or an error message starting with "MCI Error: "
	g_lingo->_theResult = Datum("");

	if (err != MCIERR_NO_ERROR) {
		g_lingo->_theResult = Datum(Common::String::format("MCI Error: Could not understand %s", name.c_str()));
		return;
	}

	if (_midiSequencer && parsedCmd.id != MCI_OPEN && _midiSequencer->hasSong(parsedCmd.device)) {
		func_mciSequencer(*_midiSequencer, parsedCmd);
		return;
	}

	switch (parsedCmd.id) {
	case MCI_OPEN: {
		// The device is a file name, which may carry a drive letter
		Common::Path path = findPath(parsedCmd.device);
		Common::SeekableReadStream *file = path.empty() ? nullptr : Common::MacResManager::openFileOrDataFork(path);

		if (!file) {
			warning("func_mci(): Failed to open %s", parsedCmd.device.c_str());
			g_lingo->_theResult = Datum(Common::String::format("MCI Error: Failed to open %s", parsedCmd.device.c_str()));
			return;
		}

		/* In the case the open command type has something like WaveAudio instead of waveaudio */
		Common::String type = parsedCmd.parameters["type"].string;
		type.toLowercase();
		// Without a type, MCI picks the device from the file extension
		if (type.empty() && parsedCmd.device.hasSuffixIgnoreCase(".wav"))
			type = "waveaudio";
		else if (type.empty() && (parsedCmd.device.hasSuffixIgnoreCase(".mid") || parsedCmd.device.hasSuffixIgnoreCase(".rmi")))
			type = "sequencer";

		if (type == "waveaudio") {
			Audio::SeekableAudioStream *sound = Audio::makeWAVStream(file, DisposeAfterUse::YES);
			if (sound && parsedCmd.parameters.contains("alias")) {
				Common::String alias = parsedCmd.parameters["alias"].string;
				closeAudioAlias(alias);
				_audioAliases[alias] = sound;
			} else {
				delete sound;
			}
		} else if (type == "sequencer") {
			// Without an alias, the file name is the name of the device
			Common::String alias = parsedCmd.device;
			if (parsedCmd.parameters.contains("alias"))
				alias = parsedCmd.parameters["alias"].string;

			if (!_midiSequencer)
				_midiSequencer = new MidiSequencer();
			if (_midiSequencer->hasSong(alias)) {
				// MCI leaves the song that is open alone
				g_lingo->_theResult = Datum(Common::String::format("MCI Error: Alias %s is already in use", alias.c_str()));
			} else if (!_midiSequencer->open(alias, *file)) {
				warning("func_mci(): %s is not a MIDI file", parsedCmd.device.c_str());
				g_lingo->_theResult = Datum(Common::String::format("MCI Error: Failed to open %s", parsedCmd.device.c_str()));
			}
			delete file;
		} else {
			warning("func_mci(): Unhandled audio type %s", type.c_str());
			delete file;
			g_lingo->_theResult = Datum(Common::String::format("MCI Error: Unhandled audio type %s", type.c_str()));
			return;
		}
		}
		break;

	case MCI_PLAY: {
		// Look up "to" before anything reads it with [], which would add it
		uint32 to = parsedCmd.parameters.contains("to") ? parsedCmd.parameters["to"].integer : -1;
		uint32 from = parsedCmd.parameters["from"].integer;

		debugC(5, kDebugLingoExec, "func_mci(): MCI play file: %s, from: %d, to: %d", parsedCmd.device.c_str(), from, to);

		if (!_audioAliases.contains(parsedCmd.device)) {
			warning("func_mci(): Unknown alias %s", parsedCmd.device.c_str());
			g_lingo->_theResult = Datum(Common::String::format("MCI Error: Unknown alias %s", parsedCmd.device.c_str()));
			return;
		}

		_vm->getCurrentWindow()->getSoundManager()->playMCI(_audioAliases[parsedCmd.device], from, to);
		}
		break;

	case MCI_STOP:
		if (_audioAliases.contains(parsedCmd.device))
			_vm->getCurrentWindow()->getSoundManager()->stopMCI(_audioAliases[parsedCmd.device]);
		break;

	case MCI_CLOSE:
		closeAudioAlias(parsedCmd.device);
		break;

	case MCI_STATUS: {
		if (!_audioAliases.contains(parsedCmd.device)) {
			warning("func_mci(): Unknown alias %s", parsedCmd.device.c_str());
			g_lingo->_theResult = Datum(Common::String::format("MCI Error: Unknown alias %s", parsedCmd.device.c_str()));
			return;
		}
		if (parsedCmd.parameters.contains("") && parsedCmd.parameters[""].integer == kMCIStatusMode)
			g_lingo->_theResult = Datum(_vm->getCurrentWindow()->getSoundManager()->isMCIPlaying(_audioAliases[parsedCmd.device]) ? "playing" : "stopped");
		else
			warning("func_mci(): Unhandled status request for %s", parsedCmd.device.c_str());
		}
		break;
	default:
		warning("func_mci: Unhandled MCI command: %d", parsedCmd.id); /* TODO: Convert MCITokenType into string */
	}
}

void Lingo::func_mciwait(const Common::String &name) {
	warning("STUB: MCI wait file: %s", name.c_str());
}

} // End of namespace Director
