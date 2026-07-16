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

// ipc headers
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pthread.h>
#include "ansc_status.h"
#include "thermal_manager.h"
#include "thermal_manager_sm.h"
#include "thermal_manager_utils.h"
#include "platform_hal.h"
#include "thermal_manager_global.h"
#include "thermal_manager_plugin_main_apis.h"

#ifdef ENABLE_FEATURE_TELEMETRY2_0
#include <telemetry_busmessage_sender.h>
#endif

#define DEFAULT_MONITORING_DELAY	(30)	// Monitoring delay default to 30 seconds
#define MAX_RADIOS 3
#define FREQ_BAND_SIZE 32

typedef enum 
{
    TEL_POWER,
    TEL_FAN_SPEED,
    TEL_CPU_TEMP,
    TEL_WIFI_TEMP,
}TEL_TYPE;

extern THERMAL_CONFIG gpThermal_config;
extern PBACKEND_MANAGER_OBJECT g_pBEManager;

static int inputCurrent , inputPower, noOfRadios =0, eco_enabled = -1;
static int fanTemp, fanSpeed, cpuTemp;
static int wifiTemperature[BUFLEN_4];
char **radioFreqBand;

static Fan_State_Ret_t fan_state_fan_initial(int temperature);
static Fan_State_Ret_t fan_state_fan_off(int temperature);
static Fan_State_Ret_t fan_state_fan_slow(int temperature);
static Fan_State_Ret_t fan_state_fan_medium(int temperature);
static Fan_State_Ret_t fan_state_fan_fast(int temperature);
static Fan_State_Ret_t fan_state_temp_monitoring(int temperature);
static ANSC_STATUS thermalmgr_set_telemetry(TEL_TYPE type);
static ANSC_STATUS thermalmgr_set_radio_telemetry(TEL_TYPE type, UINT radioIndex);

/* Initial Fan state; determine the starting position */
static Fan_State_Ret_t fan_state_initial(int temperature)
{
    Fan_State_t retState = fan_state_initial;

    if (0 < gpThermal_config.numberOfFans)
    {
        char *fanSwitchStr;

        if (temperature > gpThermal_config.fastSpdThresh)
        {
            fan_speed_set_fast();

            fanSwitchStr = "to fast speed";

            retState = fan_state_fan_fast;
        }
        else if (temperature > gpThermal_config.mediumSpdThresh)
        {
            fan_speed_set_medium();

            fanSwitchStr = "to medium speed";

            retState = fan_state_fan_medium;
        }
        else if (temperature > gpThermal_config.slowSpdThresh)
        {
            fan_speed_set_slow();

            fanSwitchStr = "to slow speed";

            retState = fan_state_fan_slow;
        }
        else
        {
            fan_speed_set_off();

            fanSwitchStr = "off";

            retState = fan_state_fan_off;
        }

        CcspTraceInfo(("Determine required initial state (fan count=%d) temp=%d switch fan %s\n",
            gpThermal_config.numberOfFans, temperature, fanSwitchStr));
    }
    else
    {
        CcspTraceInfo(("Initial Temperature monitoring state (fan count=%d) temp=%d\n",
            gpThermal_config.numberOfFans, temperature));

        retState = fan_state_temp_monitoring;
    }

    return (Fan_State_Ret_t)retState;
}

/* No fan present, just monitoring temperature */
static Fan_State_Ret_t fan_state_temp_monitoring(int temperature)
{
    /* Do nothing, just let the telemetry reporting do its thing */

    return (Fan_State_Ret_t)fan_state_temp_monitoring;
}

/* Fan off state; has temperature changed to trigger fan change */
static Fan_State_Ret_t fan_state_fan_off(int temperature)
{
    Fan_State_t retState = fan_state_fan_off;

    if (temperature > gpThermal_config.fastSpdThresh)
    {
        CcspTraceInfo(("Fan off temp=%d switch fan to fast speed\n", temperature));

        fan_speed_set_fast();

        retState = fan_state_fan_fast;
    }
    else if (temperature > gpThermal_config.mediumSpdThresh)
    {
        CcspTraceInfo(("Fan off temp=%d switch fan to medium speed\n", temperature));

        fan_speed_set_medium();

        retState = fan_state_fan_medium;
    }
    else
    {
	if (temperature > gpThermal_config.slowSpdThresh)
        {
            CcspTraceInfo(("Fan off temp=%d switch fan to slow speed\n", temperature));

            fan_speed_set_slow();

            retState = fan_state_fan_slow;
        }
    }

    return (Fan_State_Ret_t)retState;
}

