#include "stm32f1xx_hal.h"                  // Device header
#include "stdint.h"
#include "max30102.h"
#include "MyI2C.h"
#include <stdbool.h>

/*
 * @brief   MAX30102总线写函数
 * @param  Register_Address: 寄存器地址  
 * @param  Word_Data: 要写入的数据
 * 该函数用于MAX30102寄存器的写操作，用于MAX的初始化配置中
*/
uint8_t max30102_Bus_Write(uint8_t Register_Address, uint8_t Word_Data)
{

    /*第一步：启动时序*/
    MyI2C_Start();
    /*第二步：发送设备地址*/
    MyI2C_SendByte(MAX30102_WRITE_ADDR|I2C_WR); // 发送设备地址+写位
    /*第三步：接收从机的应答信号*/
    if (!MAX30102_WaitAck())//如果返回错误，进入判断
    {
        MyI2C_Stop();
        return 0; // 返回错误
    }
    MyI2C_SendByte(Register_Address); // 发送寄存器地址
    /*第五步：接收从机的应答信号*/
    if (!MAX30102_WaitAck())//如果返回错误，进入判断
    {
        MyI2C_Stop();
        return 0; // 返回错误
    }
    /*第六步：发送字节数据*/
    MyI2C_SendByte(Word_Data); // 发送数据
    /*第七步：接收从机的应答信号*/

    if (!MAX30102_WaitAck())//如果返回错误，进入判断
    {
        MyI2C_Stop();
        return 0; // 返回错误
    }
    /*第八步：发送停止信号*/
    MyI2C_Stop(); // 发送停止信号
    return 1; // 返回成功
}
/*
    * @brief  MAX30102寄存器读函数
    * @param  address: 要读取的寄存器地址
    * @retval data: 读取到的数据
    */
uint8_t MAX30102_ReadRegister(uint8_t address)
{
    uint8_t data = 0;

    //先锁定要读的寄存器地址

    /*第一步：启动I2C **/ 
    MyI2C_Start();

    /*第二步：发送从机地址*/
    MyI2C_SendByte(MAX30102_I2C_ADDRESS); // 发送设备地址

    /*第三步：发送ack信号*/
    if (!MAX30102_WaitAck())//如果返回错误，进入判断
    {
        MyI2C_Stop();
        return 0; // 返回错误
    }
    /*第四步：发送寄存器地址*/
    MyI2C_SendByte(address); // 发送寄存器地址
    /*第五步：接收从机的应答信号*/
    if (!MAX30102_WaitAck())//如果返回错误，进入判断
    {
        MyI2C_Stop();
        return 0; // 返回错误
    }

    /*第六步：发送重复起始信号*/
    MyI2C_Start(); // 重新发送起始信号
    /*第七步：发送从机地址+读位*/
    MyI2C_SendByte(MAX30102_I2C_ADDRESS | I2C_RD); // 发送设备地址和读位
    /*第八步：接收从机的应答信号*/
    if (!MAX30102_WaitAck())//如果返回错误，进入判断
    {
        MyI2C_Stop();
        return 0; // 返回错误
    } // 等待从机应答
    /*第九步：接收数据*/
    data = MyI2C_ReceiveByte(); // 接收数据,主机将控制权交给从机
    /*第十步：选择发送NACK信号，表示不再接收数据*/
    MyI2C_SendAck(1); // 发送NACK信号，表示不再接收数据
    /*第十一步：发送停止信号*/
    MyI2C_Stop(); // 发送停止信号

    return data; // 返回接收到的数据
}

/*
* @brief  MAX30102初始化函数
* @param  无
* @retval 无
*/

