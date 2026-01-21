// main.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include "readbinaryfile.h"
#include "writescriptfile.h"
#include "sector.h"

#include <iostream>
#include <filesystem>


int main() {
    try {
        std::filesystem::path currentPath = std::filesystem::current_path();

        //const std::string sampleFilename = "3ed3e56.sec";
        const std::string sampleFilename = "3e63df6.sec";

        TReadBinaryFile f;
        f.open(currentPath.string() + "\\" + sampleFilename);

        uint16_t sectorX = 0;
        uint16_t sectorY = 0;
        uint8_t sectorZ = 0;
        parseFilename(sampleFilename, sectorX, sectorY, sectorZ);

        Sector sector = FromBinaryFile(f, sectorX, sectorY, sectorZ);
        const std::string outputFilename = currentPath.string() + "\\" + generateFilename(sector);

        GenerateScriptFile(sector, outputFilename);

        f.close();
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
