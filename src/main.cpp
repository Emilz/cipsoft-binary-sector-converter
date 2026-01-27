// main.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include "readbinaryfile.h"
#include "conversionlist.h"
#include "objects.h"
#include "sector.h"

#include <iostream>
#include <filesystem>


int main() {
    const std::string resourcesDirectoryName = "dat";
    const std::string conversionListFilename = "conversion.lst";
    const std::string objectsFilename = "objects.srv";


    const std::filesystem::path inputPath = std::filesystem::current_path();
    const std::filesystem::path resourcesPath = inputPath / resourcesDirectoryName;

    ConversionList conversionList;
    Objects objects;

    try {
        const std::filesystem::path conversionListPath = resourcesPath / conversionListFilename;
        conversionList.loadFromFile(conversionListPath.string());
    }
    catch (const std::exception& e) {
        std::cerr << "error while reading " << conversionListFilename << " file: " << e.what() << "\n";
        return 1;
    }

    try {
        const std::filesystem::path objectsPath = resourcesPath / objectsFilename;
        objects.loadFromFile(objectsPath.string());
    }
    catch (const std::exception& e) {
        std::cerr << "error while reading " << objectsFilename << " file: " << e.what() << "\n";
        return 1;
    }


    //const std::string sampleFilename = "3ed3e56.sec";
    //const std::string sampleFilename = "3e63df6.sec";
    //const std::string sampleFilename = "40d3e36.sec";
    //const std::string sampleFilename = "3ef3ee7.sec";
    //const std::string sampleFilename = "1037-995-4_binCA.sec";
    //const std::string sampleFilename = "1015-988-7_binD.sec";
    const std::string sampleFilename = "1038-989-13_binE.sec"; //String and ChestQuestNumber  


    uint16_t sectorX = 0;
    uint16_t sectorY = 0;
    uint8_t sectorZ = 0;
    if (!parseFilename(sampleFilename, sectorX, sectorY, sectorZ)) {
        parseCustomFilename(sampleFilename, sectorX, sectorY, sectorZ);
    }
    
    try {
        TReadBinaryFile f;
        f.open(inputPath.string() + "\\" + sampleFilename);
        Sector sector = FromBinaryFile(f, conversionList, objects, sectorX, sectorY, sectorZ);
        const std::string outputFilename = inputPath.string() + "\\" + generateFilename(sector);

        GenerateScriptFile(sector, outputFilename);

        f.close();
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
