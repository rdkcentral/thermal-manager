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
#include "thermal_manager_utils.h"
#include "thermal_manager_dbus_utils.h"
#include "thermal_manager_sm.h"
#include "platform_hal.h"
#ifdef INCLUDE_BREAKPAD
#include "breakpad_wrapper.h"
#endif

#define DEBUG_INI_NAME    "/etc/debug.ini"

extern char * pComponentName;
extern ANSC_HANDLE bus_handle;
extern char g_Subsystem[32];
extern PCOMPONENT_COMMON_THERMAL_MANAGER g_pComponentCommonThermalMgr;

THERMAL_CONFIG gpThermal_config;

static void thermalmgr_start ()
{
    CcspTraceInfo(("%s %d: ThermalManager Start\n", __FUNCTION__, __LINE__));
    FILE * fd = NULL;
    THERMAL_PLATFORM_CONFIG ThermalPlatformConfig;

    fd = fopen("/var/tmp/thermalmanager.pid", "w+");
    if ( !fd )
    {
        CcspTraceWarning(("Create /var/tmp/thermalmanager.pid error.\n"));
        return;
    }
    char cmd[BUFLEN_8] = {0};
    snprintf(cmd, sizeof(cmd), "%d", getpid());

    if (fputs(cmd, fd) == EOF)
    {
        CcspTraceWarning(("Failed to write PID to /var/tmp/thermalmanager.pid\n"));
        fclose(fd);
        return;
    }

    if (fclose(fd) == EOF)
    {
        CcspTraceWarning(("Failed to close PID file /var/tmp/thermalmanager.pid\n"));
        return;
    }

    if (SUCCESS != platform_hal_initThermal(&ThermalPlatformConfig))
    {
        CcspTraceError(("%s %d: Cannot get configuration. Exiting..\n", __FUNCTION__, __LINE__));
        return;
    }

    /* Currently, overwriting any configuration with default information
     * provided by the platform itself.
     */
    gpThermal_config.numberOfFans = ThermalPlatformConfig.FanCount;
    gpThermal_config.slowSpdThresh = ThermalPlatformConfig.SlowSpeedThresh;
    gpThermal_config.mediumSpdThresh = ThermalPlatformConfig.MediumSpeedThresh;
    gpThermal_config.fastSpdThresh= ThermalPlatformConfig.FastSpeedThresh;
    gpThermal_config.minFanOnTime = ThermalPlatformConfig.FanMinRunTime;
    gpThermal_config.monitoringDelay = ThermalPlatformConfig.MonitoringDelay;
    gpThermal_config.powerMonitoring = ThermalPlatformConfig.PowerMonitoring;
    gpThermal_config.logInterval = ThermalPlatformConfig.LogInterval;

    thermalmgr_print_configuration_to_logfile();

    if(thermalmgr_start_monitoring_thread() == ANSC_STATUS_FAILURE)
    {
       CcspTraceInfo(("%s %d - THERMAL Monitor_Thread initialisation Failed\n", __FUNCTION__, __LINE__));
    }
    CcspTraceInfo(("%s %d - THERMAL Monitor_Thread initialisation success\n", __FUNCTION__, __LINE__));

    if(thermalmgr_start_power_monitoring_thread() == ANSC_STATUS_FAILURE)
    {
       CcspTraceInfo(("%s %d - POWER Monitor_Thread initialisation Failed\n", __FUNCTION__, __LINE__));
    }
    CcspTraceInfo(("%s %d - POWER Monitor_Thread initialisation success\n", __FUNCTION__, __LINE__));
}

bool is_valid_subsys(const char* subsys) {

    if (!subsys || strlen(subsys) == 0 || strlen(subsys) >= sizeof(g_Subsystem))
    {
        return false;
    }

    for (size_t i = 0; subsys[i]; i++)
    {
        if (!isalnum(subsys[i]) && subsys[i] != '.' && subsys[i] != '-' && subsys[i] != '_')
        {
            return false;
        }
    }
    return true;
}

