#ifndef READSCRIPT_FILE_H
#define READSCRIPT_FILE_H

#include <cstdint>
#include <vector>
#include <string>
#include <fstream>
#include "logger.h"

class StreamBuffer
{
public:
    StreamBuffer() {

    }

    virtual int getChar() {
        return 0;
    }

    virtual void ungetChar() {

    }

    virtual char nextChar() {
        char ch = getChar();

        if (ch != -1) {
            ungetChar();
        }

        return ch;
    }
};

class ScriptFile : public StreamBuffer
{
public:
    ScriptFile();
    ~ScriptFile();

    bool open(const std::string& fileNamePath);
    bool close();

    int getChar();
    void ungetChar();

    int pushLineCount();
    int addLineCount(int count);
    int popLineCount();
    int resetLineCount();
    int getLineCount();

    std::string getFileName();
    std::string getFilePath();
private:
    void setFileName();
    void setFilePath();

    std::string fileName;
    std::string fileNamePath;
    std::string filePath;
    std::fstream* file;
    int lineCount;

};

class ScriptToken;
typedef std::shared_ptr<ScriptToken> ScriptTokenPtr;

enum ScriptTokenType {
    TOKEN_ENDOFFILE = 0,
    TOKEN_IDENTIFIER = 1,
    TOKEN_NUMBER = 2,
    TOKEN_STRING = 3,
    TOKEN_BYTES = 4,
    TOKEN_COORDINATE = 5,
    TOKEN_SPECIAL = 6
};


class ScriptToken {

public:
    ScriptToken(StreamBuffer& streamBuffer);

    virtual bool retrieve(int& number) { return 0; };
    virtual bool retrieve(std::string& str, int& count) { return 0; };
    virtual bool retrieve(int& x, int& y, int& z) { return 0; };
    virtual bool retrieve(std::string& identifier) { return 0; }
    virtual bool retrieve(char& special) { return 0; }
    virtual bool retrieve(std::vector<uint8_t>& bytes) { return 0; }
    virtual bool retrieve(int& number, std::vector<uint8_t>& bytes) { return 0; }

    void error(const std::string& err) { throw std::logic_error(err); }

    ScriptTokenType type;

protected:
    StreamBuffer& streamBuffer;
};


class TokenNumber : public ScriptToken {

public:
    TokenNumber(StreamBuffer& streamBuffer);

    bool retrieve(int& number);
};


class TokenString : public ScriptToken {

public:
    TokenString(StreamBuffer& streamBuffer);

    bool retrieve(std::string& str, int& count);

private:
    const int MAX_STRING_LENGHT = 4000;
};


class TokenCoordinate : public TokenNumber {

public:
    TokenCoordinate(StreamBuffer& streamBuffer);

    bool retrieve(int& x, int& y, int& z);
    bool retrieve(int& number) { return TokenNumber::retrieve(number); }

private:
    bool retrieveSign(int& sign);
};


class TokenIdentifier : public ScriptToken {

public:
    TokenIdentifier(StreamBuffer& streamBuffer);

    bool retrieve(std::string& identifier);

private:
    const int MAX_IDENTIFIER_LENGHT = 30;
};


class TokenSpecial : public ScriptToken {

public:
    TokenSpecial(StreamBuffer& streamBuffer);

    bool retrieve(char& special);

private:
    bool retrieveRelationalOperator(char& relationalOperator);
    bool retrieveSeparator(char& separator);
};


class TokenBytes : public TokenNumber {

public:
    TokenBytes(StreamBuffer& streamBuffer);

    bool retrieve(std::vector<uint8_t>& bytes);
    bool retrieve(int& number) { return TokenNumber::retrieve(number); }
};


class TokenGenericNumber : public ScriptToken {

public:
    TokenGenericNumber(StreamBuffer& streamBuffer);

    bool retrieve(int& number, std::vector<uint8_t>& bytes);

private:
    TokenNumber tokenNumber;
    TokenBytes tokenBytes;
};


class ReadScriptFile
{
public:
    ReadScriptFile(Logger& logger);
    ~ReadScriptFile();

    void open(const std::string& fileNameStr);
    void close();

    void nextToken();

    void error(const std::string& Text);
    void printError(const std::string& err);

    void readSymbol(char);
    std::string readString();
    char readSpecial();
    int readNumber();
    std::string readIdentifier();
    void readCoordinate(int& x, int& y, int& z);
    std::vector<uint8_t> readBytesequence();

    std::string getString();
    uint8_t getSpecial();
    int getNumber();
    std::string getIdentifier();
    void getCoordinate(int& x, int& y, int& z);
    std::vector<uint8_t> getBytesequence();

private:

    bool retrieveFilename(std::string& filename);
    bool retrieveTokens();

    bool skipChars();
    bool skipLine();
    bool skipSpace();

    void closeAll();
    void internalClose(int fileIndex = 0);

public:
    ScriptTokenType Token;

private:
    static const int MAX_RECURSION_DEPTH = 3;

    ScriptFile Files[MAX_RECURSION_DEPTH];
    ScriptFile* scriptFile;

    char ErrorString[256];

    int RecursionDepth;

    char Special;
    std::vector<uint8_t> Bytes;
    std::string String;
    int Number;
    int CoordX;
    int CoordY;
    int CoordZ;

    Logger& logger;
};

#endif