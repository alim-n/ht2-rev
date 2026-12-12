// No desktop, rendering or input symbols should be needed for this executable.
#include <stdint.h>
struct DVec3 { double x,y,z; };
using Byte=uint8_t;
extern "C" {
DVec3* DVec3_Cross(DVec3*,const DVec3*,const DVec3*);
Byte* Ramp_Construct(Byte*,void*);
void Ramp_SetRange(Byte*,void*,int,float,float,float);
void Ramp_SetValue(Byte*,void*,float);
double Ramp_Value(Byte*,void*);
void SchNumber_Mul(Byte*,void*,const Byte*);
uint32_t GridTriangle_SetPoints(Byte*,void*,uint32_t,uint32_t,uint32_t,uint32_t);
void MarineMaterial_UpdateFrame(Byte*,void*,uint32_t);
double Car_ThrottleTorque(int,float,float,float);
void Node_Link(Byte*,void*,Byte*);
void Node_Unlink(Byte*,void*);
}
extern "C" int ht2_logic_check(){
    DVec3 a{1,0,0},b{0,1,0};
    DVec3_Cross(&a,&a,&b);
    if(a.x!=0||a.y!=0||a.z!=1)return 1;
    alignas(8) Byte ramp[52]={};
    Ramp_Construct(ramp,nullptr);
    Ramp_SetRange(ramp,nullptr,0,10,2,1);
    Ramp_SetValue(ramp,nullptr,6);
    if(Ramp_Value(ramp,nullptr)!=6)return 2;
    Ramp_SetValue(ramp,nullptr,12);
    if(Ramp_Value(ramp,nullptr)!=10)return 3;
    double x[4]={0,0,1,2},y[4]={0,0,3,4};
    SchNumber_Mul((Byte*)x,nullptr,(Byte*)y);
    if(x[2]!=-5||x[3]!=10)return 4;
    uint32_t tri[6]={};
    GridTriangle_SetPoints((Byte*)tri,nullptr,1,2,3,42);
    if(tri[1]!=1||tri[2]!=2||tri[3]!=3||tri[5]!=42)return 5;
    uint32_t mat[4]={5,0xfffffff0,10,0};
    MarineMaterial_UpdateFrame((Byte*)mat,nullptr,24);
    if(mat[3]!=4)return 6;
    if(Car_ThrottleTorque(0,20,4,.5f)!=12)return 7;
    struct Node {void* vt;Node* prev;Node* next;};
    Node head{},item{};
    Node_Link((Byte*)&item,nullptr,(Byte*)&head);
    if(head.next!=&item||item.prev!=&head)return 8;
    Node_Unlink((Byte*)&item,nullptr);
    if(head.next)return 9;
    return 0;
}
int main(){return ht2_logic_check();}
