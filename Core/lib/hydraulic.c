/*
 * hydraulic.c
 *
 *  Created on: Feb 20, 2025
 *      Author: ADMIN-HPZ2
 */
#include "hydraulic.h"

#include "MCP4922.h"

#include "cmsis_os.h"
#include "stdio.h"


static const uint64_t TIMER_LIMIT_HYDRAULIC = 5000 ; // 5000 ms
static uint64_t timer_hydarulic = 0 ;
//static uint64_t timer_hydarulic1 = 0 ;
static bool error_hydraulic_state = false ;
static struct DriverPump driverPump;

static const struct HydraulicTableControl wheel_up_state     = {0, 0, 1, 1} ;
static const struct HydraulicTableControl wheel_down_state   = {1, 0, 1, 1} ;
static const struct HydraulicTableControl pallet_up_state    = {1, 1, 0, 1} ;
static const struct HydraulicTableControl pallet_down_state  = {0, 1, 0, 1} ;
static const struct HydraulicTableControl free_all_state     = {0, 0, 0, 0} ;

static uint8_t* lmss_pallet_up_1 ;
static uint8_t* lmss_pallet_up_2 ;
static uint8_t* lmss_pallet_down_1 ;
static uint8_t* lmss_pallet_down_2 ;
static uint8_t* lmss_wheel_up_1 ;
static uint8_t* lmss_wheel_up_2 ;
static uint8_t* lmss_wheel_down_1 ;
static uint8_t* lmss_wheel_down_2 ;

typedef struct
{
	struct HydraulicTableControl wheel_up ;
	struct HydraulicTableControl wheel_down ;
	struct HydraulicTableControl pallet_up ;
	struct HydraulicTableControl pallet_down ;
	struct HydraulicTableControl free_all ;

}CylinderSetState;
uint16_t crc16_modbus(const uint8_t *data, size_t length) {
    uint16_t crc = 0xFFFF; // Giá trị khởi tạo

    for (size_t i = 0; i < length; i++) {
        crc ^= data[i]; // XOR byte dữ liệu với CRC

        for (uint8_t bit = 0; bit < 8; bit++) {
            if (crc & 0x0001) { // Kiểm tra bit thấp nhất
                crc = (crc >> 1) ^ 0xA001; // XOR với đa thức
            } else {
                crc >>= 1; // Dịch phải
            }
        }
    }
    return crc; // Trả về giá trị CRC 16-bit
}
/**
 * @brief    Khởi tạo kết nối tới driver.
 * @param uart: cấu hình uart
 * @param dma: cấu hình dma
 */
void pumpInit(UART_HandleTypeDef *uart)
{
	 driverPump.Serial = uart ;
	 HAL_UARTEx_ReceiveToIdle_IT(uart, driverPump.rxData, PUMP_RX_BUFFER_SIZE);
}

/**
 * @brief    Gửi tín hiệu điều khiển bơm bằng truyền thông modbus.
 * 			 sử dụng Funtion code: 0x06 Writing single Register
 * @param add_reg: địa chỉ thanh ghi
 * @param val: giá trị set
 */
void pumpSet(uint16_t add_reg, uint16_t val)
{
	driverPump.txData[0] = PUMP_ID;
	driverPump.txData[1] = 0x06;  // Function code
	driverPump.txData[2] = (add_reg >> 8) & 0xFF;  // MSB of register address
	driverPump.txData[3] = add_reg & 0xFF;         // LSB of register address
	driverPump.txData[4] = (val >> 8) & 0xFF;  // MSB of number of registers
	driverPump.txData[5] = val & 0xFF;         // LSB of number of registers

    // Calculate CRC
    uint16_t crc = crc16_modbus(driverPump.txData, 6);   // Compute CRC for the first 6 bytes
    driverPump.txData[6] = crc & 0xFF;                  // CRC Low Byte
    driverPump.txData[7] = (crc >> 8) & 0xFF;           // CRC High Byte
    HAL_UART_Transmit(driverPump.Serial, driverPump.txData, 8, 100);
}

/**
 * @brief    Gửi tín hiệu request data bằng truyền thông modbus.
 * 			 sử dụng Funtion code: 0x03 Read holding Register
 */
void pumpRead()
{
	driverPump.txData[0] = PUMP_ID;
	driverPump.txData[1] = 0x03;  // Function code
	driverPump.txData[2] = (PUMP_START_ADD>> 8) & 0xFF;  // MSB of register address
	driverPump.txData[3] = PUMP_START_ADD & 0xFF;         // LSB of register address
	driverPump.txData[4] = (PUMP_NUMBER_OF_REGISTER >> 8) & 0xFF;  // MSB of number of registers
	driverPump.txData[5] = PUMP_NUMBER_OF_REGISTER & 0xFF;         // LSB of number of registers

    // Calculate CRC
    uint16_t crc = crc16_modbus(driverPump.txData, 6);   // Compute CRC for the first 6 bytes
    driverPump.txData[6] = crc & 0xFF;                  // CRC Low Byte
    driverPump.txData[7] = (crc >> 8) & 0xFF;           // CRC High Byte
    HAL_UART_Transmit(driverPump.Serial, driverPump.txData, 8, 100);
}
bool detectFlagRisingEdge(bool currentState)
{
    static bool lastState = false;
    bool risingEdge = (currentState && !lastState);
    lastState = currentState;
    return risingEdge;
}
// t: expiration time, prd: period, now: current time. Return true if expired
bool u_timer_expired1(uint64_t *t, uint64_t prd, uint64_t now) {
  if (now + prd < *t) *t = 0;                    // Time wrapped? Reset timer
  if (*t == 0) *t = now + prd;                   // Firt poll? Set expiration
  if (*t > now) return false;                    // Not expired yet, return
  *t = (now - *t) > prd ? now + prd : *t + prd;  // Next expiration time
  return true;                                   // Expired, return true
}
/**
 * @brief    Xuất tín hiệu điều khiển xylanh.
 * @param state: bảng trạng thái điều khiển xylanh
 */

