#include "sector.h"
#include "readstream.h"
#include "readbinaryfile.h"
#include "writescriptfile.h"
#include "conversionlist.h"

#include <format>
#include <iostream>


std::string tileFlagToString(uint8_t flag) {
    switch (flag) {
    case TILE_FLAG_NONE:            return "";
    case TILE_FLAG_REFRESH:         return "Refresh";
    case TILE_FLAG_NO_LOGOUT:       return "NoLogout";
    case TILE_FLAG_PROTECTION_ZONE: return "ProtectionZone";
    default:                        return "Unknown";
    }
}

std::string generateSectorFilename(const SectorCoordinates& sectorCoordinates) {
    return std::format("{:04}", sectorCoordinates.sectorX) + "-" + std::format("{:04}", sectorCoordinates.sectorY) + "-" + std::format("{:02}", sectorCoordinates.sectorZ) + ".sec";
}

bool parseSectorFilename(const std::string& filename, SectorCoordinates& sectorCoordinates) {
    static const int expectedLength = 11; // 3 chars for X, 3 chars for Y, 1 char for Z, 4 chars for ext

    if (filename.length() != expectedLength) {
        return false;
    }

    const std::string x = filename.substr(0, 3);
    const std::string y = filename.substr(3, 3);
    const std::string z = filename.substr(6, 1);

    sectorCoordinates.sectorX = static_cast<uint16_t>(std::stoul(x, nullptr, 16));
    sectorCoordinates.sectorY = static_cast<uint16_t>(std::stoul(y, nullptr, 16));
    sectorCoordinates.sectorZ = static_cast<uint8_t>(std::stoul(z, nullptr, 16));

    return true;
}


std::string generateSectorDescription(const SectorCoordinates& sectorCoordinates)
{
    return std::to_string(sectorCoordinates.sectorX) + "/" + std::to_string(sectorCoordinates.sectorY) + "/" + std::to_string(sectorCoordinates.sectorZ);
}



void GenerateScriptFile(Sector& sector, const std::string filename) {
    TWriteScriptFile scriptFile;
    scriptFile.open(filename);

    scriptFile.writeText("# Tibia - graphical Multi-User-Dungeon");
    scriptFile.writeLn();
    scriptFile.writeText("# Data for sector " + generateSectorDescription(sector.coordinates));
    scriptFile.writeLn();
    scriptFile.writeLn();

    for (int x = 0; x < TILES_X; ++x) {
        for (int y = 0; y < TILES_Y; ++y) {
            auto& tile = sector.at(x, y);

            bool firstFlag = true;
            if (!tile.contents.empty()) {

                writeTileFlags(scriptFile, tile);

                scriptFile.writeText("Content={");
                for (int i = 0; i < tile.contents.size(); ++i) {
                    if (i > 0) {
                        scriptFile.writeText(", ");
                    }
                    writeNode(scriptFile, tile.contents[i]);
                }
                scriptFile.writeText("}");

                scriptFile.writeLn();
            }

        }
    }

    scriptFile.close();
}

void writeTileFlags(TWriteScriptFile& scriptFile, Tile& tile) {
    bool firstFlag = true;
    static const int COORDINATES_LENGTH = 2;
    const uint8_t tileCoordinates[COORDINATES_LENGTH] = { tile.x, tile.y };


    scriptFile.writeBytesequence(tileCoordinates, COORDINATES_LENGTH);
    scriptFile.writeText(": ");

    if (tile.flags & TILE_FLAG_REFRESH) {
        if (!firstFlag) {
            scriptFile.writeText(", ");
        }

        const std::string flagName = tileFlagToString(TILE_FLAG_REFRESH);
        scriptFile.writeText(flagName);
        firstFlag = false;
    }

    if (tile.flags & TILE_FLAG_NO_LOGOUT) {
        if (!firstFlag) {
            scriptFile.writeText(", ");
        }

        const std::string flagName = tileFlagToString(TILE_FLAG_NO_LOGOUT);
        scriptFile.writeText(flagName);
        firstFlag = false;
    }

    if (tile.flags & TILE_FLAG_PROTECTION_ZONE) {
        if (!firstFlag) {
            scriptFile.writeText(", ");
        }

        const std::string flagName = tileFlagToString(TILE_FLAG_PROTECTION_ZONE);
        scriptFile.writeText(flagName);
        firstFlag = false;
    }

    if (!firstFlag) {
        scriptFile.writeText(", ");
    }
}

void writeNode(TWriteScriptFile& scriptFile, const TileContentNode& tile) {

    scriptFile.writeNumber(tile.typeID);
    for (const auto& attribute : tile.attributes) {

        const std::string attributeName = " " + ObjectInstanceAttributeToString(attribute.kind) + "=";
        scriptFile.writeText(attributeName);

        if (attribute.kind == ObjectInstanceAttributes::TEXTSTRING) {
            scriptFile.writeString(attribute.valueStr);
        }
        else {
            scriptFile.writeNumber(static_cast<int>(attribute.valueNumber));
        }
    }

    if (!tile.children.empty()) {
        scriptFile.writeText(" Content={");
        for (size_t i = 0; i < tile.children.size(); ++i) {
            if (i > 0) {
                scriptFile.writeText(", ");
            }

            const auto& child = tile.children[i];
            writeNode(scriptFile, child);
        }
        scriptFile.writeText("}");
    }
}