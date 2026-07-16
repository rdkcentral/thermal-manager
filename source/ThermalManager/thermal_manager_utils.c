/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2020 Comcast Cable Communications Management, LLC
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
/*
 * Copyright [2014] [Cisco Systems, Inc.]
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "thermal_manager.h"
#include "thermal_manager_global.h"
#include "platform_hal.h"
#include "ccsp_psm_helper.h"
#include "thermal_manager_plugin_main_apis.h"
#include "rbus.h"

extern THERMAL_CONFIG gpThermal_config;
rbusHandle_t g_handle;

/* Print running configuration to logfile
 */
void thermalmgr_print_configuration_to_logfile(void)
{
    CcspTraceInfo(("Default running configuration:\n"));
    CcspTraceInfo((" Number of fans: %d\n", gpThermal_config.numberOfFans));
    if (0 < gpThermal_config.numberOfFans)
    {
        CcspTraceInfo((" Low speed temp Threshold   : %u\n", gpThermal_config.slowSpdThresh));
        CcspTraceInfo((" Medium speed temp Threshold: %u\n", gpThermal_config.mediumSpdThresh));
        CcspTraceInfo((" Fast speed temp Threshold  : %u\n", gpThermal_config.fastSpdThresh));
        CcspTraceInfo((" Min fan on time            : %u\n", gpThermal_config.minFanOnTime));
    }
    CcspTraceInfo((" Monitoring delay           : %u\n", gpThermal_config.monitoringDelay));
    CcspTraceInfo((" Power Monitoring           : %u\n", gpThermal_config.powerMonitoring));
}

/* Set fan speed to fastest available
 */
void fan_speed_set_fast(void)
{
    FAN_ERR errReason;
    int ret = 0;

    ret = platform_hal_setFanSpeed(0, FAN_SPEED_FAST, &errReason);
    if( ret == RETURN_ERR)
    {
        CcspTraceError(("Failed to set fan fast speed (err=%d)\n", errReason));
    }
}

/* Set fan speed to medium speed available
 */
void fan_speed_set_medium(void)
{
    FAN_ERR errReason;

    if (RETURN_OK != platform_hal_setFanSpeed(0, FAN_SPEED_MEDIUM, &errReason))
    {
        CcspTraceError(("Failed to set fan medium speed (err=%d)\n", errReason));
    }
}

/* Set fan speed to slowesrt available
 */
void fan_speed_set_slow(void)
{
    FAN_ERR errReason;

    if (RETURN_OK != platform_hal_setFanSpeed(0, FAN_SPEED_SLOW, &errReason))
    {
        CcspTraceError(("Failed to set fan slow speed (err=%d)\n", errReason));
    }
}

/* Turn fan off
 */
void fan_speed_set_off(void)
{
    FAN_ERR errReason;

    if (RETURN_OK != platform_hal_setFanSpeed(0, FAN_SPEED_OFF, &errReason))
    {
        CcspTraceError(("Failed to turn fan off (err=%d)\n", errReason));
    }
}

/* Get current fan speed
 */
int fan_speed_get(void)
{
    INT speed = platform_hal_getFanSpeed(0);

    return (0 > speed) ? 0 : (int)speed;

}

/* Start fan timer running
 */
void fan_start_timer()
{
    gpThermal_config.timerRunning = 1;
    gpThermal_config.startTime = time(0);
}

/* Stop fan timer running
 */
void fan_stop_timer()
{
    if (0 < gpThermal_config.timerRunning)
    {
        gpThermal_config.timerRunning = 0;
    }
}

/* Read current temperature from the device
 */
int fan_read_current_temperature()
{
    int retTemperature = 0;

    int ret = 0;

    ret = platform_hal_getFanTemperature(&retTemperature);

    if(ret == RETURN_ERR)
    {
        retTemperature = 0;
        CcspTraceError(("Faied to get temperature\n"));
    }

    return retTemperature;
}

INT read_input_current()
{
    INT retInputCurrent = 0;

    if (RETURN_OK != platform_hal_getInputCurrent(&retInputCurrent))
    {
        retInputCurrent = 0;

        CcspTraceError(("Faied to get input current\n"));
    }

    return retInputCurrent;
}

INT read_input_power()
{
    INT retInputPower;

    if (RETURN_OK != platform_hal_getInputPower(&retInputPower))
    {
        retInputPower = 0;

        CcspTraceError(("Faied to get input power\n"));
    }

    return retInputPower;
}

