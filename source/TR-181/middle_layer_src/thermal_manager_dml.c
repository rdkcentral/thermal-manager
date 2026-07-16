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

#include "thermal_manager_plugin_main_apis.h"
#include "thermal_manager_dml.h"
#include "thermal_manager_global.h"
#include "thermal_manager_utils.h"

#define MIN_TEMP_THRESHOLD 0
#define MAX_TEMP_THRESHOLD 200

extern PBACKEND_MANAGER_OBJECT g_pBEManager;

/**********************************************************************
    caller:     owner of this object

    prototype:
        BOOL
        FAN_config_GetParamUlongValue
            (
                ANSC_HANDLE                 hInsContext,
                char*                       ParamName,
                ULONG*                      pInt
            );

    description:
        This function is called to retrieve ULONG parameter value;

    argument:   ANSC_HANDLE                 hInsContext,
                The instance handle;

                char*                       ParamName,
                The parameter name;

                ULONG*                      pInt
                The buffer of returned integer value;

    return:     ULONG if succeeded.
    		
**********************************************************************/
BOOL
FAN_config_GetParamUlongValue
    (
        ANSC_HANDLE                 hInsContext,
        char*                       ParamName,
        ULONG*                      pInt
    )
{
    PFAN_MANAGER_INFO pMyObject = (PFAN_MANAGER_INFO) g_pBEManager->pFANManagerInfo;

    if( AnscEqualString(ParamName, "NumberOfFans", TRUE))
    {
        *pInt =  pMyObject->NumberOfFans;
        return TRUE;
    }
    else if( AnscEqualString(ParamName, "SlowSpeedTempThreshold", TRUE))
    {
        *pInt =  pMyObject->SlowSpeedTempThreshold;
	return TRUE;
    }
    else if(  AnscEqualString(ParamName, "MediumSpeedTempThreshold", TRUE))
    {
        *pInt = pMyObject->MediumSpeedTempThreshold;
	return TRUE;
    }
    else if( AnscEqualString(ParamName, "FastSpeedTempThreshold", TRUE))
    {
        *pInt = pMyObject->FastSpeedTempThreshold;
	return TRUE;
    }
    else if(  AnscEqualString(ParamName, "MonitoringDelay", TRUE))
    {
        *pInt = pMyObject->MonitoringDelay;
	return TRUE;
    }

    return FALSE;
}

/**********************************************************************

    caller:     owner of this object

    prototype:

        BOOL
        FAN_config_SetParamUlongValue
            (
                ANSC_HANDLE                 hInsContext,
                char*                       ParamName,
                ULONG                       uValue
            );

    description:

        This function is called to set ULONG parameter value;

    argument:   ANSC_HANDLE                 hInsContext,
                The instance handle;

                char*                       ParamName,
                The parameter name;

                ULONG                       uValue
                The updated ULONG value;

    return:     TRUE if succeeded.

**********************************************************************/

BOOL
FAN_config_SetParamUlongValue
    (
        ANSC_HANDLE                 hInsContext,
        char*                       ParamName,
        ULONG                       uValue
    )
{
    PFAN_MANAGER_INFO pMyObject = (PFAN_MANAGER_INFO) g_pBEManager->pFANManagerInfo;
    bool changed = false;

    if (uValue > MAX_TEMP_THRESHOLD)
    {
        CcspTraceError(("Temperature %lu out of valid range [%d-%d]\n", uValue, MIN_TEMP_THRESHOLD, MAX_TEMP_THRESHOLD));
        return FALSE;
    }

    if( AnscEqualString(ParamName, "SlowSpeedTempThreshold", TRUE))
    {
        if(pMyObject->SlowSpeedTempThreshold != uValue)
        {
           pMyObject->SlowSpeedTempThreshold = uValue;
           changed = true;
        }
    }
    else if(  AnscEqualString(ParamName, "MediumSpeedTempThreshold", TRUE))
    {
        if(pMyObject->MediumSpeedTempThreshold != uValue)
        {
           pMyObject->MediumSpeedTempThreshold = uValue;
           changed = true;
        }
    }
    else if( AnscEqualString(ParamName, "FastSpeedTempThreshold", TRUE))
    {
        if(pMyObject->FastSpeedTempThreshold != uValue)
        {
           pMyObject->FastSpeedTempThreshold = uValue;
           changed = true;
        }
    }

    if (changed)
    {
        if (pMyObject->SlowSpeedTempThreshold >= pMyObject->MediumSpeedTempThreshold ||
            pMyObject->MediumSpeedTempThreshold >= pMyObject->FastSpeedTempThreshold)
        {
            CcspTraceError(("Invalid threshold ordering\n"));
            return FALSE;
        }
    }

    else if(  AnscEqualString(ParamName, "MonitoringDelay", TRUE))
    {
        if(pMyObject->MonitoringDelay != uValue)
        {
           pMyObject->MonitoringDelay = uValue;
           changed = true;
        }
    }

    if(true == changed)
    {
       setFanManagerConfig(pMyObject);
       return TRUE;
    }

    return FALSE;
}

/**********************************************************************  

    caller:     owner of this object 

    prototype: 

        BOOL
        FAN_config_Validate
            (
                ANSC_HANDLE                 hInsContext,
                char*                       pReturnParamName,
                ULONG*                      puLength
            );

    description:

        This function is called to finally commit all the update.

    argument:   ANSC_HANDLE                 hInsContext,
                The instance handle;

                char*                       pReturnParamName,
                The buffer (128 bytes) of parameter name if there's a validation. 

                ULONG*                      puLength
                The output length of the param name. 

    return:     TRUE if there's no validation.

**********************************************************************/
BOOL
FAN_config_Validate
    (
        ANSC_HANDLE                 hInsContext,
        char*                       pReturnParamName,
        ULONG*                      puLength
    )
{
    return TRUE;
}

