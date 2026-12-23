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

#ifndef VIDEO_MPEGPS_DECODER_H
#define VIDEO_MPEGPS_DECODER_H

#include "common/hashmap.h"
#include "common/queue.h"
#include "graphics/surface.h"
#include "video/video_decoder.h"

namespace Audio {
class PacketizedAudioStream;
}

namespace Common {
class SeekableReadStream;
}

namespace Graphics {
struct PixelFormat;
}

namespace Image {
class MPEGDecoder;
}

namespace Video {

/**
 * Decoder for MPEG Program Stream videos.
 * Video decoder used in engines:
 *  - mtropolis
 *  - qdengine
 *  - zvision
 */
class MPEGPSDecoder : public VideoDecoder {
public:
	MPEGPSDecoder(double decibel = 0.0);
	virtual ~MPEGPSDecoder();

	bool loadStream(Common::SeekableReadStream *stream) override;
	void close() override;

	// Only program streams with nothing but MPEG video and audio
	bool isSeekable() const override;

	// Set the number of prebuffered packets in demuxer
	// Used only by qdEngine
	void setPrebufferedPackets(int packets);

protected:
	void readNextPacket() override;
	bool useAudioSync() const override { return false; }
	bool seekIntern(const Audio::Timestamp &time) override;

private:
	class MPEGPSDemuxer {
	public:
		MPEGPSDemuxer();
		~MPEGPSDemuxer();

		bool loadStream(Common::SeekableReadStream *stream);
		void close();

		Common::SeekableReadStream *getFirstVideoPacket(int32 &startCode, uint32 &pts, uint32 &dts);
		Common::SeekableReadStream *getNextPacket(uint32 currentTime, int32 &startCode, uint32 &pts, uint32 &dts);

		bool canSeek() const { return _stream && !_isESStream && _firstVideoPacketPts != 0xFFFFFFFF; }

		// Continue from a place in the file where the video is not later
		// than the time. Returns true if that is the start of the file.
		bool seekToTime(uint32 msecs);

		void setPrebufferedPackets(int packets) { _prebufferedPackets = packets; }

	private:
		class Packet {
		public:
			Packet(Common::SeekableReadStream *stream, int32 startCode, uint32 pts, uint32 dts) : _stream(stream), _startCode(startCode), _pts(pts), _dts(dts) {}

			Common::SeekableReadStream *_stream;
			int32 _startCode;
			uint32 _pts;
			uint32 _dts;
		};
		bool queueNextPacket();
		void prebuffer();
		void clearQueues();
		uint32 findNextVideoPts();
		bool fillQueues();
		int readNextPacketHeader(int32 &startCode, uint32 &pts, uint32 &dts);
		int findNextStartCode(uint32 &size);
		uint32 readPTS(int c);
		void parseProgramStreamMap(int length);

		Common::SeekableReadStream *_stream;
		Common::Queue<Packet> _videoQueue;
		Common::Queue<Packet> _audioQueue;
		// If we come across a non-packetized elementary stream
		bool _isESStream;

		uint32 _firstAudioPacketPts = 0xFFFFFFFF;
		uint32 _firstVideoPacketPts = 0xFFFFFFFF;

		int _prebufferedPackets = 150;
	};

	// Base class for handling MPEG streams
	class MPEGStream {
	public:
		virtual ~MPEGStream() {}

		enum StreamType {
			kStreamTypeVideo,
			kStreamTypeAudio
		};

		virtual bool sendPacket(Common::SeekableReadStream *packet, uint32 pts, uint32 dts) = 0;
		virtual StreamType getStreamType() const = 0;

		// Forget everything received, to continue from another place
		virtual bool canRestart() const { return false; }
		virtual void restart() {}
	};

	// An MPEG 1/2 video track
	class MPEGVideoTrack : public VideoTrack, public MPEGStream {
	public:
		MPEGVideoTrack(Common::SeekableReadStream *firstPacket);
		~MPEGVideoTrack();

		bool endOfTrack() const override { return _endOfTrack; }
		uint16 getWidth() const override;
		uint16 getHeight() const override;
		Graphics::PixelFormat getPixelFormat() const override;
		bool setOutputPixelFormat(const Graphics::PixelFormat &format) override;
		int getCurFrame() const override { return _curFrame; }
		uint32 getNextFrameStartTime() const override { return _nextFrameStartTime.msecs(); }
		const Graphics::Surface *decodeNextFrame() override;

