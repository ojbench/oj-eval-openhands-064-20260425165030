
#include "solution.h"
#include <iostream>

int main() {
    // Test basic functionality
    sjtu::printf("Hello, %s!\n", std::string("world"));
    sjtu::printf("Number: %d\n", 42);
    sjtu::printf("Unsigned: %u\n", 123U);
    sjtu::printf("Escape: %% test\n");
    
    // Test auto formatting first
    sjtu::printf("Auto int: %_\n", -123);
    sjtu::printf("Auto unsigned: %_\n", 456U);
    sjtu::printf("Auto string: %_\n", std::string("auto"));
    
    // Test vector formatting
    std::vector<int> vec = {1, 2, 3};
    sjtu::printf("Vector: %_\n", vec);
    
    return 0;
}