void getFanManagerConfig(PFAN_MANAGER_INFO  pFANManagerInfo)
{
    THERMAL_PLATFORM_CONFIG ThermalPlatformConfig;

    CcspTraceInfo(("Update Default Fan config values\n"));
    
    if (SUCCESS != platform_hal_LoadThermalConfig(&ThermalPlatformConfig))
    {
        CcspTraceError(("%s %d: Cannot get configuration. Exiting..\n", __FUNCTION__, __LINE__));
        return;
    }

    /* Currently, overwriting any configuration with default information
     * provided by the platform itself.
     */
    pFANManagerInfo->NumberOfFans = ThermalPlatformConfig.FanCount;
    pFANManagerInfo->SlowSpeedTempThreshold = ThermalPlatformConfig.SlowSpeedThresh;
    pFANManagerInfo->MediumSpeedTempThreshold = ThermalPlatformConfig.MediumSpeedThresh;
    pFANManagerInfo->FastSpeedTempThreshold = ThermalPlatformConfig.FastSpeedThresh;
    pFANManagerInfo->MonitoringDelay = ThermalPlatformConfig.MonitoringDelay;
    pFANManagerInfo->CoreTemperature = fan_read_current_temperature();
}

int getThermalTempValue()
{
    return fan_read_current_temperature();
}

void setFanManagerConfig(PFAN_MANAGER_INFO pFANManagerInfo)
{
    CcspTraceInfo(("Update Configured Fan threshold values\n"));

    gpThermal_config.numberOfFans = pFANManagerInfo->NumberOfFans;
    gpThermal_config.slowSpdThresh = pFANManagerInfo->SlowSpeedTempThreshold;
    gpThermal_config.mediumSpdThresh = pFANManagerInfo->MediumSpeedTempThreshold;
    gpThermal_config.fastSpdThresh= pFANManagerInfo->FastSpeedTempThreshold;
    gpThermal_config.monitoringDelay = pFANManagerInfo->MonitoringDelay;
}
ANSC_STATUS ThermalMgr_Rbus_Init()
{
    int rc = RBUS_ERROR_SUCCESS;
    char componentName[32] = "ThermalManager_RBUS";

    rc = rbus_open(&g_handle,componentName);
    if(rc != RBUS_ERROR_SUCCESS)
    {
        CcspTraceError(("rbus_open failed: %d\n", rc));
        return ANSC_STATUS_FAILURE;
    }

    return rc;
}
ANSC_STATUS read_RadioOperatingFrequencyBand(INT radioIndex, char *buf, size_t len)
{
    char paramName[256];
    rbusValue_t value;
    int rc = RBUS_ERROR_SUCCESS;
    const char *str = NULL;

    if (buf == NULL || len == 0)
    {
        return ANSC_STATUS_FAILURE;
    }

    memset(buf, '\0', len);

    sprintf(paramName, "Device.WiFi.Radio.%d.OperatingFrequencyBand", radioIndex +1);

    rc = rbus_get(g_handle, paramName, &value);
    if(rc != RBUS_ERROR_SUCCESS || value == NULL)
    {
        CcspTraceError(("%s: rbus_get failed: %d\n", __FUNCTION__, rc));
        return ANSC_STATUS_FAILURE;
    }

    str = rbusValue_GetString(value, NULL);
    if(str == NULL)
    {
        CcspTraceError(("%s: rbusValue_GetString failed\n", __FUNCTION__));
        return ANSC_STATUS_FAILURE;
    }

    strncpy(buf, str , len - 2);
    rbusValue_Release(value);

    return ANSC_STATUS_SUCCESS;
}
UINT get_numberofradios()
{
    char paramName[256] = "Device.WiFi.RadioNumberOfEntries";
    rbusValue_t value;
    int rc = RBUS_ERROR_SUCCESS;

    rc = rbus_get(g_handle, paramName, &value);
    if(rc != RBUS_ERROR_SUCCESS)
    {
        CcspTraceError(("%s: rbus_get failed: %d\n", __FUNCTION__, rc));
        return 0;
    }

    UINT count = rbusValue_GetUInt32(value);
    rbusValue_Release(value);
    return count;
}
INT get_ecomode_status(INT radioIndex)
{
    INT ecoStatus = -1;

    int ret = 0;

    ret = platform_hal_getEcoModeStatus(radioIndex, &ecoStatus);

    if(ret == RETURN_ERR)
    {
        CcspTraceError(("Failed to get ECO Status\n"));
    }

    return ecoStatus;
}
INT read_wifi_temperature(INT radioIndex)
{

    INT retWiFiTemp = 0;

    int ret = 0;

    ret = platform_hal_getRadioTemperature(radioIndex, &retWiFiTemp);

    if(ret == RETURN_ERR)
    {
        retWiFiTemp = 0;
        CcspTraceError(("Failed to get WiFi Temperature\n"));
    }

    return retWiFiTemp;

}
