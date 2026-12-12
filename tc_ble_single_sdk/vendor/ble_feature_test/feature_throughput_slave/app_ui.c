/********************************************************************************************************
 * @file    app_ui.c
 *
 * @brief   This is the source file for BLE SDK
 *
 * @author  BLE GROUP
 * @date    06,2022
 *
 * @par     Copyright (c) 2022, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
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
#include "../feature_config.h"

#if (FEATURE_TEST_MODE == TEST_THROUGHPUT_SLAVE)


#include "tl_common.h"
#include "drivers.h"
#include "stack/ble/ble.h"
#include "application/keyboard/keyboard.h"
#include "application/usbstd/usbkeycode.h"
#include "application/usbstd/usbkeycode.h"

#include "app.h"
#include "app_att.h"
#include "app_ui.h"

extern u32	latest_user_event_tick;

extern u8 transmit_dir;
extern u8 phy_mode;
extern u8 last_transmit_dir;
extern u32 rec_count;
extern u32 time_begin;
extern u32 last_rec_count;
extern u32 pkt_count;
extern u32 conn_param_update_tick;
extern u8  pending_conn_param_phy;


_attribute_data_retention_	int 	key_not_released;
_attribute_data_retention_	u8 		key_type;
_attribute_data_retention_	static u32 keyScanTick = 0;


#define CONSUMER_KEY   	   		1
#define KEYBOARD_KEY   	   		2



/**
 * @brief		this function is used to process keyboard matrix status change.
 * @param[in]	none
 * @return      none
 */
void key_change_proc(void)
{

	latest_user_event_tick = clock_time();

	key_not_released = 1;
	u8 test[3] = {0xff,0xff,0x00};
	if (kb_event.cnt == 2)
	{

	}
	else if(kb_event.cnt == 1)
	{
		u8 key0 = kb_event.keycode[0];

		if(key0 >= CR_VOL_UP )  //volume up/down
		{
			if(key0 == CR_VOL_UP){  	//volume up
				test[2] = 0xe9;
				transmit_dir = Central_2_Peripheral;
				tlkapi_printf(APP_THROUGHPUT_LOG_EN, "Central-->Peripheral\r\n");
			}
			else if(key0 == CR_VOL_DN){ //volume down
				test[2] = 0xea;
				transmit_dir = Peripheral_2_Central;
				tlkapi_printf(APP_THROUGHPUT_LOG_EN, "Peripheral-->Central\r\n");
			}
			while (blc_gatt_pushHandleValueNotify (BLS_CONN_HANDLE,SPP_SERVER_TO_CLIENT_DP_H, (u8 *)&test, 3));
		}else{
			if(key0 == VK_1){
				phy_mode = PHY_MODE_1M;
				while (blc_ll_setPhy(BLS_CONN_HANDLE, PHY_TRX_PREFER, PHY_PREFER_1M, PHY_PREFER_1M, CODED_PHY_PREFER_NONE));
				conn_param_update_tick = clock_time() | 1;
				pending_conn_param_phy = PHY_MODE_1M;
				tlkapi_printf(APP_THROUGHPUT_LOG_EN, "Change to 1M PHY\r\n");
			}
			else if(key0 == VK_2){
				phy_mode = PHY_MODE_2M;
				while(blc_ll_setPhy(BLS_CONN_HANDLE, PHY_TRX_PREFER, PHY_PREFER_2M, PHY_PREFER_2M, CODED_PHY_PREFER_NONE));
				conn_param_update_tick = clock_time() | 1;
				pending_conn_param_phy = PHY_MODE_2M;
				tlkapi_printf(APP_THROUGHPUT_LOG_EN, "Change to 2M PHY\r\n");
			}
		}

		tlkapi_printf(APP_THROUGHPUT_LOG_EN, "-----test reset-----\r\n");
		if(transmit_dir == Central_2_Peripheral){
		    tlkapi_printf(APP_THROUGHPUT_LOG_EN, "send direction:");
		    tlkapi_printf(APP_THROUGHPUT_LOG_EN, "Central-->Peripheral\r\n");
		}else if(transmit_dir == Peripheral_2_Central){
		    tlkapi_printf(APP_THROUGHPUT_LOG_EN, "send direction:");
		    tlkapi_printf(APP_THROUGHPUT_LOG_EN, "Peripheral-->Central\r\n");
		}
		tlkapi_printf(APP_THROUGHPUT_LOG_EN, "PHY mode:");
		if(phy_mode == PHY_MODE_1M){
		    tlkapi_printf(APP_THROUGHPUT_LOG_EN, "1M\n");
		} else if (phy_mode == PHY_MODE_2M){
		    tlkapi_printf(APP_THROUGHPUT_LOG_EN, "2M\n");
		}
		tlkapi_printf(APP_THROUGHPUT_LOG_EN, "\n");
		last_transmit_dir = transmit_dir;
		time_begin = 0;
		rec_count = 0;
		last_rec_count = 0;
		pkt_count = 0;
	}
	else
	{
	}
}



/**
 * @brief      this function is used to detect if key pressed or released.
 * @param[in]  e - LinkLayer Event type
 * @param[in]  p - data pointer of event
 * @param[in]  n - data length of event
 * @return     none
 */
void proc_keyboard(u8 e, u8 *p, int n)
{
	if(clock_time_exceed(keyScanTick, 8000)){
		keyScanTick = clock_time();
	}
	else{
		return;
	}

	kb_event.keycode[0] = 0;
	int det_key = kb_scan_key (0, 1);

	if (det_key){
		key_change_proc();
	}
}


#endif  //end of (FEATURE_TEST_MODE == ...)