int main(int argc, char* argv[])
{

    int   cmdChar = 0;
    pComponentName = COMPONENT_NAME_THERMALMANAGER;

#ifdef FEATURE_SUPPORT_RDKLOG
    RDK_LOGGER_INIT();
#endif

    BOOL                bRunAsDaemon = TRUE;
    int                 idx = 0;


    for(idx = 1; idx < argc; idx++)
    {
        if((strcmp(argv[idx], "-subsys") == 0))
        {
            if((idx + 1) < argc)
            {
                if (is_valid_subsys(argv[idx+1]))
                {
                    strncpy(g_Subsystem, argv[idx+1], sizeof(g_Subsystem) - 1);
                }
                else
                {
                    CcspTraceError(("Invalid subsystem parameter\n"));
                    return FAILURE;
                }
            }
            else
            {
                CcspTraceError(("parameter after -subsys is missing"));
            }
        }
        else if ( strcmp(argv[idx], "-c") == 0 )
        {
            bRunAsDaemon = FALSE;
        }
    }

#if defined(_ANSC_WINDOWSNT)
    AnscStartupSocketWrapper(NULL);

    cmd_dispatch('e');

    RDKLogEnable = GetLogInfo(bus_handle,"eRT.","Device.LogAgent.X_RDKCENTRAL-COM_LoggerEnable");
    RDKLogLevel = (char)GetLogInfo(bus_handle,"eRT.","Device.LogAgent.X_RDKCENTRAL-COM_LogLevel");
    FANMANAGER_RDKLogEnable = GetLogInfo(bus_handle,"eRT.","Device.LogAgent.X_RDKCENTRAL-COM_LoggerEnable");
    FANMANAGER_RDKLogLevel = (char)GetLogInfo(bus_handle,"eRT.","Device.LogAgent.X_RDKCENTRAL-COM_LogLevel");

    while ( cmdChar != 'q' )
    {
        cmdChar = getchar();

        cmd_dispatch(cmdChar);
    }

#elif defined(_ANSC_LINUX)
    if ( bRunAsDaemon )
        daemonize();

    CcspTraceInfo(("\nAfter daemonize before signal\n"));

#ifdef INCLUDE_BREAKPAD
    breakpad_ExceptionHandler();
#else
    signal(SIGTERM, sig_handler);
    signal(SIGINT, sig_handler);
    /*signal(SIGCHLD, sig_handler);*/
    signal(SIGUSR1, sig_handler);
    signal(SIGUSR2, sig_handler);

    signal(SIGSEGV, sig_handler);
    signal(SIGBUS, sig_handler);
    signal(SIGKILL, sig_handler);
    signal(SIGFPE, sig_handler);
    signal(SIGILL, sig_handler);
    signal(SIGQUIT, sig_handler);
    signal(SIGHUP, sig_handler);
#endif

    cmd_dispatch('e');

    char *subSys = NULL;
#ifdef _COSA_SIM_
    subSys = "";        /* PC simu use empty string as subsystem */
#else
    subSys = NULL;      /* use default sub-system */
#endif

    int err;
    err = Cdm_Init(bus_handle, subSys, NULL, NULL, pComponentName);
    if (err != CCSP_SUCCESS)
    {
        fprintf(stderr, "Cdm_Init: %s\n", Cdm_StrError(err));
        exit(1);
    }

    if(ANSC_STATUS_FAILURE == ThermalMgr_Rbus_Init())
    {
       return ANSC_STATUS_FAILURE;
    }

    thermalmgr_start();

    if ( bRunAsDaemon )
    {
        while(1)
        {
            sleep(30);
        }
    }
    else
    {
        while ( cmdChar != 'q' )
        {
            cmdChar = getchar();

            cmd_dispatch(cmdChar);
        }
    }

#endif

    return SUCCESS;

}
