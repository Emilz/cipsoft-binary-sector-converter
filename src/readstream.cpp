
#include "pch.h"
#include "readstream.h"

bool TReadStream::readFlag() {
	return this->readByte() != 0;
}

uint16_t TReadStream::readWord() {
	// NOTE(fusion): Data is encoded in little endian.
	uint8_t Byte0 = this->readByte();
	uint8_t Byte1 = this->readByte();
	return ((uint16_t)Byte1 << 8) | (uint16_t)Byte0;
}

uint32_t TReadStream::readQuad() {
	// NOTE(fusion): Data is encoded in little endian.
	uint8_t Byte0 = this->readByte();
	uint8_t Byte1 = this->readByte();
	uint8_t Byte2 = this->readByte();
	uint8_t Byte3 = this->readByte();
	return ((uint32_t)Byte3 << 24) | ((uint32_t)Byte2 << 16)| ((uint32_t)Byte1 << 8) | (uint32_t)Byte0;
}

void TReadStream::readString(char* buffer, int maxLength) {
	if (buffer == nullptr || maxLength == 0) {
		throw std::runtime_error(std::string("error readString: either Buffer is null or MaxLength is 0 "));
	}

	int Length = (int)this->readWord();
	if (Length == 0xFFFF) {
		Length = (int)this->readQuad();
	}

	if (Length > 0) {
		if (maxLength < 0 || maxLength > Length) {
			this->readBytes((uint8_t*)buffer, Length);
			buffer[Length] = 0;
		}
		else {
			this->readBytes((uint8_t*)buffer, maxLength - 1);
			this->skip(Length - maxLength + 1);
			buffer[maxLength - 1] = 0;
		}
	}
	else {
		buffer[0] = 0;
	}
}

void TReadStream::readBytes(uint8_t* buffer, int count) {
	if (buffer == nullptr) {
		throw std::runtime_error(std::string("error readBytes: Buffer is null"));
	}

	for (int i = 0; i < count; i += 1) {
		buffer[i] = this->readByte();
	}
}