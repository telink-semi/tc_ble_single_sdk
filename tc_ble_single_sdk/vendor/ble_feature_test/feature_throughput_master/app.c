/********************************************************************************************************
 * @file    app.c
 *
 * @brief   This is the source file for BLE SDK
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
#include "../feature_config.h"

#if (FEATURE_TEST_MODE == TEST_THROUGHPUT_MASTER)

#include "tl_common.h"
#include "drivers.h"
#include "stack/ble/ble.h"

#include "app.h"
#include "blm_host.h"
#include "app_ui.h"


/* if user set ACL_CONN_MAX_RX_OCTETS in app_config.h, then RX_FIFO_SIZE will auto calculated in vendor/common/app_buffer.h
 * otherwise, user should define it here */

#define RX_FIFO_NUM						32	//user set value

/* if user set ACL_CONN_MAX_TX_OCTETS in app_config.h, then TX_FIFO_SIZE will auto calculated in vendor/common/app_buffer.h
 * otherwise, user should define it here */

#define TX_FIFO_NUM						32	//user set value


MYFIFO_INIT(blt_rxfifo, RX_FIFO_SIZE, RX_FIFO_NUM);
MYFIFO_INIT(blt_txfifo, TX_FIFO_SIZE, TX_FIFO_NUM);


u32 led_toggle_tick = 0;
u32 start_time = 0;
u32 rec_pkt_cnt = 0;
u32 last_rec_pkt_cnt = 0;
u32 send_data_cnt = 0;
u16 payload_length = 0;

#define TEST_DATA_LEN_MAX	244
#if (BLE_HOST_SMP_ENABLE)
	#define TEST_DATA_LEN_1M	232
	#define TEST_DATA_LEN_2M	239
#else
	#define TEST_DATA_LEN_1M	236
	#define TEST_DATA_LEN_2M	243
#endif
u8	app_test_data[TEST_DATA_LEN_MAX] = {0x00,0x00,0x00,0x00,0x03,0x04,0x05,0x06,0x07,0x08,
						             0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,0x11,0x11,0x11};


extern u32 device_connection_tick;



/**
 * @brief		user initialization
 * @param[in]	none
 * @return      none
 */
