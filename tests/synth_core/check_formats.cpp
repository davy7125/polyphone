// Files refused by Sf2Reader because of their format: see README.md

#include <cstdio>
#include <string>
#include "sf2reader.h"

static int s_errorCount = 0;

static void check(const std::string &riffTag, const std::string &formType, bool isSfe)
{
    // Only the beginning of a file: an error is expected in all cases
    std::string data = riffTag + std::string(4, '\0');
    if (riffTag == "RIFS")
        data += std::string(4, '\0'); // 64-bit size
    data += formType;

    Sf2Reader::MemorySource source(data.data(), data.size());
    Sf2Reader reader;
    bool isRead = reader.read(source);
    std::string expected = isSfe ? Sf2Reader::ERROR_SFE : "invalid header";
    bool isOk = !isRead && reader.getError() == expected;
    printf("%s '%s' '%s': %s\n", isOk ? "OK    " : "FAILED", riffTag.c_str(), formType.c_str(), reader.getError().c_str());
    if (!isOk)
        s_errorCount++;
}

int main(int argc, char ** argv)
{
    check("RIFF", "SFe4", true);
    check("RIFF", "SFe ", true);
    check("RIFF", "sfen", true);
    check("RIFF", "sfe4", true);
    check("RIFF", "SFE ", true);
    check("RIFS", "SFe4", true);
    check("RIFS", "SFe ", true);
    check("RIFF", "sfbk", false);

    // Soundfonts that must still be read
    for (int i = 1; i < argc; i++)
    {
        Sf2Reader::FileSource source(argv[i]);
        Sf2Reader reader;
        bool isRead = source.isOpen() && reader.read(source);
        printf("%s %s: %s\n", isRead ? "OK    " : "FAILED", argv[i], isRead ? "read" : reader.getError().c_str());
        if (!isRead)
            s_errorCount++;
    }
    return s_errorCount == 0 ? 0 : 1;
}
