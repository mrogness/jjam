#pragma once
#ifdef __cplusplus
extern "C" {
#endif
#define LG_SET_PULL_UP 32
int lgGpiochipOpen(int chip);
int lgGpiochipClose(int handle);
int lgGpioClaimInput(int handle, int flags, int gpio);
int lgGpioFree(int handle, int gpio);
int lgGpioRead(int handle, int gpio);
#ifdef __cplusplus
}
#endif
