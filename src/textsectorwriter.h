#ifndef TEXTSECTORWRITER_H
#define TEXTSECTORWRITER_H

#include <string>

#include "writescriptfile.h"
#include "sector.h"

class TextSectorWriter {
public:
    TextSectorWriter(Logger& logger, Objects& objects) : 
        logger(logger), objects(objects)
    {}

    void writeSectorToTextFile(Sector& sector, const std::string filename);
    static std::string generateSectorFilename(const SectorCoordinates& sectorCoordinates);

private:
    void writeTileFlags(TWriteScriptFile& scriptFile, Tile& tile);
    void writeNode(TWriteScriptFile& scriptFile, const TileContentNode& tile);

    std::string generateSectorDescription(const SectorCoordinates& sectorCoordinates);

    bool shouldWriteNode(const Tile& tile) const;

    Logger& logger;
    Objects& objects;
};


#endif