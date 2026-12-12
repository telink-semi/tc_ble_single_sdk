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

#if (FEATURE_TEST_MODE == TEST_THROUGHPUT_SLAVE)


#include "tl_common.h"
#include "drivers.h"
#include "stack/ble/ble.h"

#include "app_config.h"
#include "app.h"
#include "app_ui.h"
#include "app_att.h"


#define		MY_RF_POWER_INDEX					RF_POWER_P3dBm


/**
 * @brief      LinkLayer RX & TX FIFO configuration
 */
#define RX_FIFO_NUM		32
#define TX_FIFO_NUM		32


_attribute_data_retention_  u8 		 	blt_rxfifo_b[RX_FIFO_SIZE * RX_FIFO_NUM] = {0};
_attribute_data_retention_	my_fifo_t	blt_rxfifo = {
												RX_FIFO_SIZE,
												RX_FIFO_NUM,
												0,
												0,
												blt_rxfifo_b,};


_attribute_data_retention_  u8 		 	blt_txfifo_b[TX_FIFO_SIZE * TX_FIFO_NUM] = {0};
_attribute_data_retention_	my_fifo_t	blt_txfifo = {
												TX_FIFO_SIZE,
												TX_FIFO_NUM,
												0,
												0,
												blt_txfifo_b,};



/**
 * @brief	BLE Advertising data
 */
const u8	tbl_advData[] = {
	 0x08, DT_COMPLETE_LOCAL_NAME, 'f', 'e', 'a', 't', 'u', 'r', 'e',
	 0x02, DT_FLAGS, 0x05, 							// BLE limited discoverable mode and BR/EDR not supported
	 0x05, DT_INCOMPLETE_LIST_16BIT_SERVICE_UUID, 0x12, 0x18, 0x0F, 0x18,		// incomplete list of service class UUIDs (0x1812, 0x180F)
};

/**
 * @brief	BLE Scan Response Packet data
 */
const u8	tbl_scanRsp [] = {
	 0x08, DT_COMPLETE_LOCAL_NAME, 'f', 'e', 'a', 't', 'u', 'r', 'e',
};


#define TEST_DATA_LEN_MAX	244
#if (BLE_APP_SECURITY_ENABLE)
	#define TEST_DATA_LEN_1M	232
	#define TEST_DATA_LEN_2M	239
#else
	#define TEST_DATA_LEN_1M	236
	#define TEST_DATA_LEN_2M	243
#endif

_attribute_data_retention_	int device_in_connection_state;

_attribute_data_retention_	u32 advertise_begin_tick;

_attribute_data_retention_	u32	latest_user_event_tick;

_attribute_data_retention_	u32 device_connection_tick;

_attribute_data_retention_  int write_data_test_tick;

_attribute_data_retention_  u8  app_test_data[TEST_DATA_LEN_MAX]={0x00,0x00,0x00,0x00,0x03,0x04,0x05,0x06,0x07,0x08,
															  0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,0x11,0x11,0x11};

_attribute_data_retention_  u8 enc_done_flag;

_attribute_data_retention_ 	int  mtuExchange_started_flg = 0;

_attribute_data_retention_  u32 mtuExchange_check_tick = 0;

_attribute_data_retention_  u8 dle_started_flg;

_attribute_data_retention_  u8 transmit_dir = TRANSMIT_DIR_IDLE;

_attribute_data_retention_  u8 phy_mode = PHY_MODE_1M;

_attribute_data_retention_  u8 last_transmit_dir = Peripheral_2_Central;

_attribute_data_retention_  u32 pkt_count = 0x00;

u32 rec_count = 0;
u32 last_rec_count = 0;
u32 time_begin = 0;
u16 payload_length = 0;
u32 led_toggle_tick = 0;
u32 conn_param_update_tick = 0;
u8  pending_conn_param_phy = PHY_MODE_NONE;

/**
 * @brief      callback function of LinkLayer Event "BLT_EV_FLAG_SUSPEND_ENTER"
 * @param[in]  e - LinkLayer Event type
 * @param[in]  p - data pointer of event
 * @param[in]  n - data length of event
 * @return     none
 */
