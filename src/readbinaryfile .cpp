
#include "pch.h"
#include "readbinaryfile.h"

TReadBinaryFile::TReadBinaryFile(const std::string& fileNamePath) {
	open(fileNamePath);
}

TReadBinaryFile::~TReadBinaryFile() {
	if (this->file.is_open()) {
		this->file.close();
	}
}

void TReadBinaryFile::open(const std::string& fileNamePath) {
	if (this->file.is_open()) {
		this->error("File still open");
	}

	this->file.open(fileNamePath, std::ios_base::in | std::ios_base::binary);
	if (!this->file.is_open()) {
		throw std::runtime_error(std::string("Cannot open file ") + fileNamePath);
	}

	this->fileNamePath = fileNamePath;
	this->fileSize = -1;
}

void TReadBinaryFile::close() {
	if (!this->file.is_open()) {
		return;
	}

	this->file.close();
	if (file.fail()) {
		throw std::runtime_error(std::string("Failed to close file ") + fileNamePath);
	}
}

void TReadBinaryFile::error(const std::string& text) {
	if (this->file.is_open()) {
		close();
	}

	throw std::runtime_error(std::string("error in binary-file ") + fileNamePath + ": " + text);
}

int TReadBinaryFile::getPosition() {
	return static_cast<int>(this->file.tellg());
}

std::string TReadBinaryFile::getPositionString() {
	std::ostringstream os;
	os << std::hex << (getPosition() - 1);
	return os.str();
}

int TReadBinaryFile::getSize() {
	int size = this->fileSize;

	if (size == -1) {
		std::streampos Position = this->file.tellg();
		this->file.seekg(0, std::ios::end);
		size = static_cast<int>(this->file.tellg());

		this->file.seekg(Position, std::ios::beg);
		this->fileSize = size;
	}

	return size;
}

void TReadBinaryFile::seek(int offset) {
	if (!this->file.is_open()) {
		this->error("File not open for seek");
	}

	if (offset < 0) {
		this->error("Negative offset for seek");
	}

	this->file.seekg(std::streampos(offset), std::ios::beg);
}

uint8_t TReadBinaryFile::readByte() {
	uint8_t byte;
	this->file.read(reinterpret_cast<char*>(&byte), 1);
	if (file.fail() || file.bad()) {
		close();
		this->error("Error while reading byte");
	}
	return byte;
}

void TReadBinaryFile::unreadByte() {
    this->file.unget();
}

void TReadBinaryFile::readBytes(uint8_t* buffer, int count) {
	this->file.read(reinterpret_cast<char*>(buffer), count);

	if (this->file.fail() || this->file.bad()) {
		close();
		this->error("Error while reading bytes");
	}
}

void TReadBinaryFile::skip(int Count) {
	if (!this->file.is_open()) {
		this->error("File not open for skip");
	}

	this->seek(this->getPosition() + Count);
}

bool TReadBinaryFile::eof() {
	if (!this->file.is_open()) {
		this->error("File not open for eof check");
	}

	return this->getSize() <= this->getPosition();
}

std::string TReadBinaryFile::readCString()
{
	std::string result;

	while (true) {
		uint8_t b = readByte();
		if (b == 0x00) { // null terminator
			break;
		}
		result.push_back(static_cast<char>(b));
	}

	return result;
}