// Example: Complex program with licensing and cryptographic operations
#include <cstdint>
#include <cstring>

// Sensitive license validation function
bool validate_license_key(const char* license_key) {
    if (!license_key || strlen(license_key) != 16) {
        return false;
    }
    
    // Complex validation algorithm (would be a prime target for obfuscation)
    uint32_t hash = 0x5A827999; // Crypto-like constant
    
    for (size_t i = 0; i < 16; i++) {
        hash ^= static_cast<uint32_t>(license_key[i]);
        hash = (hash << 5) | (hash >> 27);
        hash += 0x9E3779B9; // TEA constant
    }
    
    // Check against expected value
    return hash == 0xDEADBEEF;
}

// Encryption routine
void encrypt_data(uint8_t* data, size_t len, uint8_t key) {
    for (size_t i = 0; i < len; i++) {
        data[i] ^= key;
        data[i] = (data[i] << 3) | (data[i] >> 5);
    }
}

// Critical authentication function
int authenticate_user(const char* username, const char* password) {
    const char* valid_user = "admin";
    const char* valid_pass = "secret123";
    
    if (strcmp(username, valid_user) == 0 && 
        strcmp(password, valid_pass) == 0) {
        return 1; // Success
    }
    
    return 0; // Failure
}

// Main program
int main(int argc, char** argv) {
    if (argc < 2) {
        return 1;
    }
    
    // Check license
    if (!validate_license_key(argv[1])) {
        return 2;
    }
    
    // Authenticate
    const char* user = "admin";
    const char* pass = "secret123";
    
    if (!authenticate_user(user, pass)) {
        return 3;
    }
    
    // Perform sensitive operations
    uint8_t sensitive_data[] = {0x01, 0x02, 0x03, 0x04};
    encrypt_data(sensitive_data, 4, 0x42);
    
    return 0;
}
