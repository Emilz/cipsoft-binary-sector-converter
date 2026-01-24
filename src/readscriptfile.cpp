#include "readscriptfile.h"
#include <iostream>

std::string strLower(std::string a1)
{
    std::string lowerStr = a1;

    for (auto it = lowerStr.begin(); it != lowerStr.end(); it++) {
        *it = std::tolower(*it);
    }

    return lowerStr;
}

ScriptFile::ScriptFile()
{
    this->file = new std::fstream();
    this->lineCount = 0;
}

ScriptFile::~ScriptFile()
{
    delete file;
}

bool ScriptFile::open(const std::string& fileNamePath)
{
    this->fileNamePath = fileNamePath;
    this->setFileName();
    this->setFilePath();
    this->lineCount = 1;

    if (this->file != nullptr)
    {
        this->file->open(this->fileNamePath, std::ios_base::in | std::ios_base::binary);
        return this->file->is_open();
    }
    return false;
}

bool ScriptFile::close()
{
    this->fileNamePath = "";
    this->fileName = "";
    this->lineCount = 0;

    this->file->close();
    return !this->file->is_open();
}

int ScriptFile::getChar()
{
    return this->file->get();
}

void ScriptFile::ungetChar()
{
    this->file->unget();
}

int ScriptFile::pushLineCount()
{
    return this->lineCount++;
}

int ScriptFile::addLineCount(int count)
{
    return this->lineCount += count;
}

int ScriptFile::popLineCount()
{
    return this->lineCount--;
}

int ScriptFile::resetLineCount()
{
    return this->lineCount = 0;
}

int ScriptFile::getLineCount()
{
    return this->lineCount;
}

void ScriptFile::setFileName()
{
    size_t index = this->fileNamePath.find_last_of('/');

    if (index != std::string::npos) {
        this->fileName = this->fileNamePath.substr(index + 1);
    }
    else {
        this->fileName = this->fileNamePath;
    }
}

std::string ScriptFile::getFileName()
{
    return this->fileName;
}

void ScriptFile::setFilePath()
{
    size_t index = this->fileNamePath.find_last_of('/');

    if (index != std::string::npos) {
        this->filePath = this->fileNamePath.substr(0, index + 1);
    }
    else {
        this->filePath = this->fileNamePath;
    }
}

std::string ScriptFile::getFilePath()
{
    return this->filePath;
}

ScriptToken::ScriptToken(StreamBuffer& streamBuffer) :
    streamBuffer(streamBuffer)
{
}

TokenNumber::TokenNumber(StreamBuffer& streamBuffer) :
    ScriptToken(streamBuffer)
{
    this->type = ScriptTokenType::TOKEN_NUMBER;
}

bool TokenNumber::retrieve(int& number) {
    number = 0;
    int c = 0;
    bool result = false;

    while (true) {

        c = this->streamBuffer.getChar();

        if (c == -1) {
            result = false;
            this->error("unexpected end of file");
            break;
        }

        if (std::isdigit(c)) {
            number = c + 10 * number - '0';
            result = true;
        }
        else {
            this->streamBuffer.ungetChar();
            break;
        }
    }

    return result;
}

TokenString::TokenString(StreamBuffer& streamBuffer) :
    ScriptToken(streamBuffer)
{
    this->type = ScriptTokenType::TOKEN_STRING;
}

bool TokenString::retrieve(std::string& str, int& count)
{
    int c = 0;
    bool result = false;
    count = 0;

    c = this->streamBuffer.getChar();

    if (c != '"') {
        result = false;
        this->error("syntax error; '\"' expected");
        return result;
    }

    while ((c = this->streamBuffer.getChar()) != '"') {

        if (c == -1) {
            result = false;
            this->error("unexpected end of file");
            return result;
        }

        if (c == '\\') {
            c = this->streamBuffer.getChar();

            if (c == 'n') {
                str.push_back('\n');
            }
            else {
                str.push_back(c);
            }

        }
        else {
            //count the number of lines found
            if (c == '\n') {
                count++;
            }

            str.push_back(c);
        }

        if (str.length() >= MAX_STRING_LENGHT) {
            result = false;
            this->error("string too long");
            return result;
        }
    }

    if (str.length() > 0) {
        result = true;
    }

    return result;
}