/**********************************************************************  

    caller:     owner of this object 

    prototype: 

        ULONG
        FAN_config_Commit
            (
                ANSC_HANDLE                 hInsContext
            );

    description:

        This function is called to finally commit all the update.

    argument:   ANSC_HANDLE                 hInsContext,
                The instance handle;

    return:     The status of the operation.

**********************************************************************/
ULONG
FAN_config_Commit
    (
        ANSC_HANDLE                 hInsContext
    )

{
    return 0;
}

/**********************************************************************  

    caller:     owner of this object 

    prototype: 

        ULONG
        FAN_config_Rollback
            (
                ANSC_HANDLE                 hInsContext
            );

    description:

        This function is called to roll back the update whenever there's a 
        validation found.

    argument:   ANSC_HANDLE                 hInsContext,
                The instance handle;

    return:     The status of the operation.

**********************************************************************/
ULONG
FAN_config_Rollback
    (
        ANSC_HANDLE                 hInsContext
    )
{
    return ANSC_STATUS_SUCCESS;
}

/**********************************************************************
    caller:     owner of this object

    prototype:
        BOOL
        Thermal_temp_GetParamUlongValue
            (
                ANSC_HANDLE                 hInsContext,
                char*                       ParamName,
                ULONG*                      pInt
            );

    description:
        This function is called to retrieve ULONG parameter value;

    argument:   ANSC_HANDLE                 hInsContext,
                The instance handle;

                char*                       ParamName,
                The parameter name;

                ULONG*                      pInt
                The buffer of returned integer value;

    return:     ULONG if succeeded.

**********************************************************************/
BOOL
Thermal_temp_GetParamUlongValue
    (
        ANSC_HANDLE                 hInsContext,
        char*                       ParamName,
        ULONG*                      pInt
    )
{
    PFAN_MANAGER_INFO pMyObject = (PFAN_MANAGER_INFO) g_pBEManager->pFANManagerInfo;

    if( AnscEqualString(ParamName, "CoreTemperature", TRUE))
    {
        *pInt = getThermalTempValue();
        return TRUE;
    }

    return FALSE;
}

/**********************************************************************

    caller:     owner of this object

    prototype:

        BOOL
        Thermal_temp_Validate
            (
                ANSC_HANDLE                 hInsContext,
                char*                       pReturnParamName,
                ULONG*                      puLength
            );

    description:

        This function is called to finally commit all the update.

    argument:   ANSC_HANDLE                 hInsContext,
                The instance handle;

                char*                       pReturnParamName,
                The buffer (128 bytes) of parameter name if there's a validation.

                ULONG*                      puLength
                The output length of the param name.

    return:     TRUE if there's no validation.

**********************************************************************/
BOOL
Thermal_temp_Validate
    (
        ANSC_HANDLE                 hInsContext,
        char*                       pReturnParamName,
        ULONG*                      puLength
    )
{
    return TRUE;
}

/**********************************************************************

    caller:     owner of this object

    prototype:

        ULONG
        Thermal_temp_Commit
            (
                ANSC_HANDLE                 hInsContext
            );

    description:

        This function is called to finally commit all the update.

    argument:   ANSC_HANDLE                 hInsContext,
                The instance handle;

    return:     The status of the operation.

**********************************************************************/
ULONG
Thermal_temp_Commit
    (
        ANSC_HANDLE                 hInsContext
    )

{
    return 0;
}

/**********************************************************************

    caller:     owner of this object

    prototype:

        ULONG
        Thermal_temp_Rollback
            (
                ANSC_HANDLE                 hInsContext
            );

    description:

        This function is called to roll back the update whenever there's a
        validation found.

    argument:   ANSC_HANDLE                 hInsContext,
                The instance handle;

    return:     The status of the operation.

**********************************************************************/
ULONG
Thermal_temp_Rollback
    (
        ANSC_HANDLE                 hInsContext
    )
{
    return ANSC_STATUS_SUCCESS;
}

/**********************************************************************

    caller:     owner of this object

    prototype:
        BOOL
        Power_Supply_GetParamUlongValue
            (
                ANSC_HANDLE                 hInsContext,
                char*                       ParamName,
                ULONG*                      pInt
            );

    description:
        This function is called to retrieve ULONG parameter value;

    argument:   ANSC_HANDLE                 hInsContext,
                The instance handle;

                char*                       ParamName,
                The parameter name;

                ULONG*                      pInt
                The buffer of returned integer value;

    return:     TRUE if succeeded.

**********************************************************************/
BOOL
Power_Supply_GetParamUlongValue
    (
        ANSC_HANDLE                 hInsContext,
        char*                       ParamName,
        ULONG*                      pInt
    )
{

    if (!g_pBEManager || !g_pBEManager->pPowerSupplyInfo || !ParamName || !pInt)
    {
        return FALSE;
    }

    PPOWER_SUPPLY_INFO pMyObject = (PPOWER_SUPPLY_INFO) g_pBEManager->pPowerSupplyInfo;

    if( AnscEqualString(ParamName, "Power", TRUE))
    {
        *pInt = pMyObject->Power;
        return TRUE;
    }
    else if( AnscEqualString(ParamName, "Current", TRUE))
    {
        *pInt = pMyObject->Current;
        return TRUE;
    }

    return FALSE;
}