bool maxim_max30102_init()
{
    MAX30102_Reset(); // 复位传感器，确保从一个已知状态开始配置
  
  // 配置中断使能寄存器1：开启 FIFO 满（Almost Full）中断和 FIFO 数据就绪（Data Ready）中断
  if(!max30102_Bus_Write(REG_INTR_ENABLE_1, 0xc0)) 
    return false;
    
  // 配置中断使能寄存器2：关闭该寄存器对应的所有中断源
  if(!max30102_Bus_Write(REG_INTR_ENABLE_2, 0x00)) 
    return false;
    
  // 复位 FIFO 写指针，清零
  if(!max30102_Bus_Write(REG_FIFO_WR_PTR, 0x00))  
    return false;
    
  // 复位溢出计数器，清零
  if(!max30102_Bus_Write(REG_OVF_COUNTER, 0x00))  
    return false;
    
  // 复位 FIFO 读指针，清零
  if(!max30102_Bus_Write(REG_FIFO_RD_PTR, 0x00))  
    return false;
    
  // 配置 FIFO：
  // 样本平均值 = 1 (不平均)，禁止 FIFO 自动翻转 (满后不覆盖)，FIFO 几乎满阈值 = 17 (0x0f + 1)
  if(!max30102_Bus_Write(REG_FIFO_CONFIG, 0x0f))  
    return false;
    
  // 配置工作模式：
  // 0x02 = 仅红光模式, 0x03 = SpO2 模式 (红光+红外), 0x07 = 多LED模式
  if(!max30102_Bus_Write(REG_MODE_CONFIG, 0x03))   
    return false;
    
  // 配置 SPO2 设置：
  // ADC 采样范围 = 4096nA, 采样率 = 100 Hz, LED 脉冲宽度 = 400uS (16-bit 分辨率)
  if(!max30102_Bus_Write(REG_SPO2_CONFIG, 0x27))  
    return false;
  
  // 设置 LED1 (红光) 脉冲幅度 (电流)：选择约 7mA 的值
  if(!max30102_Bus_Write(REG_LED1_PA, 0x24))   
    return false;
    
  // 设置 LED2 (红外) 脉冲幅度 (电流)：选择约 7mA 的值
  if(!max30102_Bus_Write(REG_LED2_PA, 0x24))   
    return false;
    
  // 设置 PROX_INT (辅助灯/环境光) 脉冲幅度 (电流)：选择约 25mA 的值
  if(!max30102_Bus_Write(REG_PILOT_PA, 0x7f))   
    return false;
    
  return true;  
}

/*
    * @brief  MAX30102复位函数
    * @param  无
    * @retval 无
    * 该函数通过向 MODE_CONFIG 寄存器写入特定值来复位 MAX30102 传感器。
    * 首先写入 0x80 来触发复位，然后写入 0x40 来完成复位过程。
    */
void MAX30102_Reset(void)
{
	max30102_Bus_Write(REG_MODE_CONFIG,0x80);
	max30102_Bus_Write(REG_MODE_CONFIG,0x40);
}

/**
 * @brief  从 MAX30102 FIFO 读取多个字节数据
 * @param  pBuffer: 数据存储的数组
 * @param  NumByteToRead: 要读取的字节数 (例如读1个样本就是6)
 * @retval 无
 */
void MAX30102_Read_FIFO_Buffer(uint8_t *pBuffer, uint8_t NumByteToRead)
{
    uint8_t i = 0;
    // 1. 发送起始信号
    MyI2C_Start();
    
    // 2. 发送设备地址 + 写 (0)
    MyI2C_SendByte(MAX30102_I2C_ADDRESS);
    // 等待应答...
    if (!MAX30102_WaitAck())//如果返回错误，进入判断
    {
        MyI2C_Stop();
        return; // 返回错误
    }

    // 3. 发送寄存器地址 (FIFO 数据寄存器 0x07)
    MyI2C_SendByte(REG_FIFO_DATA); // 0x07
    // 等待应答...
    if (!MAX30102_WaitAck())//如果返回错误，进入判断
    {
        MyI2C_Stop();
        return; // 返回错误
    }

    // 4. 发送重复起始信号 (Restart)
    MyI2C_Start();
    
    // 5. 发送设备地址 + 读 (1)
    MyI2C_SendByte(MAX30102_I2C_ADDRESS | I2C_RD);
    // 等待应答...
    if (!MAX30102_WaitAck())//如果返回错误，进入判断
    {
        MyI2C_Stop();
        return; // 返回错误
    }
    // 6. 循环读取数据
    for (i = 0; i < NumByteToRead; i++)
    {
        // 读取一个字节
        pBuffer[i] = MyI2C_ReceiveByte();
        
        // 判断是不是最后一个字节
        if (i == (NumByteToRead - 1))
        {
            // 如果是最后一个，发送 NACK (表示结束)
            MyI2C_SendAck(1); 
        }
        else
        {
            // 如果不是最后一个，发送 ACK (表示继续)
            MyI2C_SendAck(0); 
        }
    }
    
    // 7. 发送停止信号
    MyI2C_Stop();
}

