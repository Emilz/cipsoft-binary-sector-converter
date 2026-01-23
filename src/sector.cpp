#include "sector.h"
#include "readstream.h"
#include "writescriptfile.h"
#include "conversionlist.h"

#include <format>
#include <iostream>


std::string generateFilename(const Sector& sector) {
    return std::format("{:04}", sector.sectorX) + "-" + std::format("{:04}", sector.sectorY) + "-" + std::format("{:02}", sector.sectorZ) + ".sec";
}

bool parseFilename(const std::string& filename, uint16_t& sectorX, uint16_t& sectorY, uint8_t& sectorZ) {
    static const int expectedLength = 11; // 3 chars for X, 3 chars for Y, 1 char for Z, 4 chars for ext

    if (filename.length() != expectedLength) {
        return false;
    }

    const std::string x = filename.substr(0, 3);
    const std::string y = filename.substr(3, 3);
    const std::string z = filename.substr(6, 1);

    sectorX = static_cast<uint16_t>(std::stoul(x, nullptr, 16));
    sectorY = static_cast<uint16_t>(std::stoul(y, nullptr, 16));
    sectorZ = static_cast<uint8_t>(std::stoul(z, nullptr, 16));

    return true;
}

bool parseCustomFilename(const std::string& filename, uint16_t& sectorX, uint16_t& sectorY, uint8_t& sectorZ) {
    size_t pos = 0;
    size_t next;

    // --- X ---
    next = filename.find('-', pos);
    if (next == std::string::npos) return false;
    sectorX = static_cast<uint16_t>(std::stoul(filename.substr(pos, next - pos), nullptr, 10));
    pos = next + 1;

    // --- Y ---
    next = filename.find('-', pos);
    if (next == std::string::npos) return false;
    sectorY = static_cast<uint16_t>(std::stoul(filename.substr(pos, next - pos), nullptr, 10));
    pos = next + 1;

    // --- Z (stop at first non-digit) ---
    next = pos;
    while (next < filename.size() && std::isdigit(filename[next])) {
        ++next;
    }
    if (next == pos) return false;

    sectorZ = static_cast<uint8_t>(std::stoul(filename.substr(pos, next - pos), nullptr, 10));

    return true;
}


std::string generateSectorDescription(const Sector& sector)
{
    return std::to_string(sector.sectorX) + "/" + std::to_string(sector.sectorY) + "/" + std::to_string(sector.sectorZ);
}

Sector FromBinaryFile(TReadStream& stream, ConversionList& converisonList, uint16_t sectorX, uint16_t sectorY, uint8_t sectorZ) {
    static const uint8_t TILE_DELIMITER_BYTE = 0xFF;
    
    Sector sector(sectorX, sectorY, sectorZ);

    uint8_t unknownByte = stream.readByte(); // unknown byte

    for (int x = 0; x < TILES_X; ++x) {
        for (int y = 0; y < TILES_Y; ++y) {
            uint8_t tileFlags = stream.readByte();
            auto& tile = sector.at(x, y);
            tile.flags |= tileFlags;
        }
    }

    for (int x = 0; x < TILES_X; ++x) {
        for (int y = 0; y < TILES_Y; ++y) {

            uint8_t byte = 0;

            while (byte != TILE_DELIMITER_BYTE) {
                auto& tile = sector.at(x, y);

                byte = stream.readByte();
                uint8_t group = byte; // previous byte read
                uint8_t number = stream.readByte();
                int typeID = converisonList.getTypeID(group, number);

                if (typeID == -1) {
                    throw std::runtime_error("Unknown typeID for group " + std::to_string(group) + " number " + std::to_string(number));
                }

                std::cout << "Tile (" << x << "," << y << ") - " << " typeID " << typeID << "\n";
            }
        }
    }

    return sector;
}

void GenerateScriptFile(Sector& sector, const std::string filename) {
    TWriteScriptFile scriptFile;
    scriptFile.open(filename);

    scriptFile.writeText("# Tibia - graphical Multi-User-Dungeon");
    scriptFile.writeLn();
    scriptFile.writeText("# Data for sector " + generateSectorDescription(sector));
    scriptFile.writeLn();
    scriptFile.writeLn();

    for (int x = 0; x < TILES_X; ++x) {
        for (int y = 0; y < TILES_Y; ++y) {
            auto& tile = sector.at(x, y);

            const uint8_t tileCoordinates[2] = {tile.x, tile.y};
            scriptFile.writeBytesequence(tileCoordinates, 2);
            scriptFile.writeText(": ");

            bool firstFlag = true;
            if (tile.flags != TILE_FLAG_NONE) {

                if (tile.flags & TILE_FLAG_REFRESH) {
                    if (!firstFlag) {
                        scriptFile.writeText(", ");
                    }

                    scriptFile.writeText("Refresh");
                    firstFlag = false;
                }

                if (tile.flags & TILE_FLAG_NO_LOGOUT) {
                    if (!firstFlag) {
                        scriptFile.writeText(", ");
                    }

                    scriptFile.writeText("NoLogout");
                    firstFlag = false;
                }

                if (tile.flags & TILE_FLAG_PROTECTION_ZONE) {
                    if (!firstFlag) {
                        scriptFile.writeText(", ");
                    }

                    scriptFile.writeText("ProtectionZone");
                    firstFlag = false;
                }
                
            }
            
            scriptFile.writeLn();
        }
    }

    scriptFile.close();
}
