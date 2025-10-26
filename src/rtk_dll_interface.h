/*****************************************************************
* @file:      rtk_dll_interface.h
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#ifndef RTK_DLL_H
#define RTK_DLL_H

#ifdef __cplusplus
extern "C" {
#endif

#ifdef _WIN32
#define DLL_EXPORT __declspec(dllexport)
#else
#define DLL_EXPORT
#endif

typedef void (*LogCallback)(int level, const char* message);

DLL_EXPORT void rtk_set_log_callback(LogCallback callback);

DLL_EXPORT void rtk_process(
    const char* inputFiles[],
    int pointMode,
    const double baseStationPos[3],
    int use_blh_input
);

#ifdef __cplusplus
}
#endif

#endif 
