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

#ifndef DIRECTOR_ARCHIVE_H
#define DIRECTOR_ARCHIVE_H

#include "common/hash-str.h"
#include "common/file.h"
#include "common/str-array.h"

namespace Common {
class MacResManager;
class MemoryWriteStreamDynamic;
class SeekableMemoryWriteStream;
class SeekableReadStreamEndian;
class SeekableReadStream;
class Path;
}

namespace Director {

class Cast;
class CastMember;
class Movie;

// Completely ripped off of Mohawk's Archive code

struct Resource {
	uint32 index;
	int32 offset;
	uint32 size;
	uint32 uncompSize;
	uint32 compressionType;
	uint32 castId;
	uint32 libResourceId;
	uint32 tag;
	uint16 flags;
	uint16 unk1;
	uint32 nextFreeResourceID;
	Common::String name;
	Common::Array<Resource> children;
	bool accessed;

	Resource() = default;
	Resource(Resource *original) {
		index = original->index;
		offset = original->offset;
		size = original->size;
		uncompSize = original->uncompSize;
		compressionType = original->compressionType;
		castId = original->castId;
		libResourceId = original->libResourceId;
		tag = original->tag;
		flags = original->flags;
		unk1 = original->unk1;
		nextFreeResourceID = original->nextFreeResourceID;
		name = Common::String(original->name);
		children = Common::Array<Resource>(original->children);
		accessed = original->accessed;
	}
};

// The file version of the movies that come with Touring Engine 3.8. The other
// players have files of version 0x3ef (1.00), 0x3f3 and 0x3f4 (2.2).
static const uint16 kVWVersionTour38 = 0x3f2;

class Archive {
public:
	Archive();
	virtual ~Archive();

	virtual bool openFile(const Common::Path &path);
	virtual bool openStream(Common::SeekableReadStream *stream, uint32 offset = 0) = 0;
	// Where writeToFile() puts the movie. Each mode has one kind of caller:
	enum SaveMode {
		// An explicit save from Lingo (saveMovie), which the game asked to
		// keep: written to the save folder
		kSaveToDisk,
		// The automatic save of a changed movie or cast library on a movie
		// switch with updateMovieEnabled set (Movie::saveChanges()). Kept
		// in memory until ScummVM quits; see there for why it isn't on disk
		kSaveForSession,
		// The unsaved changes of an external cast library that the next
		// movie keeps open (Movie::keepOpenCasts()). Kept in memory only
		// until a movie switch leaves it unused (SavedArchive::closeOpenFiles)
		kSaveWhileOpen
	};
	virtual bool writeToFile(Common::String filename, Movie *movie, SaveMode mode = kSaveToDisk) {
		// Saving Director movies was introduced in Director 4
		// However, from DirectorEngine::createArchive, it is evident that after Director 4 only RIFX Archives were written
		warning("Archive::writeToFile(): saving non-RIFX archives is not supported");
		return false;
	}
	virtual void close();
	// Whether this is a VideoWorks II movie, see MacArchive::convertVideoWorks()
	virtual bool isVideoWorks() const { return false; }
	virtual uint16 getVideoWorksVersion() const { return 0; }
	// The frame that marker(n) gives in a VideoWorks II movie
	virtual int getVideoWorksMarker(int n, int frame) const { return 0; }
	// What a menu item made of this line of its action text does
	virtual Common::String getVideoWorksMenuAction(uint line) const { return Common::String(); }

	/* Loading Functions for Cast */
	bool loadConfig(Cast *cast);

	Common::Path getPathName() const { return _pathName; }
	Common::String getFileName() const;
	void setPathName(const Common::Path &name) { _pathName = name; }
	virtual uint32 getFileSize();

	bool isOpen() const { return _stream != 0; }

	bool hasResource(uint32 tag, int id) const;
	bool hasResource(uint32 tag, const Common::String &resName) const;
	virtual Common::SeekableReadStreamEndian *getResource(uint32 tag, uint32 id);
	virtual Common::SeekableReadStreamEndian *getFirstResource(uint32 tag);
	virtual Common::SeekableReadStreamEndian *getFirstResource(uint32 tag, uint32 parentId);
	virtual Resource getResourceDetail(uint32 tag, uint32 id);
	uint32 getOffset(uint32 tag, uint32 id) const;
	uint getResourceSize(uint32 tag, uint32 id) const;
	uint16 findResourceID(uint32 tag, const Common::String &resName, bool ignoreCase = false) const;
	Common::String getName(uint32 tag, uint32 id) const;
	Common::SeekableReadStreamEndian *getMovieResourceIfPresent(uint32 tag);

	// Players from before Director 4 can have several movies in one file, each
	// with resource IDs 1000 above those of the one before. This selects the
	// one that is found when movie resources are looked up without an ID.
	// Counted from 1; 0 for files with a single movie
	void setMovieNumber(uint number) { _movieNumber = number; }

