// Simple test program to demonstrate Barrier
#include <iostream>

// A simple function with some complexity
int validateLicense(const char* key) {
    if (!key) return 0;
    
    int checksum = 0;
    for (int i = 0; key[i] != '\0'; i++) {
        checksum += key[i];
        if (checksum > 1000) {
            checksum = checksum % 256;
        }
    }
    
    // Complex validation logic
    if (checksum == 42) {
        return 1;
    } else if (checksum > 100) {
        return 2;
    } else {
        return 0;
    }
}

// Another function with branching
double calculateDiscount(double price, int customerType) {
    double discount = 0.0;
    
    if (customerType == 1) {
        discount = 0.10;
    } else if (customerType == 2) {
        discount = 0.20;
    } else if (customerType == 3) {
        discount = 0.30;
    }
    
    if (price > 1000) {
        discount += 0.05;
    }
    
    return price * (1.0 - discount);
}

int main() {
    std::cout << "Testing obfuscation..." << std::endl;
    
    const char* testKey = "ABC123XYZ";
    int result = validateLicense(testKey);
    
    std::cout << "License validation result: " << result << std::endl;
    
    double price = 1500.0;
    double finalPrice = calculateDiscount(price, 2);
    
    std::cout << "Final price: $" << finalPrice << std::endl;
    
    return 0;
}