// 汉明窗系数数组，用于信号滤波
// 原始计算公式：Hamm = long16(512 * hamming(5)')
const uint16_t auw_hamm[31]={ 41,    276,    512,    276,     41 }; 

// 血氧查找表
// 数据基于公式计算：-45.060*ratioAverage*ratioAverage + 30.354*ratioAverage + 94.845
// 为了避免在单片机上进行复杂的浮点运算，直接查表获取血氧值
const uint8_t uch_spo2_table[184]={ 95, 95, 95, 96, 96, 96, 97, 97, 97, 97, 97, 98, 98, 98, 98, 98, 99, 99, 99, 99, 
                            99, 99, 99, 99, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 
                            100, 100, 100, 100, 99, 99, 99, 99, 99, 99, 99, 99, 98, 98, 98, 98, 98, 98, 97, 97, 
                            97, 97, 96, 96, 96, 96, 95, 95, 95, 94, 94, 94, 93, 93, 93, 92, 92, 92, 91, 91, 
                            90, 90, 89, 89, 89, 88, 88, 87, 87, 86, 86, 85, 85, 84, 84, 83, 82, 82, 81, 81, 
                            80, 80, 79, 78, 78, 77, 76, 76, 75, 74, 74, 73, 72, 72, 71, 70, 69, 69, 68, 67, 
                            66, 66, 65, 64, 63, 62, 62, 61, 60, 59, 58, 57, 56, 56, 55, 54, 53, 52, 51, 50, 
                            49, 48, 47, 46, 45, 44, 43, 42, 41, 40, 39, 38, 37, 36, 35, 34, 33, 31, 30, 29, 
                            28, 27, 26, 25, 23, 22, 21, 20, 19, 17, 16, 15, 14, 12, 11, 10, 9, 7, 6, 5, 
                            3, 2, 1 } ;
                            
// 全局变量定义
static  int32_t an_dx[ BUFFER_SIZE-MA4_SIZE]; // 存储信号差分值 (delta)
static  int32_t an_x[ BUFFER_SIZE]; // 存储红外光 (IR) 信号
static  int32_t an_y[ BUFFER_SIZE]; // 存储红光 (Red) 信号

/**
 * \brief        计算心率和血氧饱和度
 * \par          详细说明
 *               通过检测 PPG 信号周期的波峰，以及对应的红光/红外光信号的交流(AC)与直流(DC)分量，
 *               计算出血氧饱和度(SpO2)的比值。
 *               由于该算法主要针对 Arm M0/M3 等资源受限的单片机，直接计算公式容易因寄存器溢出而失去精度。
 *               因此，预先将准确的血氧值计算好并存储在 uch_spo2_table[] 表中，通过查表法获取结果。
 *
 * \param[in]    *pun_ir_buffer      - 红外光传感器数据缓冲区
 * \param[in]    n_ir_buffer_length  - 红外光传感器数据缓冲区长度
 * \param[in]    *pun_red_buffer     - 红光传感器数据缓冲区
 * \param[out]   *pn_spo2            - 计算出的血氧值
 * \param[out]   *pch_spo2_valid     - 1 表示计算出的血氧值有效
 * \param[out]   *pn_heart_rate      - 计算出的心率值
 * \param[out]   *pch_hr_valid       - 1 表示计算出的心率值有效
 *
 * \retval       无
 **/
