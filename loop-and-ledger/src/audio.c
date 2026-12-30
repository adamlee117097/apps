// Small software synth: every sound is generated, nothing is sampled.
#include "base.h"
#define RATE 44100
static bool g_mute=false;static float aud_crowd,aud_ride,aud_rain;   // targets set by the game each frame
typedef struct {int id;float t,vol,f;} Voice;static Voice vox[24];static int nv;static pthread_mutex_t amx=PTHREAD_MUTEX_INITIALIZER;
void sfx(int id,float vol){pthread_mutex_lock(&amx);if(nv<24)vox[nv++]=(Voice){id,0,vol,.94f+.12f*((rand()&255)/255.f)};pthread_mutex_unlock(&amx);}
static u32 nrng=77;static inline float noise(void){return (float)(rng_next(&nrng)&0xFFFF)/32768.f-1;}
static float vox_sample(Voice*v,bool*done){
  float t=v->t,s=0,f=v->f;v->t+=1.0f/RATE;
  switch(v->id){
  case 0:s=sinf(2*PI*900*f*t)*expf(-t*70);*done=t>.08f;break;
  case 1:s=(sinf(2*PI*(160+90*expf(-t*30))*f*t)*.8f+noise()*.25f*expf(-t*60))*expf(-t*18);*done=t>.3f;break;
  case 2:s=(sinf(2*PI*1320*t)+(t>.07f?sinf(2*PI*1760*t):0))*.4f*expf(-t*12);*done=t>.4f;break;
  case 3:s=((fmodf(t*150*f,1)<.5f?1:-1)*.3f+sinf(2*PI*112*f*t)*.4f)*expf(-t*11)*(t<.12f||t>.16f?1:0);*done=t>.4f;break;
  case 4:s=noise()*.6f*expf(-t*16)*(.6f+.4f*sinf(2*PI*38*t));*done=t>.3f;break;
  case 5:s=(sinf(2*PI*1046*t)*.5f+sinf(2*PI*2793*t)*.2f+sinf(2*PI*1568*t)*.25f)*expf(-t*5);*done=t>1;break;
  case 7:{float a=smooth01(t*6)*expf(-t*2.4f);for(int i=0;i<4;i++){float p=640+i*173+90*sinf(t*(5+i))-160*t;s+=sinf(2*PI*p*f*t+3*sinf(2*PI*p*.5f*t))*.16f;}s=(s+noise()*.05f)*a;*done=t>1.5f;break;}
  case 8:{static const float N[5]={523,659,784,1046,1318};for(int i=0;i<5;i++){float u=t-i*.09f;if(u>0)s+=(sinf(2*PI*N[i]*u)+.3f*sinf(4*PI*N[i]*u))*.22f*expf(-u*4);}*done=t>1.6f;break;}
  default:*done=true;
  }
  return s*v->vol;
}
static void audio_mix(s16*out,int n){ // stereo
  static float lp1,lp2,lp3,lp4,c,r,w,ph;pthread_mutex_lock(&amx);
  for(int i=0;i<n;i++){
    float s=0;for(int k=0;k<nv;k++){bool d=false;s+=vox_sample(&vox[k],&d);if(d)vox[k--]=vox[--nv];}
    c+=(aud_crowd-c)*.00005f;r+=(aud_ride-r)*.0001f;w+=(aud_rain-w)*.00005f;float q=noise();lp1+=(q-lp1)*.045f;lp2+=(lp1-lp2)*.045f;float bab=(lp1-lp2);ph+=1.0f/RATE;if(ph>1000)ph=0;
    float mur=bab*(1+.5f*sinf(ph*2.1f)+.4f*sinf(ph*5.3f));lp3+=(q-lp3)*.02f;float rum=lp3*(1+.6f*sinf(2*PI*13*ph));lp4+=(q-lp4)*.45f;
    float m=(s*.5f+mur*c*.55f+rum*r*.7f+(q-lp4)*w*.10f)*(g_mute?0:.55f);m=m/(1+fabsf(m)*.6f);
    int v=(int)(m*30000);v=clampi(v,-32000,32000);out[i*2]=out[i*2+1]=(s16)v;
  }
  pthread_mutex_unlock(&amx);
}
