// テーブルジャンプの実験1
/*
 * Copyright (c) 2023 Afrel Co., Ltd. 
 * All rights reserved
 */
#include <stdlib.h>
#include <kernel.h>

#include <spike/hub/system.h>

#include <tablejump1.h>

#include "spike/pup/motor.h"
#include "spike/pup/colorsensor.h"
#include "spike/pup/forcesensor.h"
#include "spike/pup/ultrasonicsensor.h"

#include "spike/hub/battery.h"
#include "spike/hub/button.h"
#include "spike/hub/display.h"
#include "spike/hub/imu.h"
#include "spike/hub/light.h"
#include "spike/hub/speaker.h"

#include <pbio/color.h>

pup_motor_t *motorA;             //モータAを使う変数
pup_motor_t *motorB;             //モータBを使う変数
pup_device_t *ColorSensor;       //カラーセンサーを使う変数
pup_device_t *ForceSensor;       //フォースセンサーを使う変数
pup_device_t *UltraSonicSensor;  //距離センサーを使う変数

// ----関数1
void func1(void)
{
  hub_display_text("1", 1000, 200);
}

// ----関数2
void func2(void)
{
  hub_display_text("2", 1000, 200);
}

// ----関数3
void func3(void)
{
  hub_display_text("3", 1000, 200);
}

// 関数のテーブル
void (*func_table[])(void) = {
  func1,
  func2,
  func3
};

// メイン
void Main(intptr_t exinf)
{
  int i;
  while(1){
    for(i=0; i<3; i++){
      func_table[i]();     // テーブルジャンプ
      dly_tsk(1000000);    // 1秒待ちます
    }
  }

  //プログラムを終了します
  exit(0);
}
