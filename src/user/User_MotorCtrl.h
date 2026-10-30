/***********************************************************************************************************************
* File Name    : User_MotorCtrl.h
* Version      : 0.0.1
* Device(s)    : R5F572TFAxFP
* Description  : 
* Creation Date: 2025-12-07
***********************************************************************************************************************/

#ifndef USER_MOTORCTRL_H
#define USER_MOTORCTRL_H

/***********************************************************************************************************************
Includes
***********************************************************************************************************************/

/***********************************************************************************************************************
Macro definitions (Register bit)
***********************************************************************************************************************/

/***********************************************************************************************************************
Macro definitions
***********************************************************************************************************************/
#define ONEPI					(3.1415926535)			// 1ƒÎ
#define TWOPI 					(6.2831853072)			// 2ƒÎ
#define TS_CURRENT				(0.00005)				// Sampling period [s]

#define V1_LIM					(3.6)					// reference voltage limit [V]
#define I1_LIM					(10.0)					// reference current limit [A]
#define M1_LIM					(1.27)					// modulation rate limit

#define V_REF_MAX				(4.0)					// reference voltage limit [V]
#define V_REF_MIN				(V_REF_MAX * -1.0)		// reference voltage limit [V]
#define I_REF_MAX				(1.0)					// reference current limit [A]
#define I_REF_MIN				(I_REF_MAX * -1.0)		// reference current limit [A]

#define POLE_PAIRS				(7.0)
#define ENC_CNT_PPR				(4096.0)

#define DUTY_RANGE_MAX			(1.9)
#define DUTY_RANGE_MIN			(0.1)

#define MTU_CNT_MAX_VAL			(2500.0)	// MTU3.TGRA reg value
#define MTU_CNT_CENTER_VAL		(1250.0)	// MTU3.TGRA reg value * 1/2

/***********************************************************************************************************************
Typedef definitions
***********************************************************************************************************************/
typedef enum
{
	DRV_STS_INV_OFF_CURR_CALIB,
	DRV_STS_INV_ON_E_ANG_CALIB,
	DRV_STS_INV_ON_SPEED_CTRL,
	DRV_STS_INV_ON_CURRENT_CTRL,
	DRV_STS_INV_ON_F_COMMUTATION
}
drv_status_t;

/***********************************************************************************************************************
Global functions
***********************************************************************************************************************/
void User_Motor_Ctrl(void);
void User_PhaseZActEnc1(void);

#endif

