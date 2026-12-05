#ifndef HASHUTIL_H
#define HASHUTIL_H

#include <stdexcept>
#include <string>

class HashComputationError : public std::runtime_error {
public:
    explicit HashComputationError(const std::string& msg) : std::runtime_error(msg) {}
};

class HashUtil
{
public:
    // Constructor
    HashUtil();
    // Calculates the SHA-256 hash of input.
    bool sha256(
        const std::string& input,
        std::string& output,
        std::string& errorMessage
    ) const;
};

#endif
