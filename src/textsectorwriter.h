#ifndef TEXTSECTORWRITER_H
#define TEXTSECTORWRITER_H

#include <string>

#include "writescriptfile.h"
#include "sector.h"

class TextSectorWriter {
public:
    TextSectorWriter() = default;

    void writeSectorToTextFile(Sector& sector, const std::string filename);
    static std::string generateSectorFilename(const SectorCoordinates& sectorCoordinates);

private:
    void writeTileFlags(TWriteScriptFile& scriptFile, Tile& tile);
    void writeNode(TWriteScriptFile& scriptFile, const TileContentNode& tile);

    std::string generateSectorDescription(const SectorCoordinates& sectorCoordinates);
};


#endif