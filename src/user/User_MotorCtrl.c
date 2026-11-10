/***********************************************************************************************************************
* File Name    : User_MotorCtrl.c
* Device(s)    : R5F572TFAxFP
* Description  : 
***********************************************************************************************************************/

/***********************************************************************************************************************
Pragma directive
***********************************************************************************************************************/

/***********************************************************************************************************************
Includes
***********************************************************************************************************************/
#include "User_MotorCtrl.h"
#include "r_cg_macrodriver.h"
#include "mathf.h"
#include "Config_S12AD0.h"
#include "User_DRV8320H.h"
#include "User_MA730.h"

/***********************************************************************************************************************
Global variables and functions
***********************************************************************************************************************/
void User_Init_Motor_Ctrl(void);
bool User_SetADCAmpOffset(void);
void User_Motor_Ctrl_Current(void);
void User_Motor_Ctrl_Speed(void);
void User_3rd_Harmonic_Add(void);


drv_status_t e_drv_status = DRV_STS_INV_OFF_CURR_CALIB;

uint16_t an000	= 0;
uint16_t an001 	= 0; 
uint16_t an002 	= 0; 
uint16_t an100  = 0;
uint16_t an101  = 0;
uint16_t an102  = 0;

uint16_t an000_offset = 0;
uint16_t an001_offset = 0;
uint16_t an002_offset = 0;
uint16_t an100_offset = 0;
uint16_t an101_offset = 0;
uint16_t an102_offset = 0;

float	iu = 0.0;
float	iv = 0.0;
float	iw = 0.0;

float   R1f = 0.307f;  				    // 巻線抵抗R1/相[Ω]
float	Ldf = 0.000000f; 			    // d軸インダクタンス[H] 未測定
float	Lqf	= 0.000062f; 			    // q軸インダクタンス[H]
float	Kef	= 0.011785f; 			    // Ke発電定数（絶対変換）

float	ia0			= 0.0;			    // a軸電流
float	ib0 		= 0.0;			    // b軸電流
float	id0 		= 0.0;			    // d軸電流
float	iq0 		= 0.0;			    // q軸電流
float	vd0 		= 0.0;   		    // d軸電圧指令
float	vq0 		= 1.0;   		    // q軸電圧指令
float	vd1 		= 0.0;   		    // d軸電圧指令
float	vq1 		= 0.0;   		    // q軸電圧指令
float	va0 		= 0.0;   		    // a軸電圧指令
float	vb0 		= 0.0;   		    // b軸電圧指令
float	va0_t 		= 0.0;   		    // a軸電圧指令（計算用テンポラリ）
float	vb0_t 		= 0.0;   		    // b軸電圧指令（計算用テンポラリ）
float	vu0 		= 0.0;			    // U相電圧指令
float	vv0 		= 0.0;			    // V相電圧指令
float	vw0 		= 0.0;			    // W相電圧指令
float	vu1 		= 0.0;			    // U相修正後電圧指令
float	vv1 		= 0.0;			    // V相修正後電圧指令
float	vw1 		= 0.0;			    // W相修正後電圧指令

/* 電流制御 */
float	i_reasr 	= 0.0;		        // ASRの出力
float	I_req_ini 	= 0.0;		        // ASR初期値

float	id_ref		= 0.0;		        // d軸電流指令
float	iq_ref		= 0.0;		        // d軸電流指令

float	id_err 		= 0.0;		        // d軸電流偏差
float	iq_err 		= 0.0;		        // q軸電流偏差

float	kp_acr 	= 0.55334;		        // 比例ゲイン 400[rad/s] ( Rline=10.7ohm, Lline=1383.4uH )
float	ki_acr 	= 0.42800;		        // 積分ゲイン 400[rad/s] ( Rline=10.7ohm, Lline=1383.4uH )

float	s_kid_acr 	= 0.0; 		        // 積分値の中身
float	s_kiq_acr 	= 0.0; 		        // 積分値の中身

float	s_lpf_id0 	= 0.0;		        // 一次遅れフィルタ
float	k_lpid0 	= 0.05; 	        // =Ts/Tf, Ts=0.00005,Tf=0.001
float	s_lpf_iq0 	= 0.0;		        // 一次遅れフィルタ
float	k_lpiq0 	= 0.05; 	        // =Ts/Tf, Ts=0.00005,Tf=0.001

float	k_ad_2_curr	= 1.0 / 124.121;

