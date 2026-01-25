#include "stringutils.h"


std::string strLower(std::string a1)
{
    std::string lowerStr = a1;

    for (auto it = lowerStr.begin(); it != lowerStr.end(); it++) {
        *it = std::tolower(*it);
    }

    return lowerStr;
}

std::string strUpper(std::string a1)
{
    std::string upperStr = a1;

    for (auto it = upperStr.begin(); it != upperStr.end(); it++) {
        *it = std::toupper(*it);
    }

    return upperStr;
}