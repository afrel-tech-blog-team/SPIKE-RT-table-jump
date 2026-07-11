// テーブルジャンプの実験2
// ジャイロを検出して、その場旋回を繰り返す
/*
 * Copyright (c) 2023 Afrel Co., Ltd. 
 * All rights reserved
 */
#include <stdlib.h>
#include <kernel.h>

#include <spike/hub/system.h>

#include <tablejump2.h>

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

#include <math.h>

#define TIME_3SEC    3000000 // 3秒[マイクロ秒]
#define TIME_1SEC    1000000 // 1秒[マイクロ秒]
#define TIME_100MSEC 100000  // 0.1秒[マイクロ秒]
#define TIME_10MSEC  10000   // 0.01秒[マイクロ秒]

#define TASK_MAX 3  // 最大タスク数

// タスクの構造体
typedef struct {
    long time;   // タスク時刻
    long cycle;  // タスク周期
    int seq;     // シーケンス
    long work;   // ワーク
} TASKINFO;

// グローバル
TASKINFO taskinfo[TASK_MAX]; // タスク用データ
double degree = 0.0;     // ジャイロのヨー軸の絶対角度[度]

// 現在システム時刻の取得
long time_get(void)
{
  SYSTIM st;      // システム時刻の格納領域
  get_tim(&st);   // システム時刻を取得[マイクロ秒]
  return((long)st);
}

// モーターペア制御(左速度,右速度)  単位は[度/秒]
void motor_pair(int left_speed,int right_speed)
{
  if(left_speed==0){
    pup_motor_stop(motorA);    // モーター停止
  }else{
    pup_motor_set_speed(motorA, left_speed);  // モーター速度
  }
  if(right_speed==0){
    pup_motor_stop(motorB);    // モーター停止
  }else{
    pup_motor_set_speed(motorB, right_speed);  // モーター速度
  }
}

// タスク1：ジャイロセンサーの検出
void task_gyro(TASKINFO *p)
{
    float gyro[3];             // ジャイロの角速度×3軸

    hub_imu_get_angular_velocity(gyro); // 角速度を取得
      // ジャイロ角度を加算(ヨー軸)
    degree += (gyro[2] * p->cycle / TIME_1SEC);
}

// タスク2：その場旋回
void task_motor(TASKINFO *p)
{
#define MOT_SPEED   180  // モーター角速度[度/秒]

    switch(p->seq){
    case 0: //----その場旋回、開始
        motor_pair(MOT_SPEED,-MOT_SPEED); // 時計方向に旋回
        p->seq++;
        break;
    case 1: //----その場旋回、完了待ち
        if((-degree)>=180){ // 目標の角度に到着
          motor_pair(0,0); // モーター停止
          p->work = 0;
          p->seq++;
        }
        break;
    case 2: //----3秒待つ
        p->work += p->cycle;
        if(p->work >= TIME_3SEC){
          p->seq++;
        }
        break;
    case 3: //----その場旋回、開始
        motor_pair(-MOT_SPEED,MOT_SPEED); // 反時計方向に旋回
        p->seq++;
        break;
    case 4: //----その場旋回、完了待ち
        if((-degree)<=0){  // 目標の角度に到着
          motor_pair(0,0); // 停止
          p->work = 0;
          p->seq++;
        }
        break;
    case 5: //----3秒待つ
        p->work += p->cycle;
        if(p->work >= TIME_3SEC){
          p->seq = 0;
        }
        break;
    }
}

// タスク3：ライトマトリクスに向き情報を表示する
void task_display(TASKINFO *p)
{
#define BRIGHTNESS  100  // ピクセルの明るさ

    uint8_t row,column;
    double radian;
    double r = 2.4;            // 表示する半径[pixel]

    hub_display_off();   // ピクセルを消灯
    radian = 3.1415 * degree / 180.0; // 角度をラジアンに変換
    row    = (uint8_t)(sin(radian) * r + 2.5);  // 行を算出
    column = (uint8_t)(cos(radian) * r + 2.5);  // 列を算出
    hub_display_pixel(row, column, BRIGHTNESS); // ピクセルを点灯
}

// タスクのテーブル
void (*func_table[])(TASKINFO *) = {
  task_gyro,    // タスク1
  task_motor,   // タスク2
  task_display  // タスク3
};

// タスクの周期
long cycle_table[TASK_MAX]={
  TIME_10MSEC,  // タスク1
  TIME_100MSEC, // タスク2
  TIME_100MSEC  // タスク3
};

// メイン
void Main(intptr_t exinf)
{
  int i;
  long time_now;

  hub_imu_init();    // IMUドライバを初期化

  // モーター初期化
  motorA = pup_motor_init(
    PBIO_PORT_ID_A, PUP_DIRECTION_COUNTERCLOCKWISE); 
  motorB = pup_motor_init(
    PBIO_PORT_ID_B, PUP_DIRECTION_CLOCKWISE);

  // 3秒待ちます
  dly_tsk(3000000);

  time_now = time_get();  // 現在時刻

  // タスク初期化
  for(i=0; i<TASK_MAX; i++){
     // タスク周期
     taskinfo[i].cycle = cycle_table[i];
     // タスク時刻
     taskinfo[i].time = time_now + taskinfo[i].cycle;
     taskinfo[i].seq = 0;
     taskinfo[i].work = 0;
  }

  while(1){
    time_now = time_get();  // 現在時刻
    for(i=0; i<TASK_MAX; i++){
      // タスク時刻を確認
      if(time_now >= taskinfo[i].time){
        func_table[i](&taskinfo[i]);     // テーブルジャンプ
        taskinfo[i].time += taskinfo[i].cycle;
      }
    }
  }

  //プログラムを終了します
  exit(0);
}
