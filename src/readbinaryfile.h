#ifndef READBINARY_FILE_H
#define READBINARY_FILE_H

#include <cstdint>
#include <string>
#include <fstream>

#include "readstream.h"


class TReadBinaryFile : public TReadStream {
public:
	TReadBinaryFile() = default;
	TReadBinaryFile(const std::string& fileNamePath);
	void open(const std::string& fileNamePath);
	void close();
	void error(const std::string& text);
	int getPosition();
	std::string getPositionString();
	int getSize();
	void seek(int Offset);

	uint8_t readByte() override;
	void unreadByte();
	void readBytes(uint8_t* Buffer, int Count) override;
	bool eof() override;
	void skip(int Count) override;
	std::string readCString();

	virtual ~TReadBinaryFile();

	std::fstream file;
	std::string fileNamePath;
	int fileSize;
};

#endif