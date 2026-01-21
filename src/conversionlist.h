#ifndef CONVERSIONLIST_FILE_H
#define CONVERSIONLIST_FILE_H

#include "pch.h"


class ConversionList {
public:
	ConversionList() = default;
	ConversionList(const std::string& fileNamePath);
	~ConversionList() = default;

	void loadFromFile(const std::string& fileNamePath);
	
	int getTypeID(uint8_t group, uint8_t number);

private:
	void registerNewType(uint8_t group, uint8_t number, int typeID);
	uint16_t getTypeIDIndex(uint8_t group, uint8_t number);

	static constexpr size_t mappingSize = static_cast<size_t>(UINT16_MAX) + 1;
	std::vector<int> typeIDMapping = std::vector<int>(mappingSize, -1);
};


#endif