
#include "binarysectorloader.h"

#include "readbinaryfile.h"
#include "conversionlist.h"

#include <iostream>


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
                std::cout << "[DEBUG] read contents for tile(" << static_cast<int>(x) << "," << static_cast<int>(y) << ")" << "\n";

                auto& tile = sector.at(x, y);
                tile.contents = readTileContentList(stream);
            }
            catch (const std::exception& e)
            {
                std::cerr << "error while reading contents for tile(" << static_cast<int>(x) << "," << static_cast<int>(y) << "): " << e.what() << "\n";
            }
            
        }
    }

    return sector;
}

TileContentNode BinarySectorLoader::readTileContentNode(TReadBinaryFile& stream) {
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

        if (something > 0) {
            std::cout << "[DEBUG] ObjectInstanceAttribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << " has value " << static_cast<int>(something) << "\n";
        }

        switch (instanceAttribute) {
        case ObjectInstanceAttributes::CONTENT:
        {
            content.children = readTileContentList(stream);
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
            std::cout << "[WARNING] unknown instance attribute " << ObjectInstanceAttributeToString(instanceAttribute) << " for typeID " << typeID << " at filePos:" << stream.getPositionString() << "\n";
            break;
        }
    }

    return content;
}

std::vector<TileContentNode> BinarySectorLoader::readTileContentList(TReadBinaryFile& stream) {
    static const uint8_t END_OF_CONTENT_BYTE = 0xFF;

    std::vector<TileContentNode> contents;

    while (!stream.eof()) {
        uint8_t firstContentByte = stream.readByte();
        if (firstContentByte == END_OF_CONTENT_BYTE) {
            break;
        }

        // put back the byte for reading tile content node
        stream.unreadByte();

        TileContentNode contentNode = readTileContentNode(stream);
        contents.emplace_back(std::move(contentNode));
    }
    return contents;
}