/* 速度制御 */
float	n_rpm_err 	= 0.0;				// 速度誤差
float	kp_asr 		= 0.000844;			// 比例ゲイン 10[rad/s]
float	ki_asr 		= 0.0000000844;		// 積分ゲイン 10[rad/s]

float	s_ki_asr 	= 0.0; 				// 積分器中身
float	n_rpm_ref 	= 0.0; 				// 速度指令[r/min]

float	sin_theta 	= 0.0;				// sinθ buffer
float	cos_theta 	= 0.0;				// cosθ buffer

/* 角度関連 */
float	enc1_cnt			= 0.0;
float   enc1_mech_ang0      = 0.0;
float	enc1_mech_ang1 		= 0.0;
float	enc1_elec_ang0 		= 0.0;
float	enc1_elec_ang1 		= 0.0;
float	enc1_elec_ang1_pre 	= 0.0;
float	enc1_elec_diff 		= 0.0;
float	enc1_elec_ang_off	= 0.0;
float	elec_ang_forced 	= 0.0;
float	enc1_n_rpm			= 0.0;

/* state machine */
float	time_sts0	= 3.0; 				// [sec]
float	time_sts1	= 3.0;				// [sec]

//float	k_cnt_2_e_ang		= (TWOPI / 14) * POLE_PAIRS;
//float	k_cnt_dif2_rpm	= (1.0 / ENC_CNT_PPR) * (60.0 / TS_SPEED);

/***********************************************************************************************************************
* Function Name: User_Motor_Ctrl
* Description  : 
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/

void User_Motor_Ctrl(void)
{
	PORT9.PODR.BIT.B6 = 1U;		// for debug
	
	User_Motor_Ctrl_Current();	
	
	PORT9.PODR.BIT.B6 = 0U;		// for debug
}

/***********************************************************************************************************************
* Function Name: User_Init_Motor_Ctrl
* Description  :
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/

void User_Init_Motor_Ctrl(void)
{
    /* 無電流状態でADCオフセットを校正 */
    User_DisableGateDrive();
    (void)R_BSP_SoftwareDelay(100U, BSP_DELAY_MICROSECS);

    while (!User_SetADCAmpOffset()) { nop(); }

    /* エンコーダSPI初期化 */
    User_MA730_Init(1U);
/*
    uint16_t ang_raw    = User_MA730_ReadAngle();
    enc1_mech_ang0      = (float)ang_raw * (TWOPI / 65536.0);
*/
}

/***********************************************************************************************************************
* Function Name: User_SetADCAmpOffset
* Description  :
* Arguments    : None
* Return Value : bool
***********************************************************************************************************************/

bool User_SetADCAmpOffset(void)
{
    const uint8_t avg_shift_count = 8U;

    static uint32_t sum_cnt = 0U;
    static uint32_t sum_buff_an000 = 0U;
    static uint32_t sum_buff_an001 = 0U;
    static uint32_t sum_buff_an002 = 0U;
    static uint32_t sum_buff_an100 = 0U;
    static uint32_t sum_buff_an101 = 0U;
    static uint32_t sum_buff_an102 = 0U;

    /* 完了済み */
    if (sum_cnt >= (1U << avg_shift_count))
    {
        return true;
    }

    /* Start ADC */
    S12AD.ADCSR.BIT.ADST    = 1U;
    S12AD1.ADCSR.BIT.ADST   = 1U;

    /* Wait for ADC */
    while ((S12AD.ADCSR.BIT.ADST || S12AD1.ADCSR.BIT.ADST)) { nop(); }

    /* Get ADC result */
    an000 = S12AD.ADDR0;
    an001 = S12AD.ADDR1;
    an002 = S12AD.ADDR2;
    an100 = S12AD1.ADDR0;
    an101 = S12AD1.ADDR1;
    an102 = S12AD1.ADDR2;

    /* 加算 */
    sum_buff_an000 += an000;
    sum_buff_an001 += an001;
    sum_buff_an002 += an002;
    sum_buff_an100 += an100;
    sum_buff_an101 += an101;
    sum_buff_an102 += an102;
    sum_cnt++;

    /* 加算中 */
    if (sum_cnt < (1U << avg_shift_count))
    {
        return false;
    }

    /* 256回目に一度だけ実行 */
    an000_offset = (uint16_t)(sum_buff_an000 >> avg_shift_count);
    an001_offset = (uint16_t)(sum_buff_an001 >> avg_shift_count);
    an002_offset = (uint16_t)(sum_buff_an002 >> avg_shift_count);
    an100_offset = (uint16_t)(sum_buff_an100 >> avg_shift_count);
    an101_offset = (uint16_t)(sum_buff_an101 >> avg_shift_count);
    an102_offset = (uint16_t)(sum_buff_an102 >> avg_shift_count);

    return true;
}

