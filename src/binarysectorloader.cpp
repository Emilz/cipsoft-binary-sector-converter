
#include "binarysectorloader.h"

#include "readbinaryfile.h"
#include "conversionlist.h"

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

    static const uint8_t SKIP_MAXIMUM_TILES_BYTE = 0xFE;
    static const uint8_t MAX_TILES_TO_SKIP = 0xFF;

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

            // read the amount of tiles to skip
            int tilesToSkip = static_cast<int>(stream.readByte());
            
            if (tilesToSkip == SKIP_MAXIMUM_TILES_BYTE && !stream.eof()) {
                const uint8_t nextByte = stream.readByte();
                stream.unreadByte();

                if (nextByte == SKIP_TILES_BYTE) {
                    tilesToSkip = MAX_TILES_TO_SKIP;
                }
            }

            currentTile += tilesToSkip;
            continue;
        }

        // this was not a control byte, so unread it for further processing
        stream.unreadByte();

        auto& tile = sector.at(static_cast<size_t>(currentTile));
        try
        {
            logger.debugf("reading contents for tile({}, {})", static_cast<int>(tile.x), static_cast<int>(tile.y));

            tile.contents = readTileContentList(stream);
        }
        catch (const std::exception& e)
        {
            logger.errorf("error while reading contents for tile({}, {}): {}",
                static_cast<int>(tile.x),
                static_cast<int>(tile.y),
                e.what());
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

    if (!object.hasInstanceAttributes()) {
        return content;
    }

    int offset = 0;
    // stops at 1, because 0 is CONTENT and it will be handled later
    for (int i = OBJECT_INSTANCE_ATTRIBUTE_COUNT; i >= 1; --i) {
        const ObjectInstanceAttributes instanceAttribute = static_cast<ObjectInstanceAttributes>(i);
        
        if (!object.hasInstanceAttribute(instanceAttribute)) {
            continue;
        }

        switch (instanceAttribute) {

        // those attributes uses the offset from the object to get the value
        case ObjectInstanceAttributes::CHESTQUESTNUMBER:
        case ObjectInstanceAttributes::DOORQUESTNUMBER:
        case ObjectInstanceAttributes::DOORQUESTVALUE:
        {
            int something = 0;
            int objectOffset = object.getInstanceAttributeOffset(instanceAttribute);
            if (objectOffset < ATTRIBUTES_COUNT) {
                something = attributesValue[objectOffset];
            }else{
                logger.warningf("instance attribute offset {} of {} for typeID {} exceeds pre-read attributes count {} at filePos: {} for file {}",
                    objectOffset,
                    ObjectInstanceAttributeToString(instanceAttribute),
                    content.typeID,
                    ATTRIBUTES_COUNT,
                    stream.getPositionString(),
                    stream.fileNamePath);
            }
            content.attributes.push_back({ instanceAttribute, something });
            break;
        }

        // those attributes uses the offset from the current read position to get the value
        case ObjectInstanceAttributes::AMOUNT:
        case ObjectInstanceAttributes::KEYNUMBER:
        case ObjectInstanceAttributes::KEYHOLENUMBER:
        case ObjectInstanceAttributes::DOORLEVEL:
        case ObjectInstanceAttributes::CHARGES:
        case ObjectInstanceAttributes::EDITOR:
        case ObjectInstanceAttributes::CONTAINERLIQUIDTYPE:
        case ObjectInstanceAttributes::POOLLIQUIDTYPE:
        case ObjectInstanceAttributes::ABSTELEPORTDESTINATION:
        case ObjectInstanceAttributes::RESPONSIBLE:
        case ObjectInstanceAttributes::REMAININGEXPIRETIME:
        case ObjectInstanceAttributes::SAVEDEXPIRETIME:
        case ObjectInstanceAttributes::REMAININGUSES:
        {
            int something = 0;
            if (offset < ATTRIBUTES_COUNT) {
                something = attributesValue[offset++];
            }
            else {
                logger.warningf("instance attribute offset {} of {} for typeID {} exceeds pre-read attributes count {} at filePos: {} for file {}",
                    offset,
                    ObjectInstanceAttributeToString(instanceAttribute),
                    content.typeID,
                    ATTRIBUTES_COUNT,
                    stream.getPositionString(),
                    stream.fileNamePath);
            }

            if (object.hasFlag(CUMULATIVE) && something <= 0){
                something = 1; //this is the amount attribute for cumulative objects, it should be at least 1
            }

            if (object.hasFlag(RUNE) && instanceAttribute == ObjectInstanceAttributes::CHARGES && something <= 0) {
                something = 1; //this is the charges attribute for runes, it should be at least 1
            }

            if (object.hasFlag(LIQUIDPOOL) && instanceAttribute == ObjectInstanceAttributes::POOLLIQUIDTYPE && something <= 0) {
                something = 1; //this is the liquid type for liquid pools, the default value is 1 (water)
            }

            if (object.hasFlag(WEAROUT) && instanceAttribute == ObjectInstanceAttributes::REMAININGUSES && something <= 0) {
                something = object.getTypeAttribute(TOTALUSES); // the default value is the total uses
            }

            if (something != 0) {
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

        default:
            logger.warningf("unknown instance attribute {} for typeID {} at filePos: {} for file {}",
                ObjectInstanceAttributeToString(instanceAttribute),
                content.typeID,
                stream.getPositionString(),
                stream.fileNamePath);
            break;
        }
    }

    // objects with liquidpool flags has extra 4bytes of value. It is always zero
    if (object.hasFlag(LIQUIDPOOL)) {
        int unknownData = stream.readQuad();

        if (unknownData != 0) {
            logger.debugf("pool object({}) at filePos: {}, has unknown extra attribute value: {} for file {}",
                content.typeID,
                stream.getPositionString(),
                unknownData,
                stream.fileNamePath);
        }
    }

    if (object.hasInstanceAttribute(ObjectInstanceAttributes::CONTENT)) {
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

    if (typeID == INVALID_TYPE_ID || typeID == 0 || typeID >= MAXIMUM_OBJECTS) {
        throw std::runtime_error(std::format(
            "invalid typeID({}) for group {}(0x{:02X}), number {}(0x{:02X}), filePos: {} for file: {}",
            typeID,
            static_cast<int>(group), static_cast<int>(group),
            static_cast<int>(number), static_cast<int>(number),
            stream.getPositionString(),
            stream.fileNamePath
        ));
    }

    return typeID;
}
