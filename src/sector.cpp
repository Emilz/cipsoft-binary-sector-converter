#include "sector.h"
#include "readstream.h"
#include "readbinaryfile.h"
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

Sector FromBinaryFile(TReadBinaryFile& stream, ConversionList& converisonList, Objects& objects, uint16_t sectorX, uint16_t sectorY, uint8_t sectorZ) {
    static const uint8_t SKIP_TILES_BYTE = 0xFE;
    static const uint8_t TILE_DELIMITER_BYTE = 0xFF;
    
    Sector sector(sectorX, sectorY, sectorZ);

    // this byte looks to have the value of the flags that will be present on the tile header
    uint8_t unknownByte = stream.readByte(); // unknown byte

    // TODO: still to check if the loop is X and Y or Y and X
    for (int x = 0; x < TILES_X; ++x) {
        for (int y = 0; y < TILES_Y; ++y) {
            uint8_t tileFlags = stream.readByte();
            auto& tile = sector.at(x, y);
            tile.flags |= tileFlags;
        }
    }

    int skipCount = 0;

    for (int y = 0; y < TILES_Y; ++y) {
        for (int x = 0; x < TILES_X; ++x) {

            while (!stream.eof()) {

                if (skipCount > 0) {
                    std::cout << "Skipping tile (" << x << "," << y << ") filePos:" << std::hex << static_cast<int>(stream.getPosition() - 1) << std::dec << "\n";
                    --skipCount;
                    break;
                }

                uint8_t group = stream.readByte();
                if (group == SKIP_TILES_BYTE) {
                    std::cout << "Skip byte in tile (" << x << "," << y << ") filePos:" << std::hex << static_cast<int>(stream.getPosition() - 1) << std::dec << "\n";

                    // read the amount of tiles to skip, the max value is 0xFE (as 0XFF is a reserved byte for tile-delimiter
                    skipCount = static_cast<int>(stream.readByte());
                    break;
                }

                //std::cout << "Read group byte: 0x" << std::hex << static_cast<int>(group) << std::dec << "\n";
                if (group == TILE_DELIMITER_BYTE) {
                    //std::cout << "End of tile (" << x << "," << y << ") filePos:" << std::hex << static_cast<int>(stream.getPosition()-1) << std::dec << "\n";
                    break;
                }



                uint8_t number = stream.readByte();
                //std::cout << "Read number byte: 0x" << std::hex << static_cast<int>(number) << std::dec << "\n";
                int typeID = converisonList.getTypeID(group, number);

                if (typeID == -1) {
                    throw std::runtime_error("Unknown typeID for group " + std::to_string(group) + " number " + std::to_string(number));
                }

                uint8_t attributes[8];
                for (int i = 0; i < 8; ++i) {
                    attributes[i] = stream.readByte(); // skip 8 bytes attributes
                }

                auto& tile = sector.at(x, y);
                bool hasWrittenContent = false;
                const Object& object = objects.getObjectByTypeID(static_cast<uint32_t>(typeID));

                if (object.hasInstanceAttributes()) {
                    // read instance attributes based on the flags set in the object
                    for (int i = 0; i < OBJECT_INSTANCE_ATTRIBUTE_COUNT; ++i) {
                        const ObjectInstanceAttributes instanceAttribute = static_cast<ObjectInstanceAttributes>(i);
                        const int offset = object.getInstanceAttributeOffset(instanceAttribute);
                        if (offset == INVALID_INSTANCE_ATTRIBUTE_OFFSET) {
                            continue;
                        }

                        // this attribute is present, read its value
                        switch (instanceAttribute) {
 
                        case ObjectInstanceAttributes::TEXTSTRING:
                        {
                            std::string text = stream.readCString();
                            tile.contents.push_back(TileContent{ static_cast<uint16_t>(typeID), ObjectInstanceAttributes::TEXTSTRING, 0, text });
                            hasWrittenContent = true;
                            break;
                        }

                        default:
                            std::cout << "unknown instance attribute " << static_cast<int>(instanceAttribute) << " for typeID " << typeID << "\n";
                            break;
                        }
                        
                    }
                }

                if (!hasWrittenContent) {
                    // if no special instance attribute was written, ensure at least the typeID is recorded
                    tile.contents.push_back(TileContent{ static_cast<uint16_t>(typeID), ObjectInstanceAttributes::CONTENT, 0, "" });
                }
                

                std::cout << "Tile (" << x << "," << y << ") - " << " typeID " << typeID << std::hex << " filePos:" << static_cast<int>(stream.getPosition()-1) << std::dec << "\n";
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

            bool firstFlag = true;
            if (!tile.contents.empty()) {
                const uint8_t tileCoordinates[2] = { tile.x, tile.y };
                scriptFile.writeBytesequence(tileCoordinates, 2);
                scriptFile.writeText(": ");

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
                
                if (!firstFlag) {
                    scriptFile.writeText(", ");
                }

                scriptFile.writeText("Content={");
                for (size_t i = 0; i < tile.contents.size(); ++i) {
                    const auto& content = tile.contents[i];

                    if (content.kind == ObjectInstanceAttributes::AMOUNT) {
                        scriptFile.writeText("Amount=");
                        scriptFile.writeNumber(static_cast<int>(content.valueNumber));
                    }
                    else if (content.kind == ObjectInstanceAttributes::TEXTSTRING) {
                        scriptFile.writeNumber(content.typeID);
                        scriptFile.writeText(" String=");
                        scriptFile.writeString(content.valueStr);
                    }
                    else {
                        scriptFile.writeNumber(content.typeID);
                    }

                    if (i < tile.contents.size() - 1) {
                        scriptFile.writeText(", ");
                    }
                }
                scriptFile.writeText("}");

                scriptFile.writeLn();
            }

        }
    }

    scriptFile.close();
}