/***********************************************************************************************************************
* Function Name: User_Motor_Ctrl_Current
* Description  : 
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/

void User_Motor_Ctrl_Current(void)
{	
	/* Start ADC */
	S12AD.ADCSR.BIT.ADST    = 1U;
    S12AD1.ADCSR.BIT.ADST   = 1U;
	
	/* Wait for ADC */
	while ((S12AD.ADCSR.BIT.ADST || S12AD1.ADCSR.BIT.ADST)) { nop(); }
	
	/* Get ADC result */
	an000 = S12AD.ADDR0;
	an001 = S12AD.ADDR1;
    an002 = S12AD.ADDR2;
    an100 = S12AD1.ADDR0;
    an101 = S12AD1.ADDR1;
    an102 = S12AD1.ADDR2;

    /* ADC値 → 相電流：スター中点方向を正とする */
    iw = -(((float)an001 - (float)an001_offset) * 0.002116992929);
    iv = -(((float)an000 - (float)an000_offset) * 0.002116992929);

#if 1U
    /* 中性線のない3相系：iu + iv + iw = 0 */
    iu = -(((float)an102 - (float)an102_offset) * 0.002077046967);
#else
    /* 中性線のない3相系：iu + iv + iw = 0 */
    iu = -iv - iw;
#endif

    /* Iuvw → Iαβ（電力不変形Clarke変換） */
	ia0 = 0.8164965809280 * (iu - 0.5 * (iv + iw));			// Ia = sqrt(2/3) * {Iu - (Iv + Iw) / 2}
	ib0 = 0.7071067811866 * (iv - iw);						// Ib = sqrt(1/2) * (Iv - Iw)
	
    /* Test code */
    uint16_t ang_raw    = User_MA730_ReadAngle();
    enc1_mech_ang0      = (float)ang_raw * (TWOPI / 65536.0);

    /* Calc elec angle */
	enc1_cnt 		= (float)(MTU1.TCNT & 0x0FFF);
	enc1_mech_ang1	= (enc1_cnt / ENC_CNT_PPR) * TWOPI;
	enc1_elec_ang0	= fmodf((enc1_mech_ang1 * POLE_PAIRS), TWOPI);
	
	if (enc1_elec_ang0 < 0.0f) enc1_elec_ang0 += TWOPI;

	/* Calibration elec angle */
	if (e_drv_status == DRV_STS_INV_ON_E_ANG_CALIB) 
	{		
		enc1_elec_ang_off	= enc1_elec_ang0;
		enc1_elec_ang1		= 0.0;
	}
	else
	{	
		enc1_elec_ang1 = enc1_elec_ang0 - enc1_elec_ang_off;
	}
	
	if (enc1_elec_ang1 >= TWOPI) enc1_elec_ang1 -= TWOPI;
	if (enc1_elec_ang1 < 0.0f)   enc1_elec_ang1 += TWOPI;
	
	/* Commutation mode */
	if (e_drv_status == DRV_STS_INV_ON_F_COMMUTATION)
	{
		elec_ang_forced += 0.0001428 * 2.0;	// [rad/s]
		
		if (elec_ang_forced >= TWOPI) elec_ang_forced -= TWOPI;
		if (elec_ang_forced < 0.0f)   elec_ang_forced += TWOPI;
		
		/* Calc sinθ, cosθ */
		sin_theta = sinf(elec_ang_forced);
		cos_theta = cosf(elec_ang_forced);
	}
	else
	{
		/* Calc sinθ, cosθ */
		sin_theta = sinf(enc1_elec_ang1);
		cos_theta = cosf(enc1_elec_ang1);
	}
	
	/* Iab -> Idq */
	id0 =  ia0 * cos_theta + ib0 * sin_theta;
	iq0 = -ia0 * sin_theta + ib0 * cos_theta;
	
	/* LPF(Id,Iq) */
	s_lpf_id0 += (id0 - s_lpf_id0) * k_lpid0; 
    s_lpf_iq0 += (iq0 - s_lpf_iq0) * k_lpiq0; 
	
	/* Current PI controller (ACR) */
	switch (e_drv_status)
	{
		case DRV_STS_INV_OFF_CURR_CALIB:
			
			id_ref 		= 0.0;
			iq_ref 		= 0.0;
			id_err 		= 0.0;
			iq_err 		= 0.0;
			s_kid_acr	= 0.0;
			s_kiq_acr 	= 0.0;

			time_sts0 -= TS_CURRENT;
			
			if (time_sts0 <= 0.0) e_drv_status = DRV_STS_INV_ON_E_ANG_CALIB;
			
			break;
			
		case DRV_STS_INV_ON_E_ANG_CALIB:
		
			id_ref	= 0.5;
			iq_ref 	= 0.0;
			id_err 	= id_ref - s_lpf_id0;
			iq_err 	= iq_ref - s_lpf_iq0;
			
			time_sts1 -= TS_CURRENT;
			
			if (time_sts1 <= 0.0) e_drv_status = DRV_STS_INV_ON_CURRENT_CTRL;

			break;
			
		case DRV_STS_INV_ON_CURRENT_CTRL:

			id_ref	= 0.0;
			iq_ref	= 0.5;
			id_err 	= id_ref - s_lpf_id0;
			iq_err 	= iq_ref - s_lpf_iq0;
			break;
			
		case DRV_STS_INV_ON_F_COMMUTATION:
		
			id_ref 		= 0.0;
			iq_ref 		= 0.0;
			id_err 		= 0.0;
			iq_err 		= 0.0;
			s_kid_acr	= 0.0;
			s_kiq_acr 	= 0.0;
			break;
	}
	
	/* Id ACR */
	if ((vd0 >= V_REF_MAX) && (id_err > 0))
	{
		/* do nothing */
	}
	else if ((vd0 <= V_REF_MIN) && (id_err < 0))
	{
		/* do nothing */		
	}
	else
	{
		s_kid_acr += ki_acr * id_err; 						// Calc coefI
	}

	if (s_kid_acr > V_REF_MAX) s_kid_acr = V_REF_MAX;		// Integral limitter (+)
	if (s_kid_acr < V_REF_MIN) s_kid_acr = V_REF_MIN;		// Integral limitter (-)
	
	vd0 = s_kid_acr + kp_acr * id_err;						// Calc coefP and Vq_refarence
	
	if (vd0 > V_REF_MAX)	vd0 = V_REF_MAX;				// Vd_refarence limitter (+)
	if (vd0 < V_REF_MIN)	vd0 = V_REF_MIN;				// Vd_refarence limitter (-)
	
	/* Iq ACR */
	if ((vq0 >= V_REF_MAX) && (iq_err > 0))
	{
		/* do nothing */	
	}
	else if ((vq0 <= V_REF_MIN) && (iq_err < 0))
	{
		/* do nothing */		
	}
	else
	{
		s_kiq_acr += ki_acr * iq_err; 						// Calc coefI
	}

	if (s_kiq_acr > V_REF_MAX) s_kiq_acr = V_REF_MAX;		// Integral limitter (+)
	if (s_kiq_acr < V_REF_MIN) s_kiq_acr = V_REF_MIN;		// Integral limitter (-)
	
	vq0 = s_kiq_acr + kp_acr * iq_err; 						// Calc coefP and Vq_refarence
	
	if (vq0 > V_REF_MAX)	vq0 = V_REF_MAX;				// Vq_refarence limitter (+)
	if (vq0 < V_REF_MIN)	vq0 = V_REF_MIN;				// Vq_refarence limitter (-)
	
	/* Forced commutation */
	if (e_drv_status == DRV_STS_INV_ON_F_COMMUTATION)
	{
		vd0 = 0.0; 
		vq0 = V_REF_MAX * 0.25;
	}
	
    /* Vdq -> Vab */
    va0 = vd0 * cos_theta - vq0 * sin_theta;
    vb0 = vd0 * sin_theta + vq0 * cos_theta;

    /* Vab -> Vuvw */
    va0_t = 0.40824892046 * va0;
    vb0_t = 0.70710678118 * vb0;
	
    vu0 = 2.0 * va0_t;
    vv0 = -va0_t + vb0_t;
    vw0 = -va0_t - vb0_t;

	/* 3rd harmonic addition */
	User_3rd_Harmonic_Add();

	/* Offset negative amplitude for PWM */
	vu1 += 1.0;
	vv1 += 1.0;
	vw1 += 1.0;

	if (vu1 > DUTY_RANGE_MAX) 	vu1 = DUTY_RANGE_MAX;
	if (vu1 < DUTY_RANGE_MIN) 	vu1 = DUTY_RANGE_MIN;
	
	if (vv1 > DUTY_RANGE_MAX) 	vv1 = DUTY_RANGE_MAX;
	if (vv1 < DUTY_RANGE_MIN) 	vv1 = DUTY_RANGE_MIN;
	
	if (vw1 > DUTY_RANGE_MAX) 	vw1 = DUTY_RANGE_MAX;
	if (vw1 < DUTY_RANGE_MIN) 	vw1 = DUTY_RANGE_MIN;

	MTU3.TGRB = (uint16_t) MTU_CNT_MAX_VAL - (vu1 * MTU_CNT_CENTER_VAL);
    MTU3.TGRD = (uint16_t) MTU_CNT_MAX_VAL - (vu1 * MTU_CNT_CENTER_VAL);
	
    MTU4.TGRA = (uint16_t) MTU_CNT_MAX_VAL - (vv1 * MTU_CNT_CENTER_VAL);
    MTU4.TGRC = (uint16_t) MTU_CNT_MAX_VAL - (vv1 * MTU_CNT_CENTER_VAL);
	
    MTU4.TGRB = (uint16_t) MTU_CNT_MAX_VAL - (vw1 * MTU_CNT_CENTER_VAL);
    MTU4.TGRD = (uint16_t) MTU_CNT_MAX_VAL - (vw1 * MTU_CNT_CENTER_VAL);
}

