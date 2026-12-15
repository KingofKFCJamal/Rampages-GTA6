#pragma once
#include <mmsystem.h>
#pragma comment(lib,"winmm.lib")
inline bool goldFanfare(const std::string& file,bool preview=false){
 return PlaySoundA(file.c_str(),nullptr,SND_FILENAME|SND_NODEFAULT|(preview?SND_SYNC:SND_ASYNC))!=FALSE;
}
