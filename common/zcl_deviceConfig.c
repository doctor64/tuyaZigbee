/********************************************************************************************************
 * @file    zcl_deviceConfig.c
 *
 * @brief   Generic device configuration cluster (0x6464).
 *
 *          Application independent part: attribute table, cluster
 *          registration and NV persistence. The application registers an
 *          apply callback that pushes the values into its own hardware.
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

/**********************************************************************
 * INCLUDES
 */
#include "tl_common.h"
#include "zcl_include.h"

#include "zcl_deviceConfig.h"

/**********************************************************************
 * LOCAL CONSTANTS
 */

/*
 * NV item used to keep the configuration across power loss. 0x2D is the first
 * free id after the SDK app items (NV_ITEM_APP_GP_TRANS_TABLE is 0x2C) and is
 * only used inside NV_MODULE_ZCL.
 */
#define NV_ITEM_ZCL_DEVICE_CONFIG                   0x2D

/**********************************************************************
 * LOCAL VARIABLES
 */
static zcl_deviceConfig_applyCb_t deviceConfig_applyCb = NULL;

/**********************************************************************
 * GLOBAL VARIABLES
 */
zcl_deviceConfigAttr_t g_zcl_deviceConfigAttrs =
{
    .flags              = DEVICE_CONFIG_DEFAULT_FLAGS,
    .battCheckInterval  = DEVICE_CONFIG_DEFAULT_BATT_CHECK_INT,
};

const zclAttrInfo_t deviceConfig_attrTbl[] =
{
    { ZCL_ATTRID_DEVICE_CONFIG_FLAGS,          ZCL_DATA_TYPE_BITMAP32, ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE, (u8*)&g_zcl_deviceConfigAttrs.flags },
    { ZCL_ATTRID_DEVICE_CONFIG_BATT_CHECK_INT, ZCL_DATA_TYPE_UINT32,   ACCESS_CONTROL_READ | ACCESS_CONTROL_WRITE, (u8*)&g_zcl_deviceConfigAttrs.battCheckInterval },

    { ZCL_ATTRID_GLOBAL_CLUSTER_REVISION,      ZCL_DATA_TYPE_UINT16,   ACCESS_CONTROL_READ,                        (u8*)&zcl_attr_global_clusterRevision },
};

/**********************************************************************
 * LOCAL FUNCTIONS
 */

/*********************************************************************
 * @fn      zcl_deviceConfig_cmdHandler
 *
 * @brief   Cluster specific command handler. The cluster only exposes
 *          attributes, so every cluster specific command is unsupported.
 *
 * @param   pInHdlrMsg - incoming message to process
 *
 * @return  ZCL status
 */
static status_t zcl_deviceConfig_cmdHandler(zclIncoming_t *pInHdlrMsg)
{
    return ZCL_STA_UNSUP_CLUSTER_COMMAND;
}

/*********************************************************************
 * @fn      zcl_deviceConfig_nvRestore
 *
 * @brief   Load the device configuration from NV, keeping the defaults
 *          when no record exists yet.
 *
 * @param   None
 *
 * @return  None
 */
static void zcl_deviceConfig_nvRestore(void)
{
#if NV_ENABLE
    zcl_deviceConfigAttr_t stored;

    if(nv_flashReadNew(1, NV_MODULE_ZCL, NV_ITEM_ZCL_DEVICE_CONFIG,
                       sizeof(stored), (u8*)&stored) == NV_SUCC){
        g_zcl_deviceConfigAttrs = stored;
    }
#endif
}

/**********************************************************************
 * FUNCTIONS
 */

/*********************************************************************
 * @fn      zcl_deviceConfig_register
 *
 * @brief   Register the device configuration cluster.
 *
 * @param   endpoint - endpoint number
 * @param   manuCode - manufacturer code
 * @param   attrNum  - attribute number
 * @param   attrTbl  - attribute table
 * @param   cb       - application callback
 *
 * @return  ZCL status
 */
status_t zcl_deviceConfig_register(u8 endpoint, u16 manuCode, u8 attrNum, const zclAttrInfo_t attrTbl[], cluster_forAppCb_t cb)
{
    return zcl_registerCluster(endpoint, ZCL_CLUSTER_DEVICE_CONFIG, manuCode, attrNum,
                               attrTbl, zcl_deviceConfig_cmdHandler, cb);
}

/*********************************************************************
 * @fn      zcl_deviceConfig_nvSave
 *
 * @brief   Store the device configuration in NV.
 *
 * @param   None
 *
 * @return  None
 */
void zcl_deviceConfig_nvSave(void)
{
#if NV_ENABLE
    nv_flashWriteNew(1, NV_MODULE_ZCL, NV_ITEM_ZCL_DEVICE_CONFIG,
                     sizeof(g_zcl_deviceConfigAttrs), (u8*)&g_zcl_deviceConfigAttrs);
#endif
}

/*********************************************************************
 * @fn      zcl_deviceConfig_apply
 *
 * @brief   Clamp the battery check interval and let the application apply
 *          the configuration. Called on every write to the cluster and once
 *          after the NV values are restored.
 *
 * @param   None
 *
 * @return  None
 */
void zcl_deviceConfig_apply(void)
{
    u32 interval = g_zcl_deviceConfigAttrs.battCheckInterval;

    if(interval < DEVICE_CONFIG_BATT_CHECK_INT_MIN){
        interval = DEVICE_CONFIG_BATT_CHECK_INT_MIN;
    }else if(interval > DEVICE_CONFIG_BATT_CHECK_INT_MAX){
        interval = DEVICE_CONFIG_BATT_CHECK_INT_MAX;
    }
    g_zcl_deviceConfigAttrs.battCheckInterval = interval;

    if(deviceConfig_applyCb){
        deviceConfig_applyCb();
    }
}

/*********************************************************************
 * @fn      zcl_deviceConfig_init
 *
 * @brief   Restore the configuration from NV, store the application apply
 *          callback and apply the configuration on startup.
 *
 * @param   applyCb - application callback, may be NULL
 *
 * @return  None
 */
void zcl_deviceConfig_init(zcl_deviceConfig_applyCb_t applyCb)
{
    deviceConfig_applyCb = applyCb;
    zcl_deviceConfig_nvRestore();
    zcl_deviceConfig_apply();
}