void  task_sleep_enter (u8 e, u8 *p, int n)
{
	(void)e;(void)p;(void)n;
	if( blc_ll_getCurrentState() == BLS_LINK_STATE_CONN && ((u32)(bls_pm_getSystemWakeupTick() - clock_time())) > 80 * SYSTEM_TIMER_TICK_1MS){  //suspend time > 30ms.add gpio wakeup
		bls_pm_setWakeupSource(PM_WAKEUP_PAD);  //gpio pad wakeup suspend/deepsleep
	}
}


/**
 * @brief      callback function of LinkLayer Event "BLT_EV_FLAG_CONNECT"
 * @param[in]  e - LinkLayer Event type
 * @param[in]  p - data pointer of event
 * @param[in]  n - data length of event
 * @return     none
 */
void	task_connect (u8 e, u8 *p, int n)
{
	(void)e;(void)p;(void)n;
	tlk_contr_evt_connect_t *pConnEvt = (tlk_contr_evt_connect_t *)p;
	tlkapi_send_string_data(APP_CONTR_EVENT_LOG_EN, "[APP][EVT] connect, intA & advA:", pConnEvt->initA, 12);

	bls_l2cap_requestConnParamUpdate (CONN_INTERVAL_12P5MS, CONN_INTERVAL_12P5MS, 0, CONN_TIMEOUT_10S);

	latest_user_event_tick = clock_time();

	device_in_connection_state = 1;

	device_connection_tick = clock_time() | 1;

	enc_done_flag = 0;

	#if (UI_LED_ENABLE)
		gpio_write(GPIO_LED_RED, LED_ON_LEVEL);  //red led on
	#endif
}



/**
 * @brief      callback function of LinkLayer Event "BLT_EV_FLAG_TERMINATE"
 * @param[in]  e - LinkLayer Event type
 * @param[in]  p - data pointer of event
 * @param[in]  n - data length of event
 * @return     none
 */
void 	task_terminate(u8 e, u8 *p, int n) //*p is terminate reason
{
	(void)e;(void)n;
	tlk_contr_evt_terminate_t *pEvt = (tlk_contr_evt_terminate_t *)p;

	device_in_connection_state = 0;

	device_connection_tick = 0;

	write_data_test_tick = 0;

	mtuExchange_started_flg = 0;

	mtuExchange_check_tick = 0;

	dle_started_flg = 0;

	if(pEvt->terminate_reason == HCI_ERR_CONN_TIMEOUT){

	}
	else if(pEvt->terminate_reason == HCI_ERR_REMOTE_USER_TERM_CONN){

	}
	else if(pEvt->terminate_reason == HCI_ERR_CONN_TERM_MIC_FAILURE){

	}
	else{

	}

	time_begin = 0;
	rec_count = 0;
	last_rec_count = 0;
	pkt_count = 0;

	tlkapi_printf(APP_LOG_EN, "[APP][EVT] disconnect, reason 0x%x\n", pEvt->terminate_reason);
	#if (UI_LED_ENABLE)
		gpio_write(GPIO_LED_RED, !LED_ON_LEVEL);  //red led off
	#endif

	advertise_begin_tick = clock_time();
}


void att_writeHandler(void *p){

	rf_packet_att_data_t *req = (rf_packet_att_data_t *)p;
	payload_length = req->l2cap-3;
	rec_count = req->dat[0] | (req->dat[1]<<8) | (req->dat[2]<<16) | (req->dat[3]<<24);
	extern u8 phy_update_flag;
	if (phy_update_flag == 1 && clock_time_exceed(time_begin, 200*1000*SYSTEM_TIMER_TICK_1US)) {
		time_begin = clock_time()|1;
		last_rec_count = rec_count;
		phy_update_flag = 0;
	}
	if(time_begin == 0){
		time_begin = clock_time()|1;
	}
}


