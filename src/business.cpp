#include "business.hpp"
#include "screens.h"

i2c_master_dev_handle_t ina226::ina226_dev_handle=NULL;

esp_err_t ina226::ina226_write(uint8_t add,uint16_t value){
    uint8_t buf[3]={add,(uint8_t)(value>>8),(uint8_t)(value&0xff)};       //ina226寄存器为大端，esp32是小端
    return i2c_master_transmit(ina226_dev_handle,buf,sizeof(buf),-1);
}

esp_err_t ina226::ina226_read(uint8_t add,uint16_t *raw){
    uint8_t rx_buf[2];
    esp_err_t ret=i2c_master_transmit_receive(ina226_dev_handle,&add,sizeof(add),rx_buf,sizeof(rx_buf),-1);
    if(ret!=ESP_OK)return ret;
    *raw=((uint16_t)rx_buf[0]<<8)|rx_buf[1];
    return ESP_OK;
}
esp_err_t ina226::ina226_config(void){
    return ina226_write(INA226_CONF,0x44df);                    //16 次平均、588µs 转换时间、分流与总线连续测量  
}

esp_err_t ina226::ina226_calibration(void){
    uint16_t cal_value=(uint16_t)( 0.00512f/ ( (float)CURRENT_LSB* R_shunt) );
    return ina226_write(INA226_CALIBRATION,cal_value);
}

ina226& ina226::GetInstance(){
    static ina226 instance;
    return instance;
}

void ina226::bsp_ina226_init(void){
    i2c_master_bus_handle_t i2c_bus_handle=NULL;

    ESP_ERROR_CHECK( i2c_master_get_bus_handle(I2C_NUM_0,&i2c_bus_handle) );

    i2c_device_config_t i2c_dev_conf={};
    i2c_dev_conf={
        .dev_addr_length=I2C_ADDR_BIT_LEN_7,
        .device_address=INA226_ADD,
        .scl_speed_hz=100000
    };
    esp_err_t ret=i2c_master_bus_add_device(i2c_bus_handle,&i2c_dev_conf,&ina226_dev_handle);
    if(ret!=ESP_OK){
        printf("[I2C_ina226 ERROR] I2C dev add failtur! failure: %s\n", esp_err_to_name(ret));
        return;
    }
    else printf("[I2C_ina226 ok] I2C dev add success!\n");
    esp_err_t cfg_ret= ina226_config();
    esp_err_t cal_ret = ina226_calibration();
    if(cal_ret!=ESP_OK||cfg_ret!=ESP_OK){
        printf("[I2C_ina226 ERROR] config/calibration fail! cfg:%s cal:%s\n",esp_err_to_name(cfg_ret), esp_err_to_name(cal_ret));
    }
    else printf("cfg and cal ok\n");
    // VoltapgeGet();
    // CurrentGet();
    // EstimateTrait();
}

void ina226::VoltageGet(){
    uint16_t v_cur;
    if(ina226_read(INA226_VOLTAGE,&v_cur)!=ESP_OK)return;
    v=(float)v_cur*0.00125;
    printf("v=%.2f\n",v);
    lv_label_set_text_fmt(objects.voltage,"voltage:%.2f",v);
}

void ina226::CurrentGet(){
    uint16_t i_cur;
    if(ina226_read(INA226_CURRENT,&i_cur)!=ESP_OK)return;
    i=(float)( (int16_t)i_cur*CURRENT_LSB );
    printf("i=%.2f\n",i);
    lv_label_set_text_fmt(objects.amp,"amp:%.2f",i);
}

void ina226::EstimateCoulomb(){
    if(i>0.001f)soc=soc-( i*dt /(Cn*3600));                  //放电
    else if(i<-0.001f)soc=soc-( 0.995*i*dt /(Cn*3600));      //充电
    else EstimateTrait();
    lv_label_set_text_fmt(objects.voltage_percentage,"%.0f%",soc*100);
    lv_arc_set_value(objects.battery_curve,soc*100);
}

void ina226::EstimateTrait(){
    soc=v/3.7;
    lv_label_set_text_fmt(objects.voltage_percentage,"%.0f",soc*100);
    lv_arc_set_value(objects.battery_curve,soc*100);
}

void ina226::Alarm(){

}

void ina226::CollectionTask(){
    VoltageGet();
    CurrentGet();
    EstimateCoulomb();
}





