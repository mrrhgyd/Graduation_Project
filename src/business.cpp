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
    i2c_master_bus_config_t i2c_conf={};
    i2c_conf={
        .i2c_port=I2C_NUM_0,
        .sda_io_num=(gpio_num_t)INA226_SDA,
        .scl_io_num=(gpio_num_t)INA226_SCL,
        .clk_source=I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt=7,
        .intr_priority=0,
        .trans_queue_depth=0,
        .flags={.enable_internal_pullup=true}
    };
    
    i2c_master_bus_handle_t i2c_bus_handle=NULL;
    esp_err_t ret=i2c_new_master_bus(&i2c_conf,&i2c_bus_handle);
    if(ret!=ESP_OK){
        printf("[I2C_ina226 ERROR] I2C hardware bus create failed! failure: %s\n", esp_err_to_name(ret));
        return;
    }

    i2c_device_config_t i2c_dev_conf={};
    i2c_dev_conf={
        .dev_addr_length=I2C_ADDR_BIT_LEN_7,
        .device_address=INA226_ADD,
        .scl_speed_hz=100000
    };
    ret=i2c_master_bus_add_device(i2c_bus_handle,&i2c_dev_conf,&ina226_dev_handle);
    if(ret!=ESP_OK){
        printf("[I2C_ina226 ERROR] I2C dev add failtur! failure: %s\n", esp_err_to_name(ret));
        return;
    }
    ina226_config();
    ina226_calibration();
}

void ina226::VoltageGet(){
    if(ina226_read(INA226_VOLTAGE,&v)!=ESP_OK)return;
    float v_cur=(float)v*0.00125;
    lv_label_set_text_fmt(objects.voltage,"voltage:%.2f",v_cur);
}

void ina226::CurrentGet(){
    if(ina226_read(INA226_CURRENT,&i)!=ESP_OK)return;
    float i_cur=(float)( (int16_t)i*CURRENT_LSB );
    lv_label_set_text_fmt(objects.amp,"amp:%.2f",i_cur);
}

void ina226::EstimateCoulomb(){
    static float cursoc=1;
    if(i>0.001f)soc=cursoc+( i*dt /(Cn*3600));                  //放电
    else if(i<-0.001f)soc=cursoc+( 0.995*i*dt /(Cn*3600));      //充电
    cursoc=soc;
    lv_label_set_text_fmt(objects.voltage_percentage,"%.0f",soc*100);
    lv_arc_set_value(objects.battery_curve,soc*100);
}

void ina226::EstimateTrait(){
    soc=3.7/v;
}

void ina226::Alarm(){

}

void ina226::CollectionTask(){
    VoltageGet();
    CurrentGet();
    EstimateCoulomb();
}





