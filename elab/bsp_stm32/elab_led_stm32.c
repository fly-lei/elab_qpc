// elab/bsp_stm32/elab_led_stm32.c
#include "elab_device.h"
#include "gpio.h" // CubeMX 生成的头文件 (安全隔离区)
#include <stdbool.h>

static elab_device_t led_device;
static elab_err_t led_enable(elab_device_t *dev, bool status) {

    return ELAB_OK;
}


/* STM32 下的真实写操作：操作寄存器/HAL库 */

static int led_write(elab_device_t *dev, uint32_t pos, const void *buffer, uint32_t size) {
    bool state = *(bool *)buffer;
    // 假设你的 LED 接在 PB2 上
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
    return size;
}

static  const elab_dev_ops_t led_ops = {
    .enable = led_enable,  /* 填补空缺，消灭断言炸弹！ */
    .write  = led_write
};



/* 如果有 eLab 的链接器魔法，这里可以用 INIT_EXPORT */
 void led_hw_init(void) {
    /* 1. 绑定操作接口 */
    led_device.ops = &led_ops;
    
    /* 2. 构造属性 */
    static elab_device_attr_t attr = {
        .name = "led_status",
        .sole = false          /* 设为独占设备 */
    };
    
    /* 3. 调用 2 个参数的注册函数 */
    elab_device_register(&led_device, &attr);
}

// ✨ 关键行：只需这句，系统启动时就会自动调用 led_hw_init
ELAB_INIT_EXPORT(led_hw_init,EXPORT_DRVIVER);