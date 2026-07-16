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

#ifndef _THERMALMGR_UTLS_H_
#define _THERMALMGR_UTLS_H_
#include "thermal_manager_plugin_main_apis.h"

/* Print running configuration to logfile
 */
void thermalmgr_print_configuration_to_logfile(void);

/* Set fan to fastest speed
 */
void fan_speed_set_fast(void);

/* Set fan to mediumspeed
 */
void fan_speed_set_medium(void);

/* Set fan to slowest speed
 */
void fan_speed_set_slow(void);

/* Turn fan off
 */
void fan_speed_set_off(void);

/* Get fan speed
 */
int fan_speed_get(void);

/* Start fan timer running
 */
void fan_start_timer();

/* Stop fan timer running
 */
void fan_stop_timer();

/* Read current temperature
 */
UINT fan_read_current_temperature();

/* Read input current*/

INT read_input_current();

/* Read input power*/
INT read_input_power();

void getFanManagerConfig(PFAN_MANAGER_INFO  pFANManagerInfo);
void setFanManagerConfig(PFAN_MANAGER_INFO pFANManagerInfo);
int getThermalTempValue();

/*Initialize RBUS*/
ANSC_STATUS ThermalMgr_Rbus_Init();

/*Read wifi Operating Frequency Band*/
ANSC_STATUS read_RadioOperatingFrequencyBand(INT radioIndex, char *buf, size_t len);

/*Get number of radios*/
UINT get_numberofradios();

/* Read wifi temperature*/
INT read_wifi_temperature(INT radioIndex);

#endif /* _THERMALMGR_UTLS_H_ */
