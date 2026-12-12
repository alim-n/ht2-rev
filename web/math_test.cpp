#include "vecmath.h"
#include "car.h"
#include <cassert>
#include <cmath>
int main() {
    Vec3 p={3,4,0},q=p;
    assert(Vec3_Length(&p)==5);
    q.Normalize();
    assert(std::abs(Vec3_Length(&q)-1)<1e-6);
    Vec3_Normalized(&q,&g_zeroVec);
    assert(Vec3_NearlyEqual(&q,&g_zeroVec));
    Matrix m,r,inverse;
    Matrix_Translation(&m,{2,1,3});
    Matrix_RotationZ(&r,.4f);
    m.Transform(&r);
    Matrix_Inverse(&inverse,&m);
    q=p;
    q.TransformPoint(&m);
    q.TransformPoint(&inverse);
    assert(Vec3_NearlyEqual(&p,&q));
    Plane ground={{0,0,1},0};
    assert(ground.Intersect(&q,{0,0,1},{0,0,-1})==1);
    assert(Vec3_NearlyEqual(&q,&g_zeroVec));
    assert(ground.Intersect(&q,{1,0,1},{2,0,1})==0);
    auto& drive=g_carTypes[0];
    drive.wheelRadius=.51f;
    drive.gearCount=3;
    drive.gearRatio[2]=9.2f;
    drive.gearRatio[3]=5.6f;
    drive.finalDrive=4.1f;
    drive.maxTorque=1760;
    drive.torqueRpm=1450.f/60;
    float rpm;
    int gear=0;
    assert(Car_TopSpeedInGear(0,15,9800,&rpm)==0 && rpm==0);
    assert(Car_BestGear(0,9800,&gear,&rpm)>0 && gear>=2 && gear<=3);
    puts("Portable math and gearbox checks passed");
}
