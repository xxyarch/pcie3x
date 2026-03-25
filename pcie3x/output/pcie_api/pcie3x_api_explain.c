/**
 * 功能：
 *   打开所有可访问设备
 * 参数：
 *   void
 * 返回值：
 *   成功 - WT_SUCCESS
 *   失败 - WT_UNSUCCESS
*/
int WTAPI_OpenDevice(void);

/**
 * 功能：
 *   根据设备id查找设备标识符
 * 参数：
 *   设备id信息
 * 返回值：
 *   成功 - 设备标识符
 * 	 失败 - WT_UNSUCCESS
*/
int WTAPI_find_device(struct dev_id id);

/**
 * 功能：
 *   关闭设备
 * 参数说明：
 *   nDevIdx - 设备num
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int WTAPI_CloseDevice(int nDevIdx);

/**
 * 功能：
 *   设置回调函数
 * 参数说明：
 *   nDevIdx - 设备num
 *   function - 回调函数指针
 * 返回值：
 *   NULL
*/
void Wtdriver_setup_callback(int nDevIdx, WT_UserHandle function);

/**
 * 功能：
 *   设置缓冲区标志
 * 参数说明：
 *   nDevIdx - 设备num
 * 	 flag - 已处理完缓冲区标号
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_set_userflag(int nDevIdx, unsigned char flag);

/**
 * 功能：
 *   获取数据信息
 * 参数说明：
 *   nDevIdx - 设备num
 * 	 info：
 *      addr - 数据起始地址
 *      size - 数据长度
 *      flag - 缓冲区标号
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_get_datainfo(int nDevIdx, struct frame_info *info);

/**
 * 功能：
 *   设备bar空间读写测试
 * 参数说明：
 *   nDevIdx - 设备num
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_Bar_ReadWrite_test(int nDevIdx);

/**
 * 功能：
 *   获取版本信息
 * 参数说明：
 *   nDevIdx - 设备num
 *   info - 版本信息结构体
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_get_version(int nDevIdx, struct pcie3x_version_info *info);

/**
 * 功能：
 *   获取板卡温度电压采样率等状态信息
 * 参数说明：
 *   nDevIdx - 设备num
 *   data - 状态信息结构体
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_get_board_data(int nDevIdx, struct pcie3x_board_data *data);

/**
 * 功能：
 *   设置风扇启动温度
 * 参数说明：
 *   nDevIdx - 设备num
 *   temp - 温度
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_set_fan_ctr(int nDevIdx, int temp);

/**
 * 功能：
 *   C9284复位
 * 参数说明：
 *   nDevIdx - 设备num
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
//int Wtdriver_FXT_reset(int nDevIdx);

/**
 * 功能：
 *   设置采集拍数
 * 参数说明：
 *   nDevIdx - 设备num
 *   value:
 *      采集时长，单位ms
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_set_FXT_PULSE(int nDevIdx, unsigned int value);

/**
 * 功能：
 *   设置采集间隔
 * 参数说明：
 *   nDevIdx - 设备num
 *   value:
 *      采集间隔，单位ms
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_set_FXT_INTERVAL(int nDevIdx, unsigned int value);

/**
 * 功能：
 *   设置采集时长
 * 参数说明：
 *   nDevIdx - 设备num
 *   value:
 *      采集拍数
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_set_FXT_TIMES(int nDevIdx, unsigned int value);

/**
 * 功能：
 *   获取设备状态
 * 参数说明：
 *   nDevIdx - 设备num
 * 	 状态值：
 *      bit[0] - Link Rate is Gen2
 *          0 = 2.5GT/s(if bit[12]=0), or 8.0GT/s(if bit[12]=1)
 *          1 = 5.0GT/s
 *      bit[2:1] - Link Width
 *          00 - x1
 *          01 - x2
 *          10 - x4
 *          11 - x8
 *      bit[8:3] - LTSSM State
 *      bit[10:9] - Reserved
 *      bit[11] - Link Up
 *          1 = Link Up
 *          0 = Link Down
 *      bit[12] - Link Rate is Gen3
 *          0 = see bit[0]
 *          1 = 8.0GT/s
 *      bit[13] - Link Width is x16
 *          0 = see bit[2:1]
 *          1 = x16
 *      bit[31:13] - Reserved
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_get_PHY_Status(int nDevIdx, unsigned int *status);

/**
 * 功能：
 *   设置FPGA时间
 * 参数说明：
 *   nDevIdx - 设备num
 *   结构体：
 *     date：
 *       Bit[31:24]默认20；
 *       Bit[23:16]表示n年；
 *       Bit[15: 8]表示n月；
 *       Bit[7 : 0]表示n日；
 *     time：
 *       Bit[31:24]保留，默认0；
 *       Bit[23:16]表示n时；
 *       Bit[15: 8]表示n分；
 *       Bit[7 : 0]表示n秒；
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
//int Wtdriver_set_fpga_time(int nDevIdx, struct point_time point);

/**
 * 功能：
 *   启动模拟发送
 * 参数说明：
 *   nDevIdx - 设备num
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_TX_start(int nDevIdx);

/**
 * 功能：
 *   设置模拟发送参数
 * 参数说明：
 *   nDevIdx - 设备num
 *   type：
 *      Bit[2:0] 模拟发送频段，V=0;U1=1;U2=2
 *      Bit[31:3]保留，默认0；
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_TX_set_type(int nDevIdx, unsigned int type);

/**
 * 功能：
 *   设置模拟发送参数
 * 参数说明：
 *   nDevIdx - 设备num
 *   gps_time：
 *      Bit[31:26]表示n年；
 *      Bit[25:22]表示n月；
 *      Bit[21:17]表示n日；
 *      Bit[16:12]表示n时；
 *      Bit[11: 6]表示n分；
 *      Bit[5 : 0]表示n秒；
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_TX_set_gpst(int nDevIdx, unsigned int gps_time);

/**
 * 功能：
 *   设置模拟发送参数
 * 参数说明：
 *   nDevIdx - 设备num
 *   rate：
 *      0 - 100MHz；
 *      1 - 12.5MHz；
 *      2 - 6.25MHz；
 *      3 - 3.125MHz；
 *      4 - 1.5625MHz；
 *      5 - 195.3125KHz；
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_TX_set_rate(int nDevIdx, unsigned int rate);

/**
 * 功能：
 *   停止模拟发送
 * 参数说明：
 *   nDevIdx - 设备num
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_TX_stop(int nDevIdx);

/**
 * 功能：
 *   启动接收
 * 参数说明：
 *   nDevIdx - 设备num
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_RX_start(int nDevIdx);

/**
 * 功能：
 *   RX_TYPE
 * 参数说明：
 *   nDevIdx - 设备num
 *   type - V=0;U1=1;U2=2
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_RX_set_type(int nDevIdx, unsigned int type);

/**
 * 功能：
 *   RX_TYPE
 * 参数说明：
 *   nDevIdx - 设备num
 *   rate：
 *      0 - 100MHz；
 *      1 - 12.5MHz；
 *      2 - 6.25MHz；
 *      3 - 3.125MHz；
 *      4 - 1.5625MHz；
 *      5 - 195.3125KHz；
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_RX_set_rate(int nDevIdx, unsigned int rate);

/**
 * 功能：
 *   RX_TYPE
 * 参数说明：
 *   nDevIdx - 设备num
 *   nume - 数据类型
 *      0 - int；
 *      1 - float；
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_RX_set_nume(int nDevIdx, unsigned short nume);

/**
 * 功能：
 *   RX_TYPE
 * 参数说明：
 *   nDevIdx - 设备num
 *   gps_time - 采集时刻
 *      Bit[31:26]表示n年；
 *      Bit[25:22]表示n月；
 *      Bit[21:17]表示n日；
 *      Bit[16:12]表示n时；
 *      Bit[11: 6]表示n分；
 *      Bit[5 : 0]表示n秒；
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_RX_set_gpst(int nDevIdx, unsigned int gps_time);

/**
 * 功能：
 *   GPS time on or off
 * 参数说明：
 *   nDevIdx - 设备num
 *   onoff - 数据类型
 *      1 - on；
 *      0 - off；
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_RX_set_gpst_onoff(int nDevIdx, unsigned int onoff);

/**
 * 功能：
 *   停止接收
 * 参数说明：
 *   nDevIdx - 设备num
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_RX_stop(int nDevIdx);

/**
 * 功能：
 *   回读参数
 * 参数说明：
 *   nDevIdx - 设备num
 *   param - 读到的参数 结构体
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_RX_get_param(int nDevIdx, struct rx_param *param);

/**
 * 功能：
 *   不访问寄存器的方式读取gtx状态
 * 参数说明：
 *   nDevIdx - 设备num
 *   data - 读到的参数 结构体
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_get_gtx_status(int nDevIdx, struct pcie3x_gtx_status *data);
/**
 * 功能：
 *   访问寄存器的方式读取gtx状态
 * 参数说明：
 *   nDevIdx - 设备num
 *   data - 读到的参数 结构体
 * 返回值：
 *   WT_SUCCESS - 成功
 *   WT_UNSUCCESS - 失败
*/
int Wtdriver_get_gtx_status_pl(int nDevIdx, struct pcie3x_gtx_status *data);