void maxim_heart_rate_and_oxygen_saturation(uint32_t *pun_ir_buffer,  int32_t n_ir_buffer_length, uint32_t *pun_red_buffer, int32_t *pn_spo2, int8_t *pch_spo2_valid, 
                              int32_t *pn_heart_rate, int8_t  *pch_hr_valid)
{
    uint32_t un_ir_mean ,un_only_once ;
    int32_t k ,n_i_ratio_count;
    int32_t i, s, m, n_exact_ir_valley_locs_count ,n_middle_idx;
    int32_t n_th1, n_npks,n_c_min;      
    int32_t an_ir_valley_locs[15] ;
    int32_t an_exact_ir_valley_locs[15] ;
    int32_t an_dx_peak_locs[15] ;
    int32_t n_peak_interval_sum;
    
    int32_t n_y_ac, n_x_ac;
    int32_t n_spo2_calc; 
    int32_t n_y_dc_max, n_x_dc_max; 
    int32_t n_y_dc_max_idx, n_x_dc_max_idx; 
    int32_t an_ratio[5],n_ratio_average; 
    int32_t n_nume,  n_denom ;
    
    // --- 1. 信号预处理：去除红外信号的直流(DC)分量 ---
    un_ir_mean =0; 
    for (k=0 ; k<n_ir_buffer_length ; k++ ) un_ir_mean += pun_ir_buffer[k] ;
    un_ir_mean =un_ir_mean/n_ir_buffer_length ; // 计算信号均值
    for (k=0 ; k<n_ir_buffer_length ; k++ )  an_x[k] =  pun_ir_buffer[k] - un_ir_mean ; // 去除直流基线
    
    // --- 2. 4点移动平均滤波 ---
    for(k=0; k< BUFFER_SIZE-MA4_SIZE; k++){
        n_denom= ( an_x[k]+an_x[k+1]+ an_x[k+2]+ an_x[k+3]);
        an_x[k]=  n_denom/(int32_t)4; 
    }

    // --- 3. 计算平滑后信号的差分 ---
    for( k=0; k<BUFFER_SIZE-MA4_SIZE-1;  k++)
        an_dx[k]= (an_x[k+1]- an_x[k]);

    // --- 4. 对差分信号进行2点移动平均 ---
    for(k=0; k< BUFFER_SIZE-MA4_SIZE-2; k++){
        an_dx[k] =  ( an_dx[k]+an_dx[k+1])/2 ;
    }
    
    // --- 5. 应用汉明窗并翻转波形 ---
    // 翻转波形是为了能使用峰值检测算法来检测波谷（脉搏波的特征点）
    for ( i=0 ; i<BUFFER_SIZE-HAMMING_SIZE-MA4_SIZE-2 ;i++){
        s= 0;
        for( k=i; k<i+ HAMMING_SIZE ;k++){
            s -= an_dx[k] *auw_hamm[k-i] ; // 卷积计算并翻转符号
        }
        an_dx[i]= s/ (int32_t)1146; // 除以汉明窗系数之和 (41+276+512+276+41 = 1146)
    }

    // --- 6. 计算峰值检测的阈值 ---
    n_th1=0; 
    for ( k=0 ; k<BUFFER_SIZE-HAMMING_SIZE ;k++){
        // 计算差分信号绝对值的均值作为阈值
        n_th1 += ((an_dx[k]>0)? an_dx[k] : ((int32_t)0-an_dx[k])) ;
    }
    n_th1= n_th1/ ( BUFFER_SIZE-HAMMING_SIZE);
    
    // --- 7. 寻找峰值 ---
    // 参数：峰值位置数组, 峰值数量, 信号数据, 数据长度, 阈值, 最小峰值间距, 最大峰值数
    maxim_find_peaks( an_dx_peak_locs, &n_npks, an_dx, BUFFER_SIZE-HAMMING_SIZE, n_th1, 8, 5 );

    // --- 8. 计算心率 ---
    n_peak_interval_sum =0;
    if (n_npks>=2){
        // 计算相邻峰值之间的平均间隔
        for (k=1; k<n_npks; k++)
            n_peak_interval_sum += (an_dx_peak_locs[k]-an_dx_peak_locs[k -1]);
        n_peak_interval_sum=n_peak_interval_sum/(n_npks-1);
        *pn_heart_rate=(int32_t)(6000/n_peak_interval_sum); // 转换为每分钟心跳次数 (BPM)
        *pch_hr_valid  = 1; // 心率有效
    }
    else  {
        *pn_heart_rate = -999; // 无法计算心率
        *pch_hr_valid  = 0; // 心率无效
    }
            
    // 将检测到的差分信号峰值位置映射回原始红外信号的波谷位置
    for ( k=0 ; k<n_npks ;k++)
        an_ir_valley_locs[k]=an_dx_peak_locs[k]+HAMMING_SIZE/2; 

    // --- 9. 准备原始红光和红外光数据 ---
    for (k=0 ; k<n_ir_buffer_length ; k++ )  {
        an_x[k] =  pun_ir_buffer[k] ; // IR
        an_y[k] =  pun_red_buffer[k] ; // Red
    }

    // --- 10. 在粗略波谷附近寻找精确的最小值 ---
    n_exact_ir_valley_locs_count =0; 
    for(k=0 ; k<n_npks ;k++){
        un_only_once =1;
        m=an_ir_valley_locs[k];
        n_c_min= 16777216;// 初始化为一个很大的数 (2^24)
        // 在粗略波谷位置前后5个点的范围内搜索
        if (m+5 <  BUFFER_SIZE-HAMMING_SIZE  && m-5 >0){
            for(i= m-5;i<m+5; i++)
                if (an_x[i]<n_c_min){
                    if (un_only_once >0){
                       un_only_once =0; // 标记已找到
                   } 
                   n_c_min= an_x[i] ;
                   an_exact_ir_valley_locs[k]=i; // 记录精确位置
                }
            if (un_only_once ==0)
                n_exact_ir_valley_locs_count ++ ;
        }
    }
    
    // 如果找到的精确波谷少于2个，无法计算血氧
    if (n_exact_ir_valley_locs_count <2 ){
       *pn_spo2 =  -999 ; 
       *pch_spo2_valid  = 0; 
       return;
    }
    
    // --- 11. 对原始红光和红外光信号进行4点移动平均 ---
    for(k=0; k< BUFFER_SIZE-MA4_SIZE; k++){
        an_x[k]=( an_x[k]+an_x[k+1]+ an_x[k+2]+ an_x[k+3])/(int32_t)4;
        an_y[k]=( an_y[k]+an_y[k+1]+ an_y[k+2]+ an_y[k+3])/(int32_t)4;
    }

    // --- 12. 使用精确的波谷位置，计算血氧比值 ---
    n_ratio_average =0; 
    n_i_ratio_count =0; 
    
    // 初始化比值数组
    for(k=0; k< 5; k++) an_ratio[k]=0;
    
    // 检查波谷位置是否越界
    for (k=0; k< n_exact_ir_valley_locs_count; k++){
        if (an_exact_ir_valley_locs[k] > BUFFER_SIZE ){             
            *pn_spo2 =  -999 ; 
            *pch_spo2_valid  = 0; 
            return;
        }
    }
    
    // 在两个波谷之间寻找信号的最大值 (即波峰)，用于计算AC和DC分量
    for (k=0; k< n_exact_ir_valley_locs_count-1; k++){
        n_y_dc_max= -16777216 ; // 红光直流最大值
        n_x_dc_max= - 16777216; // 红外光直流最大值
        
        // 如果两个波谷之间的距离大于10，才进行计算
        if (an_exact_ir_valley_locs[k+1]-an_exact_ir_valley_locs[k] >10){
            for (i=an_exact_ir_valley_locs[k]; i< an_exact_ir_valley_locs[k+1]; i++){
                if (an_x[i]> n_x_dc_max) {n_x_dc_max =an_x[i];n_x_dc_max_idx =i; }
                if (an_y[i]> n_y_dc_max) {n_y_dc_max =an_y[i];n_y_dc_max_idx=i;}
            }
            
            // --- 计算红光交流分量 (AC) ---
            // 使用线性插值法估算波谷到波峰的基线
            n_y_ac= (an_y[an_exact_ir_valley_locs[k+1]] - an_y[an_exact_ir_valley_locs[k] ] )*(n_y_dc_max_idx -an_exact_ir_valley_locs[k]);
            n_y_ac=  an_y[an_exact_ir_valley_locs[k]] + n_y_ac/ (an_exact_ir_valley_locs[k+1] - an_exact_ir_valley_locs[k])  ; 
            n_y_ac=  an_y[n_y_dc_max_idx] - n_y_ac;    // 用峰值减去基线得到交流分量
            
            // --- 计算红外光交流分量 (AC) ---
            n_x_ac= (an_x[an_exact_ir_valley_locs[k+1]] - an_x[an_exact_ir_valley_locs[k] ] )*(n_x_dc_max_idx -an_exact_ir_valley_locs[k]);
            n_x_ac=  an_x[an_exact_ir_valley_locs[k]] + n_x_ac/ (an_exact_ir_valley_locs[k+1] - an_exact_ir_valley_locs[k]); 
            n_x_ac=  an_x[n_y_dc_max_idx] - n_x_ac;      // 用峰值减去基线得到交流分量
            
            // 计算比值的分子和分母 (右移7位相当于除以128，用于防止溢出)
            n_nume=( n_y_ac *n_x_dc_max)>>7 ; 
            n_denom= ( n_x_ac *n_y_dc_max)>>7;
            
            // 防止除以0，并限制最多计算5个比值
            if (n_denom>0  && n_i_ratio_count <5 &&  n_nume != 0)
            {   
                // 计算比值 R = (AC_Red * DC_IR) / (AC_IR * DC_Red)
                // 这里乘以20是为了缩放数值，方便后续查表
                an_ratio[n_i_ratio_count]= (n_nume*20)/n_denom ; 
                n_i_ratio_count++;
            }
        }
    }

    // --- 13. 对计算出的多个比值进行排序，取中位数 ---
    maxim_sort_ascend(an_ratio, n_i_ratio_count);
    n_middle_idx= n_i_ratio_count/2;

    // 取中间值或中间两个数的平均值
    if (n_middle_idx >1)
        n_ratio_average =( an_ratio[n_middle_idx-1] +an_ratio[n_middle_idx])/2; 
    else
        n_ratio_average = an_ratio[n_middle_idx ];

    // --- 14. 根据比值查表得出血氧饱和度 ---
    // 比值在2到184之间被认为是有效范围
    if( n_ratio_average>2 && n_ratio_average <184){
        n_spo2_calc= uch_spo2_table[n_ratio_average] ;
        *pn_spo2 = n_spo2_calc ;
        *pch_spo2_valid  = 1;
    }
    else{
        *pn_spo2 =  -999 ; // 比值超出范围，血氧无效
        *pch_spo2_valid  = 0; 
    }
}