void user_init(void)
{
	//random number generator must be initiated here( in the beginning of user_init_nromal)
	//when deepSleep retention wakeUp, no need initialize again
#if(MCU_CORE_TYPE == MCU_CORE_825x || MCU_CORE_TYPE == MCU_CORE_827x)
	random_generator_init();  //this is must
#endif

	//	debug init
	#if(UART_PRINT_DEBUG_ENABLE || USB_PRINT_DEBUG_ENABLE)
		tlkapi_debug_init();
		blc_debug_enableStackLog(STK_LOG_DISABLE);
	#endif

	blc_readFlashSize_autoConfigCustomFlashSector();

	pm_update_status_info(1);
	/* attention that this function must be called after "blc_readFlashSize_autoConfigCustomFlashSector" and "pm_update_status_info" !!!*/
	blc_app_loadCustomizedParameters_normal();


///////////// BLE stack Initialization ////////////////
	u8  mac_public[6];
	u8  mac_random_static[6];
	//for 512K Flash, flash_sector_mac_address equals to 0x76000
	//for 1M  Flash, flash_sector_mac_address equals to 0xFF000
	blc_initMacAddress(flash_sector_mac_address, mac_public, mac_random_static);
	tlkapi_send_string_data(APP_LOG_EN,"[APP][INI]Public Address", mac_public, 6);


	////// Controller Initialization  //////////
	blc_ll_initBasicMCU();
	blc_ll_initStandby_module(mac_public);				//mandatory
	blc_ll_initScanning_module(mac_public); 			//scan module: 		 mandatory for BLE master,
	blc_ll_initInitiating_module();						//initiate module: 	 mandatory for BLE master,
	blc_ll_initConnection_module();						//connection module  mandatory for BLE slave/master
	blc_ll_initMasterRoleSingleConn_module();			//master module: 	 mandatory for BLE master,
	blc_ll_initChannelSelectionAlgorithm_2_feature();
	blc_ll_init2MPhyCodedPhy_feature();					//mandatory for 2M/Coded PHY

	rf_set_power_level_index (RF_POWER_P3dBm);


	////// Host Initialization  //////////
	blc_gap_central_init();										//gap initialization
	blc_l2cap_register_handler (app_l2cap_handler);    			//l2cap initialization
	blc_hci_registerControllerEventHandler(controller_event_callback); //controller hci event to host all processed in this func

	//ATT initialization
	blc_att_setRxMtuSize(MTU_SIZE_SETTING); //set MTU size, default MTU is 23 if not call this API

	#if (MTU_SIZE_SETTING > ATT_MTU_MAX_SDK_DFT_BUF)
		blc_l2cap_initMtuBuffer(app_l2cap_rx_fifo, ACL_L2CAP_BUFF_SIZE, app_l2cap_tx_fifo, ACL_L2CAP_BUFF_SIZE);
	#endif

	//bluetooth event
	blc_hci_setEventMask_cmd (HCI_EVT_MASK_DISCONNECTION_COMPLETE | HCI_EVT_MASK_ENCRYPTION_CHANGE);

	//bluetooth low energy(LE) event
	blc_hci_le_setEventMask_cmd(		HCI_LE_EVT_MASK_CONNECTION_COMPLETE 		\
									|	HCI_LE_EVT_MASK_ADVERTISING_REPORT 			\
									|   HCI_LE_EVT_MASK_CONNECTION_UPDATE_COMPLETE  \
									|	HCI_LE_EVT_MASK_PHY_UPDATE_COMPLETE			\
									|	HCI_LE_EVT_MASK_DATA_LENGTH_CHANGE			\
									|   HCI_LE_EVT_MASK_CONNECTION_ESTABLISH );         //connection establish: telink private event



	#if (BLE_HOST_SMP_ENABLE)
		blm_smp_configPairingSecurityInfoStorageAddr(flash_sector_master_pairing);
		blm_smp_registerSmpFinishCb(app_host_smp_finish);

		blc_smp_central_init();

		//SMP trigger by master
		blm_host_smp_setSecurityTrigger(MASTER_TRIGGER_SMP_FIRST_PAIRING | MASTER_TRIGGER_SMP_AUTO_CONNECT);
	#else
		blc_smp_setSecurityLevel(No_Security);
	#endif


	/* set scan parameter and scan enable */
	blc_ll_setScanParameter(SCAN_TYPE_PASSIVE, SCAN_INTERVAL_100MS, SCAN_INTERVAL_100MS,	\
							OWN_ADDRESS_PUBLIC, SCAN_FP_ALLOW_ADV_ANY);
	blc_ll_setScanEnable (BLC_SCAN_ENABLE, DUP_FILTER_DISABLE);

	/* Check if any Stack(Controller & Host) Initialization error after all BLE initialization done.
	 * attention that code will stuck in "while(1)" if any error detected in initialization, user need find what error happens and then fix it */
	blc_app_checkControllerHostInitialization();

	blc_ll_throughput_init();

	tlkapi_printf(APP_LOG_EN, "[APP][INI] BLE feature throughput master init \n");
	led_toggle_tick = clock_time();
}



extern u8 test_mode_update_flag;
extern u8 transmit_dir;
extern u8 phy_mode;

