#ifndef OUTPUTREDIRECTOR_H
#define OUTPUTREDIRECTOR_H

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

// Class to redirect standard output to file, internal string buffer, and console
class OutputRedirector {
public:
    // Constructor that takes a file name to which the output will be redirected
    explicit OutputRedirector(const std::string& fileName);
    
    // Destructor that restores the original standard output buffer and closes the file
    ~OutputRedirector();

    // Function to get the captured output and clear the internal string buffer
    std::string getCapturedOutput();

private:
    std::ofstream outFile;              // File output stream
    std::ostringstream stringStream;    // String output stream
    std::streambuf* originalCoutBuffer; // Original standard output buffer

    // Custom stream buffer that writes to three buffers simultaneously
    class MultiBuffer : public std::streambuf {
    public:
        MultiBuffer(std::streambuf* sb1, std::streambuf* sb2, std::streambuf* sb3);
    protected:
        int overflow(int c) override;
        int sync() override;
    private:
        std::streambuf* buf1; // First buffer (file buffer)
        std::streambuf* buf2; // Second buffer (string buffer)
        std::streambuf* buf3; // Third buffer (console buffer)
    };

    MultiBuffer multiBuf; // Instance of the custom multi-buffer
};

#endif // OUTPUTREDIRECTOR_H
