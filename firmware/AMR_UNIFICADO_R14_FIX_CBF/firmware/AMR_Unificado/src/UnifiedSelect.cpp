#include "UnifiedSelect.h"
#include <Preferences.h>
namespace AMRUnified {
static uint8_t bootModel=0;
uint8_t activeModel(){return bootModel;}
uint8_t loadModel(){Preferences nvs;bootModel=0;if(!nvs.begin("amr10select",true))return bootModel;auto m=nvs.getUChar("model",0);nvs.end();return bootModel=sanitize(m);}
bool persistModel(uint8_t model){if(model>=ModelCount)return false;Preferences nvs;if(!nvs.begin("amr10select",false))return false;bool ok=nvs.putUChar("model",model)==1 && nvs.getUChar("model",255)==model;nvs.end();return ok;}
}