static Fan_State_Ret_t fan_state_fan_slow(int temperature)
{
    Fan_State_t retState = fan_state_fan_slow;

    if (temperature > gpThermal_config.fastSpdThresh)
    {
        /* Temperature has risen to point where fast fan
         * is required, apply fast fan settings!
         */
        fan_stop_timer(); /* Stop any running timer */

        CcspTraceInfo(("Fan slow temp=%d switch fan to fast speed\n", temperature));

        fan_speed_set_fast();

        retState = fan_state_fan_fast;
    }
    else if (temperature > gpThermal_config.mediumSpdThresh)
    {
        /* Temperature has risen to point where medium
         * fan speed required.
         */
        fan_stop_timer(); /* Stop any running timer */

        CcspTraceInfo(("Fan slow temp=%d switch fan to medium speed\n", temperature));

        fan_speed_set_medium();

        retState = fan_state_fan_medium;
    }
    else
    {
        if (temperature >  gpThermal_config.slowSpdThresh)
        {
            fan_stop_timer(); /* Stop any running timer */
        }
        else if (0 == gpThermal_config.timerRunning)
        {
            /* Temperature has dropped, but keep the fan running
             * on slow speed for a little longer.
             */
            fan_start_timer();
        }
        else
        {
            double timeSpan = difftime(time(0), gpThermal_config.startTime);

            if (gpThermal_config.minFanOnTime < timeSpan)
            {
                fan_stop_timer();

                CcspTraceInfo(("Fan slow temp=%d switch fan off\n", temperature));

                fan_speed_set_off();

                retState = fan_state_fan_off;
            }
        }

        /* Re-assert slow fan speed, if still in this state */
        if (fan_state_fan_slow == retState)
        {
            fan_speed_set_slow();
        }
    }

    return (Fan_State_Ret_t)retState;
}

static Fan_State_Ret_t fan_state_fan_medium(int temperature)
{
    Fan_State_t retState = fan_state_fan_medium;

    if (temperature > gpThermal_config.fastSpdThresh)
    {
        /* Temperature has continued to increase,
         * increase the fan speed to fast to compensate.
         */
        fan_stop_timer(); /* Stop timer if it was running */

        CcspTraceInfo(("Fan medium temp=%d switch fan to fast speed\n", temperature));

        fan_speed_set_fast();

        retState = fan_state_fan_fast;
    }
    else
    {
        if (temperature > gpThermal_config.mediumSpdThresh)
        {
            /* Fan running at medium speed, but temperature is still
             * not low enough yet .... continue running the fan!
             */
            fan_stop_timer(); /* Stop any runnning timer */
        }
        else if (0 == gpThermal_config.timerRunning)
        {
            /* This the first check that has seen a reduced
             * temperature, start a timer going to allow the fan
             * to continue running for a little longer.
             */
            fan_start_timer();
        }
        else
        {
            double timeSpan = difftime(time(0), gpThermal_config.startTime);

            if (gpThermal_config.minFanOnTime < timeSpan)
            {
                fan_stop_timer(); /* Stop the running timter */

                if (temperature > gpThermal_config.slowSpdThresh)
                {
                    /* Fan has been running at medium speed for long enough,
                     * but temperature not low enough to turn off the fan
                     * completely, switch to low speed for now!
                     */
                    CcspTraceInfo(("Fan medium temp=%d switch fan to slow speed\n", temperature));

                    fan_speed_set_slow();

                    retState = fan_state_fan_slow;
                }
                else
                {
                    CcspTraceInfo(("Fan medium temp=%d switch fan off\n", temperature));

                    fan_speed_set_off();

                    retState = fan_state_fan_off;
                }
            }
        }

        /* Re-assert medium fan speed, if still in this state */
        if (fan_state_fan_medium == retState)
        {
            fan_speed_set_medium();
        }
    }

    return (Fan_State_Ret_t)retState;
}