/**
 * @brief      callback function of LinkLayer Event "BLT_EV_FLAG_SUSPEND_EXIT"
 * @param[in]  e - LinkLayer Event type
 * @param[in]  p - data pointer of event
 * @param[in]  n - data length of event
 * @return     none
 */
_attribute_ram_code_ void	task_suspend_exit (u8 e, u8 *p, int n)
{
	(void)e;(void)p;(void)n;
	rf_set_power_level_index (MY_RF_POWER_INDEX);
}


u8 phy_update_flag=0;
void callback_phy_update_complete_event(u8 e,u8 *p, int n)
{
	static last_phy_mode = PHY_MODE_1M;
	if (last_phy_mode != phy_mode){

	    tlkapi_printf(APP_THROUGHPUT_LOG_EN, "RF mode:");
		if (phy_mode == PHY_MODE_1M){
		    tlkapi_printf(APP_THROUGHPUT_LOG_EN, "Phy mode has changed to 1M\n");
		} else if (phy_mode == PHY_MODE_2M){
		    tlkapi_printf(APP_THROUGHPUT_LOG_EN, "Phy mode has changed to 2M\n");
		}
		tlkapi_printf(APP_THROUGHPUT_LOG_EN, "\n");
		phy_update_flag = 1;

		time_begin = clock_time()|1;
		rec_count = 0;
		last_rec_count = 0;
		pkt_count = 0;
	}
	else{
		if (phy_mode == PHY_MODE_1M){
		    tlkapi_printf(APP_THROUGHPUT_LOG_EN, "Phy mode has been 1M mode\n");
		} else if (phy_mode == PHY_MODE_2M){
		    tlkapi_printf(APP_THROUGHPUT_LOG_EN, "Phy mode has been 2M mode\n");
		}
	}
}


/**
 * @brief      callback function of Host Event
 * @param[in]  h - Host Event type
 * @param[in]  para - data pointer of event
 * @param[in]  n - data length of event
 * @return     0
 */
int app_host_event_callback (u32 h, u8 *para, int n)
{

	u8 event = h & 0xFF;

	switch(event)
	{
		case GAP_EVT_SMP_PAIRING_BEGIN:
		{
			gap_smp_pairingBeginEvt_t *pEvt = (gap_smp_pairingBeginEvt_t *)para;
			tlkapi_send_string_data(APP_SMP_LOG_EN, "[APP][SMP] paring begin:", pEvt, sizeof(gap_smp_pairingBeginEvt_t));
		}
		break;

		case GAP_EVT_SMP_PAIRING_SUCCESS:
		{
			gap_smp_pairingSuccessEvt_t *pEvt = (gap_smp_pairingSuccessEvt_t *)para;
			tlkapi_send_string_data(APP_SMP_LOG_EN, "[APP][SMP] paring success:", pEvt, sizeof(gap_smp_pairingSuccessEvt_t));
		}
		break;

		case GAP_EVT_SMP_PAIRING_FAIL:
		{
			gap_smp_pairingFailEvt_t *pEvt = (gap_smp_pairingFailEvt_t *)para;
			tlkapi_send_string_data(APP_SMP_LOG_EN, "[APP][SMP] paring fail:", pEvt, sizeof(gap_smp_pairingFailEvt_t));
		}
		break;

		case GAP_EVT_SMP_CONN_ENCRYPTION_DONE:
		{
			gap_smp_connEncDoneEvt_t *pEvt = (gap_smp_connEncDoneEvt_t *)para;
			tlkapi_send_string_data(APP_SMP_LOG_EN, "[APP][SMP] encryption done:", pEvt, sizeof(gap_smp_connEncDoneEvt_t));
			enc_done_flag = 1;
		}
		break;

		case GAP_EVT_SMP_SECURITY_PROCESS_DONE:
		{
		}
		break;


		case GAP_EVT_SMP_TK_DISPLAY:
		{
		}
		break;

		case GAP_EVT_SMP_TK_REQUEST_PASSKEY:
		{
		}
		break;

		case GAP_EVT_SMP_TK_REQUEST_OOB:
		{
		}
		break;

		case GAP_EVT_SMP_TK_NUMERIC_COMPARE:
		{
		}
		break;

		case GAP_EVT_ATT_EXCHANGE_MTU:
		{
			gap_gatt_mtuSizeExchangeEvt_t *pEvt = (gap_gatt_mtuSizeExchangeEvt_t *)para;
			tlkapi_send_string_data(APP_HOST_EVENT_LOG_EN, "[APP][MTU] mtu exchange", pEvt, sizeof(gap_gatt_mtuSizeExchangeEvt_t));
			mtuExchange_started_flg = 1;   //set MTU size exchange flag here
		}
		break;

		case GAP_EVT_GATT_HANDLE_VALUE_CONFIRM:
		{
		}
		break;


		default:
		break;
	}

	return 0;
}




