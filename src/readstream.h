
#ifndef READSTREAM_FILE_H
#define READSTREAM_FILE_H

#include <cstdint>

class TReadStream {
	public:
		TReadStream() = default;
		virtual ~TReadStream() = default;
		virtual bool readFlag();
		virtual uint8_t readByte() = 0;
		virtual uint16_t readWord();
		virtual uint32_t readQuad();
		virtual void readString(char* Buffer, int MaxLength);
		virtual void readBytes(uint8_t* Buffer, int Count);
		virtual bool eof() = 0;
		virtual void skip(int Count) = 0;
};

#endif