/***********************************************************************************************************************
* Function Name: User_Motor_Ctrl_Speed
* Description  : 
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/

void User_Motor_Ctrl_Speed(void)
{
	vd1	= vd0;	// Set before value Vd0 to Vd1
	vq1	= vq0;	// Set before value Vq0 to Vq1
	
	/* Speed PI controller (ASR) */
	switch (e_drv_status)
	{
		case DRV_STS_INV_OFF_CURR_CALIB:
			
			n_rpm_ref 	= 0.0;
			n_rpm_err 	= 0.0;
			s_ki_asr	= 0.0;
			break;
			
		case DRV_STS_INV_ON_E_ANG_CALIB:
		
			n_rpm_ref 	= 0.0;
			n_rpm_err 	= 0.0;
			s_ki_asr	= 0.0;
			break;
		
		case DRV_STS_INV_ON_SPEED_CTRL:
			
			n_rpm_err = n_rpm_ref - enc1_n_rpm;	
			break;
	}
	
    s_ki_asr += ki_asr * n_rpm_err;					// Calc coefI
	
    if (s_ki_asr > I_REF_MAX) s_ki_asr = I_REF_MAX;		// Integral limitter (+)
	if (s_ki_asr < I_REF_MIN) s_ki_asr = I_REF_MIN;		// Integral limitter (-)

	i_reasr = s_ki_asr + kp_asr * n_rpm_err;		// Calc coefP and Curr_refarence
    
	if (i_reasr > I_REF_MAX) i_reasr = I_REF_MAX;	// Curr_refarence limitter (+)
	if (i_reasr < I_REF_MIN) i_reasr = I_REF_MIN;	// Curr_refarence limitter (-)
}