/**
 * @brief      power management code for application
 * @param	   none
 * @return     none
 */
void blt_pm_proc(void)
{

#if(BLE_APP_PM_ENABLE)
	if(blc_ll_getCurrentState() == BLS_LINK_STATE_IDLE){
	}
	else{
		#if (PM_DEEPSLEEP_RETENTION_ENABLE)
			bls_pm_setSuspendMask (SUSPEND_ADV | DEEPSLEEP_RETENTION_ADV | SUSPEND_CONN | DEEPSLEEP_RETENTION_CONN);
		#else
			bls_pm_setSuspendMask (SUSPEND_ADV | SUSPEND_CONN);
		#endif


		#if (UI_KEYBOARD_ENABLE)
			if(scan_pin_need || key_not_released){
				bls_pm_setSuspendMask (SUSPEND_DISABLE);
			}
		#endif
	}
#endif  //end of BLE_APP_PM_ENABLE
}


/**
 * @brief		user initialization when MCU power on or wake_up from deepSleep mode
 * @param[in]	none
 * @return      none
 */
_attribute_no_inline_ void user_init_normal(void)
{

//////////////////////////// basic hardware Initialization  Begin //////////////////////////////////

	/* random number generator must be initiated before any BLE stack initialization.
	 * When deepSleep retention wakeUp, no need initialize again */
#if(MCU_CORE_TYPE == MCU_CORE_825x || MCU_CORE_TYPE == MCU_CORE_827x)
	random_generator_init();  //this is must
#endif

	//	debug init
	#if(UART_PRINT_DEBUG_ENABLE)
		tlkapi_debug_init();
		blc_debug_enableStackLog(STK_LOG_DISABLE);
	#endif

	blc_readFlashSize_autoConfigCustomFlashSector();

	pm_update_status_info(1);
	/* attention that this function must be called after "blc_readFlashSize_autoConfigCustomFlashSector" and "pm_update_status_info" !!!*/
	blc_app_loadCustomizedParameters_normal();


//////////////////////////// basic hardware Initialization  End //////////////////////////////////




//////////////////////////// BLE stack Initialization  Begin //////////////////////////////////
	//////////// Controller Initialization  Begin /////////////////////////
	u8  mac_public[6];
	u8  mac_random_static[6];
	/* for 512K Flash, flash_sector_mac_address equals to 0x76000, for 1M  Flash, flash_sector_mac_address equals to 0xFF000 */
	blc_initMacAddress(flash_sector_mac_address, mac_public, mac_random_static);
	tlkapi_send_string_data(APP_LOG_EN,"[APP][INI]Public Address", mac_public, 6);


	blc_ll_initBasicMCU();
	blc_ll_initStandby_module(mac_public);
	blc_ll_initAdvertising_module(mac_public);
	blc_ll_initConnection_module();
	blc_ll_initSlaveRole_module();
	blc_ll_initChannelSelectionAlgorithm_2_feature();

	blc_ll_init2MPhyCodedPhy_feature();
	//////////// Controller Initialization  End /////////////////////////


	//////////// Host Initialization  Begin /////////////////////////
	/* Host Initialization */
	/* GAP initialization must be done before any other host feature initialization !!! */
	blc_gap_peripheral_init();    //gap initialization
	blc_l2cap_register_handler (blc_l2cap_packet_receive);  	//l2cap initialization
	att_writeCallbackRegister(att_writeHandler);
	my_att_init(); //gatt initialization
	blc_att_setRxMtuSize(MTU_SIZE_SETTING); //set MTU size, default MTU is 23 if not call this API

	#if (MTU_SIZE_SETTING > ATT_MTU_MAX_SDK_DFT_BUF)
		blc_l2cap_initMtuBuffer(app_l2cap_rx_fifo, ACL_L2CAP_BUFF_SIZE, app_l2cap_tx_fifo, ACL_L2CAP_BUFF_SIZE);
	#endif

	/* SMP Initialization may involve flash write/erase(when one sector stores too much information,
	 *   is about to exceed the sector threshold, this sector must be erased, and all useful information
	 *   should re_stored) , so it must be done after battery check */
	#if (BLE_APP_SECURITY_ENABLE)
		/* attention: If this API is used, must be called before "blc smp_peripheral_init" when initialization !!! */
		bls_smp_configPairingSecurityInfoStorageAddr(flash_sector_smp_storage);
		blc_smp_peripheral_init();

		/* Hid device on android7.0/7.1 or later version
		 * New paring: send security_request immediately after connection complete
		 * reConnect:  send security_request 1000mS after connection complete. If master start paring or encryption before 1000mS timeout, slave do not send security_request. */
		blc_smp_configSecurityRequestSending(SecReq_IMM_SEND, SecReq_PEND_SEND, 1000); //if not set, default is:  send "security request" immediately after link layer connection established(regardless of new connection or reconnection)
	#else
		blc_smp_setSecurityLevel(No_Security);
	#endif


	/* host(GAP/SMP/GATT/ATT) event process: register host event callback and set event mask */
	blc_gap_registerHostEventHandler(app_host_event_callback);
	/* enable some frequently-used host event by default, user can add more host event */
	blc_gap_setEventMask( GAP_EVT_MASK_SMP_PAIRING_BEGIN 			|  \
						  GAP_EVT_MASK_SMP_PAIRING_SUCCESS   		|  \
						  GAP_EVT_MASK_SMP_PAIRING_FAIL				|  \
						  GAP_EVT_MASK_SMP_CONN_ENCRYPTION_DONE		|  \
						  GAP_EVT_MASK_ATT_EXCHANGE_MTU);
	//////////// Host Initialization  End /////////////////////////

//////////////////////////// BLE stack Initialization  End //////////////////////////////////


//////////////////////////// User Configuration for BLE application ////////////////////////////
	////////////////// config ADV packet /////////////////////
	bls_ll_setAdvParam(  ADV_INTERVAL_30MS, ADV_INTERVAL_35MS,
						 ADV_TYPE_CONNECTABLE_UNDIRECTED, OWN_ADDRESS_PUBLIC,
						 0,  NULL,
						 BLT_ENABLE_ADV_ALL,
						 ADV_FP_NONE);
	bls_ll_setAdvData( (u8 *)tbl_advData, sizeof(tbl_advData) );
	bls_ll_setScanRspData( (u8 *)tbl_scanRsp, sizeof(tbl_scanRsp));
	bls_ll_setAdvEnable(BLC_ADV_ENABLE);  //ADV enable

	/* set RF power index, user must set it after every suspend wake_up, because relative setting will be reset in suspend */
	rf_set_power_level_index (MY_RF_POWER_INDEX);

	bls_app_registerEventCallback (BLT_EV_FLAG_CONNECT, &task_connect);
	bls_app_registerEventCallback (BLT_EV_FLAG_TERMINATE, &task_terminate);
	bls_app_registerEventCallback (BLT_EV_FLAG_SUSPEND_EXIT, &task_suspend_exit);
	bls_app_registerEventCallback (BLT_EV_FLAG_PHY_UPDATE, &callback_phy_update_complete_event);

	///////////////////// Power Management initialization///////////////////
	#if(BLE_APP_PM_ENABLE)
		blc_ll_initPowerManagement_module();

		#if (PM_DEEPSLEEP_RETENTION_ENABLE)
		    blc_app_setDeepsleepRetentionSramSize(); //select DEEPSLEEP_MODE_RET_SRAM_LOW16K or DEEPSLEEP_MODE_RET_SRAM_LOW32K
			bls_pm_setSuspendMask (SUSPEND_ADV | DEEPSLEEP_RETENTION_ADV | SUSPEND_CONN | DEEPSLEEP_RETENTION_CONN);
			blc_pm_setDeepsleepRetentionThreshold(95, 95);

			#if(MCU_CORE_TYPE == MCU_CORE_825x)
				blc_pm_setDeepsleepRetentionEarlyWakeupTiming(260);
			#elif((MCU_CORE_TYPE == MCU_CORE_827x))
				blc_pm_setDeepsleepRetentionEarlyWakeupTiming(270);
			#else
				blc_pm_setDeepsleepRetentionEarlyWakeupTiming(380);
			#endif
		#else
			bls_pm_setSuspendMask (SUSPEND_ADV | SUSPEND_CONN);
		#endif

		bls_app_registerEventCallback (BLT_EV_FLAG_SUSPEND_ENTER, &task_sleep_enter);
	#else
		#if (PM_DEEPSLEEP_RETENTION_ENABLE)
			#error "can not use deep retention when PM disable !!!"
		#endif

		bls_pm_setSuspendMask (SUSPEND_DISABLE);
	#endif


	#if (UI_KEYBOARD_ENABLE)
		/////////// keyboard gpio wakeup init ////////
		u32 pin[] = KB_DRIVE_PINS;
		for (int i=0; i<(sizeof (pin)/sizeof(*pin)); i++)
		{
			cpu_set_gpio_wakeup (pin[i], Level_High,1);  //drive pin pad high wakeup deepsleep
		}

		bls_app_registerEventCallback (BLT_EV_FLAG_GPIO_EARLY_WAKEUP, &proc_keyboard);
	#endif
////////////////////////////////////////////////////////////////////////////////////////////////

	/* Check if any Stack(Controller & Host) Initialization error after all BLE initialization done.
	 * attention that code will stuck in "while(1)" if any error detected in initialization, user need find what error happens and then fix it */
	blc_app_checkControllerHostInitialization();

	blc_ll_throughput_init();
	advertise_begin_tick = clock_time();
	led_toggle_tick=clock_time();

	tlkapi_printf(APP_LOG_EN, "[APP][INI] BLE feature throughput slave init \n");

}



