#ifndef __WTAPI_PCI_H__
#define __WTAPI_PCI_H__

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <stdio.h>
#include <poll.h>
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "Public.h"

#define CH_NUM_V  (64)
#define CH_NUM_U  (96)
#define CH_POINT(pulse, rate)  (pulse*1000*rate)

#define  WT_SUCCESS         (0)
#define  WT_SUCCESSOPEN     (1)
#define  WT_UNSUCCESS       (-1)

extern int pcie3x_fd[nMaxDevice];
extern struct user_meminfo user_mem[nMaxDevice];
extern unsigned char userflag[nMaxDevice];
extern int user_off[nMaxDevice];
extern unsigned long long data_size[nMaxDevice];
extern unsigned long long frame_size[nMaxDevice];
extern unsigned char finish_flag[nMaxDevice];
extern unsigned char memcpy_flag[nMaxDevice];
extern unsigned char stop_flag[nMaxDevice];
typedef int (*WT_UserHandle)(int nDevIdx);

////////////////////////////////////////////////////////////////

struct pcie3x_version_info{
    unsigned int version;
    unsigned int version_date;
};

struct pcie3x_board_data{
    unsigned int ID;
    
    int temp;
    int vccint;
    int vccaux;
    int vbram;
    int gtx_1v0;
    int gtx_1v2;
    int ddr_1v5;
    int sys_3v3;
    int mpo_temp;
    int mpo_volt;
    int mpo_lost;
    int fan_adc;
    int fan_ctr;
    
    unsigned int rx_type;
    unsigned int rx_gpsd;
    unsigned int rx_rate;

    int fxt_pulse;
    int fxt_interval;
    int fxt_times;
    /* unsigned int fxt_type; */
};

struct pcie3x_gtx_status{
    unsigned int gtx0_link_err;
    unsigned int gtx0_hard_err;
    unsigned int gtx0_soft_err;
    unsigned int gtx0_frame_err;
    unsigned int gtx0_missd_err;

    unsigned int gtx1_link_err;
    unsigned int gtx1_hard_err;
    unsigned int gtx1_soft_err;
    unsigned int gtx1_frame_err;
    unsigned int gtx1_missd_err;

    unsigned int gtx2_link_err;
    unsigned int gtx2_hard_err;
    unsigned int gtx2_soft_err;
    unsigned int gtx2_frame_err;
    unsigned int gtx2_missd_err;

    unsigned int gtx3_link_err;
    unsigned int gtx3_hard_err;
    unsigned int gtx3_soft_err;
    unsigned int gtx3_frame_err;
    unsigned int gtx3_missd_err;
};

struct point_time{
	unsigned int date;
	unsigned int time;
};

struct chan_info
{
    void * chan_base_addr;
    unsigned int chan_size;
    unsigned char chan_num;
    unsigned char multiple;
    unsigned char multiple1;
    unsigned char type;
    unsigned char rate;
    unsigned char nume;
    unsigned int pulse_point;
    unsigned int pulse_point1;
    unsigned char times;

    unsigned int blk_size;
};

struct rx_param
{
    unsigned int type;
    unsigned int gps_time;
    unsigned int rate;
    unsigned short nume;
    unsigned char gps_onoff;
};

////////////////////////////////////////////////////////////////

int WTAPI_OpenDevice(void);
int WTAPI_find_device(struct dev_id id);
int WTAPI_CloseDevice(int nDevIdx);

int Wtdriver_setup_callback(int nDevIdx, WT_UserHandle function);
int Wtdriver_set_userflag(int nDevIdx, unsigned char flag);
int Wtdriver_get_datainfo(int nDevIdx, struct frame_info *info);

////////////////////////////////////////////////////////////////

int Wtdriver_Bar_ReadWrite_test(int nDevIdx);
int Wtdriver_get_version(int nDevIdx, struct pcie3x_version_info *info);
int Wtdriver_get_board_data(int nDevIdx, struct pcie3x_board_data *data);
int Wtdriver_get_gtx_status(int nDevIdx, struct pcie3x_gtx_status *data);
int Wtdriver_get_gtx_status_pl(int nDevIdx, struct pcie3x_gtx_status *data);
int Wtdriver_set_fan_ctr(int nDevIdx, int temp);
int Wtdriver_FXT_reset(int nDevIdx);

int Wtdriver_set_FXT_PULSE(int nDevIdx, unsigned int value);
int Wtdriver_set_FXT_INTERVAL(int nDevIdx, unsigned int value);
int Wtdriver_set_FXT_TIMES(int nDevIdx, unsigned int value);

int Wtdriver_get_PHY_Status(int nDevIdx, unsigned int *status);

int Wtdriver_TX_start(int nDevIdx);
int Wtdriver_TX_set_type(int nDevIdx, unsigned int type);
int Wtdriver_TX_set_gpst(int nDevIdx, unsigned int gps_time);
int Wtdriver_TX_set_rate(int nDevIdx, unsigned int rate);
int Wtdriver_TX_stop(int nDevIdx);

int Wtdriver_RX_start(int nDevIdx);
int Wtdriver_RX_set_type(int nDevIdx, unsigned int type);
int Wtdriver_RX_set_rate(int nDevIdx, unsigned int rate);
int Wtdriver_RX_set_nume(int nDevIdx, unsigned short nume);
int Wtdriver_RX_set_gpst(int nDevIdx, unsigned int gps_time);
int Wtdriver_RX_set_gpst_onoff(int nDevIdx, unsigned int onoff);
int Wtdriver_RX_stop(int nDevIdx);
int Wtdriver_RX_get_param(int nDevIdx, struct rx_param *param);

int Wtdriver_set_fpga_time(int nDevIdx, unsigned int fpga_time);

////////////////////////////////////////////////////////////////

int Wtdriver_Read_DMAMemory(int nDevIdx, unsigned int reg);
////////////////test//////////////////////////////////////////
int Wtdriver_reg_print(nDevIdx);
#endif /* __WTAPI_PCI_H__ */
