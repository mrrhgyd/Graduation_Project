#include "business.hpp"
#include "screens.h"
#include "esp_timer.h"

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

esp_err_t ina226::bsp_ina226_init(void){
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
        return ret;
    }
    else printf("[I2C_ina226 ok] I2C dev add success!\n");
    ret= ina226_config();
    if(ret!=ESP_OK){
        printf("INA226 cfg fail:%s\n",esp_err_to_name(ret));
        return ret;
    }
    ret = ina226_calibration();
    if(ret!=ESP_OK){
        printf("INA226 cal fail:%s\n",esp_err_to_name(ret));
        return ret;
    }
    printf("cfg and cal ok\n");

    bool voltage_ok=VoltageGet();
    bool current_ok=CurrentGet();
    if(voltage_ok&&current_ok)last_sample_us=esp_timer_get_time();
    else {
        //首次读取失败，后续采集任务继续尝试
        last_sample_us=0;
        printf("INA226 init falide\n");
    }

    return ESP_OK;
    // EstimateTrait();
}

bool ina226::VoltageGet(){
    uint16_t v_cur=0;
    esp_err_t ret=ina226_read(INA226_VOLTAGE,&v_cur);
    if(ret!=ESP_OK){
        printf("INA226 Voltage read fail:%s\n",esp_err_to_name(ret));
        return false;
    }
    float v_raw=(float)v_cur*0.00125;           //原始电压
    v=vlotage_filler.update(v_raw,0.15f);       //滤波后的电压
    return true;
}

bool ina226::CurrentGet(){
    uint16_t i_cur=0;
    esp_err_t ret=ina226_read(INA226_CURRENT,&i_cur);
    if(ret!=ESP_OK){
        printf("INA226 current read fail:%s\n",esp_err_to_name(ret));
        return false;
    }
    float i_raw=(float)( (int16_t)i_cur*CURRENT_LSB );
    i=current_filler.update(i_raw,0.30f);
    return true;
}

void ina226::EstimateCoulomb(float elapsed_s){
    if(i>0.001f)soc-=( i*elapsed_s /(Cn*3600));                  //放电
    else if(i<-0.001f)soc-=( 0.995*i*elapsed_s /(Cn*3600));      //充电

    //电流处于死区，不积分
    if(soc>1.0f)soc=1.0f;
    else if(soc<0.0f)soc=0.0f;
}

void ina226::EstimateTrait(){
    soc=v/3.7;
}

void ina226::Alarm(){

}

void ina226::CollectionTask(){
    bool voltage_ok=VoltageGet();
    bool current_ok=CurrentGet();

    if(!voltage_ok||!current_ok)return;

    int64_t now_us=esp_timer_get_time();

    if(last_sample_us==0){
        last_sample_us=now_us;
        return;
    }

    float elapsed_s=(float)(now_us-last_sample_us)/1000000.0f;
    last_sample_us=now_us;
    EstimateCoulomb(elapsed_s);
    // else EstimateTrait();
}

void ina226::UpdateComponent(){
    lv_label_set_text_fmt(objects.voltage,"voltage:%.2f",v);
    lv_label_set_text_fmt(objects.amp,"amp:%.2f",i);
    lv_label_set_text_fmt(objects.voltage_percentage,"%.0f%%",soc*100);
    lv_arc_set_value(objects.battery_curve,soc*100);
}