/**
 * @brief		user initialization when MCU wake_up from deepSleep_retention mode
 * @param[in]	none
 * @return      none
 */
_attribute_ram_code_ void user_init_deepRetn(void)
{
#if (PM_DEEPSLEEP_RETENTION_ENABLE)

	blc_app_loadCustomizedParameters_deepRetn();

	blc_ll_initBasicMCU();   //mandatory
	rf_set_power_level_index (MY_RF_POWER_INDEX);

	blc_ll_recoverDeepRetention();

	irq_enable();

	#if (UI_KEYBOARD_ENABLE)
		/////////// keyboard GPIO wake_up initialization ////////
		u32 pin[] = KB_DRIVE_PINS;
		for (int i=0; i<(sizeof (pin)/sizeof(*pin)); i++)
		{
			cpu_set_gpio_wakeup (pin[i], Level_High,1);  //drive pin high level wake_up deepsleep
		}
	#endif
#endif
}


/**
 * @brief      the function serves to sdle test in mainloop
 * @param[in]  none
 * @return     none
 */
void feature_sdle_test_mainloop(void)
{
	if(device_connection_tick && clock_time_exceed(device_connection_tick, 1000000)){
		device_connection_tick = 0;

		mtuExchange_check_tick = clock_time() | 1;
		if(!mtuExchange_started_flg){
			blc_att_requestMtuSizeExchange(BLS_CONN_HANDLE, MTU_SIZE_SETTING);
			tlkapi_printf(APP_THROUGHPUT_LOG_EN, "After conn 100ms, P send MTU size req to the Central.\n");
		}
	}

	if(mtuExchange_check_tick && clock_time_exceed(mtuExchange_check_tick, 500000)){
		mtuExchange_check_tick = 0;
		if(!dle_started_flg){
		    tlkapi_printf(APP_THROUGHPUT_LOG_EN, "C hasn't initiated the DLE yet, P send DLE req to the Central.\n");
			blc_ll_exchangeDataLength(0x14 , ACL_CONN_MAX_TX_OCTETS);
			write_data_test_tick = clock_time() | 1;
			dle_started_flg = 1;
		}
	}

}


