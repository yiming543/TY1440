/**
  Generated Main Source File

  Company:
    Microchip Technology Inc.

  File Name:
    main.c

  Summary:
    This is the main file generated using PIC10 / PIC12 / PIC16 / PIC18 MCUs

  Description:
    This header file provides implementations for driver APIs for all modules
  selected in the GUI. Generation Information : Product Revision  :  PIC10 /
  PIC12 / PIC16 / PIC18 MCUs - 1.81.8 Device            :  PIC12F1501 Driver
  Version    :  2.00
*/

/*
    (c) 2018 Microchip Technology Inc. and its subsidiaries.

    Subject to your compliance with these terms, you may use Microchip software
   and any derivatives exclusively with Microchip products. It is your
   responsibility to comply with third party license terms applicable to your
   use of third party software (including open source software) that may
   accompany Microchip software.

    THIS SOFTWARE IS SUPPLIED BY MICROCHIP "AS IS". NO WARRANTIES, WHETHER
    EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS SOFTWARE, INCLUDING ANY
    IMPLIED WARRANTIES OF NON-INFRINGEMENT, MERCHANTABILITY, AND FITNESS
    FOR A PARTICULAR PURPOSE.

    IN NO EVENT WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE,
    INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY KIND
    WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF MICROCHIP
    HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE FORESEEABLE. TO
    THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP'S TOTAL LIABILITY ON ALL
    CLAIMS IN ANY WAY RELATED TO THIS SOFTWARE WILL NOT EXCEED THE AMOUNT
    OF FEES, IF ANY, THAT YOU HAVE PAID DIRECTLY TO MICROCHIP FOR THIS
    SOFTWARE.
*/
//**********************************************************************************
//          PIC12F1501 Pinout for this example
//                       ----------
//                   Vdd |1      8| GND
//          T IN ->  RA5 |2      7| RA0 ->
//         DT IN ->  RA4 |3      6| RA1 -> TURN_IN
//               ->  RA3 |4      5| RA2 -> EN
//                       ----------
//
//***********************************************************************************
// 20250826 TY1440_V02 CS:B6D8
// 新增功能: 當TURN_IN接高電位時, EN輸出關閉, 並啟動1400ms的延遲計時
// 1400ms內, EN不會因T_IN或DT_IN的狀態而改變
// 1400ms後, EN恢復T_IN或DT_IN的控制
// DT:晝行 duty 100%
// T:POS freq 1Khz duty 16% (160us ON, 840us OFF)

//20250911 TY1440 V03 CS:6778
//LED會閃爍  改用PWM控制使duty更穩定
// T:POS freq 1Khz duty 16.1%

#include "mcc_generated_files/mcc.h"
#include <stdbool.h>
// Hardware_IO_定義
// #define  PORTAbits.RA0   //
#define TURN_IN PORTAbits.RA1 //
#define EN PORTAbits.RA2      //
// #define  PORTAbits.RA3  //
#define DT_IN PORTAbits.RA4 //
#define T_IN PORTAbits.RA5  //
#define ON 1
#define OFF 0
#define DUTY_32P (0x00A1)
#define DUTY_100P (0x03E8)
#define DUTY_0P (0x0000)
#define DRL_MODE() PWM1_LoadDutyValue(DUTY_100P)
#define POS_MODE() PWM1_LoadDutyValue(DUTY_32P)
#define OFF_MODE() PWM1_LoadDutyValue(DUTY_0P)
int d = 0;
bool flag_1400ms = 0;
int T1MS_CNT = 0;

void TMR0_EvenHandler(void) {
  if (T1MS_CNT > 0) { // 1400ms
    T1MS_CNT--;
  } else {
    flag_1400ms = 0;
  }
}

/*
                         Main application
 */
void main(void) {
  // initialize the device
  SYSTEM_Initialize();
  TMR0_SetInterruptHandler(TMR0_EvenHandler);

  // When using interrupts, you need to set the Global and Peripheral
  // Interrupt Enable bits Use the following macros to:

  // Enable the Global Interrupts
  INTERRUPT_GlobalInterruptEnable();

  // Enable the Peripheral Interrupts
  INTERRUPT_PeripheralInterruptEnable();

  // Disable the Global Interrupts
  // INTERRUPT_GlobalInterruptDisable();

  // Disable the Peripheral Interrupts
  // INTERRUPT_PeripheralInterruptDisable();
  OFF_MODE();

  while (1) {
    if (TURN_IN == 0) {
      if (flag_1400ms == 0) {
        if (T_IN == ON && DT_IN == OFF) {
          POS_MODE();
          // EN = ON;
          // __delay_us(160);
          // EN = OFF;
          // __delay_us(840);
        }
        if (DT_IN == ON) {
          DRL_MODE();
          // EN = ON;
          __delay_ms(1);
        }
        if (DT_IN == OFF && T_IN == OFF) {
          OFF_MODE();
          // EN = OFF;
        }
      } else {
        OFF_MODE();
        // EN = OFF;
      }
    } else {
      OFF_MODE();
      // EN = OFF;
      flag_1400ms = 1;
      T1MS_CNT = 1400;
    }
  }
}

/**
 End of File
*/