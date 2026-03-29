#pragma once
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

__declspec(dllexport) BOOL  RazerOpen(void);
__declspec(dllexport) BOOL  RazerMove(LONG dx, LONG dy);
__declspec(dllexport) void  RazerClose(void);

#ifdef __cplusplus
}
#endif