TokenCoordinate::TokenCoordinate(StreamBuffer& streamBuffer) :
    TokenNumber(streamBuffer)
{
    this->type = ScriptTokenType::TOKEN_COORDINATE;
}

bool TokenCoordinate::retrieve(int& x, int& y, int& z)
{
    bool result = true;

    if (this->streamBuffer.getChar() != '[') {
        result = false;
        this->error("syntax error; '[' expected");
        return result;
    }

    int number = 0;
    int sign = 1;

    if (!this->retrieveSign(sign)) {
        result = false;
        this->error("unexpected end of file");
        return result;
    }

    if (!this->retrieve(number)) {
        result = false;
        this->error("unexpected end of file");
        return result;
    }
    x = number * sign;


    if (this->streamBuffer.getChar() != ',') {
        result = false;
        this->error("syntax error; ',' expected");
        return result;
    }

    if (!this->retrieveSign(sign)) {
        result = false;
        this->error("unexpected end of file");
        return false;
    }

    if (!this->retrieve(number)) {
        result = false;
        this->error("unexpected end of file");
        return result;
    }
    y = number * sign;


    if (this->streamBuffer.getChar() != ',') {
        result = false;
        this->error("syntax error; ',' expected");
        return result;
    }


    if (!this->retrieveSign(sign)) {
        result = false;
        this->error("unexpected end of file");
        return result;
    }

    if (!this->retrieve(number)) {
        result = false;
        this->error("unexpected end of file");
        return result;
    }
    z = number * sign;


    if (this->streamBuffer.getChar() != ']') {
        result = false;
        this->error("syntax error; ']' expected");
        return result;
    }

    return result;
}

bool TokenCoordinate::retrieveSign(int& sign)
{
    bool result = false;
    int c = this->streamBuffer.getChar();

    if (c == -1) {
        result = false;
        this->error("unexpected end of file");
    }

    if (std::isdigit(c)) {
        result = true;
        sign = 1;
        this->streamBuffer.ungetChar();
    }
    else {

        if (c != '-') {
            result = false;
            this->error("syntax error; '-' expected");
            return result;
        }

        result = true;
        sign = -1;
    }

    return result;
}

TokenIdentifier::TokenIdentifier(StreamBuffer& streamBuffer) :
    ScriptToken(streamBuffer)
{
    this->type = ScriptTokenType::TOKEN_IDENTIFIER;
}

bool TokenIdentifier::retrieve(std::string& identifier)
{
    int c = 0;
    bool result = false;

    while (true) {
        c = this->streamBuffer.getChar();

        if (identifier.length() >= MAX_IDENTIFIER_LENGHT)
            this->error("identifier too long");

        if (c == -1) {
            result = false;
            break;
        }

        if (std::isalpha(c) || std::isdigit(c) || c == '_') {
            identifier.push_back(c);
        }
        else {
            this->streamBuffer.ungetChar();
            result = false;
            break;
        }
    }

    if (identifier.length() > 0) {
        result = true;
    }

    return result;
}

TokenSpecial::TokenSpecial(StreamBuffer& streamBuffer) :
    ScriptToken(streamBuffer)
{
    this->type = ScriptTokenType::TOKEN_SPECIAL;
}

bool TokenSpecial::retrieve(char& special)
{
    int c = this->streamBuffer.getChar();
    bool result = false;

    if (c == '[') {
        special = c;

        c = this->streamBuffer.getChar();

        if (c == -1) {
            result = true;
            return result;
        }

        if (!std::isdigit(c) && c != '-') {
            this->streamBuffer.ungetChar();
            result = true;
            return result;
        }

        this->streamBuffer.ungetChar();
        this->streamBuffer.ungetChar();
        result = false;
        return result;
    }

    if (c == '<' || c == '>')
    {
        special = c;
        this->streamBuffer.ungetChar();
        result = this->retrieveRelationalOperator(special);

        return result;
    }

    if (c == '-') {
        special = c;
        this->streamBuffer.ungetChar();
        result = this->retrieveSeparator(special);

        return result;
    }

    special = c;
    result = true;
    return result;
}

