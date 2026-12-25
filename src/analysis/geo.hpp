// Yeryüzündeki uzaklık hesabı.
#pragma once

namespace flightlog {

// Derece olarak verilen iki nokta arasındaki yüzey uzaklığını metre olarak döndürür (haversine formülü).
// latitude1, longitude1: ilk nokta; latitude2, longitude2: ikinci nokta
double haversineMeters(double latitude1, double longitude1, double latitude2, double longitude2);

}  // namespace flightlog
