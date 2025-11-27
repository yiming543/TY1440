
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

// 20250911 TY1440 V03 CS:6778
// LED會閃爍  改用PWM控制使duty更穩定
//  T:POS freq 1Khz duty 16.1%

// 20251127 V04 CS:EC91
// DRL POS  Y
// 0   0    OFF
// 0   1    POS
// 1   0    DRL
// 1   1    DRL
// 當有方向燈時POS 不變.
// 當有方向燈時DRL OFF，等待1400ms沒有方向燈再恢復DRL

// PWM 1KHZ (period 1000us)
// POS duty 16% 160us
// DRL dut 100%

// #define _XTAL_FREQ 16000000
// PR2=249
// T2CKPS 1:16; T2OUTPS 1:1; TMR2ON on;
// TOSC = 1/_XTAL_FREQ

// PWM Period = [(PR2 + 1)]* 4 * TOSC *(TMR2 Prescale Value)
// =[(249)+1]*4*TOSC*(16)
// =250*4*TOSC*16
// = 16000 * (1/16000000)
// = (1/1000)Sec
// = 1000us

// duty cycle 16.1% = 1000us * 16% = 160us
// Pulse Width = (PWMxDCH:PWMxDCL<7:6>) *TOSC * (TMR2 Prescale Value)
// 160us /TOSC / (TMR2 Prescale Value) = (PWMxDCH:PWMxDCL<7:6>)
// (PWMxDCH:PWMxDCL<7:6>) = 160us * 16000000 /16
// (PWMxDCH:PWMxDCL<7:6>) = 160us * 1000000
// (PWMxDCH:PWMxDCL<7:6>) = 160
// PWMxDCH *4 = 160
// PWMxDCH = 160/4
// PWMxDCH = 40
// PWMxDCL<7:6> =0

#include "mcc_generated_files/mcc.h"
#include "mcc_generated_files/pin_manager.h"
#include <stdbool.h>
#include <stdint.h>
// Hardware_IO_定義
#define TURN_IN PORTAbits.RA1
#define EN PORTAbits.RA2 // PWM OUT
#define DRL_IN PORTAbits.RA4
#define POS_IN PORTAbits.RA5
#define ON 1
#define OFF 0
#define DUTY_0P (0)
#define DUTY_16P (160)   // 16% 160us
#define DUTY_100P (1000) // 100% 1000us
#define OFF_MODE() PWM1_LoadDutyValue(DUTY_0P)
#define POS_MODE() PWM1_LoadDutyValue(DUTY_16P)
#define DRL_MODE() PWM1_LoadDutyValue(DUTY_100P)

typedef union {
  unsigned char Byte;
  struct {
    unsigned TURN : 1;
    unsigned DRL : 1;
    unsigned POS : 1;
    unsigned bit3 : 1;
    unsigned bit4 : 1;
    unsigned bit5 : 1;
    unsigned bit6 : 1;
    unsigned bit7 : 1;
  };
} FLAG_t;

#define BIT0 0x01
#define BIT1 0x02
#define BIT2 0x04
#define BIT3 0x08
#define BIT4 0x10
#define BIT5 0x20
#define BIT6 0x40
#define BIT7 0x80

enum MODE {
  eOFF = 0,
  ePOS,
  eDRL,
};

// int d = 0;
bool flag_1400ms = 0;
bool fDRL_Disabe = 0;
uint16_t T1400ms_CountDown = 0;
uint8_t T1ms_cnt = 0;
FLAG_t ORB;
FLAG_t TRB;
uint8_t mode = eOFF;
uint8_t mode_old = eOFF;

void TMR0_1msEven(void) {
  T1ms_cnt++;
  if (T1400ms_CountDown >= 1) { // 1400ms
    T1400ms_CountDown--;
  } else {
    T1400ms_CountDown = 0;
    // flag_1400ms = 0;
    fDRL_Disabe = 0;
  }
}

void Debounce(void) {
  uint8_t temp = 0;
  if (TURN_IN == HIGH) {
    temp |= BIT0;
  }
  if (DRL_IN == HIGH) {
    temp |= BIT1;
  }
  if (POS_IN == HIGH) {
    temp |= BIT2;
  }
  if (TRB.Byte ^ temp) {
    TRB.Byte = temp;
  } else {
    ORB.Byte = temp;
  }
}

/*
                         Main application
 */
int main(void) {
  // initialize the device
  SYSTEM_Initialize();
  TMR0_SetInterruptHandler(TMR0_1msEven);

  // Enable the Global Interrupts
  INTERRUPT_GlobalInterruptEnable();
  // Enable the Peripheral Interrupts
  INTERRUPT_PeripheralInterruptEnable();

  OFF_MODE();
  ORB.Byte = 0;
  TRB.Byte = 0;
  fDRL_Disabe = 0;
  Debounce();

  while (1) {
    // debounce IO for 5ms
    if (T1ms_cnt >= 5) {
      T1ms_cnt = 0;
      Debounce();
    }

    // POS 最優先
    if (ORB.DRL == 0 && ORB.POS == 0) {
      mode = eOFF;
    } else if (ORB.DRL == 0 && ORB.POS == 1) {
      mode = ePOS;
    } else if (fDRL_Disabe == 1) {
      mode = eOFF;
      if (ORB.TURN == 1) {
        T1400ms_CountDown = 1400;
        fDRL_Disabe = 1;
      }
    } else if (ORB.TURN == 1) {
      mode = eOFF;
      T1400ms_CountDown = 1400;
      fDRL_Disabe = 1;
    } else if (ORB.DRL == 1) {
      mode = eDRL;
    } else {
      mode = eOFF;
    }

    switch (mode) {
    case eOFF:
      if (mode != mode_old) {
        mode_old = mode;
        OFF_MODE();
      }
      break;
    case eDRL:
      if (mode != mode_old) {
        mode_old = mode;
        DRL_MODE();
      }
      break;

    case ePOS:
      if (mode != mode_old) {
        mode_old = mode;
        POS_MODE();
      }
      break;

    default:
      mode = eOFF;
      if (mode != mode_old) {
        mode_old = mode;
        OFF_MODE();
      }
      break;
    }
  }
  return 0;
}

/**
 End of File
*/