static Fan_State_Ret_t fan_state_fan_fast(int temperature)
{
    Fan_State_t retState = fan_state_fan_fast;

    /* If the temperature has not dropped sufficiently
     * yet, then keep the fan running fast.
     */
    if (temperature > gpThermal_config.fastSpdThresh)
    {
        fan_stop_timer(); /* Stop the timer running if it was */
    }
    /* Device cooled down, but leave the fan running fast for
     * a little while longer.
     */
    else if (0 == gpThermal_config.timerRunning)
    {
        fan_start_timer();
    }
    /* Check to see if fan has been running fast for long enough?
     */
    else
    {
        double timeSpan = difftime(time(0), gpThermal_config.startTime);

        if (gpThermal_config.minFanOnTime < timeSpan)
        {
            fan_stop_timer(); /* Stop the running timer */

            /* Determine what speed fan we need now, depending on
             * the current temperature being reported.
             */
            if (temperature > gpThermal_config.mediumSpdThresh)
            {
                CcspTraceInfo(("Fan fast temp=%d switch fan to medium speed\n", temperature));

                fan_speed_set_medium();

                retState = fan_state_fan_medium;
            }
            else if (temperature > gpThermal_config.slowSpdThresh)
            {
                CcspTraceInfo(("Fan fast temp=%d switch fan to slow speed\n", temperature));

                fan_speed_set_slow();

                retState = fan_state_fan_slow;
            }
            else
            {
                CcspTraceInfo(("Fan fast temp=%d switch fan off\n", temperature));

                fan_speed_set_off();

                retState = fan_state_fan_off;
            }
        }
    }

    /* Re-assert fast fan speed, if still in this state */
    if (fan_state_fan_fast == retState)
    {
        fan_speed_set_fast();
    }

    return (Fan_State_Ret_t)retState;
}

ANSC_STATUS thermalmgr_set_telemetry(TEL_TYPE type)
{

    switch(type)
    {
        case TEL_POWER:
                        CcspTraceInfo(("CURRENT_MONITOR: INPUT_CURRENT %d mA\n", inputCurrent));
                        CcspTraceInfo(("POWER_MONITOR: INPUT_POWER %d mW\n", inputPower));
                        break;
        case TEL_CPU_TEMP:
                        CcspTraceInfo(("TEMPERATURE_MONITOR: cpu-temperature: %d\n", cpuTemp));
                        break;
        case TEL_FAN_SPEED:
                        CcspTraceInfo(("FAN_MONITOR: fan-speed: %d\n", fanSpeed));
                        break;

        default:
                break;

    }
    return ANSC_STATUS_SUCCESS;
}

ANSC_STATUS thermalmgr_set_radio_telemetry(TEL_TYPE type, UINT radioIndex)
{
    switch(type)
    {
        case TEL_WIFI_TEMP:
            if(wifiTemperature[radioIndex] != 0)
            {
                CcspTraceInfo(("TEMPERATURE_MONITOR:  wifi%s-temperature:%d \n", radioFreqBand[radioIndex], wifiTemperature[radioIndex]));
            }
            break;
        default:
            break;
    }

    return ANSC_STATUS_SUCCESS;
}
#define TEL_SET_TIMEOUT (900)	/* 900 seconds, or 15minutes*/

