
#include "conversionlist.h"

ConversionList::ConversionList(const std::string& fileNamePath) {
	loadFromFile(fileNamePath);
}

void ConversionList::loadFromFile(const std::string& fileNamePath) {
	std::ifstream file(fileNamePath, std::ios::in);

	if (file.fail()) {
		throw std::runtime_error("Could not open conversion list file: " + fileNamePath);
	}

	while (true) {
		int group, number, typeID;

		file >> group >> number >> typeID;
		if (file.fail()) {
			file.close();
			break;
		}

		registerNewType(group, number, typeID);
	}


	// Map and body containers.
	for (uint8_t TypeID = 0; TypeID <= 10; TypeID += 1) {
		registerNewType(0, TypeID, TypeID);
	}

	// Creature container.
	registerNewType(250, 0, 99);

	file.close();
}

uint16_t ConversionList::getTypeIDIndex(uint8_t group, uint8_t number) const {
    return (static_cast<uint16_t>(group) << 8) | static_cast<uint16_t>(number);
}

void ConversionList::registerNewType(uint8_t group, uint8_t number, int typeID) {
    const uint16_t index = getTypeIDIndex(group, number);
    typeIDMapping[index] = typeID;
}

int ConversionList::getTypeID(uint8_t group, uint8_t number) const {
    const uint16_t index = getTypeIDIndex(group, number);
    return typeIDMapping[index];
}