/*****************************************************************
* @file:      rtk_dll_test.c
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#include "rtk_dll_interface.h"
#include <stdio.h>

// 日志回调函数
void log_callback(int level, const char* message) {
    // 根据级别添加前缀
    const char* level_str = "未知";
    switch (level) {
        case 1: level_str = "信息"; break;
        case 2: level_str = "警告"; break;
        case 3: level_str = "调试"; break;
        case 4: level_str = "错误"; break;
    }
    
    // 输出到控制台
    printf("[%s] %s", level_str, message);
}

int main() {
    // 输入文件数组
    const char* inputFiles[] = {
        "D:/Desktop/906a20230713_IGG3bf/input/20220309gnss/JM803/jm803-01.22P",  // 导航文件
        "D:/Desktop/906a20230713_IGG3bf/input/20220309gnss/JM803/jm803-01.22O",  // 流动站观测文件
        "D:/Desktop/906a20230713_IGG3bf/input/20220309gnss/base/alloy/02210680.22o"  // 基准站观测文件
    };

    // 定位模式
    int pointMode = 1;  // 0单点 1RTk，只有这两个模式

    // 基准站位置
    double baseStationPos[3] = {
        30.4450008149599, 
        114.396881509,  
        25.2670   
    };

    // 坐标系类型
    int use_blh_input = 1;  // 0:XYZ坐标系(默认), 1:BLH坐标系

    // 设置日志回调函数
    rtk_set_log_callback(log_callback);
    printf("日志回调函数已设置\n");

    // 调用DLL函数
    printf("开始RTK处理...\n");
    rtk_process(inputFiles, pointMode, baseStationPos, use_blh_input);

    printf("RTK处理完成\n");
    return 0;
} 