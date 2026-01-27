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


    //const std::string binarySectorFilename = "3ed3e56.sec";
    //const std::string binarySectorFilename = "3e63df6.sec";
    //const std::string binarySectorFilename = "40d3e36.sec";
    //const std::string binarySectorFilename = "3ef3ee7.sec";
    //const std::string binarySectorFilename = "1037-995-4_binCA.sec";
    //const std::string binarySectorFilename = "1015-988-7_binD.sec";
    const std::string binarySectorFilename = "1038-989-13_binE.sec"; //String and ChestQuestNumber  


    SectorCoordinates sectorCoordinates;
    Sector sector;
    if (!parseSectorFilename(binarySectorFilename, sectorCoordinates)) {
        std::cerr << "could not parse binary sector filename " << binarySectorFilename << "\n";

        // this is a fallback for development only, will be removed later
        if (!parseSectorCustomFilename(binarySectorFilename, sectorCoordinates)) {
            std::cerr << "could not parse custom binary sector filename " << binarySectorFilename << "\n";
            return 1;
        }
    }
    
    try {
        const std::filesystem::path binarySectorFilePath = inputPath / binarySectorFilename;
        TReadBinaryFile sectorBinaryFile(binarySectorFilePath.string());

        sector = FromBinaryFile(sectorBinaryFile, conversionList, objects, sectorCoordinates);
    }
    catch (const std::exception& e) {
        std::cerr << "error while parsing sector binary file " << binarySectorFilename << ": " << e.what() << "\n";
        return 1;
    }

    const std::string outputFilename = generateSectorFilename(sectorCoordinates);
    try {
        const std::filesystem::path textSectorFilePath = inputPath / outputFilename;
        GenerateScriptFile(sector, textSectorFilePath.string());
    }
    catch (const std::exception& e) {
        std::cerr << "error while writting sector text file " << outputFilename << ": " << e.what() << "\n";
        return 1;
    }
}