static void* thermal_monitoring_thread_func(void* arg)
{
    int monitoring_delay = (0 < gpThermal_config.monitoringDelay) ? gpThermal_config.monitoringDelay : DEFAULT_MONITORING_DELAY;
    time_t telStartTime = time(0);
    UINT index;

    Fan_State_t curState;

    /* This function should periodically request the temperature from the
     *  - SOC
     *  - WiFi Chips
     *  - Any other temperature capable chips
     *
     * and determine whether a fan speed change is required.
     */

    CcspTraceInfo(("Start temperature monitoring (delay = %d)\n", monitoring_delay));

    curState = fan_state_initial;

    while(1)
    {
        int new_monitoring_delay = (0 < gpThermal_config.monitoringDelay) ? gpThermal_config.monitoringDelay : DEFAULT_MONITORING_DELAY;

        if (new_monitoring_delay != monitoring_delay)
        {
            monitoring_delay = new_monitoring_delay;

            CcspTraceInfo(("Temperature monitoring changed (delay = %d)\n", monitoring_delay));
        }

        cpuTemp = fan_read_current_temperature();
        fanTemp = cpuTemp;
        if (access("/tmp/wifi_initialized", F_OK ) == 0)
        {
            if (noOfRadios == 0) {
                noOfRadios = get_numberofradios();
                if (noOfRadios > MAX_RADIOS)
                {
                   CcspTraceWarning(("Radio count %d exceeds max %d, limiting\n", noOfRadios, MAX_RADIOS));
                   noOfRadios = MAX_RADIOS;
                }
                if (noOfRadios < 0)
                {
                    CcspTraceWarning(("Invalid Radio count %d\n", noOfRadios));
                    noOfRadios = 0;
                }
                if(noOfRadios > 0)
                {
                    radioFreqBand = (char **)malloc(noOfRadios * sizeof(char*));
                    if(radioFreqBand !=NULL)
                    {
                        for (index = 0; index < noOfRadios; index++)
                        {
                            radioFreqBand[index] = (char *)malloc(FREQ_BAND_SIZE);
                            if(!radioFreqBand[index])
                            {
                                CcspTraceError(("Failed to allocate radioFreqBand[%d]\n",index)); 
                                for (UINT j = 0; j < index; j++)
                                {
                                    free(radioFreqBand[j]);
                                }
                                free(radioFreqBand);
                                radioFreqBand = NULL;
                                noOfRadios = 0;
                                break;
                            }
                            else
                            {
                                memset(radioFreqBand[index], '\0', FREQ_BAND_SIZE);
                            }
                        }
                    }
                    else
                    {
                        CcspTraceError(("Failed to allocate radioFreqBand\n"));
                        noOfRadios = 0;
                    }
                }
            }
            for(index = 0; index < noOfRadios; index++)
            {
                eco_enabled = get_ecomode_status(index);
                if(eco_enabled == 1)
                {
                    wifiTemperature[index] = 0;
                }
                // for all other cases, read the temp from driver
                else
                {
                    wifiTemperature[index] = read_wifi_temperature(index);
                    if(wifiTemperature[index] > fanTemp)
                    {
                        fanTemp = wifiTemperature[index];
                    }
                }
                if (radioFreqBand != NULL && radioFreqBand[index][0] == '\0')
                {
                    read_RadioOperatingFrequencyBand(index, radioFreqBand[index], FREQ_BAND_SIZE);
                }
            }
        }   
        else
        {
            noOfRadios = 0;
        }

        curState = (Fan_State_t) curState(fanTemp);

        /* The presumption being, that if no fans are present
         * the monitoring delay, set by the platform HAL,
         * will be set to the telemetry logging interval required.
         */
        int log_interval = (0 < gpThermal_config.logInterval) ? gpThermal_config.logInterval : TEL_SET_TIMEOUT;
        if ((0 == gpThermal_config.numberOfFans) || (log_interval < difftime(time(0), telStartTime)))
        {
            if (0 < gpThermal_config.powerMonitoring)
            {
                inputCurrent = read_input_current();

                inputPower = read_input_power();

                thermalmgr_set_telemetry(TEL_POWER);
            }
            if(cpuTemp != 0)
            {
                thermalmgr_set_telemetry(TEL_CPU_TEMP);
            }

            if (0 < gpThermal_config.numberOfFans)
            {
                fanSpeed = fan_speed_get();

                thermalmgr_set_telemetry(TEL_FAN_SPEED);
            }
            for(index = 0; index < noOfRadios; index++)
            {
                thermalmgr_set_radio_telemetry(TEL_WIFI_TEMP,index);
            }

            /* Re-start the telemetry time-out, now that we
             * have serviced this instance.
             * Note: That this is only relevant in the case
             * where there is at least one fan present.
             */
           telStartTime = time(0);
        }

        sleep(monitoring_delay);
    }

    CcspTraceInfo(("Monitoring thread exited\n"));

    return NULL;
}

ANSC_STATUS thermalmgr_start_monitoring_thread()
{
    pthread_t thermal_thread;
    int ret;

    CcspTraceInfo(("Starting thermal monitoring thread...\n"));

    ret = pthread_create(&thermal_thread, NULL, thermal_monitoring_thread_func, NULL);
    if (ret != 0)
    {
        CcspTraceError(("Failed to create thermal monitoring thread: %d\n", ret));
        return ANSC_STATUS_FAILURE;
    }

    pthread_detach(thermal_thread);

    CcspTraceInfo(("Thermal monitoring thread created successfully\n"));

    return ANSC_STATUS_SUCCESS;
}

