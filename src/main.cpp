// main.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include "conversionlist.h"
#include "objects.h"
#include "sector.h"

#include "binarysectorloader.h"
#include "textsectorwriter.h"

#include "filelogger.h"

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

std::string nowTimestampString() {
    using namespace std::chrono;

    const auto now = std::chrono::system_clock::now();
    const auto secs = floor< std::chrono::seconds>(now);

    return std::format("{:%Y-%m-%d_%H-%M-%S}", secs);
}

int main() {
    const auto startTime = std::chrono::steady_clock::now();

    const std::filesystem::path inputPath = std::filesystem::current_path();

    const std::filesystem::path fileLoggerFilePath = inputPath /  std::string("sector_conversion_" + nowTimestampString() + ".log");
    
    FileLogger logger(fileLoggerFilePath.string());
    logger.WithMinLevel(Logger::Level::Info);
    logger.WithTimestamp();

    const std::string sectorFileExtension = ".sec";

    const std::string directoryToConvert = "map.bak";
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
        logger.errorf("no files to convert found in {}", directoryToConvertPath.string());
        return 1;
    }

    logger.infof("found {} files to convert in {}", filesToConvert.size(), directoryToConvertPath.string());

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
        logger.errorf("error while reading {} file: {}", conversionListFilename, e.what());
        return 1;
    }

    try {
        const std::filesystem::path objectsPath = resourcesPath / objectsFilename;
        objects.loadFromFile(logger, objectsPath.string());
    }
    catch (const std::exception& e) {
        logger.errorf("error while reading {} file: {}", objectsFilename, e.what());
        return 1;
    }
    

    constexpr auto PROGRESS_INTERVAL = std::chrono::seconds(5);
    const auto progressStartTime = std::chrono::steady_clock::now();
    auto lastProgressLogTime = progressStartTime;

    size_t convertedCount = 0;
    int readErrorsCount = 0;
    int writeErrorsCount = 0;

    for (const auto& filePath : filesToConvert) {

        const std::string binarySectorFilename = filePath.filename().string();
        SectorCoordinates sectorCoordinates;
        Sector sector;

        const auto now = std::chrono::steady_clock::now();
        if (now - lastProgressLogTime >= PROGRESS_INTERVAL) {
            const double percent =
                (static_cast<double>(convertedCount) / filesToConvert.size()) * 100.0;

            logger.infof(
                "progress: {:.1f}% ({} / {}), read errors: {}, write errors: {}",
                percent,
                convertedCount,
                filesToConvert.size(),
                readErrorsCount,
                writeErrorsCount
            );

            lastProgressLogTime = now;
        }


        if (!BinarySectorLoader::parseBinarySectorFilename(binarySectorFilename, sectorCoordinates)) {
            logger.errorf("could not parse binary sector filename {}", binarySectorFilename);

            // this is a fallback for development only, will be removed later
            if (!parseSectorCustomFilename(binarySectorFilename, sectorCoordinates)) {
                logger.errorf("could not parse custom binary sector filename {}", binarySectorFilename);
                continue;
            }
        }

        try {
            const std::filesystem::path binarySectorFilePath = filePath;

            BinarySectorLoader binaryLoader(logger, conversionList, objects);
            sector = binaryLoader.loadFromFile(binarySectorFilePath.string(), sectorCoordinates);
        }
        catch (const std::exception& e) {
            logger.errorf("error while parsing sector binary file {}: {}", binarySectorFilename, e.what());
            readErrorsCount++;
            continue;
        }

        const std::string outputFilename = TextSectorWriter::generateSectorFilename(sectorCoordinates);
        try {
            const std::filesystem::path textSectorFilePath = convertedDirectoryPath / outputFilename;

            TextSectorWriter textSectorWriter(logger, objects);
            textSectorWriter.writeSectorToTextFile(sector, textSectorFilePath.string());
            convertedCount++;
        }
        catch (const std::exception& e) {
            logger.errorf("error while writting sector text file {}: {}", outputFilename, e.what());
            writeErrorsCount++;
            continue;
        }
    }

    const auto endTime = std::chrono::steady_clock::now();
    const auto duration = endTime - startTime;
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
    const auto sec = std::chrono::duration_cast<std::chrono::seconds>(duration).count();

    logger.infof("conversion completed with {} read errors and {} write errors from {} files",
        readErrorsCount,
        writeErrorsCount,
        filesToConvert.size()
    );


    logger.infof("total duration: {} seconds ({} ms)", sec, ms);
}
