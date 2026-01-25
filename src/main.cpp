// main.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include "readbinaryfile.h"
#include "conversionlist.h"
#include "objects.h"
#include "sector.h"

#include <iostream>
#include <filesystem>


int main() {
    try {
        std::filesystem::path currentPath = std::filesystem::current_path();

        ConversionList conversionList(currentPath.string() + "\\dat\\conversion.lst");
        Objects objects(currentPath.string() + "\\dat\\objects.srv");

        //const std::string sampleFilename = "3ed3e56.sec";
        //const std::string sampleFilename = "3e63df6.sec";
        //const std::string sampleFilename = "40d3e36.sec";
        //const std::string sampleFilename = "3ef3ee7.sec";
        //const std::string sampleFilename = "1037-995-4_binCA.sec";
        const std::string sampleFilename = "1015-988-7_binD.sec";
        //const std::string sampleFilename = "1038-989-13_binE.sec"; //String and ChestQuestNumber  

        TReadBinaryFile f;
        f.open(currentPath.string() + "\\" + sampleFilename);

        uint16_t sectorX = 0;
        uint16_t sectorY = 0;
        uint8_t sectorZ = 0;
        if (!parseFilename(sampleFilename, sectorX, sectorY, sectorZ)) {
            parseCustomFilename(sampleFilename, sectorX, sectorY, sectorZ);
        }
    

        Sector sector = FromBinaryFile(f, conversionList, objects, sectorX, sectorY, sectorZ);
        const std::string outputFilename = currentPath.string() + "\\" + generateFilename(sector);

        GenerateScriptFile(sector, outputFilename);

        f.close();
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
