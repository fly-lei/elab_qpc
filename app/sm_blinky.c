// app/sm_blinky.c
#include "qpc.h"
#include "elab_device.h"
#include <stdbool.h>
#include <stdio.h>
#include "app_events.h"
Q_DEFINE_THIS_MODULE("sm_blinky")

/* 1. 定义 Blinky 状态机对象 */
typedef struct {
    QActive super;
    QTimeEvt timeEvt;       // 定时器事件
    bool led_state;         // 内部状态
    elab_device_t *led_dev; // 虚拟设备句柄
} Blinky;

static Blinky l_blinky; // 静态实例

QActive * const AO_Blinky = &l_blinky.super;

/* 状态函数前置声明 */
static QState Blinky_initial(Blinky * const me, void const * const par);
static QState Blinky_active(Blinky * const me, QEvt const * const e);

/* 2. 状态机启动与构造 */
void Blinky_ctor(void) {
    Blinky *me = &l_blinky;
    QActive_ctor(&me->super, Q_STATE_CAST(&Blinky_initial));
    QTimeEvt_ctorX(&me->timeEvt, &me->super, TIMEOUT_SIG, 0U); // 信号 TIMEOUT_SIG
}

/* 3. 初始伪状态 (只执行一次) */
static QState Blinky_initial(Blinky * const me, void const * const par) {
    (void)par;
    // 寻找 VFS 设备节点
    me->led_dev = elab_device_find("led_status");
    /* 🔴 探针 1：看状态机是否被启动，设备指针是否为空 */
    // printf(">>> DEBUG [AO]: Blinky_initial entered! led_dev = %p\n", (void*)me->led_dev);
    if (me->led_dev) {
        elab_device_open(me->led_dev); // 打开设备
    }
    static QEvt const startEvt = QEVT_INITIALIZER(START_SIG);
    QACTIVE_POST(&me->super, &startEvt, me);
    
    return Q_TRAN(&Blinky_active);
    // // 启动周期性定时器 (假设 系统节拍是 1ms，这里定时 500ms)
    // QTimeEvt_armX(&me->timeEvt, 500U, 500U);
    // return Q_TRAN(&Blinky_active);
}

/* 4. 活动状态 (循环处理事件) */
static QState Blinky_active(Blinky * const me, QEvt const * const e) {
    /* 🔴 探针 2：看状态机是否真的收到了事件 */
    // printf(">>> DEBUG [AO]: Blinky_active received SIG = %d\n", e->sig);
    switch (e->sig) {

        case START_SIG: {
            /* 此时 QF_run() 已经开始运行，时间引擎已就绪，安全启动定时器！ */
            QTimeEvt_armX(&me->timeEvt, 500U, 500U);
       
            return Q_HANDLED();
            
        }
        case TIMEOUT_SIG: { // 定时器滴答事件到达
            me->led_state = !me->led_state; // 逻辑翻转
            
            if (me->led_dev) {
                // 将布尔值通过 VFS 写入底层
                elab_device_write(me->led_dev, 0, &me->led_state, sizeof(bool));
            }
            return Q_HANDLED();
            
        }
    }
    return Q_SUPER(&QHsm_top);
}