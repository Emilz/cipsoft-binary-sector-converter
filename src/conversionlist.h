#ifndef CONVERSIONLIST_FILE_H
#define CONVERSIONLIST_FILE_H

#include "pch.h"

const int INVALID_TYPE_ID = -1;

class ConversionList {
public:
	ConversionList() = default;
	ConversionList(const std::string& fileNamePath);
	~ConversionList() = default;

	void loadFromFile(const std::string& fileNamePath);
	
	int getTypeID(uint8_t group, uint8_t number) const;

private:
	void registerNewType(uint8_t group, uint8_t number, int typeID);
	uint16_t getTypeIDIndex(uint8_t group, uint8_t number) const;

	static constexpr size_t mappingSize = static_cast<size_t>(UINT16_MAX) + 1;
	std::vector<int> typeIDMapping = std::vector<int>(mappingSize, INVALID_TYPE_ID);
};


#endif