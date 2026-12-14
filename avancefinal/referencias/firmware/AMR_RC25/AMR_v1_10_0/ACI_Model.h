#pragma once
#include <stdint.h>
#include <math.h>
// ACI-AR: observation only. Trained on 36 captures (100 records each).
namespace ACI {
enum Status : uint8_t { NO_DATA, WRONG_MODE, SATURATED, OUT_OF_RANGE, TRANSITION, DARK, REJECTED, ACCEPTED };
struct Result { float corrected[3], chroma[3], light, distance, radius, score; uint8_t status, regime, candidate, color; };
struct Prototype { float x[4]; float radius; uint8_t label; };
static const char* const names[]={"blanco","negro","gris","rojo","verde","azul","amarillo","naranja","violeta"};
static const char* const statuses[]={"no_data","wrong_mode","saturated","out_of_range","transition","dark","rejected","accepted"};
static constexpr uint8_t UNKNOWN=255;
static constexpr uint16_t SAT=21504;
static constexpr float gain1[3]={1.286260098f,0.880417885f,0.920193465f};
static constexpr Prototype p1[]={
  {{0.335757925f,0.332359923f,0.331882153f,-0.000000014f},0.007042846f,0},
  {{0.331510479f,0.334263763f,0.334225758f,0.016193372f},0.014938793f,0},
  {{0.334282871f,0.332587675f,0.333129454f,0.000503445f},0.007105266f,0},
  {{0.407974360f,0.290626254f,0.301399385f,-0.063800294f},0.035357266f,1},
  {{0.418147275f,0.292813160f,0.289039565f,-0.063150907f},0.040741683f,1},
  {{0.409315980f,0.297678657f,0.293005362f,-0.063800294f},0.036086974f,1},
  {{0.346871010f,0.327873840f,0.325255150f,-0.029979134f},0.016479460f,2},
  {{0.333027881f,0.332684593f,0.334287526f,-0.013603776f},0.007042846f,2},
  {{0.357803827f,0.319446739f,0.322749435f,-0.029202352f},0.019930851f,2},
  {{0.601770881f,0.194716111f,0.203513009f,-0.043969528f},0.026038139f,3},
  {{0.604726219f,0.192144458f,0.203129323f,-0.043381266f},0.025873428f,3},
  {{0.602015917f,0.193591872f,0.204392211f,-0.040893026f},0.026030133f,3},
  {{0.282051766f,0.397473340f,0.320474894f,-0.030844272f},0.042673673f,4},
  {{0.282534711f,0.407922392f,0.309542897f,-0.029809642f},0.047658193f,4},
  {{0.277865403f,0.412984987f,0.309149610f,-0.029641291f},0.050941557f,4},
  {{0.316613917f,0.300067674f,0.383318409f,-0.043673667f},0.014343731f,5},
  {{0.316157825f,0.291766390f,0.392075785f,-0.042806528f},0.011094922f,5},
  {{0.313879468f,0.297476127f,0.388644405f,-0.042244707f},0.013215991f,5},
  {{0.481484324f,0.332043794f,0.186471882f,-0.010219820f},0.068688525f,6},
  {{0.484953743f,0.331940600f,0.183105657f,-0.008007526f},0.071163274f,6},
  {{0.478324650f,0.334266191f,0.187409159f,-0.006891577f},0.068617640f,6},
  {{0.619754922f,0.216032443f,0.164212634f,-0.024231053f},0.025873428f,7},
  {{0.628196570f,0.213186976f,0.158616454f,-0.021786949f},0.029331532f,7},
  {{0.629829022f,0.213770911f,0.156400067f,-0.021249938f},0.030705346f,7},
  {{0.332417140f,0.280447054f,0.387135806f,-0.030494616f},0.011921402f,8},
  {{0.330019096f,0.279908543f,0.390072361f,-0.027860603f},0.011833615f,8},
  {{0.327563536f,0.280817614f,0.391618851f,-0.027243288f},0.011094922f,8},
};
static constexpr float gain2[3]={1.302617608f,0.852535762f,0.943980714f};
static constexpr Prototype p2[]={
  {{0.333333335f,0.333333335f,0.333333331f,0.052461971f},0.025440155f,0},
  {{0.415600665f,0.294670935f,0.289728400f,0.029275528f},0.015078719f,1},
  {{0.391316123f,0.303431837f,0.305252041f,0.030688052f},0.015078719f,2},
  {{0.474304132f,0.257798671f,0.267897198f,0.035347917f},0.026851875f,3},
  {{0.343335714f,0.363242654f,0.293421632f,0.051345197f},0.025440155f,4},
  {{0.366151759f,0.295408806f,0.338439435f,0.042080989f},0.021959146f,5},
  {{0.428076497f,0.341711848f,0.230211655f,0.071800970f},0.043929347f,6},
  {{0.490930217f,0.273235290f,0.235834493f,0.071972498f},0.026851875f,7},
  {{0.351940229f,0.288604214f,0.359455557f,0.080653339f},0.023333311f,8},
};
inline Result classify(uint16_t r,uint16_t g,uint16_t b,uint16_t c,int mode){
 Result z{}; z.color=z.candidate=UNKNOWN; z.status=NO_DATA;
 if(r>=SAT || g>=SAT || b>=SAT || c>=SAT){z.status=SATURATED;return z;}
 if(mode!=1){z.status=WRONG_MODE;return z;}
 if(c==0 || (uint32_t)r+g+b==0){z.status=DARK;return z;}
 if(c<38 || c>12459){z.status=OUT_OF_RANGE;return z;}
 if(c>932 && c<1572){z.status=TRANSITION;return z;}
 z.regime=c<=932?1:2;
 const float* k=z.regime==1?gain1:gain2;
 z.corrected[0]=r*k[0]; z.corrected[1]=g*k[1]; z.corrected[2]=b*k[2];
 const float sum=z.corrected[0]+z.corrected[1]+z.corrected[2];
 for(unsigned j=0;j<3;j++)z.chroma[j]=z.corrected[j]/sum;
 z.light=.025f*logf(c/487.65f);
 const Prototype* p=z.regime==1?p1:p2; const unsigned n=z.regime==1?27:9;
 float best=INFINITY; unsigned ix=0;
 for(unsigned i=0;i<n;i++){float d=0;for(unsigned j=0;j<4;j++){const float delta=(j==3?z.light:z.chroma[j])-p[i].x[j];d+=delta*delta;}if(d<best){best=d;ix=i;}}
 z.distance=sqrtf(best); z.radius=p[ix].radius; z.candidate=p[ix].label;
 z.score=fmaxf(0.f,1.f-z.distance/z.radius);
 if(best>z.radius*z.radius){z.status=REJECTED;return z;}
 z.color=z.candidate;
 if(z.regime==1 && (z.color==0 || z.color==2))z.color=c>385?0:2;
 z.status=ACCEPTED;return z;
}
}
