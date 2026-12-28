#ifndef _BUSINESS_H_
#define _BUSINESS_H_

#ifdef __cplusplus
extern "C"{
#endif

#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

#define INA226_SDA              16
#define INA226_SCL              15
#define INA226_ADD              0X40                //INA226地址
#define INA226_CONF             0X00                //配置寄存器地址
#define INA226_VOLTAGE          0x02                //总线电压寄存器
#define INA226_CURRENT          0x04                //电流寄存器
#define INA226_CALIBRATION      0x05                //校准寄存器
#define R_shunt                 0.1f                //采样电阻
#define CURRENT_LSB             0.0001f             //电流分辨率为0.1mA         current_lsb=最大电流/2^15
#define Cn                      13680/3.7/1000      //电池最大容量Ah
#define dt                      0.05                //采样时间50ms


class ina226{
private:
    static i2c_master_dev_handle_t ina226_dev_handle;
    float i;                                                //电流
    float v;                                                //电压
    float soc;                                              //电量

/**
 * @brief 写入数据
 * @param add 地址
 * @param value 传输的数值
 * @return 返回错误代码值
 */
    esp_err_t ina226_write(uint8_t add,uint16_t value);

/**
 * @brief 读取数据
 * @param add 地址
 * @param raw 存储数据
 * @return 返回错误代码值
 */
    esp_err_t ina226_read(uint8_t add,uint16_t *raw);

/**
 * @brief 配置配置寄存器
 * @return 返回错误代码值
 */
    esp_err_t ina226_config(void);

/**
 * @brief 配置基准寄存器
 * @return 返回错误代码值
 */
    esp_err_t ina226_calibration(void);

/**
 * @brief 获取电压
 * @param 
 */
    void VoltageGet();

/**
 * @brief 获取电流
 */
    void CurrentGet();

    ina226()=default;
    ~ina226()=default;

    //禁止拷贝构造、赋值操作
    ina226(const ina226&)=delete;
    ina226& operator=(const ina226&)=delete;
public:
/**
 * @brief 单例构造函数
 */
    static ina226& GetInstance(void);

/**
 * @brief 初始化INA226电压电流采集模块
 */
void bsp_ina226_init(void);

/**
 * @brief 电量估算-库伦积分法
 * @param
 */
    void EstimateCoulomb();

/**
 * @brief 电量估算-电压特性法
 * @param
 */
    void EstimateTrait();

/**
 * @brief 告警处理
 * @param
 */
    void Alarm();

/**
 * @brief 电压电流采集任务
 */
    void CollectionTask(void);
};



#ifdef __cplusplus
}
#endif






#endif