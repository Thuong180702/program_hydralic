/*
 * hydraulic.h
 *
 *  Created on: Feb 20, 2025
 *      Author: ADMIN-HPZ2
 */

#ifndef HYDRAULIC_H_
#define HYDRAULIC_H_
#ifdef __cplusplus
extern "C" {
#endif
#include "stdint.h"
#include "stdbool.h"
#include "main.h"
#define PUMP_RX_BUFFER_SIZE 16
#define PUMP_ID 1

#define DBLS_REG_CONTROL_STATUS 0x8106U
#define DBLS_REG_ACCEL_DECEL    0x810BU
#define DBLS_REG_SPEED_CMD      0x8110U

#define DBLS_CONTROL_RUN_FORWARD 0x0701U
#define DBLS_CONTROL_RUN_REVERSE 0x0703U
#define DBLS_CONTROL_BRAKE_STOP  0x0704U

#define DBLS_SPEED_RPM_DEFAULT 3000U
#define DBLS_ACCEL_DECEL_VALUE 0xC8FFU
typedef enum {
	CYLINDER_OFF ,
	CYLINDER_PALLET_UP ,
	CYLINDER_WHEEL_UP ,
	CYLINDER_PALLET_DOWN ,
	CYLINDER_WHEEL_DOWN
}CylinderState;
struct HydraulicTableControl
{
	uint8_t valve1 ;
	uint8_t valve2 ;
	uint16_t control ;
};
struct DriverPump
{
	uint8_t rxData[PUMP_RX_BUFFER_SIZE];
	UART_HandleTypeDef *Serial;
	uint8_t txData[8];

};

void configCylinderLimitSensor(uint8_t* limitUpPallet1, uint8_t* limitUpPallet2, uint8_t* limitDownPallet1, uint8_t* limitDownPallet2,
							   uint8_t* limitUpWheel1, uint8_t* limitUpWheel2, uint8_t* limitDownWheel1, uint8_t* limitDownWheel2) ;

bool controlCylinder(CylinderState cmd, bool en ) ;
void hydraulicSetState(struct HydraulicTableControl state );
bool checkErrorHydraulic();
void resetErrorHydraulic();
void pumpInit(UART_HandleTypeDef *uart);
#ifdef __cplusplus
}
#endif
#endif /* HYDRAULIC_H_ */