bool TokenSpecial::retrieveRelationalOperator(char& relationalOperator)
{
    int c = this->streamBuffer.getChar();
    bool result = false;

    if (c == '<')
    {
        c = this->streamBuffer.getChar();

        if (c == -1) {
            result = true;
            return result;
        }

        if (c == '=') {
            relationalOperator = 'L';
            result = true;
            return result;
        }

        if (c == '>') {
            relationalOperator = 'N';
            result = true;
            return result;
        }

        relationalOperator = '<';
        this->streamBuffer.ungetChar();
        result = true;
        return result;
    }

    if (c == '>')
    {
        c = this->streamBuffer.getChar();

        if (c == -1) {
            result = true;
            return result;
        }

        if (c == '=') {
            relationalOperator = 'G';
            result = true;
            return result;
        }

        relationalOperator = '>';
        this->streamBuffer.ungetChar();
        result = true;
        return result;
    }

    if (c == -1) {
        result = true;
        return result;
    }

    result = true;
    return result;
}

bool TokenSpecial::retrieveSeparator(char& separator)
{
    int c = this->streamBuffer.getChar();
    bool result = false;

    if (c == '-') {

        c = this->streamBuffer.getChar();
        if (c == -1) {
            result = false;
            return result;
        }

        if (c == '>') {
            separator = 'I';
            result = true;
            return result;
        }
    }

    result = false;
    this->streamBuffer.ungetChar();
    return result;
}

TokenBytes::TokenBytes(StreamBuffer& streamBuffer) :
    TokenNumber(streamBuffer)
{
    this->type = ScriptTokenType::TOKEN_BYTES;
}

bool TokenBytes::retrieve(std::vector<uint8_t>& bytes)
{
    bool result = false;
    int number = 0;

    bytes.clear();

    this->retrieve(number);
    bytes.emplace_back(number);

    while (this->streamBuffer.getChar() == '-') {
        this->retrieve(number);
        bytes.emplace_back(number);
        result = true;
    }

    if (!result) {
        bytes.clear();
    }

    this->streamBuffer.ungetChar();
    return result;
}

TokenGenericNumber::TokenGenericNumber(StreamBuffer& streamBuffer) :
    tokenBytes(streamBuffer), tokenNumber(streamBuffer), ScriptToken(streamBuffer)
{
    this->type = ScriptTokenType::TOKEN_ENDOFFILE;
}

bool TokenGenericNumber::retrieve(int& number, std::vector<uint8_t>& bytes)
{
    bool result = false;
    int number_ = 0;
    int c = 0;
    std::vector<uint8_t> bytes_;

    if (this->tokenNumber.retrieve(number_)) {
        number = number_;
        this->type = ScriptTokenType::TOKEN_NUMBER;
        result = true;
    }

    if (result) {
        c = this->streamBuffer.getChar();

        if (c == -1) {
            return result;
        }

        if (c == '-') {
            this->type = ScriptTokenType::TOKEN_BYTES;
            bytes_.emplace_back(number_);

            if (this->tokenBytes.retrieve(bytes)) {
                bytes_.insert(bytes_.end(), bytes.begin(), bytes.end());
                bytes = bytes_;
                result = true;
                return result;
            }
        }
    }

    this->streamBuffer.ungetChar();
    return result;
}

ReadScriptFile::ReadScriptFile()
{
    this->RecursionDepth = -1;

    this->Bytes.reserve(4);
    this->String.reserve(4000);
}

ReadScriptFile::~ReadScriptFile()
{
    if (this->RecursionDepth != -1)
    {
        this->printError("TReadScriptFile::~TReadScriptFile: Datei ist noch offen.\n");
        this->closeAll();
    }
}

void ReadScriptFile::readSymbol(char Symbol)
{
    this->nextToken();
    if (this->Token != TOKEN_SPECIAL)
        this->error("special-char expected");

    if (Symbol != this->Special)
        this->error("special-char expected");
}