/* Power Monitoring Thread - Samples every minute, averages over 15 minutes */
#define POWER_SAMPLE_INTERVAL_SEC    60     // Sample every 1 minute
#define POWER_SAMPLE_COUNT           15     // 15 samples = 15 minutes

static void* power_monitoring_thread_func(void* arg)
{
    UINT powerSamples[POWER_SAMPLE_COUNT];
    UINT currentSamples[POWER_SAMPLE_COUNT];
    UINT sampleIndex = 0;
    ULONG avgPower = 0;
    ULONG avgCurrent = 0;
    UINT i;
    char avgPwr[32] = {0};
    char avgCur[32] = {0};

    CcspTraceInfo(("Power monitoring thread started - sampling every %d seconds\n", POWER_SAMPLE_INTERVAL_SEC));

    // Initialize sample arrays
    memset(powerSamples, 0, sizeof(powerSamples));
    memset(currentSamples, 0, sizeof(currentSamples));

    while(1)
    {
        // Check if power monitoring is enabled
        if (0 < gpThermal_config.powerMonitoring)
        {
            INT currentPower = read_input_power();
            INT currentCurrent = read_input_current();

            if(sampleIndex < POWER_SAMPLE_COUNT)
            {
                powerSamples[sampleIndex] = (currentPower >= 0) ? (UINT)currentPower : 0;
                currentSamples[sampleIndex] = (currentCurrent >= 0) ? (UINT)currentCurrent : 0; 
            }

            sampleIndex++;

            if (sampleIndex >= POWER_SAMPLE_COUNT)
            {
                ULONG powerSum = 0;
                ULONG currentSum = 0;

                for (i = 0; i < POWER_SAMPLE_COUNT; i++)
                {
                    powerSum += powerSamples[i];
                    currentSum += currentSamples[i];
                }

                avgPower = powerSum / POWER_SAMPLE_COUNT;
                avgCurrent = currentSum / POWER_SAMPLE_COUNT;

                if (g_pBEManager && g_pBEManager->pPowerSupplyInfo)
                {
                    g_pBEManager->pPowerSupplyInfo->Power = avgPower;
                    g_pBEManager->pPowerSupplyInfo->Current = avgCurrent;

                    snprintf(avgPwr, sizeof(avgPwr), "%lu mW", avgPower);
                    snprintf(avgCur, sizeof(avgCur), "%lu mA", avgCurrent);
#ifdef ENABLE_FEATURE_TELEMETRY2_0
                    t2_event_s("SYS_INFO_AvgPwr_split", avgPwr);
                    t2_event_s("SYS_INFO_AvgCurr_split", avgCur);
#endif
                    CcspTraceInfo(("AVERAGE_POWER: %s\n",avgPwr));
                    CcspTraceInfo(("AVERAGE_CURRENT: %s\n",avgCur));
                }
                else
                {
                    CcspTraceError(("POWER_MONITOR: Failed to update DML - g_pBEManager not initialized\n"));
                }

                sampleIndex = 0;
            }
        }
        else
        {
            CcspTraceInfo(("POWER_MONITOR: Power monitoring disabled\n"));
            break;
        }

        sleep(POWER_SAMPLE_INTERVAL_SEC);
    }

    CcspTraceInfo(("Power monitoring thread exited\n"));
    return NULL;
}

ANSC_STATUS thermalmgr_start_power_monitoring_thread()
{
    pthread_t power_thread;
    int ret;

    CcspTraceInfo(("Starting power monitoring thread...\n"));

    ret = pthread_create(&power_thread, NULL, power_monitoring_thread_func, NULL);
    if (ret != 0)
    {
        CcspTraceError(("Failed to create power monitoring thread: %d\n", ret));
        return ANSC_STATUS_FAILURE;
    }

    pthread_detach(power_thread);

    CcspTraceInfo(("Power monitoring thread created successfully\n"));

    return ANSC_STATUS_SUCCESS;
}