/***********************************************************************************************************************
* Function Name: User_3rd_Harmonic_Add
* Description  : 
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/

void User_3rd_Harmonic_Add(void)
{
	float hip_vmax 	= 0.0;	// Buffer for choise max voltage
	float hip_vmin 	= 0.0;	// Buffer for choise min voltage
	float hip_vzero = 0.0;	// Buffer correction phase zero voltage
 
	if ( vu0 > vv0 )
	{
		if (vu0 > vw0 )			// Max = Vu
		{
			hip_vmax = vu0;
	
			if ( vv0 > vw0 )
			{
				hip_vmin = vw0;	// Min = Vw
			}
			else
			{
				hip_vmin = vv0;	// Min = Vv
			}
		}
		else
		{
			hip_vmax = vw0;		// Max = Vw
			hip_vmin = vv0;		// Min = Vv
		}	
	}
	else
	{
		if (vv0 > vw0 )			// Max = Vv
		{
			hip_vmax = vv0;
	
			if ( vu0 > vw0 )
			{
				hip_vmin = vw0;	// Min = Vw
			}
			else
			{
				hip_vmin = vu0;	// Min = Vu
			}
		}
		else
		{
			hip_vmax = vw0;		// Max = Vw
			hip_vmin = vu0;		// Min = Vu
		}
	}
  
	hip_vzero = (hip_vmax + hip_vmin) * 0.5;	// Calc correction phase zero voltage
	
 	vu1 = vu0 - hip_vzero;
	vv1 = vv0 - hip_vzero;
	vw1 = vw0 - hip_vzero;
}