std::string ReadScriptFile::readString()
{
    this->nextToken();
    return this->getString();
}

std::string ReadScriptFile::getString()
{
    if (this->Token != TOKEN_STRING)
        this->error("string expected");

    return this->String;
}

char ReadScriptFile::readSpecial()
{
    this->nextToken();
    return this->getSpecial();
}

uint8_t ReadScriptFile::getSpecial()
{
    if (this->Token != TOKEN_SPECIAL)
        this->error("special-char expected");

    return this->Special;
}

int ReadScriptFile::readNumber()
{
    int signal = 1;

    this->nextToken();

    if (this->Token == TOKEN_SPECIAL && this->Special == '-')
    {
        signal = -1;
        this->nextToken();
    }

    return this->getNumber() * signal;
}

int ReadScriptFile::getNumber()
{
    if (this->Token != TOKEN_NUMBER)
        this->error("number expected");
    return this->Number;
}

std::string ReadScriptFile::readIdentifier(void)
{
    this->nextToken();
    return this->getIdentifier();
}

std::string ReadScriptFile::getIdentifier()
{
    if (this->Token != TOKEN_IDENTIFIER)
        this->error("identifier expected");

    return strLower(this->String);
}

void ReadScriptFile::readCoordinate(int& x, int& y, int& z)
{
    this->nextToken();
    this->getCoordinate(x, y, z);
}

void ReadScriptFile::getCoordinate(int& x, int& y, int& z)
{
    if (this->Token != TOKEN_COORDINATE)
        this->error("coordinates expected");
    x = this->CoordX;
    y = this->CoordY;
    z = this->CoordZ;
}

std::vector<uint8_t> ReadScriptFile::readBytesequence()
{
    this->nextToken();
    return this->getBytesequence();
}

std::vector<uint8_t> ReadScriptFile::getBytesequence()
{
    if (this->Token != TOKEN_BYTES)
        this->error("byte-sequence expected");
    return this->Bytes;
}

void ReadScriptFile::open(const std::string& name)
{
    std::string fileName = name;
    this->RecursionDepth += 1;
    if (this->RecursionDepth >= MAX_RECURSION_DEPTH)
    {
        this->printError("TReadScriptFile::open: Rekursionstiefe zu gro");
        this->error("Recursion depth too high");
    }

    if (this->RecursionDepth > 0 || fileName.front() != '/')
    {
        fileName = this->scriptFile->getFilePath() + fileName;
    }

    if (!this->Files[this->RecursionDepth].open(fileName))
    {
        this->printError("TReadScriptFile::open: Kann Datei " + fileName + " nicht ");
        this->error(fileName);

        --this->RecursionDepth;

        this->error("Cannot open script-file");
    }

    this->scriptFile = &this->Files[this->RecursionDepth];
}

bool ReadScriptFile::retrieveFilename(std::string& filename)
{
    bool result = false;
    int count = 0;

    if (this->scriptFile->getChar() != '@') {
        result = false;
        return result;
    }

    ScriptTokenPtr token = ScriptTokenPtr(new TokenString(*this->scriptFile));
    if (token->retrieve(filename, count)) {
        result = true;
        return result;
    }

    return result;
}

bool ReadScriptFile::retrieveTokens()
{
    bool result = false;
    int c = this->scriptFile->nextChar();
    ScriptTokenPtr token;

    // retrieve identifier
    if (std::isalpha(c))
    {
        token = ScriptTokenPtr(new TokenIdentifier(*this->scriptFile));
        if (token->retrieve(this->String)) {
            this->Token = token->type;
            result = true;
            return result;
        }
    }

    // retrieve Number or ByteSequence
    if (std::isdigit(c))
    {
        token = ScriptTokenPtr(new TokenGenericNumber(*this->scriptFile));
        if (token->retrieve(this->Number, this->Bytes)) {
            this->Token = token->type;
            result = true;
            return result;
        }
    }

    // retrieve string
    if (c == '"')
    {
        int count = 0;
        token = ScriptTokenPtr(new TokenString(*this->scriptFile));
        if (token->retrieve(this->String, count)) {
            this->scriptFile->addLineCount(count);
            this->Token = token->type;
            result = true;
            return result;
        }
    }

    {
        // If reaches here, it is special
        token = ScriptTokenPtr(new TokenSpecial(*this->scriptFile));
        if (token->retrieve(this->Special)) {
            this->Token = token->type;
            result = true;
            return result;
        }
    }

    {
        // If reaches here, can only be coordinate
        token = ScriptTokenPtr(new TokenCoordinate(*this->scriptFile));
        if (token->retrieve(this->CoordX, this->CoordY, this->CoordZ)) {
            this->Token = token->type;
            result = true;
            return result;
        }
    }
    return result;
}

