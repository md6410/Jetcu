#include "main.h"




#define PWM_MAX 65535




/**
 * @brief Convert a motor angle into a–ß components.
 *
 * @param angle   Motor angle in radians.
 * @param alpha   Pointer to store the computed a component.
 * @param beta    Pointer to store the computed ß component.
 *
 * This function calculates a unit vector (a, ß) corresponding to the input angle.
 */
void AngleToAlphaBeta(float angle, float *alpha, float *beta)
{
    // Ensure the angle is in the range [0, 2*pi)
    const float twoPi = 6.28318530718f;
    while(angle < 0.0f)
    {
        angle += twoPi;
    }
    while(angle >= twoPi)
    {
        angle -= twoPi;
    }

    // Calculate the components of the unit vector
    *alpha = cosf(angle);
    *beta  = sinf(angle);
}


// SVPWM function: calculates PWM values for three phases from alpha-beta inputs.
// Assumptions:
//   - The input alpha and beta are normalized (maximum modulation index is 1).
//   - The switching period is normalized to 1 (T = 1).
//   - The function implements a symmetric (full alternating) switching pattern.
void svpwm(float alpha, float beta, uint16_t pwm[3])
{
    // Calculate the magnitude and angle of the reference voltage vector.
    float magnitude = sqrtf(alpha * alpha + beta * beta);
    float angle = atan2f(beta, alpha);
    if (angle < 0)
        angle += 2.0f * M_PI;  // shift angle to [0, 2pi]

    // Determine the sector (0 to 5). Each sector spans 60° (pi/3 radians).
    int sector = (int)(angle / (M_PI / 3.0f));
    
    // Calculate the angle within the current sector.
    float angle_sector = angle - sector * (M_PI / 3.0f);

    // Calculate the active vector times.
    // T1 and T2 are proportional to the sine of the complementary angles.
    float T1 = magnitude * sinf((M_PI / 3.0f) - angle_sector);
    float T2 = magnitude * sinf(angle_sector);
    
    // Calculate zero-vector time (T0).
    float T0 = 1.0f - (T1 + T2);
    
    // Compute the normalized duty cycles for the three phases based on the sector.
    float dutyA, dutyB, dutyC;
    switch (sector)
    {
        case 0:
            dutyA = T1 + T2 + T0 / 2.0f;
            dutyB = T2 + T0 / 2.0f;
            dutyC = T0 / 2.0f;
            break;
        case 1:
            dutyA = T1 + T0 / 2.0f;
            dutyB = T1 + T2 + T0 / 2.0f;
            dutyC = T0 / 2.0f;
            break;
        case 2:
            dutyA = T0 / 2.0f;
            dutyB = T1 + T2 + T0 / 2.0f;
            dutyC = T2 + T0 / 2.0f;
            break;
        case 3:
            dutyA = T0 / 2.0f;
            dutyB = T1 + T0 / 2.0f;
            dutyC = T1 + T2 + T0 / 2.0f;
            break;
        case 4:
            dutyA = T2 + T0 / 2.0f;
            dutyB = T0 / 2.0f;
            dutyC = T1 + T2 + T0 / 2.0f;
            break;
        case 5:
            dutyA = T1 + T2 + T0 / 2.0f;
            dutyB = T0 / 2.0f;
            dutyC = T1 + T0 / 2.0f;
            break;
        default:
            // Fallback to center-aligned if an error occurs.
            dutyA = dutyB = dutyC = 0.5f;
            break;
    }

    // Ensure duty cycles are within [0, 1] (clamping if needed).
    if (dutyA < 0) dutyA = 0;
    if (dutyA > 1) dutyA = 1;
    if (dutyB < 0) dutyB = 0;
    if (dutyB > 1) dutyB = 1;
    if (dutyC < 0) dutyC = 0;
    if (dutyC > 1) dutyC = 1;

    // Scale the normalized duty cycles to the PWM resolution.
    pwm[0] = (uint16_t)(dutyA * PWM_MAX);
    pwm[1] = (uint16_t)(dutyB * PWM_MAX);
    pwm[2] = (uint16_t)(dutyC * PWM_MAX);
}

void Run1(void);
void focRoutine(void){
/*	
	static uint16_t angle =0;
	angle+=5;
	angle%=360;
	
	float   alpha, beta;
	
	AngleToAlphaBeta(angle,&alpha,&beta);
	uint16_t pwm[3]={0,0,0};
	svpwm(alpha, beta,pwm);
	*/
	
//	Run1();
	///setSeperatorBldcSignalFoc(pwm[0],pwm[1],pwm[2]);
		osDelay(OS_TICK_FREQ/50 );
}