	Common::Array<uint32> getResourceTypeList() const;
	Common::Array<uint32> getResourceIDList(uint32 type) const;
	bool _isBigEndian;
	static uint32 convertTagToUppercase(uint32 tag);

	virtual Common::String formatArchiveInfo();

	void listUnaccessedChunks();

protected:
	void dumpChunk(Resource &res, Common::DumpFile &out);
	Common::SeekableReadStream *_stream;
	// RIFX files number all their chunks, which can be more than 65536
	typedef Common::HashMap<uint32, Resource> ResourceMap;

	// Mac resource IDs are signed 16-bit values, and are stored unsigned
	static uint32 resKey(uint32 id) { return id >= 0xFFFF8000 ? (id & 0xFFFF) : id; }
	typedef Common::HashMap<uint32, ResourceMap> TypeMap;
	typedef Common::HashMap<uint32, uint32> MovieChunkMap;
	TypeMap _types;
	MovieChunkMap _movieChunks;

	Common::Path _pathName;
	uint _movieNumber = 0;

	bool isInSelectedMovie(uint32 tag, uint32 id) const;
};

class MacArchive : public Archive {
public:
	MacArchive();
	~MacArchive() override;

	uint32 getFileSize() override;
	void close() override;
	bool isVideoWorks() const override { return !_converted.empty(); }
	uint16 getVideoWorksVersion() const override { return _videoWorksVersion; }
	int getVideoWorksMarker(int n, int frame) const override;
	Common::String getVideoWorksMenuAction(uint line) const override { return line < _menuActions.size() ? _menuActions[line] : Common::String(); }
	bool openFile(const Common::Path &path) override;
	bool openStream(Common::SeekableReadStream *stream, uint32 startOffset = 0) override;
	Common::SeekableReadStreamEndian *getResource(uint32 tag, uint32 id) override;
	Common::String formatArchiveInfo() override;

private:
	Common::MacResManager *_resFork;

	// Resources made from the data fork of a VideoWorks II movie
	typedef Common::HashMap<uint32, Common::Array<byte> > ConvertedMap;
	Common::HashMap<uint32, ConvertedMap> _converted;
	uint16 _videoWorksVersion = 0;
	Common::Array<uint16> _videoWorksMarkers;

	void readTags();
	Common::StringArray _menuActions;
	bool convertVideoWorks(Common::SeekableReadStream &stream, bool is1985);
	void addConvertedResource(uint32 tag, uint32 id, Common::MemoryWriteStreamDynamic &data);
};

class RIFFArchive : public Archive {
public:
	RIFFArchive() : Archive() { _startOffset = 0; }
	~RIFFArchive() override {}

	bool openStream(Common::SeekableReadStream *stream, uint32 startOffset = 0) override;
	Common::SeekableReadStreamEndian *getResource(uint32 tag, uint32 id) override;
	Common::String formatArchiveInfo() override;

	uint32 _startOffset;
};

class RIFXArchive : public Archive {
public:
	RIFXArchive();
	~RIFXArchive() override;

	bool openStream(Common::SeekableReadStream *stream, uint32 startOffset = 0) override;
	bool writeToFile(Common::String filename, Movie *movie, SaveMode mode = kSaveToDisk) override;

	Common::SeekableReadStreamEndian *getFirstResource(uint32 tag) override;
	virtual Common::SeekableReadStreamEndian *getFirstResource(uint32 tag, bool fileEndianness);
	Common::SeekableReadStreamEndian *getFirstResource(uint32 tag, uint32 parentId) override;
	Common::SeekableReadStreamEndian *getResource(uint32 tag, uint32 id) override;
	virtual Common::SeekableReadStreamEndian *getResource(uint32 tag, uint32 id, bool fileEndianness);
	Resource getResourceDetail(uint32 tag, uint32 id) override;
	Common::String formatArchiveInfo() override;

	// Offset of the RIFX data in its file; non-zero for a movie embedded in a projector
	uint32 getStartOffset() const { return _startOffset; }

private:
	uint32 _startOffset = 0;

	/* archive-save.cpp */
	/* These functions are for writing movies */
	bool writeMemoryMap(Common::SeekableWriteStream *writeStream, Common::Array<Resource *> resource); 	// Parallel to readMemoryMap
	bool writeAfterBurnerMap(Common::SeekableWriteStream *writeStreaa);	// Parallel to readAfterBurnerMap
	bool writeKeyTable(Common::SeekableWriteStream *writeStream, uint32 offset);	// Parallel to readKeyTable
	bool writeCast(Common::SeekableWriteStream *writeStream, uint32 offset, uint32 castLib);	// Parallel to readCast
	// Write the movie image as changes over the game file it was made from
	bool writeOverlay(Common::WriteStream *out, const byte *image, uint32 imageSize, const Common::Array<Resource *> &builtResources);
	void invalidateAfterSave(const Common::String &filename);

