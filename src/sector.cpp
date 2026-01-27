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

bool parseSectorCustomFilename(const std::string& filename, SectorCoordinates& sectorCoordinates) {
    size_t pos = 0;
    size_t next;

    // --- X ---
    next = filename.find('-', pos);
    if (next == std::string::npos) return false;
    sectorCoordinates.sectorX = static_cast<uint16_t>(std::stoul(filename.substr(pos, next - pos), nullptr, 10));
    pos = next + 1;

    // --- Y ---
    next = filename.find('-', pos);
    if (next == std::string::npos) return false;
    sectorCoordinates. sectorY = static_cast<uint16_t>(std::stoul(filename.substr(pos, next - pos), nullptr, 10));
    pos = next + 1;

    // --- Z (stop at first non-digit) ---
    next = pos;
    while (next < filename.size() && std::isdigit(filename[next])) {
        ++next;
    }
    if (next == pos) return false;

    sectorCoordinates.sectorZ = static_cast<uint8_t>(std::stoul(filename.substr(pos, next - pos), nullptr, 10));

    return true;
}


std::string generateSectorDescription(const SectorCoordinates& sectorCoordinates)
{
    return std::to_string(sectorCoordinates.sectorX) + "/" + std::to_string(sectorCoordinates.sectorY) + "/" + std::to_string(sectorCoordinates.sectorZ);
}

Sector FromBinaryFile(TReadBinaryFile& stream, ConversionList& conversionList, Objects& objects, const SectorCoordinates& sectorCoordinates) {
    static const uint8_t SKIP_TILES_BYTE = 0xFE;
    static const uint8_t TILE_DELIMITER_BYTE = 0xFF;
    
    Sector sector;
    sector.coordinates = sectorCoordinates;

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

            if (skipCount > 0) {
                --skipCount;
                break;
            }

            uint8_t controlByte = stream.readByte();
            if (controlByte == SKIP_TILES_BYTE) {
                // read the amount of tiles to skip, the max value is 0xFE
                skipCount = static_cast<int>(stream.readByte());
                break;
            }

            if (controlByte == TILE_DELIMITER_BYTE) {
                break;
            }

            // put back the byte for reading contents
            stream.unreadByte(); 

            try
            {
                std::cout << "read contents for tile(" << static_cast<int>(x) << "," << static_cast<int>(y) << ")" << "\n";

                auto& tile = sector.at(x, y);
                tile.contents = readTileContentList(stream, objects, conversionList);
            }
            catch (const std::exception& e)
            {
                std::cerr << "error while reading contents for tile(" << static_cast<int>(x) << "," << static_cast<int>(y) << "): " << e.what() << "\n";
            }
            
        }
    }

    return sector;
}

TileContentNode readTileContentNode(TReadBinaryFile& stream, const Objects& objects, const ConversionList& conversionList) {
    static const uint8_t END_OF_CONTENT_BYTE = 0xFF;
    static const int ATTRIBUTES_COUNT = 2;
    
    TileContentNode content;

    uint8_t firstContentByte = stream.readByte();
    if (firstContentByte == END_OF_CONTENT_BYTE) {
        // no content
        return content;
    }

    uint8_t group = firstContentByte;
    uint8_t number = stream.readByte();
    int typeID = conversionList.getTypeID(group, number);

    if (typeID == INVALID_TYPE_ID) {
        throw std::runtime_error("Unknown typeID for group " + std::to_string(group) + " number " + std::to_string(number));
    }

    content.typeID = typeID;

    int attributesValue[ATTRIBUTES_COUNT];
    for (int i = 0; i < ATTRIBUTES_COUNT; ++i) {
        attributesValue[i] = static_cast<int>(stream.readQuad());
    }

    const Object& object = objects.getObjectByTypeID(static_cast<uint32_t>(typeID));

    if (!object.hasInstanceAttributes()) {
        return content;
    }

    for (int i = 0; i < OBJECT_INSTANCE_ATTRIBUTE_COUNT; ++i) {
        const ObjectInstanceAttributes instanceAttribute = static_cast<ObjectInstanceAttributes>(i);
        const int offset = object.getInstanceAttributeOffset(instanceAttribute);
        if (offset == INVALID_INSTANCE_ATTRIBUTE_OFFSET) {
            continue;
        }

        int something = attributesValue[offset];

        std::cout << "ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has value " << static_cast<int>(something) << "\n";

        switch (instanceAttribute) {
        case ObjectInstanceAttributes::CONTENT:
        {
            content.children = readTileContentList(stream, objects, conversionList);
            break;
        }

        case ObjectInstanceAttributes::CHESTQUESTNUMBER:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }
            break;
        }

        case ObjectInstanceAttributes::AMOUNT:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }

            break;
        }

        case ObjectInstanceAttributes::KEYNUMBER:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }

            break;
        }

        case ObjectInstanceAttributes::KEYHOLENUMBER:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }
            break;
        }

        case ObjectInstanceAttributes::DOORLEVEL:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }
            break;
        }

        case ObjectInstanceAttributes::DOORQUESTNUMBER:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }
            break;
        }

        case ObjectInstanceAttributes::DOORQUESTVALUE:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }
            break;
        }

        case ObjectInstanceAttributes::CHARGES:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }
            break;
        }

        case ObjectInstanceAttributes::TEXTSTRING:
        {
            std::string text = stream.readCString();
            content.attributes.push_back({ instanceAttribute, 0, text });
            break;
        }

        case ObjectInstanceAttributes::EDITOR:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }
            break;
        }

        case ObjectInstanceAttributes::CONTAINERLIQUIDTYPE:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }
            break;
        }

        case ObjectInstanceAttributes::POOLLIQUIDTYPE:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }
            break;
        }

        case ObjectInstanceAttributes::ABSTELEPORTDESTINATION:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }
            break;
        }

        case ObjectInstanceAttributes::RESPONSIBLE:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }
            break;
        }

        case ObjectInstanceAttributes::REMAININGEXPIRETIME:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }
            break;
        }

        case ObjectInstanceAttributes::SAVEDEXPIRETIME:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }
            break;
        }

        case ObjectInstanceAttributes::REMAININGUSES:
        {
            if (something > 0) {
                content.attributes.push_back({ instanceAttribute, something });
            }
            break;
        }

        default:
            std::cout << "unknown instance attribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << "\n";
            break;
        }
    }

    return content;
}

std::vector<TileContentNode> readTileContentList(TReadBinaryFile& stream, const Objects& objects, const ConversionList& conversionList) {
    static const uint8_t END_OF_CONTENT_BYTE = 0xFF;

    std::vector<TileContentNode> contents;

    while (!stream.eof()) {
        uint8_t firstContentByte = stream.readByte();
        if (firstContentByte == END_OF_CONTENT_BYTE) {
            break;
        }

        // put back the byte for reading tile content node
        stream.unreadByte();

        TileContentNode contentNode = readTileContentNode(stream, objects, conversionList);
        contents.emplace_back(std::move(contentNode));
    }
    return contents;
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