/**
 * \brief        寻找峰值
 * \par          详细说明
 *               该函数用于寻找信号中最多 MAX_NUM 个满足条件的峰值。
 *               条件是：峰值高度必须高于 MIN_HEIGHT，且峰值之间的间隔至少为 MIN_DISTANCE。
 *
 * \param[out]   *pn_locs        - 用于存储找到的峰值位置的数组
 * \param[in/out] *pn_npks       - 输入/输出参数：找到的峰值数量
 * \param[in]    *pn_x           - 输入信号数组
 * \param[in]    n_size          - 信号数组的大小
 * \param[in]    n_min_height    - 峰值的最小高度阈值
 * \param[in]    n_min_distance  - 两个峰值之间允许的最小距离
 * \param[in]    n_max_num       - 允许找到的最大峰值数量
 *
 * \retval       None
 */
void maxim_find_peaks(int32_t *pn_locs, int32_t *pn_npks, int32_t *pn_x, int32_t n_size, int32_t n_min_height, int32_t n_min_distance, int32_t n_max_num)
{
    // 1. 首先找出所有高于最小高度的峰
    maxim_peaks_above_min_height( pn_locs, pn_npks, pn_x, n_size, n_min_height );
    
    // 2. 然后移除那些距离太近的峰
    maxim_remove_close_peaks( pn_locs, pn_npks, pn_x, n_min_distance );
    
    // 3. 确保最终数量不超过设定的最大值
    *pn_npks = min( *pn_npks, n_max_num );
}

