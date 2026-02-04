
#include "textsectorwriter.h"

#include <format>


std::string tileFlagToString(uint8_t flag) {
    switch (flag) {
    case TILE_FLAG_NONE:            return "";
    case TILE_FLAG_REFRESH:         return "Refresh";
    case TILE_FLAG_NO_LOGOUT:       return "NoLogout";
    case TILE_FLAG_PROTECTION_ZONE: return "ProtectionZone";
    default:                        return "Unknown";
    }
}

std::string TextSectorWriter::generateSectorFilename(const SectorCoordinates& sectorCoordinates) {
    return std::format("{:04}", sectorCoordinates.sectorX) + "-" + std::format("{:04}", sectorCoordinates.sectorY) + "-" + std::format("{:02}", sectorCoordinates.sectorZ) + ".sec";
}

std::string TextSectorWriter::generateSectorDescription(const SectorCoordinates& sectorCoordinates)
{
    return std::to_string(sectorCoordinates.sectorX) + "/" + std::to_string(sectorCoordinates.sectorY) + "/" + std::to_string(sectorCoordinates.sectorZ);
}

void TextSectorWriter::writeSectorToTextFile(Sector& sector, const std::string filename) {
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

            if (!shouldWriteNode(tile)) {
                continue;
            }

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

void TextSectorWriter::writeTileFlags(TWriteScriptFile& scriptFile, Tile& tile) {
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

void TextSectorWriter::writeNode(TWriteScriptFile& scriptFile, const TileContentNode& tile) {

    scriptFile.writeNumber(tile.typeID);
    for (const auto& attribute : tile.attributes) {

        if (attribute.kind == ObjectInstanceAttributes::EDITOR) {
            // skip ObjectAttribute EDITOR: plain-text format its a string attribute, at binary files it was a dynamic string value pointer, so it is useless to plain-text format
            continue;
        }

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


bool TextSectorWriter::shouldWriteNode(const Tile& tile) const {
    
    for (auto& contentNode : tile.contents) {
        if (contentNode.typeID == 0) {
            return false;
        }

        const Object& object = objects.getObjectByTypeID(static_cast<uint32_t>(contentNode.typeID));

       
        if (object.hasFlag(ObjectFlags::UNMOVE)) {
            return true;
        }
    }

    return false;
}