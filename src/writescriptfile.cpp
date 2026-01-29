#include "writescriptfile.h"
#include <iomanip>

TWriteScriptFile::~TWriteScriptFile() {
	if (this->file.is_open()) {
		this->file.close();
	}
}

void TWriteScriptFile::open(const std::string& fileNamePath) {
	if (this->file.is_open()) {
		this->error("File still open");
	}


	this->file.open(fileNamePath, std::ios_base::out | std::ios_base::binary | std::ios::trunc);
	if (!this->file.is_open()) {
		throw std::runtime_error(std::string("Cannot create script-file ") + fileNamePath);
	}

	this->fileNamePath = fileNamePath;
	this->line = 0;
}

void TWriteScriptFile::close() {
	if (!this->file.is_open()) {
		return;
	}

	this->file.close();
	if (file.fail()) {
		throw std::runtime_error(std::string("Failed to close file ") + fileNamePath);
	}
}

void TWriteScriptFile::error(const std::string& text) {
	if (this->file.is_open()) {
		close();
	}

	throw std::runtime_error(std::string("error in script-file ") + fileNamePath + ", line " + std::to_string(this->line) + ": " + text);
}

void TWriteScriptFile::writeLn() {
	if (!file.is_open()) {
		throw std::runtime_error(std::string("Cannot write linefeed"));
	}

	file.put('\n');
}

void TWriteScriptFile::writeText(std::string_view text) {
	if (!file.is_open()) {
		throw std::runtime_error(std::string("Cannot write text"));
	}

	file.write(text.data(), static_cast<std::streamsize>(text.size()));
}

void TWriteScriptFile::writeNumber(int number) {
	if (!file.is_open()) {
		throw std::runtime_error(std::string("Cannot write number"));
	}

	file << number;
}

void TWriteScriptFile::writeString(std::string_view text) {
	if (!file.is_open()) {
		throw std::runtime_error(std::string("Cannot write string"));
	}

	file.put('"');
	for (char c : text) {
		if (c == '"' || c == '\\') {
			file.put('\\');
			file.put(c);
		}
		else if (c == '\n') {
			file.put('\\');
			file.put('n');
		}
		else {
			file.put(c);
		}
	}
	file.put('"');
}

void TWriteScriptFile::writeCoordinate(int x, int y, int z) {
	if (!file.is_open()) {
		throw std::runtime_error(std::string("Cannot write coordinate"));
	}

	if (x < 0 || y < 0 || z < 0) {
		throw std::runtime_error(std::string("Cannot write coordinates"));
	}

	file.put('[');
	file << x << ',' << y << ',' << z;
	file.put(']');
}

void TWriteScriptFile::writeBytesequence(const uint8_t* sequence, int length) {
	if (!file.is_open()) {
		throw std::runtime_error(std::string("Cannot write bytesequence"));
	}

	if (!sequence || length <= 0) {
		throw std::runtime_error("Cannot write bytesequence");
	}

	for (int i = 0; i < length; ++i) {
		if (i > 0) {
			file.put('-');
		}
		// print as number, not char
		file << std::setw(2) << std::setfill('0') << static_cast<unsigned>(sequence[i]);
	}
}

void TWriteScriptFile::writeBytesequence(const std::vector<uint8_t>& sequence) {
	writeBytesequence(sequence.data(), static_cast<int>(sequence.size()));
}