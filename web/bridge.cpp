#include "car.h"
CarType g_carTypes[1] = {};
extern "C" CarType* vehicle_data() { return g_carTypes; }
