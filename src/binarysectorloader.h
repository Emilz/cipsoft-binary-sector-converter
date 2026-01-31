#ifndef BINARYSECTORLOADER_H
#define BINARYSECTORLOADER_H

#include <string>

#include "readbinaryfile.h"

#include "conversionlist.h"
#include "objects.h"
#include "sector.h"

#include "logger.h"

class BinarySectorLoader {
public:
	BinarySectorLoader(Logger& logger, ConversionList& conversionList, Objects& objects)
		: logger(logger), conversionList(conversionList), objects(objects) {
	}

	Sector loadFromFile(const std::string& filename, const SectorCoordinates& sectorCoordinates);

	static bool parseBinarySectorFilename(const std::string& filename, SectorCoordinates& sectorCoordinates);
private:
	Sector fromBinaryFile(TReadBinaryFile& stream, const SectorCoordinates& sectorCoordinates);

	TileContentNode readTileContentNode(TReadBinaryFile& stream);
	std::vector<TileContentNode> readTileContentList(TReadBinaryFile& stream);
	int readTypeID(TReadBinaryFile& stream);

	ConversionList& conversionList;
	Objects& objects;
	Logger& logger;
};


#endif