		bool sendPacket(Common::SeekableReadStream *packet, uint32 pts, uint32 dts) override;
		StreamType getStreamType() const override { return kStreamTypeVideo; }

		void setEndOfTrack() { _endOfTrack = true; }

		bool canRestart() const override { return true; }
		void restart() override;
		void setCurFrameFromTime(uint32 msecs);
		uint32 getFramePeriodMsecs() const { return _framePeriod / 27000; }

	private:
		bool _endOfTrack;
		int _curFrame;
		uint32 _framePts;
		uint32 _framePeriod;	// in 1/27000000 s
		Audio::Timestamp _nextFrameStartTime;
		Graphics::Surface *_surface;

		uint16 _width;
		uint16 _height;
		Graphics::PixelFormat _pixelFormat;

		void findDimensions(Common::SeekableReadStream *firstPacket);

#ifdef USE_MPEG2
		Image::MPEGDecoder *_mpegDecoder;
#endif
	};

#ifdef USE_MAD
	// An MPEG audio track
	class MPEGAudioTrack : public AudioTrack, public MPEGStream {
	public:
		MPEGAudioTrack(Common::SeekableReadStream &firstPacket, Audio::Mixer::SoundType soundType);
		~MPEGAudioTrack();

		bool canRestart() const override { return true; }
		void restart() override;

		bool sendPacket(Common::SeekableReadStream *packet, uint32 pts, uint32 dts) override;
		StreamType getStreamType() const override { return kStreamTypeAudio; }

	protected:
		Audio::AudioStream *getAudioStream() const override;

	private:
		Audio::PacketizedAudioStream *_audStream;
	};
#endif

#ifdef USE_A52
	class AC3AudioTrack : public AudioTrack, public MPEGStream {
	public:
		AC3AudioTrack(Common::SeekableReadStream &firstPacket, double decibel, Audio::Mixer::SoundType soundType);
		~AC3AudioTrack();

		bool sendPacket(Common::SeekableReadStream *packet, uint32 pts, uint32 dts) override;
		StreamType getStreamType() const override { return kStreamTypeAudio; }

	protected:
		Audio::AudioStream *getAudioStream() const override;

	private:
		Audio::PacketizedAudioStream *_audStream;
	};
#endif

	class PS2AudioTrack : public AudioTrack, public MPEGStream {
	public:
		PS2AudioTrack(Common::SeekableReadStream *firstPacket, Audio::Mixer::SoundType soundType);
		~PS2AudioTrack();

		bool sendPacket(Common::SeekableReadStream *packet, uint32 pts, uint32 dts) override;
		StreamType getStreamType() const override { return kStreamTypeAudio; }

	protected:
		Audio::AudioStream *getAudioStream() const override;

	private:
		Audio::PacketizedAudioStream *_audStream;

		enum {
			PS2_PCM = 0x01,
			PS2_ADPCM = 0x10
		};

		uint32 _channels;
		uint32 _soundType;
		uint32 _interleave;
		bool _isFirstPacket;

		byte *_blockBuffer;
		uint32 _blockPos, _blockUsed;

		uint32 calculateSampleCount(uint32 packetSize) const;
	};

	// The different types of private streams we can detect at the moment
	enum PrivateStreamType {
		kPrivateStreamUnknown,
		kPrivateStreamAC3,
		kPrivateStreamDTS,
		kPrivateStreamDVDPCM,
		kPrivateStreamPS2Audio
	};

	PrivateStreamType detectPrivateStreamType(Common::SeekableReadStream *packet);

	bool addFirstVideoTrack();
	MPEGStream *getStream(uint32 startCode, Common::SeekableReadStream *packet);

	bool decodeUntil(uint32 msecs, bool fromStart);

	MPEGPSDemuxer *_demuxer;
	bool _atStart;	// nothing has been read since loading or rewinding

	// A map from stream types to stream handlers
	typedef Common::HashMap<int, MPEGStream *> StreamMap;
	StreamMap _streamMap;

	double _decibel;
};

} // End of namespace Video

#endif
