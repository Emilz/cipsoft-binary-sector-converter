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

    for (int y = 0; y < TILES_Y; ++y) {
        for (int x = 0; x < TILES_X; ++x) {
            uint8_t tileFlags = stream.readByte();
            auto& tile = sector.at(x, y);
            tile.flags |= tileFlags;
            tile.x = x;
            tile.y = y;
        }
    }

    int skipCount = 0;

    for (int y = 0; y < TILES_Y; ++y) {
        for (int x = 0; x < TILES_X; ++x) {

            while (!stream.eof()) {

                if (skipCount > 0) {
                    //std::cout << "Skipping tile (" << x << "," << y << ") filePos:" << std::hex << static_cast<int>(stream.getPosition() - 1) << std::dec << "\n";
                    --skipCount;
                    break;
                }

                uint8_t group = stream.readByte();
                if (group == SKIP_TILES_BYTE) {
                    //std::cout << "Skip byte in tile (" << x << "," << y << ") filePos:" << std::hex << static_cast<int>(stream.getPosition() - 1) << std::dec << "\n";

                    // read the amount of tiles to skip, the max value is 0xFE (as 0XFF is a reserved byte for tile-delimiter
                    skipCount = static_cast<int>(stream.readByte());
                    break;
                }

                if (group == TILE_DELIMITER_BYTE) {
                    // no contents for this tile
                    break;
                }

                stream.unreadByte(); // put back the byte for reading contents

                auto& tile = sector.at(x, y);
               
                std::cout << "About to read contents for tile(" << x << "," << y << ")" << "\n";
                ReadTileContents(stream, tile, objects, converisonList);
                

                //std::cout << "Tile (" << x << "," << y << ") - " << " typeID " << typeID << std::hex << " filePos:" << static_cast<int>(stream.getPosition()-1) << std::dec << "\n";
            }
            
        }
    }

    return sector;
}

void ReadTileContents(TReadBinaryFile& stream, Tile& tile, const Objects& objects, const ConversionList& conversionList) {
    static const uint8_t END_OF_CONTENT_BYTE = 0xFF;
    static const int ATTRIBUTES_COUNT = 2;

    //std::cout << "Reading Tile Contents for tile(" << static_cast<int>(tile.x) << "," << static_cast<int>(tile.y) << ")" << "\n";

    uint8_t firstContentByte = stream.readByte();
    if (firstContentByte == END_OF_CONTENT_BYTE) {
        // no contents
        return;
    }

    uint8_t group = firstContentByte;
    uint8_t number = stream.readByte();
    int typeID = conversionList.getTypeID(group, number);

    if (typeID == INVALID_TYPE_ID) {
        throw std::runtime_error("Unknown typeID for group " + std::to_string(group) + " number " + std::to_string(number));
    }

    int attributesValue[ATTRIBUTES_COUNT];
    for (int i = 0; i < ATTRIBUTES_COUNT; ++i) {
        attributesValue[i] = static_cast<int>(stream.readQuad());
    }

    const Object& object = objects.getObjectByTypeID(static_cast<uint32_t>(typeID));

    if (!object.hasInstanceAttributes()) {
        tile.contents.push_back(TileContent{ typeID, ObjectInstanceAttributes::CONTENT, 0, "" });
        return;
    }

    for (int i = 0; i < OBJECT_INSTANCE_ATTRIBUTE_COUNT; ++i) {
        const ObjectInstanceAttributes instanceAttribute = static_cast<ObjectInstanceAttributes>(i);
        const int offset = object.getInstanceAttributeOffset(instanceAttribute);
        if (offset == INVALID_INSTANCE_ATTRIBUTE_OFFSET) {
            continue;
        }

        switch (instanceAttribute) {
        case ObjectInstanceAttributes::CONTENT:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has value " << static_cast<int>(something) << "\n";
            
            tile.contents.push_back(TileContent{ typeID, ObjectInstanceAttributes::CONTENT, 0, "" });
            ReadTileContents(stream, tile, objects, conversionList);
            break;
        }

        case ObjectInstanceAttributes::CHESTQUESTNUMBER:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }
            break;
        }

        case ObjectInstanceAttributes::AMOUNT:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }

            break;
        }

        case ObjectInstanceAttributes::KEYNUMBER:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }

            break;
        }

        case ObjectInstanceAttributes::KEYHOLENUMBER:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }
            break;
        }

        case ObjectInstanceAttributes::DOORLEVEL:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }
            break;
        }

        case ObjectInstanceAttributes::DOORQUESTNUMBER:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }
            break;
        }

        case ObjectInstanceAttributes::DOORQUESTVALUE:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }
            break;
        }

        case ObjectInstanceAttributes::CHARGES:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }
            break;
        }

        case ObjectInstanceAttributes::TEXTSTRING:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            std::string text = stream.readCString();
            tile.contents.push_back(TileContent{ typeID, ObjectInstanceAttributes::TEXTSTRING, 0, text });
            break;
        }

        case ObjectInstanceAttributes::EDITOR:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }
            break;
        }

        case ObjectInstanceAttributes::CONTAINERLIQUIDTYPE:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }
            break;
        }

        case ObjectInstanceAttributes::POOLLIQUIDTYPE:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }
            break;
        }

        case ObjectInstanceAttributes::ABSTELEPORTDESTINATION:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }
            break;
        }

        case ObjectInstanceAttributes::RESPONSIBLE:
        {
            int something = attributesValue[offset];
            //std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }
            break;
        }

        case ObjectInstanceAttributes::REMAININGEXPIRETIME:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }
            break;
        }

        case ObjectInstanceAttributes::SAVEDEXPIRETIME:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }
            break;
        }

        case ObjectInstanceAttributes::REMAININGUSES:
        {
            int something = attributesValue[offset];
            std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has offset " << static_cast<int>(offset) << " and value " << static_cast<int>(something) << "\n";

            if (something > 0) {
                tile.contents.push_back(TileContent{ typeID, instanceAttribute, something, "" });
            }
            break;
        }

        default:
            std::cout << "unknown instance attribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << "\n";
            break;
        }

    }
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
                        const std::string contentKind = " " + ObjectInstanceAttributeToString(content.kind) + "=";
                        scriptFile.writeText(contentKind);
                        scriptFile.writeString(content.valueStr);
                    }
                    else if (content.kind == ObjectInstanceAttributes::CHESTQUESTNUMBER) {
                        scriptFile.writeNumber(content.typeID);
                        const std::string contentKind = " " + ObjectInstanceAttributeToString(content.kind) + "=";
                        scriptFile.writeText(contentKind);
                        scriptFile.writeNumber(static_cast<int>(content.valueNumber));
                    }
                    else if (content.kind == ObjectInstanceAttributes::DOORQUESTNUMBER) {
                        scriptFile.writeNumber(content.typeID);
                        const std::string contentKind = " " + ObjectInstanceAttributeToString(content.kind) + "=";
                        scriptFile.writeText(contentKind);
                        scriptFile.writeNumber(static_cast<int>(content.valueNumber));
                    }
                    else if (content.kind == ObjectInstanceAttributes::DOORQUESTVALUE) {
                        scriptFile.writeNumber(content.typeID);
                        const std::string contentKind = " " + ObjectInstanceAttributeToString(content.kind) + "=";
                        scriptFile.writeText(contentKind);
                        scriptFile.writeNumber(static_cast<int>(content.valueNumber));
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