	uint32 getArchiveSize(Common::Array<Resource *> resources);
	uint32 getMmapSize();
	uint32 getImapSize();
	uint32 getCASResourceSize(uint32 castLib);
	uint32 getKeyTableResourceSize();
	Common::Array<Resource *> rebuildResources(Movie *movie);

	bool readMemoryMap(Common::SeekableReadStreamEndian &stream, uint32 moreOffset, Common::SeekableMemoryWriteStream *dumpStream, uint32 movieStartOffset);
	bool readAfterburnerMap(Common::SeekableReadStreamEndian &stream, uint32 moreOffset);
	void readCast(Common::SeekableReadStreamEndian &casStream, uint32 libResourceId);
	void readKeyTable(Common::SeekableReadStreamEndian &keyStream);

	static const uint32 kNoParent = 0xFFFFFFFF;
	uint32 findParentIndex(uint32 tag, uint32 index);	// kNoParent when absent
	CastMember *findResourceOwner(Movie *movie, uint32 tag, uint32 index);	// nullptr when unresolvable
	void giveOwnXMED(CastMember *member, Resource *res);
	void giveOwnBITD(CastMember *member, Resource *res);
	CastMember *findChangedOwner(Movie *movie, uint32 tag, uint32 index);	// nullptr when kept verbatim
	Cast *findCast(Movie *movie, uint32 libResourceId);	// the movie's cast stored in this archive
	Cast *findConfigCast(Movie *movie);	// the cast whose config this archive holds

	/* Memory Map data to save the file */
	uint32 _metaTag;
	uint32 _mapversion;
	uint32 _mmapHeaderSize;
	uint32 _mmapEntrySize;
	uint32 _mmapJunkHead = 0xFFFFFFFF;
	uint32 _mmapJunkHead2 = 0xFFFFFFFF;
	uint32 _mmapFreeHead = 0xFFFFFFFF;
	uint32 _totalCount;
	uint32 _resCount;
	uint32 _imapLength;
	uint32 _version;
	uint32 _size;

	/* Key Table data to save the file */
	uint16 _keyTableEntrySize;
	uint16 _keyTableEntrySize2;
	uint32 _keyTableEntryCount;
	uint32 _keyTableUsedCount;

	/* AfterBurner data to save the file */
	uint32 _fverLength;
	uint32 _afterBurnerVersion;
	uint32 _fcdrLength;
	Common::Array<bool> _fcdrZlibTypes;
	uint32 _abmpLength;
	uint32 _abmpEnd;
	uint32 _abmpCompressionType;
	uint32 _abmpUncompLength;
	uint32 _abmpActualUncompLength;

protected:
	uint32 _rifxType;

	// Each resource is independent
	Common::Array<Resource *> _resources;
	Common::HashMap<uint32, byte *> _ilsData;
	uint32 _ilsBodyOffset;
	typedef Common::Array<uint32> KeyArray;
	typedef Common::HashMap<uint32, KeyArray> KeyMap;

	// In the RIFX container type, some resources are related of other resources in a child-parent relation
	// If you want to check the relation between a 'BITD' resource and some other resource (e.g. 'CASt')
	// Check if index of 'BITD' resource is present in _keyData['BITD'][index of 'CASt' resource]
	Common::HashMap<uint32, KeyMap> _keyData;
};

/*******************************************
 *
 * Projector Archive
 *
 *******************************************/

class ProjectorArchive : public Common::Archive {
public:
	ProjectorArchive(Common::Path path);
	~ProjectorArchive() override;

	bool hasFile(const Common::Path &path) const override;
	int listMembers(Common::ArchiveMemberList &list) const override;
	const Common::ArchiveMemberPtr getMember(const Common::Path &path) const override;
	Common::SeekableReadStream *createReadStreamForMember(const Common::Path &path) const override;
	bool isLoaded() { return _isLoaded; }
	const Common::StringArray &getXtraNames() const { return _xtraNames; }
	const Common::String &getMovieName() const { return _movieName; }
private:
	Common::SeekableReadStream *createBufferedReadStream();
	bool loadArchive(Common::SeekableReadStream *stream);

	struct Entry {
		uint32 offset;
		uint32 size;
	};
	typedef Common::HashMap<Common::Path, Entry, Common::Path::IgnoreCase_Hash, Common::Path::IgnoreCase_EqualTo> FileMap;
	FileMap _files;
	Common::Path _path;
	Common::StringArray _xtraNames; // embedded Xtras ('RIFF' blocks)
	Common::String _movieName; // the first embedded movie

	bool _isLoaded;
};

void dumpFile(Common::String filename, uint32 id, uint32 tag, byte *dumpData, uint32 dumpSize);

} // End of namespace Director

#endif
