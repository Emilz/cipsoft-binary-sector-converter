#ifndef SECTOR_H
#define SECTOR_H

#include "pch.h"
#include "readstream.h"
#include "readbinaryfile.h"
#include "writescriptfile.h"
#include "conversionlist.h"
#include "objects.h"

static constexpr int TILES_X = 32;
static constexpr int TILES_Y = 32;

enum TileFlags {
	TILE_FLAG_NONE				= 0x00,
	TILE_FLAG_REFRESH			= 0x01,
	TILE_FLAG_NO_LOGOUT			= 0x02,
	TILE_FLAG_PROTECTION_ZONE	= 0x04,
};

std::string tileFlagToString(uint8_t flag);

struct TileAttributes {
	ObjectInstanceAttributes kind;
	int valueNumber;
	std::string valueStr;
};

struct TileContentNode {
	int typeID;
	std::vector<TileAttributes> attributes;
	std::vector<TileContentNode> children;
};

struct Tile {
	uint8_t x = 0;
	uint8_t y = 0;

	uint8_t flags = TILE_FLAG_NONE;
	std::vector<TileContentNode> contents;
};

struct SectorCoordinates {
	uint16_t sectorX = 0;
	uint16_t sectorY = 0;
	uint8_t sectorZ = 0;
};

class Sector {
public:
	Sector(const SectorCoordinates& sectorCoordinates)
		: coordinates(sectorCoordinates), tiles(TILES_X* TILES_Y) {

		for (int yy = 0; yy < TILES_Y; ++yy) {
			for (int xx = 0; xx < TILES_X; ++xx) {
				auto& t = at(xx, yy);
				t.x = static_cast<uint8_t>(xx);
				t.y = static_cast<uint8_t>(yy);
				t.flags = TILE_FLAG_NONE;
			}
		}
	
	}

	Tile& at(int x, int y) {
		if (x < 0 || x >= TILES_X || y < 0 || y >= TILES_Y) {
			throw std::out_of_range("Sector::at(x,y) out of range");
		}
		return tiles[static_cast<size_t>(y) * TILES_X + static_cast<size_t>(x)];
	}

	const Tile& at(int x, int y) const {
		if (x < 0 || x >= TILES_X || y < 0 || y >= TILES_Y) {
			throw std::out_of_range("Sector::at(x,y) out of range");
		}
		return tiles[static_cast<size_t>(y) * TILES_X + static_cast<size_t>(x)];
	}

	SectorCoordinates coordinates;

private:
	std::vector<Tile> tiles;
};

bool parseSectorFilename(const std::string& filename, SectorCoordinates& sectorCoordinates);
bool parseSectorCustomFilename(const std::string& filename, SectorCoordinates& sectorCoordinates);
std::string generateSectorFilename(const SectorCoordinates& sectorCoordinates);

Sector FromBinaryFile(TReadBinaryFile& stream, ConversionList& converisonList, Objects& objects, const SectorCoordinates& sectorCoordinates);

TileContentNode readTileContentNode(TReadBinaryFile& stream, const Objects& objects, const ConversionList& conversionList);
std::vector<TileContentNode> readTileContentList(TReadBinaryFile& stream, const Objects& objects, const ConversionList& conversionList);

void GenerateScriptFile(Sector& sector, const std::string filename);

void writeTileFlags(TWriteScriptFile& scriptFile, Tile& tile);
void writeNode(TWriteScriptFile& scriptFile, const TileContentNode& tile);




#endif