void hydraulicSetState(struct HydraulicTableControl state) {
	HAL_GPIO_WritePin(GPIOG, GPIO_PIN_5, (GPIO_PinState) state.valve2);
	HAL_GPIO_WritePin(GPIOG, GPIO_PIN_6, (GPIO_PinState) state.valve3);

	if (state.pump == 1) {
		HAL_GPIO_WritePin(GPIOG, GPIO_PIN_4, (GPIO_PinState) state.valve1);
		HAL_GPIO_WritePin(GPIOG, GPIO_PIN_11, (GPIO_PinState) state.pump);
//		mcp4922.setDAC(1024, 1024);
		pumpSet(PUMP_ENABLE_REG, 1);
	} else {
		osDelay(100);
		HAL_GPIO_WritePin(GPIOG, GPIO_PIN_4, (GPIO_PinState) state.valve1);
		HAL_GPIO_WritePin(GPIOG, GPIO_PIN_11, (GPIO_PinState) state.pump);
//		mcp4922.setDAC(0, 0);
		pumpSet(PUMP_ENABLE_REG, 0);

	}
}

bool controlCylinder(CylinderState cmd, bool en )
{
	if(detectFlagRisingEdge(en)) { timer_hydarulic = 0 ;}  // Reset lại timer mỗi lần chạy bơm
	if(!en) {
		hydraulicSetState(free_all_state);
		//MG_DEBUG(("TẮT THỦY LỰC \n"));
		return true ;
	}
	bool state = false;
	uint64_t now = (uint64_t) ((osKernelGetTickCount() * 1000) / osKernelGetTickFreq());
	switch (cmd) {
		case CYLINDER_OFF:
			hydraulicSetState(free_all_state);
			break;
		case CYLINDER_PALLET_UP:
			state = *lmss_pallet_up_1 == 0 || *lmss_pallet_up_2 == 0 ;
			if(state)
			{
				hydraulicSetState(pallet_up_state);
		    	//MG_DEBUG(("NÂNG PALLET \n"));
			}
			break;
		case CYLINDER_WHEEL_UP:
			state = *lmss_wheel_up_1 == 0 || *lmss_wheel_up_2 == 0 ;
			if(state)
			{
				hydraulicSetState(wheel_up_state);
		    	//MG_DEBUG(("NÂNG BÁNH XE \n"));
			}
			break;
		case CYLINDER_PALLET_DOWN:
			state = *lmss_pallet_down_1 == 0 || *lmss_pallet_down_2 == 0 ;
			if(state)
			{
				hydraulicSetState(pallet_down_state);
		    	//MG_DEBUG(("HẠ PALLET \n"));

			}
			break;
		case CYLINDER_WHEEL_DOWN:
			state = *lmss_wheel_down_1 == 0 || *lmss_wheel_down_2 == 0 ;
			if(state)
			{
				hydraulicSetState(wheel_down_state);
		    	//MG_DEBUG(("HẠ BÁNH XE \n"));
			}
			break;
		default:
			break;
	}

	if(u_timer_expired1(&timer_hydarulic, TIMER_LIMIT_HYDRAULIC, now) && state)
	{
		// báo lỗi sau 5s nếu không tác động cảm biến
		error_hydraulic_state = true ;
	}

	if(!state) { hydraulicSetState(free_all_state); }
	return !state ;
}

void configCylinderLimitSensor(uint8_t* limitUpPallet1, uint8_t* limitUpPallet2, uint8_t* limitDownPallet1, uint8_t* limitDownPallet2 ,
							   uint8_t* limitUpWheel1, uint8_t* limitUpWheel2, uint8_t* limitDownWheel1, uint8_t* limitDownWheel2)
{
	lmss_pallet_down_1 = limitDownPallet1 ;
	lmss_pallet_down_2 = limitDownPallet2 ;
	lmss_pallet_up_1   = limitUpPallet1 ;
	lmss_pallet_up_2   = limitUpPallet2 ;
	lmss_wheel_down_1  = limitDownWheel1 ;
	lmss_wheel_down_2  = limitDownWheel2 ;
	lmss_wheel_up_1    = limitUpWheel1   ;
	lmss_wheel_up_2    = limitUpWheel2  ;
}

bool checkErrorHydraulic() {
	return error_hydraulic_state ;
}

void resetErrorHydraulic(){
	error_hydraulic_state = false ;
}
