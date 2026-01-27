#ifndef WRITESCRIPT_FILE_H
#define WRITESCRIPT_FILE_H

#include <cstdint>
#include <vector>
#include <string>
#include <fstream>

class TWriteScriptFile {
public:
	TWriteScriptFile() = default;
	~TWriteScriptFile();
	void open(const std::string& fileNamePath);
	void close();
	void error(const std::string& text);
	void writeLn();
	void writeText(std::string_view text);
	void writeNumber(int Number);
	void writeString(std::string_view text);
	void writeCoordinate(int x, int y, int z);
	void writeBytesequence(const uint8_t* sequence, int length);
	void writeBytesequence(const std::vector<uint8_t>& seq);

	std::ofstream file;
	std::string fileNamePath;
	int line;
};


#endif