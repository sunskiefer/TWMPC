/* a stand-in for MPC: loads the packaged ARM plugin and uses it as a VST2 host does (run under qemu) */
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <unistd.h>
#include <string>
#include <vector>
struct AE { int32_t magic; intptr_t (*disp)(AE*,int32_t,int32_t,intptr_t,void*,float); void (*proc)(AE*,float**,float**,int32_t); void (*setP)(AE*,int32_t,float); float (*getP)(AE*,int32_t); int32_t nProg,nPar,nIn,nOut,flags; intptr_t r1,r2; int32_t d,rq,oq; float io; void*obj,*user; int32_t uid,ver; void (*rep)(AE*,float**,float**,int32_t); char pad[64]; };
struct TI { double samplePos,sampleRate,nano,ppq,tempo,bar,cs,ce; int32_t n,dn,so,sf,sn,flags; };
struct ME { int32_t type,size,delta,flags,len,off; unsigned char m[4]; char x[4]; }; struct EV { int32_t n; intptr_t r; void* e[2]; };
static TI ti; static bool play=false; static long autos=0, upd=0; static std::vector<int> touched;
static intptr_t master(AE*,int32_t op,int32_t i,intptr_t,void*,float){ if(op==0){autos++;touched.push_back(i);} if(op==42)upd++; if(op==1)return 2400; if(op==7){ti.flags=(1<<9)|(1<<10)|(play?2:0);return (intptr_t)&ti;} return 0; }
static AE* a; static float L[512],R[512]; static double pk,sum; static long cnt;
static void run(double sec){ long n=(long)(sec*44100/128); float*o[2]={L,R}; for(long k=0;k<n;k++){ a->rep(a,o,o,128); if(play)ti.ppq+=128*ti.tempo/60/44100; for(int i=0;i<128;i++){double v=fabs(L[i]); if(fabs(R[i])>v)v=fabs(R[i]); if(!(v<=1.0)){printf("BAD SAMPLE %g\n",v);exit(1);} if(v>pk)pk=v; sum+=L[i]*L[i]+R[i]*R[i]; cnt+=2;} } }
static void rst(){pk=sum=0;cnt=0;} static double rms(){return sqrt(sum/(cnt?cnt:1));}
static std::string disp(int i){char b[256]={0};a->disp(a,7,i,0,b,0);return b;} static std::string name(int i){char b[256]={0};a->disp(a,8,i,0,b,0);return b;}
static int find(const char*n){for(int i=0;i<a->nPar;i++)if(name(i)==n)return i;printf("no %s\n",n);exit(1);}
int fails=0; static void ok(bool c,const char*w){printf("%s  %s\n",c?"PASS":"FAIL",w);if(!c)fails++;}
int main(int c,char**v){
  setenv("TWMPC_NO_SCREEN","1",1); void*h=dlopen(v[1],RTLD_NOW); if(!h){printf("dlopen: %s\n",dlerror());return 1;}
  auto mk=(AE*(*)(void*))dlsym(h,"VSTPluginMain"); a=mk((void*)master); if(!a){puts("no effect");return 1;}
  ti.tempo=124; ti.sampleRate=44100; char b[256];
  a->disp(a,45,0,0,b,0); printf("%s, %d parameters, %d programs, uid %08x\n",b,a->nPar,a->nProg,a->uid);
  run(.2); ok(a->nPar==150&&a->nProg==82,"150 parameters, 82 presets");
  // the first note of a fresh instance
  rst(); ME m{}; m.type=1;m.size=32;m.delta=10;m.m[0]=0x90;m.m[1]=36;m.m[2]=110; EV e{1,0,{&m,0}}; a->disp(a,25,0,0,&e,0); run(.5); ok(pk>.1,"a pad plays the kick");
  int silent=0,loud=0,hot=0; play=true; double lo=9,hi=0,slow=1e9; std::string slowN;
  for(int p=0;p<a->nProg;p++){ a->disp(a,2,0,p,0,0); usleep(120000); run(.3); rst(); struct timespec q0,q1; clock_gettime(CLOCK_MONOTONIC,&q0); double sec=c>2?4:7.8; run(sec); clock_gettime(CLOCK_MONOTONIC,&q1); double sp=100*sec/((q1.tv_sec-q0.tv_sec)+(q1.tv_nsec-q0.tv_nsec)*1e-9); char nm[64]={0}; a->disp(a,29,p,0,nm,0); double r=rms(); if(c>3)printf("LEVEL %s|%.4f|%.3f\n",nm,r,pk); if(sp<slow){slow=sp;slowN=nm;} if(r<.004){silent++;printf("  quiet: %s rms %.4f\n",nm,r);} if(pk>.999)loud++; if(r>.4){hot++;printf("  hot: %s rms %.3f\n",nm,r);} if(r<lo&&p)lo=r; if(r>hi)hi=r; }
  printf("rms over the presets %.3f .. %.3f\n",lo,hi); printf("slowest in the emulator: %s, %.0f%% of real time\n",slowN.c_str(),slow); ok(!silent,"every preset sounds"); ok(!hot&&!loud,"no preset clips");
  a->disp(a,2,0,9,0,0); usleep(100000); run(.2); ok(disp(3)=="Traun Falls","the preset's name shows"); 
  int pit=find("PITCH"), kp=find("KICK PITCH"), dv=find("MYC DELAY"), th=find("THRESHOLD"), bp=find("BPM"), wh=find("LIST");
  touched.clear(); a->setP(a,pit,.75f); run(.1); bool rep=false; for(int i:touched)if(i==kp)rep=true; ok(fabs(a->getP(a,kp)-.75)<.001&&rep,"PITCH moves the selected voice, and MPC hears of KICK PITCH"); printf("  PITCH shows %s, BPM %s, THRESHOLD %s, MYC DELAY %s\n",disp(pit).c_str(),disp(bp).c_str(),disp(th).c_str(),disp(dv).c_str());
  a->setP(a,th,1); a->setP(a,dv,1); a->setP(a,bp,.5f); ok(disp(th)=="10"&&disp(dv)=="1/8"&&disp(bp)=="130","whole numbers, lists and BPM land where set");
  for(int i=0;i<30;i++)a->setP(a,wh,a->getP(a,wh)+.01f); run(.1); ok(fabs(a->getP(a,wh)-.5)<.36,"the wheel's own parameter comes back to its middle");
  // project save and load
  void*ch=0; intptr_t n=a->disp(a,23,0,0,&ch,0); std::string st((char*)ch,n); printf("  state %ld bytes\n",(long)n); float want[150]; for(int i=0;i<150;i++)want[i]=a->getP(a,i);
  a->disp(a,2,0,40,0,0); usleep(100000); run(.2); AE*o1=a; AE*o2=mk((void*)master); a=o2; run(.1); a->disp(a,24,0,st.size(),(void*)st.data(),0); run(.2); int diff=0; for(int i=3;i<150;i++)if(fabs(a->getP(a,i)-want[i])>.002&&i!=16){diff++;printf("  %s %g %g\n",name(i).c_str(),a->getP(a,i),want[i]);} ok(!diff,"a saved project comes back the same in a new track"); ok(disp(3)=="Traun Falls","with its preset name");
  ok(a->getP(a,0)!=o1->getP(o1,0),"two tracks have two numbers"); o2->disp(o2,1,0,0,0,0); a=o1; run(.3); 
  // stopped and silent: nothing should run on
  play=false; a->disp(a,2,0,0,0,0); usleep(100000); run(6); rst(); run(1); ok(rms()<.0005,"silence when stopped");
  // host start: the step lands on the beat
  { AE*z=a; play=false; run(.5); ti.ppq=0; play=true; rst(); float*o[2]={L,R}; long at=-1; for(long k=0;k<400&&at<0;k++){z->rep(z,o,o,128); ti.ppq+=128*ti.tempo/60/44100; for(int i=0;i<128;i++)if(fabs(L[i])>.02){at=k*128+i;break;}} printf("  first sound %ld samples after the start\n",at); ok(at>=0&&at<400,"plays with MPC's transport from the first beat"); }
  printf("host told of %ld changes, %ld redraws\n",autos,upd); a->disp(a,1,0,0,0,0); printf("%s\n",fails?"FAILED":"ALL PASS"); return fails; }
