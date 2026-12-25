// Programın giriş noktası.
#include "cli/application.hpp"

#include <iostream>

// argumentCount: argüman sayısı; argumentValues: ilki program adı olan argümanlar
int main(int argumentCount, char* argumentValues[]) {
    return flightlog::cli::runApplication({argumentValues + 1, argumentValues + argumentCount}, {std::cout, std::cerr});
}