/**
 * @brief		This is main_loop function
 * @param[in]	none
 * @return      none
 */
_attribute_no_inline_ void main_loop(void)
{
	////////////////////////////////////// BLE entry /////////////////////////////////
	blt_sdk_main_loop();


	////////////////////////////////////// UI entry /////////////////////////////////
	#if (UI_KEYBOARD_ENABLE)
		proc_keyboard(0, 0, 0);
	#endif

	feature_sdle_test_mainloop();

	if (conn_param_update_tick && clock_time_exceed(conn_param_update_tick, 500*1000)){
		conn_param_update_tick = 0;
		if (pending_conn_param_phy == PHY_MODE_1M){
			bls_l2cap_requestConnParamUpdate (CONN_INTERVAL_12P5MS, CONN_INTERVAL_12P5MS, 0, CONN_TIMEOUT_10S);
			tlkapi_printf(APP_THROUGHPUT_LOG_EN, "1M PHY: conn interval update to 12.5ms\r\n");
		}
		else if (pending_conn_param_phy == PHY_MODE_2M){
			bls_l2cap_requestConnParamUpdate (CONN_INTERVAL_20MS, CONN_INTERVAL_20MS, 0, CONN_TIMEOUT_10S);
			tlkapi_printf(APP_THROUGHPUT_LOG_EN, "2M PHY: conn interval update to 20ms\r\n");
		}
		pending_conn_param_phy = PHY_MODE_NONE;
	}


	if (transmit_dir == Peripheral_2_Central){
		write_data_test_tick = clock_time() | 1;

		if (blc_ll_getCurrentState() == BLS_LINK_STATE_CONN)
		{
			u16 cur_test_data_len = (phy_mode == PHY_MODE_2M) ? TEST_DATA_LEN_2M : TEST_DATA_LEN_1M;
			while (BLE_SUCCESS == blc_gatt_pushHandleValueNotify (BLS_CONN_HANDLE,SPP_SERVER_TO_CLIENT_DP_H, app_test_data, cur_test_data_len)){
				pkt_count++;
				app_test_data[0] = pkt_count & 0x00ff;
				app_test_data[1] = (pkt_count >> 8) & 0x00ff;
				app_test_data[2] = (pkt_count >> 16) & 0x00ff;
				app_test_data[3] = (pkt_count >> 24) & 0x00ff;
			}
		}
	}

	if (time_begin && clock_time_exceed(time_begin, 1000*1000*10) && (transmit_dir == Central_2_Peripheral)){
		u32 throughput = 0;
		time_begin = 0;
		throughput = payload_length * (rec_count - last_rec_count) / 10;
		last_rec_count = rec_count;

		if(( (phy_mode == PHY_MODE_1M) && (throughput > 100000)) || ( (phy_mode == PHY_MODE_2M) && (throughput > 1800000) )){

		} else {
			u8 r = irq_disable();
			tlkapi_printf(APP_THROUGHPUT_LOG_EN, "%d Bytes/s\r\n", throughput);
			irq_restore(r);
		}
		time_begin = clock_time() | 1;
	}

	if (clock_time_exceed(led_toggle_tick, 500*1000)){
		led_toggle_tick = clock_time();
		gpio_toggle(GPIO_LED_BLUE);
	}

	blt_pm_proc();
}





#endif  //end of (FEATURE_TEST_MODE == ...)
