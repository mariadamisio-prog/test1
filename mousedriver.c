#include <windows.h>
#include <setupapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define RAZER_IOCTL_MOVE CTL_CODE(FILE_DEVICE_MOUSE, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)

typedef struct {
    LONG  dx;
    LONG  dy;
    ULONG flags;
} RAZER_MOVE_INPUT;

static HANDLE hDevice = INVALID_HANDLE_VALUE;

__declspec(dllexport) BOOL RazerOpen(void)
{
    if (hDevice != INVALID_HANDLE_VALUE) return TRUE;

    GUID guid = {0xe3be005d, 0xd130, 0x4910, {0x88,0xff,0x09,0xae,0x02,0xf6,0x80,0xe9}};
    HDEVINFO di = SetupDiGetClassDevsA(&guid, NULL, NULL, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (di == INVALID_HANDLE_VALUE) return FALSE;

    SP_DEVICE_INTERFACE_DATA ifd;
    ifd.cbSize = sizeof(ifd);
    DWORD idx = 0;

    while (SetupDiEnumDeviceInterfaces(di, NULL, &guid, idx++, &ifd)) 
    {
        DWORD needed = 0;
        SetupDiGetDeviceInterfaceDetailA(di, &ifd, NULL, 0, &needed, NULL);

        PSP_DEVICE_INTERFACE_DETAIL_DATA_A det = (PSP_DEVICE_INTERFACE_DETAIL_DATA_A)malloc(needed);
        if (!det) continue;
        
        det->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_A);

        if (SetupDiGetDeviceInterfaceDetailA(di, &ifd, det, needed, NULL, NULL)) {
            char upperPath[512];
            strncpy(upperPath, det->DevicePath, sizeof(upperPath) - 1);
            upperPath[sizeof(upperPath) - 1] = '\0';
            
            for(int i = 0; upperPath[i]; i++) {
                upperPath[i] = toupper(upperPath[i]);
            }

            if (strstr(upperPath, "VID_1532") != NULL && strstr(upperPath, "PID_0084") != NULL) {
                hDevice = CreateFileA(det->DevicePath,
                                      GENERIC_READ | GENERIC_WRITE,
                                      FILE_SHARE_READ | FILE_SHARE_WRITE,
                                      NULL, OPEN_EXISTING, 0, NULL);
                
                if (hDevice != INVALID_HANDLE_VALUE) {
                    free(det);
                    break; 
                }
            }
        }
        free(det);
    }

    SetupDiDestroyDeviceInfoList(di);
    return (hDevice != INVALID_HANDLE_VALUE);
}

__declspec(dllexport) BOOL RazerMove(LONG dx, LONG dy)
{
    if (hDevice == INVALID_HANDLE_VALUE) return FALSE;
    RAZER_MOVE_INPUT inp = {dx, dy, MOUSE_MOVE_RELATIVE};
    DWORD ret = 0;
    return DeviceIoControl(hDevice, RAZER_IOCTL_MOVE, &inp, sizeof(inp), NULL, 0, &ret, NULL);
}

__declspec(dllexport) void RazerClose(void)
{
    if (hDevice != INVALID_HANDLE_VALUE) {
        CloseHandle(hDevice);
        hDevice = INVALID_HANDLE_VALUE;
    }
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r)
{
    (void)h; (void)r;
    if (reason == DLL_PROCESS_DETACH) RazerClose();
    return TRUE;
}