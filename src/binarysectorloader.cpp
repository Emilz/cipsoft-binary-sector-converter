
#include "binarysectorloader.h"

#include "readbinaryfile.h"
#include "conversionlist.h"

#include <iostream>
#include <format>

bool BinarySectorLoader::parseBinarySectorFilename(const std::string& filename, SectorCoordinates& sectorCoordinates) {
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

Sector BinarySectorLoader::loadFromFile(const std::string& filename, const SectorCoordinates& sectorCoordinates) {
    TReadBinaryFile sectorBinaryFile(filename);

    return fromBinaryFile(sectorBinaryFile, sectorCoordinates);
}

Sector BinarySectorLoader::fromBinaryFile(TReadBinaryFile& stream, const SectorCoordinates& sectorCoordinates) {
    static const uint8_t SKIP_TILES_BYTE = 0xFE;
    static const uint8_t TILE_DELIMITER_BYTE = 0xFF;
    
    Sector sector;
    sector.coordinates = sectorCoordinates;

    // this byte looks to have the value of the flags that will be present on the tile header
    uint8_t unknownByte = stream.readByte(); // unknown byte

    for (int x = 0; x < TILES_X; ++x) {
        for (int y = 0; y < TILES_Y; ++y) {
            uint8_t tileFlags = stream.readByte();
            auto& tile = sector.at(x, y);
            tile.flags |= tileFlags;
        }
    }

    uint32_t currentTile = 0;
    while (currentTile < TILES_Y * TILES_X) {

        if (stream.eof()) {
            break;
        }

        uint8_t controlByte = stream.readByte();
        if (controlByte == SKIP_TILES_BYTE) {
            // read the amount of tiles to skip, the max value is 0xFE
            currentTile += static_cast<int>(stream.readByte());
            continue;
        }

        // this was not a control byte, so unread it for further processing
        stream.unreadByte();

        auto& tile = sector.at(static_cast<size_t>(currentTile));
        try
        {
            //std::cout << "[DEBUG] read contents for tile(" << static_cast<int>(tile.x) << "," << static_cast<int>(tile.y) << ")" << "\n";
            tile.contents = readTileContentList(stream);
        }
        catch (const std::exception& e)
        {
            std::cerr << "error while reading contents for tile(" << static_cast<int>(tile.x) << "," << static_cast<int>(tile.y) << "): " << e.what() << "\n";
        }

        currentTile++;
    }

    return sector;
}

TileContentNode BinarySectorLoader::readTileContentNode(TReadBinaryFile& stream) {
    static const int ATTRIBUTES_COUNT = 2;
    
    TileContentNode content;
    content.typeID = readTypeID(stream);

    
    int attributesValue[ATTRIBUTES_COUNT];
    for (int i = 0; i < ATTRIBUTES_COUNT; ++i) {
        attributesValue[i] = static_cast<int>(stream.readQuad());
    }

    const Object& object = objects.getObjectByTypeID(static_cast<uint32_t>(content.typeID));

    if (object.hasFlag(LIQUIDPOOL)) {
        const int originalAttribute0 = attributesValue[0];
        const int originalAttribute1 = attributesValue[1];
        attributesValue[1] = originalAttribute0;
        attributesValue[0] = originalAttribute1;

        int unknownData = stream.readQuad();

        //const std::string swappedStr = std::format("[0] from {} to {} and [1] from {} to {}", originalAttribute0, attributesValue[0], originalAttribute1, attributesValue[1]);
        //std::cout << "[DEBUG] swapped attributes for pool object(" << typeID << ") " << swappedStr << " at filePos: " << stream.getPositionString() << ", unknown extra attribute: " << unknownData << " for file " << stream.fileNamePath << "\n";
        
    }

    if (!object.hasInstanceAttributes()) {
        return content;
    }

    // start from 1, because 0 is CONTENT and it will be handled later
    for (int i = 1; i <= OBJECT_INSTANCE_ATTRIBUTE_COUNT; ++i) {
        const ObjectInstanceAttributes instanceAttribute = static_cast<ObjectInstanceAttributes>(i);
        const int offset = object.getInstanceAttributeOffset(instanceAttribute);
        if (offset == INVALID_INSTANCE_ATTRIBUTE_OFFSET) {
            continue;
        }

        int something = 0;
        if (offset < ATTRIBUTES_COUNT) {
            something = attributesValue[offset];
        }
        else {
            std::cout << "[WARNING] instance attribute offset " << offset << " for " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " exceeds pre-read attributes count " << ATTRIBUTES_COUNT << ", reading from stream for file " << stream.fileNamePath << "\n";
        }


        //std::cout << "[DEBUG] ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has value " << static_cast<int>(something) << "\n";

        switch (instanceAttribute) {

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
            std::cout << "[WARNING] unknown instance attribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << content.typeID << " at filePos:" << stream.getPositionString() << "\n";
            break;
        }
    }

    const int offset = object.getInstanceAttributeOffset(ObjectInstanceAttributes::CONTENT);
    if (offset != INVALID_INSTANCE_ATTRIBUTE_OFFSET) {
        content.children = readTileContentList(stream);
    }

    return content;
}

std::vector<TileContentNode> BinarySectorLoader::readTileContentList(TReadBinaryFile& stream) {
    static const uint8_t SKIP_CONTENT_BYTE = 0xFE;
    static const uint8_t END_OF_CONTENT_BYTE = 0xFF;

    std::vector<TileContentNode> contents;

    while (true) {
        // this was the last Tile Content Node
        if (stream.eof()) {
            break;
        }

        uint8_t nextContentByte = stream.readByte();
        if (nextContentByte == END_OF_CONTENT_BYTE) {
            break;
        }

        if (nextContentByte == SKIP_CONTENT_BYTE) {
            stream.unreadByte(); // put the byte back, the outer will handle it
            break;
        }

        // this was not a end/skip content byte, so unread it for further processing
        stream.unreadByte();

        TileContentNode contentNode = readTileContentNode(stream);
        contents.emplace_back(std::move(contentNode));
    }

    return contents;
}

int BinarySectorLoader::readTypeID(TReadBinaryFile& stream) {
    uint8_t group = stream.readByte();
    uint8_t number = stream.readByte();
    int typeID = conversionList.getTypeID(group, number);

    if (typeID == INVALID_TYPE_ID) {
        const std::string groupStr = std::format("{}(0x{:02X})", static_cast<int>(group), static_cast<int>(group));
        const std::string  numberStr = std::format("{}(0x{:02X})", static_cast<int>(number), static_cast<int>(number));

        throw std::runtime_error("Unknown typeID for group " + groupStr + " number " + numberStr + " filePos:" + stream.getPositionString() + " for file " + stream.fileNamePath + "\n");
    }

    if (typeID == 0 || typeID >= MAXIMUM_OBJECTS) {
        const std::string groupStr = std::format("{}(0x{:02X})", static_cast<int>(group), static_cast<int>(group));
        const std::string  numberStr = std::format("{}(0x{:02X})", static_cast<int>(number), static_cast<int>(number));

        throw std::runtime_error("invalid typeID for group " + groupStr + " number " + numberStr + " filePos:" + stream.getPositionString() + " for file " + stream.fileNamePath + "\n");
    }

    return typeID;
}