bool ReadScriptFile::skipChars()
{
    bool result = false;
    int c = this->scriptFile->nextChar();

    // skip and push line count
    if (c == '\n')
    {
        this->scriptFile->getChar();
        this->scriptFile->pushLineCount();
        result = true;
        return result;
    }

    // skip spaces
    if (std::isspace(c)) {
        this->skipSpace();
        result = true;
        return result;
    }

    // skip comment
    if (c == '#')
    {
        this->skipLine();
        result = true;
        return result;
    }

    return result;
}

bool ReadScriptFile::skipSpace()
{
    int c = 0;

    if (!std::isspace(this->scriptFile->getChar())) {
        return false;
    }

    do {
        c = this->scriptFile->getChar();
    } while (std::isspace(c));

    this->scriptFile->ungetChar();

    return true;
}

bool ReadScriptFile::skipLine()
{
    int c = 0;

    if (this->scriptFile->getChar() != '#') {
        return false;
    }

    do {
        c = this->scriptFile->getChar();
    } while (c != '\n');

    this->scriptFile->pushLineCount();

    return true;
}

void ReadScriptFile::nextToken()
{

    if (this->RecursionDepth == -1)
    {
        this->printError("TReadScriptFile::nextToken: Kein Skript zum Lesen ge");
        this->Token = TOKEN_ENDOFFILE;
        return;
    }

    int c = 0;
    this->Number = 0;

    this->Bytes.clear();
    this->String.clear();

    try {

        while (true)
        {
            c = this->scriptFile->nextChar();

            if (c == -1) {
                if (this->RecursionDepth <= 0) {
                    this->Token = TOKEN_ENDOFFILE;
                    return;
                }
                this->internalClose();
                this->nextToken();
                return;
            }

            if (this->skipChars()) {
                continue;
            }

            // retrieve and open file
            if (c == '@')
            {
                std::string filename;
                if (this->retrieveFilename(filename)) {
                    this->open(filename);
                    this->nextToken();
                }
                return;
            }

            if (this->retrieveTokens()) {
                return;
            }
        }

    }
    catch (const std::exception& e) {
        this->error(e.what());
    }

    this->printError("TReadScriptFile::nextToken: Ung");
}

void ReadScriptFile::error(const std::string& err)
{
    if (this->scriptFile != nullptr) {
        snprintf(this->ErrorString, 256, "error in script-file \"%s\", line %d: %s \n", this->scriptFile->getFileName().c_str(), this->scriptFile->getLineCount(), err.c_str());
    }

    this->closeAll();

    throw std::logic_error(this->ErrorString);
}

void ReadScriptFile::printError(const std::string& err)
{
    std::cout << err << std::endl;
}

void ReadScriptFile::internalClose(int fileIndex)
{
    int index = fileIndex ? fileIndex : this->RecursionDepth;

    if (!this->Files[index].close()) {
        this->printError("TReadScriptFile::close: Fehler %d beim Schlie");
    }

    --this->RecursionDepth;
    this->scriptFile = &this->Files[this->RecursionDepth];
}

void ReadScriptFile::close()
{
    if (this->RecursionDepth == -1)
    {
        this->printError("TReadScriptFile::~TReadScriptFile: Datei ist noch offen.");
    }
    else
    {
        this->internalClose(this->RecursionDepth);
    }
}

void ReadScriptFile::closeAll()
{
    int recursion = this->RecursionDepth;
    for (int i = 0; i < recursion; i++) {
        this->internalClose();
    }
}

