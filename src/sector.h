#ifndef SECTOR_H
#define SECTOR_H

#include "pch.h"
#include "readstream.h"
#include "readbinaryfile.h"
#include "conversionlist.h"

static constexpr int TILES_X = 32;
static constexpr int TILES_Y = 32;

enum TILE_FLAG {
    TILE_FLAG_NONE              = 0x00,
    TILE_FLAG_REFRESH           = 0x01,
    TILE_FLAG_NO_LOGOUT         = 0x02,
    TILE_FLAG_PROTECTION_ZONE   = 0x04,
};

enum ContentKind : int {
	CONTENT = 0,
	CHESTQUESTNUMBER = 1,
	AMOUNT = 2,
	KEYNUMBER = 3,
	KEYHOLENUMBER = 4,
	DOORLEVEL = 5,
	DOORQUESTNUMBER = 6,
	DOORQUESTVALUE = 7,
	CHARGES = 8,
	TEXTSTRING = 9,
	EDITOR = 10,
	CONTAINERLIQUIDTYPE = 11,
	POOLLIQUIDTYPE = 12,
	ABSTELEPORTDESTINATION = 13,
	RESPONSIBLE = 14,
	REMAININGEXPIRETIME = 15,
	SAVEDEXPIRETIME = 16,
	REMAININGUSES = 17,
};

struct TileContent {
	uint16_t typeID;
	ContentKind kind;
	uint32_t valueNumber;
    std::string valueStr;
};

struct Tile {
	uint8_t x = 0;
	uint8_t y = 0;

    uint8_t flags = TILE_FLAG_NONE;
    std::vector<TileContent> contents;
};

class Sector {
public:
    Sector(uint16_t x, uint16_t y, uint8_t z)
		: sectorX(x), sectorY(y), sectorZ(z), tiles(TILES_X* TILES_Y) {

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

	uint16_t sectorX;
	uint16_t sectorY;
	uint8_t sectorZ;

private:
	std::vector<Tile> tiles;
};

bool parseFilename(const std::string& filename, uint16_t& sectorX, uint16_t& sectorY, uint8_t& sectorZ);
bool parseCustomFilename(const std::string& filename, uint16_t& sectorX, uint16_t& sectorY, uint8_t& sectorZ);
std::string generateFilename(const Sector& sector);

Sector FromBinaryFile(TReadBinaryFile& stream, ConversionList& converisonList, uint16_t sectorX, uint16_t sectorY, uint8_t sectorZ);
void GenerateScriptFile(Sector& sector, const std::string filename);

static const char InstanceAttributeNames[18][30] = {
	"Content",						// CONTENT
	"ChestQuestNumber",				// CHESTQUESTNUMBER
	"Amount",						// AMOUNT
	"KeyNumber",					// KEYNUMBER
	"KeyholeNumber",				// KEYHOLENUMBER
	"Level",						// DOORLEVEL
	"DoorQuestNumber",				// DOORQUESTNUMBER
	"DoorQuestValue",				// DOORQUESTVALUE
	"Charges",						// CHARGES
	"String",						// TEXTSTRING
	"Editor",						// EDITOR
	"ContainerLiquidType",			// CONTAINERLIQUIDTYPE
	"PoolLiquidType",				// POOLLIQUIDTYPE
	"AbsTeleportDestination",		// ABSTELEPORTDESTINATION
	"Responsible",					// RESPONSIBLE
	"RemainingExpireTime",			// REMAININGEXPIRETIME
	"SavedExpireTime",				// SAVEDEXPIRETIME
	"RemainingUses",				// REMAININGUSES
};

static const char TileFlagNames[4][30] = {
	"",					// 0x00
	"Refresh",			// 0x01
	"NoLogout",			// 0x02
	"ProtectionZone",	// 0x04
};


#endif