void feature_md_test_mainloop(void)
{
	if (test_mode_update_flag == 1 && clock_time_exceed(start_time, 400*1000)){
		start_time = clock_time() | 1;
		last_rec_pkt_cnt = rec_pkt_cnt;
		test_mode_update_flag = 0;
		last_rec_pkt_cnt = 0;
		rec_pkt_cnt = 0;
	}

	if (start_time && clock_time_exceed(start_time, 1000*1000*10) && (transmit_dir == Peripheral_2_Central))
	{
		u32 throughput = 0;
		throughput = payload_length * (rec_pkt_cnt - last_rec_pkt_cnt) / 10;
		last_rec_pkt_cnt = rec_pkt_cnt;
		if(throughput < 1400000){
			u8 r = irq_disable();
			tlkapi_printf(APP_THROUGHPUT_LOG_EN, "%d Bytes/s\r\n", throughput);
			irq_restore(r);
		}
		start_time = clock_time() | 1;
	}

	if(blc_ll_getCurrentState() == BLS_LINK_STATE_CONN && (transmit_dir == Central_2_Peripheral))
	{
		u16 cur_test_data_len = (phy_mode == PHY_MODE_2M) ? TEST_DATA_LEN_2M : TEST_DATA_LEN_1M;
		while(BLE_SUCCESS == blc_gatt_pushWriteCommand(cur_conn_device.conn_handle, SPP_HANDLE_DATA_C2S, app_test_data, cur_test_data_len)){
			send_data_cnt++;
			app_test_data[0] = send_data_cnt & 0x00ff;
			app_test_data[1] = (send_data_cnt >> 8) & 0x00ff;
			app_test_data[2] = (send_data_cnt >> 16) & 0x00ff;
			app_test_data[3] = (send_data_cnt >> 24) & 0x00ff;
		}
	}
}

void feature_mdle_test_mainloop(void)
{
	if(device_connection_tick && clock_time_exceed(device_connection_tick, 500000)){
		device_connection_tick = 0;
		mtuExchange_check_tick = clock_time() | 1;

		if(!mtuExchange_started_flg){
			tlkapi_printf(APP_THROUGHPUT_LOG_EN, "After conn 500ms, if not receive S's MTU exchange pkt, M send MTU exchange req to S.\n");
			blc_att_requestMtuSizeExchange(cur_conn_device.conn_handle, MTU_SIZE_SETTING);
		}
	}

	if(mtuExchange_check_tick && clock_time_exceed(mtuExchange_check_tick, 500000)){
		mtuExchange_check_tick = 0;

		if(!dle_started_flg){
			tlkapi_printf(APP_THROUGHPUT_LOG_EN, "Master initiated the DLE.\n");
			blc_ll_exchangeDataLength(LL_LENGTH_REQ, ACL_CONN_MAX_TX_OCTETS);
		}
	}
}

/**
 * @brief		host pair or upair proc in main loop
 * @param[in]	none
 * @return      none
 */
_attribute_ram_code_
void host_pair_unpair_proc(void)
{

	//terminate and unpair proc
	static int master_disconnect_flag;
	if(central_unpair_enable){
		if(!master_disconnect_flag && blc_ll_getCurrentState() == BLS_LINK_STATE_CONN){
			if( blm_ll_disconnect(cur_conn_device.conn_handle, HCI_ERR_REMOTE_USER_TERM_CONN) == BLE_SUCCESS){
				master_disconnect_flag = 1;
				central_unpair_enable = 0;

				#if (BLE_HOST_SMP_ENABLE)
					tbl_bond_slave_unpair_proc(cur_conn_device.mac_adrType, cur_conn_device.mac_addr); //by telink stack host smp
				#endif
			}
		}
	}
	if(master_disconnect_flag && blc_ll_getCurrentState() != BLS_LINK_STATE_CONN){
		master_disconnect_flag = 0;
	}
}








/**
 * @brief     BLE main idle loop
 * @param[in]  none.
 * @return     none.
 */
int main_idle_loop (void)
{


	////////////////////////////////////// BLE entry /////////////////////////////////
	blt_sdk_main_loop();

	////////////////////////////////////// UI entry /////////////////////////////////
	host_pair_unpair_proc();

	feature_md_test_mainloop();

	feature_mdle_test_mainloop();

	#if (UI_KEYBOARD_ENABLE)
		proc_keyboard(0, 0, 0);
	#endif

	if(host_update_conn_param_req){
		host_update_conn_proc();
	}

	return 0;
}





/**
 * @brief     BLE main loop
 * @param[in]  none.
 * @return     none.
 */
void main_loop(void)
{
	main_idle_loop ();

	if(clock_time_exceed(led_toggle_tick, 500*1000)){
		led_toggle_tick = clock_time();
		gpio_toggle(GPIO_LED_BLUE);
	}
}




#endif  //end of (FEATURE_TEST_MODE == ...)
