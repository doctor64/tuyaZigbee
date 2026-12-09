/********************************************************************************************************
 * @file    zcl_deviceConfig.h
 *
 * @brief   Generic device configuration cluster (0x6464).
 *
 *          The cluster itself is application independent: it owns the
 *          attribute table and NV persistence, while the application provides
 *          a callback that applies the configuration to its hardware.
 *
 * @author  doctor64
 * @date    2026
 *
 * @par     Copyright (c) 2021, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
 *          All rights reserved.
 *
 *          Licensed under the Apache License, Version 2.0 (the "License");
 *          you may not use this file except in compliance with the License.
 *          You may obtain a copy of the License at
 *
 *              http://www.apache.org/licenses/LICENSE-2.0
 *
 *          Unless required by applicable law or agreed to in writing, software
 *          distributed under the License is distributed on an "AS IS" BASIS,
 *          WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *          See the License for the specific language governing permissions and
 *          limitations under the License.
 *
 *******************************************************************************************************/

#ifndef _ZCL_DEVICE_CONFIG_H_
#define _ZCL_DEVICE_CONFIG_H_

#include "types.h"
#include "zcl.h"

/**********************************************************************
 * CONSTANT
 */

/* Application-specific cluster holding the device configuration. */
#define ZCL_CLUSTER_DEVICE_CONFIG                   0x6464

/* Device configuration attributes. */
#define ZCL_ATTRID_DEVICE_CONFIG_FLAGS              0x0000
#define ZCL_ATTRID_DEVICE_CONFIG_BATT_CHECK_INT     0x0001

/* Bits for ZCL_ATTRID_DEVICE_CONFIG_FLAGS. */
#define DEVICE_CONFIG_FLAG_LED_FEEDBACK             0x00000001

#define DEVICE_CONFIG_DEFAULT_FLAGS                 DEVICE_CONFIG_FLAG_LED_FEEDBACK

/* Battery check interval, in milliseconds. */
#define DEVICE_CONFIG_DEFAULT_BATT_CHECK_INT        5000
#define DEVICE_CONFIG_BATT_CHECK_INT_MIN            5000
#define DEVICE_CONFIG_BATT_CHECK_INT_MAX            (24 * 60 * 60 * 1000)   // 24 h

/* Number of entries in deviceConfig_attrTbl, used by the cluster list. */
#define ZCL_DEVICECONFIG_ATTR_NUM                   3

/**********************************************************************
 * TYPEDEFS
 */
typedef struct{
    u32 flags;
    u32 battCheckInterval;      // in milliseconds
}zcl_deviceConfigAttr_t;

/*
 * Called by zcl_deviceConfig_apply() after the values were clamped. The
 * application reschedules its timers and applies its own policy here.
 */
typedef void (*zcl_deviceConfig_applyCb_t)(void);

/**********************************************************************
 * GLOBAL VARIABLES
 */
extern zcl_deviceConfigAttr_t g_zcl_deviceConfigAttrs;

extern const zclAttrInfo_t deviceConfig_attrTbl[];

/**********************************************************************
 * FUNCTIONS
 */
status_t zcl_deviceConfig_register(u8 endpoint, u16 manuCode, u8 attrNum, const zclAttrInfo_t attrTbl[], cluster_forAppCb_t cb);

void zcl_deviceConfig_init(zcl_deviceConfig_applyCb_t applyCb);
void zcl_deviceConfig_apply(void);
void zcl_deviceConfig_nvSave(void);

#endif /* _ZCL_DEVICE_CONFIG_H_ */
