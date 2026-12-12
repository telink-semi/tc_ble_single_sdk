/********************************************************************************************************
 * @file    app.h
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
#ifndef APP_H_
#define APP_H_

#include "../feature_config.h"

#if (FEATURE_TEST_MODE == TEST_THROUGHPUT_SLAVE)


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


extern unsigned int	scan_pin_need;



/**
 * @brief		user initialization when MCU power on or wake_up from deepSleep mode
 * @param[in]	none
 * @return      none
 */
void user_init_normal(void);

/**
 * @brief		user initialization when MCU wake_up from deepSleep_retention mode
 * @param[in]	none
 * @return      none
 */
void user_init_deepRetn(void);


/**
 * @brief     BLE main loop
 * @param[in]  none.
 * @return     none.
 */
void main_loop(void);




/**
 * @brief      this function is used to detect if key pressed or released.
 * @param[in]  e - LinkLayer Event type
 * @param[in]  p - data pointer of event
 * @param[in]  n - data length of event
 * @return     none
 */
void proc_keyboard(u8 e, u8 *p, int n);

#endif  //end of (FEATURE_TEST_MODE == ...)
#endif /* APP_H_ */
