// Programın parçalarını birbirine bağlayan tek yer; main ve testler buradan girer.
#pragma once

#include "cli/command.hpp"

#include <string>
#include <vector>

namespace flightlog::cli {

// flightlog'u arguments ile (program adı hariç) çalıştırır ve çıkış kodunu döndürür.
int runApplication(const std::vector<std::string>& arguments, CommandStreams streams);

}  // namespace flightlog::cli
