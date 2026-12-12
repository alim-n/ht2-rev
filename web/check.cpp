#include "car.h"
#include <cstdio>
int main() {
    auto& c=g_carTypes[0];
    c.wheelRadius=.51f;
    c.airDrag=3.9f;
    c.rollSpeedFactor=.48f;
    c.finalDrive=4.1f;
    for(int i=0;i<15;++i) c.gearRatio[i]=12.f/(i+1);
    for(int i=0;i<=400;++i) {
        float rpm=i*10, throttle=(i-100)*.005f, v=i*.125f;
        printf("%.17g %.17g %.17g %.17g %.17g %.17g\n",
            Car_RollingFactor(v,.1f), Car_EngineBrake(rpm,.15f,.1f,2),
            Car_EngineTorque(rpm,1450,1760,1), Car_ThrottleTorque(0,1760,-100,throttle),
            Car_WheelForce(0,rpm,i%15), Car_Resistance(0,v,9800));
    }
}
