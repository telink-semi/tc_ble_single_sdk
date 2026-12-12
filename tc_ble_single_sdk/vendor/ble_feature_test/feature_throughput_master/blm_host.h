/********************************************************************************************************
 * @file    blm_host.h
 *
 * @brief   This is the header file for BLE SDK
 *
 * @author  BLE GROUP
 * @date    06,2020
 *
 * @par     Copyright (c) 2020, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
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
#ifndef APP_HOST_H_
#define APP_HOST_H_

#include "../feature_config.h"

#if (FEATURE_TEST_MODE == TEST_THROUGHPUT_MASTER)


/* transmit direction: indicates the data flow direction between Central and Peripheral */
typedef enum {
    Central_2_Peripheral  = 0,   // Central (master) sends, Peripheral (slave) receives
    Peripheral_2_Central  = 1,   // Peripheral (slave) sends, Central (master) receives
    TRANSMIT_DIR_IDLE     = 0xff,// not initialized / idle
} transmit_dir_e;


/* PHY mode: indicates the current BLE PHY in use */
typedef enum {
    PHY_MODE_NONE = 0,   // none / idle 
    PHY_MODE_1M = 1,   // 1 Mbps PHY
    PHY_MODE_2M = 2,   // 2 Mbps PHY
} phy_mode_e;


int controller_event_callback (u32 h, u8 *p, int n);
int app_l2cap_handler (u16 conn_handle, u8 *raw_pkt);
int app_host_smp_finish (void);
void host_update_conn_proc(void);
void feature_mdle_test_mainloop(void);


extern u32 host_update_conn_param_req;
extern int central_smp_pending;

extern int central_pairing_enable;
extern int central_unpair_enable;

extern u8 transmit_dir;
extern u8 phy_mode;
extern u8 test_mode_update_flag;
extern u8 mtuExchange_started_flg;
extern u8 dle_started_flg;
extern u32 mtuExchange_check_tick;
extern u32 device_connection_tick;


#endif  //end of (FEATURE_TEST_MODE == ...)

#endif /* APP_HOST_H_ */


