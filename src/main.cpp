// main.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include "conversionlist.h"
#include "objects.h"
#include "sector.h"

#include "binarysectorloader.h"
#include "textsectorwriter.h"

#include <iostream>
#include <filesystem>
#include <chrono>


bool parseSectorCustomFilename(const std::string& filename, SectorCoordinates& sectorCoordinates) {
    size_t pos = 0;
    size_t next;

    // --- X ---
    next = filename.find('-', pos);
    if (next == std::string::npos) return false;
    sectorCoordinates.sectorX = static_cast<uint16_t>(std::stoul(filename.substr(pos, next - pos), nullptr, 10));
    pos = next + 1;

    // --- Y ---
    next = filename.find('-', pos);
    if (next == std::string::npos) return false;
    sectorCoordinates.sectorY = static_cast<uint16_t>(std::stoul(filename.substr(pos, next - pos), nullptr, 10));
    pos = next + 1;

    // --- Z (stop at first non-digit) ---
    next = pos;
    while (next < filename.size() && std::isdigit(filename[next])) {
        ++next;
    }
    if (next == pos) return false;

    sectorCoordinates.sectorZ = static_cast<uint8_t>(std::stoul(filename.substr(pos, next - pos), nullptr, 10));

    return true;
}


int main() {
    const auto startTime = std::chrono::steady_clock::now();

    const std::filesystem::path inputPath = std::filesystem::current_path();

    const std::string sectorFileExtension = ".sec";

    const std::string directoryToConvert = "map.bak";
    //const std::string directoryToConvert = "map.bak_dev";
    const std::filesystem::path directoryToConvertPath = inputPath / directoryToConvert;

    const std::filesystem::path convertedDirectoryPath = inputPath / (directoryToConvert + "_converted");
    std::filesystem::create_directories(convertedDirectoryPath);

    std::vector<std::filesystem::path> filesToConvert;

    for (auto& entry : std::filesystem::recursive_directory_iterator(directoryToConvertPath)) {
        if(!entry.is_regular_file()) {
            continue;
        }

        const auto& path = entry.path();
        if (path.extension() == sectorFileExtension) {
            filesToConvert.emplace_back(path);
        }
    }

    if (filesToConvert.empty()) {
        std::cerr << "[ERROR] no files to convert found in " << directoryToConvertPath.string() << "\n";
        return 1;
    }

    std::cout << "[INFO ]found " << filesToConvert.size() << " files to convert in " << directoryToConvertPath.string() << "\n";

    const std::string resourcesDirectoryName = "dat";
    const std::filesystem::path resourcesPath = inputPath / resourcesDirectoryName;
    const std::string conversionListFilename = "conversion.lst";
    const std::string objectsFilename = "objects.srv";

    ConversionList conversionList;
    Objects objects;

    try {
        const std::filesystem::path conversionListPath = resourcesPath / conversionListFilename;
        conversionList.loadFromFile(conversionListPath.string());
    }
    catch (const std::exception& e) {
        std::cerr << "[ERROR] error while reading " << conversionListFilename << " file: " << e.what() << "\n";
        return 1;
    }

    try {
        const std::filesystem::path objectsPath = resourcesPath / objectsFilename;
        objects.loadFromFile(objectsPath.string());
    }
    catch (const std::exception& e) {
        std::cerr << "[ERROR] error while reading " << objectsFilename << " file: " << e.what() << "\n";
        return 1;
    }
    
    int readErrorsCount = 0;
    int writeErrorsCount = 0;

    for (const auto& filePath : filesToConvert) {

        const std::string binarySectorFilename = filePath.filename().string();
        SectorCoordinates sectorCoordinates;
        Sector sector;


        if (!BinarySectorLoader::parseBinarySectorFilename(binarySectorFilename, sectorCoordinates)) {
            std::cerr << "could not parse binary sector filename " << binarySectorFilename << "\n";

            // this is a fallback for development only, will be removed later
            if (!parseSectorCustomFilename(binarySectorFilename, sectorCoordinates)) {
                std::cerr << "[ERROR] could not parse custom binary sector filename " << binarySectorFilename << "\n";
                continue;
            }
        }

        try {
            const std::filesystem::path binarySectorFilePath = filePath;

            BinarySectorLoader binaryLoader(conversionList, objects);
            sector = binaryLoader.loadFromFile(binarySectorFilePath.string(), sectorCoordinates);
        }
        catch (const std::exception& e) {
            std::cerr << "[ERROR] error while parsing sector binary file " << binarySectorFilename << ": " << e.what() << "\n";
            readErrorsCount++;
            continue;
        }

        const std::string outputFilename = TextSectorWriter::generateSectorFilename(sectorCoordinates);
        try {
            const std::filesystem::path textSectorFilePath = convertedDirectoryPath / outputFilename;

            TextSectorWriter textSectorWriter;
            textSectorWriter.writeSectorToTextFile(sector, textSectorFilePath.string());
        }
        catch (const std::exception& e) {
            std::cerr << "[ERROR] error while writting sector text file " << outputFilename << ": " << e.what() << "\n";
            writeErrorsCount++;
            continue;
        }
    }

    const auto endTime = std::chrono::steady_clock::now();
    const auto duration = endTime - startTime;
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
    const auto sec = std::chrono::duration_cast<std::chrono::seconds>(duration).count();

    std::cout << "[INFO] conversion completed with " << readErrorsCount << " read errors and " << writeErrorsCount << " write errors from " << filesToConvert.size() << '\n';
    std::cout << "[INFO] total duration: " << sec << " seconds ("<< ms << " ms)\n";
}
