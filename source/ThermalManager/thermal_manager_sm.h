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

#include "thermal_manager.h"
#include "thermal_manager_global.h"

#ifndef _THERMALMGR_SM_H_
#define _THERMALMGR_SM_H_

typedef void (*Fan_State_Ret_t)(int);
typedef Fan_State_Ret_t (*Fan_State_t)(int);
ANSC_STATUS thermalmgr_start_monitoring_thread();
ANSC_STATUS thermalmgr_start_power_monitoring_thread();
#endif /* _THERMALMGR_SM_H_ */