/**
 * \brief        寻找高于指定高度的峰值
 * \par          详细说明
 *               遍历信号，找出所有高于 MIN_HEIGHT 的峰值。
 *               此函数会处理平顶峰（连续多个点数值相同），并将平顶峰的左边缘作为峰值位置。
 *
 * \param[out]   *pn_locs        - 存储找到的峰值位置的数组
 * \param[out]   *pn_npks        - 返回找到的峰值数量
 * \param[in]    *pn_x           - 输入信号数组
 * \param[in]    n_size          - 信号数组的大小
 * \param[in]    n_min_height    - 峰值的最小高度阈值
 *
 * \retval       None
 */
void maxim_peaks_above_min_height(int32_t *pn_locs, int32_t *pn_npks, int32_t  *pn_x, int32_t n_size, int32_t n_min_height)
{
    int32_t i = 1, n_width;
    *pn_npks = 0; // 初始化峰值计数器
    
    while (i < n_size-1){
        // 寻找潜在峰值的左边缘：当前点高于阈值且高于前一个点
        if (pn_x[i] > n_min_height && pn_x[i] > pn_x[i-1]){            
            n_width = 1;
            // 处理平顶峰：计算连续相同数值的宽度
            while (i+n_width < n_size && pn_x[i] == pn_x[i+n_width])    
                n_width++;
            
            // 寻找峰值的右边缘：当前点高于下一个点
            // 同时检查存储数组是否已满 (*pn_npks < 15)
            if (pn_x[i] > pn_x[i+n_width] && (*pn_npks) < 15 ){                            
                pn_locs[(*pn_npks)++] = i;  // 记录峰值位置
                i += n_width+1; // 跳过平顶区域和右边缘，继续向后查找
            }
            else
                i += n_width; // 如果不是峰顶，继续扫描
        }
        else
            i++; // 继续寻找上升沿
    }
}

