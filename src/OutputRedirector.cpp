#include "OutputRedirector.h"

// Constructor for the custom multi-buffer
OutputRedirector::MultiBuffer::MultiBuffer(std::streambuf* sb1, std::streambuf* sb2, std::streambuf* sb3)
    : buf1(sb1), buf2(sb2), buf3(sb3) {}

// Overflow function to handle character output
int OutputRedirector::MultiBuffer::overflow(int c) {
    if (c == EOF) return !EOF;
    int r1 = buf1->sputc(c);
    int r2 = buf2->sputc(c);
    int r3 = buf3->sputc(c);
    return (r1 == EOF || r2 == EOF || r3 == EOF) ? EOF : c;
}

// Sync function to synchronize all buffers
int OutputRedirector::MultiBuffer::sync() {
    int r1 = buf1->pubsync();
    int r2 = buf2->pubsync();
    int r3 = buf3->pubsync();
    return (r1 == 0 && r2 == 0 && r3 == 0) ? 0 : -1;
}

// Constructor implementation
OutputRedirector::OutputRedirector(const std::string& fileName)
    : outFile(fileName, std::ios::app), originalCoutBuffer(std::cout.rdbuf()), multiBuf(outFile.rdbuf(), stringStream.rdbuf(), originalCoutBuffer) {
    // Redirect std::cout to the custom multi-buffer
    std::cout.rdbuf(&multiBuf);
}

// Destructor implementation
OutputRedirector::~OutputRedirector() {
    // Restore the original standard output buffer
    std::cout.rdbuf(originalCoutBuffer);
    
    // Close the file output stream
    outFile.close();
}

// Function to get the captured output and clear the internal string buffer
std::string OutputRedirector::getCapturedOutput() {
    std::string output = stringStream.str();
    stringStream.str("");  // Clear the string stream content
    stringStream.clear();  // Reset the stream state
    return output;
}