/**
 * \brief        移除距离太近的峰值
 * \par          详细说明
 *               移除那些相互之间距离小于 MIN_DISTANCE 的峰值。
 *               算法策略是保留较高的峰值，剔除较低的峰值。
 *
 * \param[in/out] *pn_locs       - 输入/输出参数：峰值位置数组
 * \param[in/out] *pn_npks       - 输入/输出参数：峰值数量
 * \param[in]     *pn_x          - 输入信号数组（用于比较峰值高度）
 * \param[in]     n_min_distance - 峰值之间允许的最小距离
 *
 * \retval       None
 */
void maxim_remove_close_peaks(int32_t *pn_locs, int32_t *pn_npks, int32_t *pn_x, int32_t n_min_distance)
{    
    int32_t i, j, n_old_npks, n_dist;
    
    /* 第一步：根据峰值高度对索引进行降序排列 (高的在前) */
    maxim_sort_indices_descend( pn_x, pn_locs, *pn_npks );

    // 第二步：筛选距离
    // 从最高的峰开始遍历，剔除周围距离太近的峰
    for ( i = -1; i < *pn_npks; i++ ){
        n_old_npks = *pn_npks; // 记录当前的峰值数量
        *pn_npks = i+1; // 更新计数器
        
        // 检查剩余的峰
        for ( j = i+1; j < n_old_npks; j++ ){
            // 计算当前峰与上一个保留峰的距离
            // 如果 i == -1，说明是第一个峰，距离设为特殊值
            n_dist =  pn_locs[j] - ( i == -1 ? -1 : pn_locs[i] ); 
            
            // 如果距离大于最小距离（双向判断），则保留该峰
            if ( n_dist > n_min_distance || n_dist < -n_min_distance )
                pn_locs[(*pn_npks)++] = pn_locs[j];
        }
    }

    // 第三步：将最终保留下来的峰值位置按索引（位置）从小到大排序
    maxim_sort_ascend( pn_locs, *pn_npks );
}

/**
 * \brief        升序排序
 * \par          详细说明
 *               使用插入排序算法，将数组按从小到大的顺序排列。
 *
 * \param[in/out] *pn_x          - 待排序的数组
 * \param[in]     n_size         - 数组大小
 *
 * \retval       None
 */
void maxim_sort_ascend(int32_t *pn_x,int32_t n_size) 
{
    int32_t i, j, n_temp;
    for (i = 1; i < n_size; i++) {
        n_temp = pn_x[i];
        // 将较大的元素向右移动，为 n_temp 腾出位置
        for (j = i; j > 0 && n_temp < pn_x[j-1]; j--)
            pn_x[j] = pn_x[j-1];
        pn_x[j] = n_temp; // 插入元素
    }
}

/**
 * \brief        按索引降序排序
 * \par          详细说明
 *               使用插入排序算法，但排序的依据是 *pn_x 数组中的值。
 *               结果是 *pn_indx 数组被重排，使得 pn_x[pn_indx[0]] 是最大的值，
 *               pn_x[pn_indx[1]] 是第二大的值，以此类推。
 *
 * \param[in]     *pn_x          - 用于比较大小的基准数组
 * \param[in/out] *pn_indx       - 索引数组，根据 pn_x 的值进行降序排列
 * \param[in]     n_size         - 数组大小
 *
 * \retval       None
 */ 
void maxim_sort_indices_descend(int32_t *pn_x, int32_t *pn_indx, int32_t n_size)
{
    int32_t i, j, n_temp;
    for (i = 1; i < n_size; i++) {
        n_temp = pn_indx[i];
        // 比较的是 pn_x 中的值，如果当前值更大，则向前移动
        for (j = i; j > 0 && pn_x[n_temp] > pn_x[pn_indx[j-1]]; j--)
            pn_indx[j] = pn_indx[j-1];
        pn_indx[j] = n_temp;
    }
}
