#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include <signal.h>
#include <pthread.h>

#include "wtapi_pci.h"
#include "Public.h"

#define DEF_CTRLC_SAVE_FILE  1

unsigned int nDevIdx = 0;
struct ioctl_args args;
unsigned int *reg = NULL;
unsigned int reg_offset = 0x00;
unsigned int value = 0;
struct dev_id id;
struct pcie3x_version_info info;
struct pcie3x_board_data data;
struct pcie3x_gtx_status gtx_status;

unsigned char int_num = 0;
unsigned char break_flag = 0;
#if DEF_CTRLC_SAVE_FILE
unsigned char file_flag = 0;
#endif

///////////////////////////////////////////////////////////////////////////

#define pcie3x_data "/root/pcie3x_data"
#define DATA_NAME  "pcie3x_card_cdev"

int callback_fun(int DevIdx0)
{
	int ret;
	double data_s;
	struct frame_info info0;
	int fd = 0;
	static int index = 0;
	char data_file[20];

	printf("\ncallback_fun() Enter - DevIdx = %d\n", DevIdx0);

	ret = Wtdriver_get_datainfo(DevIdx0, &info0);
	if (!ret)
	{
		printf(" addr:%p\n", info0.addr);
		printf(" size:%lld\n", info0.size);
		printf(" flag:%d\n", info0.flag);
	}
	if((info0.addr==NULL)||(info0.size==0)){
		printf("data buf empty!\n");
		return -1;
	}
	Wtdriver_set_userflag(DevIdx0, !info0.flag);

	if(index < 10){
		sprintf(data_file, "%s%d", pcie3x_data, index++);
		printf("save to file %s\n", data_file);
		fd = open(data_file, O_RDWR|O_CREAT);
		if(fd<0){
			printf("open fail\n");
			goto error;
		}
		write(fd, info0.addr, info0.size);
		close(fd);
	}
	//Wtdriver_get_gtx_status_pl(DevIdx0, gtx_status);
	data_s = (info0.size*1.0)/(1024*1024);
	printf("size: %lf M\n", data_s);

error:
	return 0;
}

#if DEF_CTRLC_SAVE_FILE

int save_data_file(int DevIdx0)
{
	struct frame_info info0;
	int fd = 0;

	info0.addr = (userflag[nDevIdx])?user_mem[nDevIdx].user_addr1:user_mem[nDevIdx].user_addr0;
	//info0.size = (data_size[nDevIdx])?(data_size[nDevIdx]+frame_size):frame_size;
	info0.size = frame_size[DevIdx0];
	printf("\naddr:%p\n", info0.addr);
	printf("size:%lld\n", info0.size);
	if((info0.addr==NULL)||(info0.size==0)){
		printf("data buf empty!\n");
		return -1;
	}

	printf("save to file %s\n", pcie3x_data);
	fd = open(pcie3x_data, O_RDWR|O_CREAT);
	if(fd<0){
		printf("open fail\n");
		goto error;
	}
	write(fd, info0.addr, info0.size);
	close(fd);
	
error:
	return 0;
}

#endif

unsigned int parse_time(unsigned long long value)
{
	unsigned int time_v, year, mon, day, hour, min, sec;

	sec = value%(100);
        value = (unsigned long long)(value/(100));
        printf("sec: %d\n", sec);
        //printf("str: %lld\n", value);

        min = value%(100);
        value = (unsigned long long)(value/(100));
        printf("min: %d\n", min);
        //printf("str: %lld\n", value);

        hour = value%(100);
        value = (unsigned long long)(value/(100));
        printf("hour: %d\n", hour);
        //printf("str: %lld\n", value);

        day = value%(100);
        value = (unsigned long long)(value/(100));
        printf("day: %d\n", day);
        //printf("str: %lld\n", value);

        mon = value%(100);
        value = (unsigned long long)(value/(100));
        printf("mon: %d\n", mon);
        //printf("str: %lld\n", value);

        year = value;
	printf("year: %d\n", year);

	time_v = ((year-2000)<<26)|((mon&0xf)<<22)|((day&0x1f)<<17)|((hour&0x1f)<<12)|((min&0x3f)<<6)|(sec&0x3f);
	printf("time_v: %x\n", time_v);
	return time_v;
}

void usage_help(void)
{
	printf("/******** usage help ***********/\n");
	printf("/*   -h   help                 */\n");
	printf("/*   -m   mem alloc            */\n");
	printf("/*   -r   reg offset           */\n");
	printf("/*   -v   reg value            */\n");
	printf("/*   -R   read                 */\n");
	printf("/*   -W   write                */\n");
	printf("/*   -L   loop                 */\n");
	printf("/*   -F   file                 */\n");
	printf("/*   -M   dri to read DMA buf  */\n");
	printf("/*   -0   board info           */\n");
	printf("/*   -1   rate                 */\n");
	printf("/*   -2   int/float            */\n");
	printf("/*   -3   start                */\n");
	printf("/*   -4   v/u                  */\n");
	printf("/*   -p   pulse                */\n");
	printf("/*   -i   interval             */\n");
	printf("/*   -t   times                */\n");
	printf("/*******************************/\n");
}

static void demo_signal_handler(int signal)
{
	printf("catch signal:%d, int_num: %d\n", signal, ++int_num);
	Wtdriver_RX_stop(nDevIdx);
	if(int_num == 3){
	    break_flag = 1;
	}
}

int main(int argc, char *argv[])
{
	int ret = 0;
	int ch = 0;
	unsigned int phy_status;
	unsigned char loop_flag = 1;
	unsigned long long value = 0;
	static const struct option options[] = {
		{ "help", no_argument, NULL, 'h' },
		{ "reg", required_argument, NULL, 'r' },
		{ "value", required_argument, NULL, 'v' },
		{ "read", no_argument, NULL, 'R' },
		{ "write", no_argument, NULL, 'W' },
		{ "loop", no_argument, NULL, 'L' },
		{ "file", no_argument, NULL, 'F' },
		{ "dma", required_argument, NULL, 'M' },
		{ "0", no_argument, NULL, '0' },
		{ "1", required_argument, NULL, '1' },
		{ "2", required_argument, NULL, '2' },
		{ "3", no_argument, NULL, '3' },
		{ "4", required_argument, NULL, '4' },
		{ "pulse", required_argument, NULL, 'p' },
		{ "interval", required_argument, NULL, 'i' },
		{ "times", required_argument, NULL, 't' },
		{ "fpga_time", required_argument, NULL, '5' },
		{ "RX_gpst_time", required_argument, NULL, 'g' },
		{ "TX_gpst_time", required_argument, NULL, '7' },
		{ "gpst_onoff", required_argument, NULL, '6' },
	};

	memset(&args, 0, sizeof(args));

	signal(SIGINT, demo_signal_handler);

	ret = WTAPI_OpenDevice();
	if(ret){
		goto error;
	}
	id.VendorID = PCIe3x_VENDOR_ID;
	id.DeviceID = PCIe3x_DEVICE_ID;
	id.RevisionID = PCIe3x_REVISION_ID;
	nDevIdx = WTAPI_find_device(id);
	if (nDevIdx == WT_UNSUCCESS){
		printf("WTAPI_CARD_FindDevice() failed!\n");
		goto err_close;
	}
	Wtdriver_setup_callback(nDevIdx, callback_fun);

	while((ch = getopt_long_only(argc, argv, "hr:v:RWLFM:01:2:34:p:i:t:5:g:7:6:", options, NULL)) != -1){
		switch (ch){
		case 'h':
			usage_help();
			break;
		case 'r':
			reg_offset = strtoull(optarg, NULL, 0)/4;
			break;
		case 'v':
			value = strtoull(optarg, NULL, 0);
			break;
		case 'R':
			args.reg_offset = reg_offset;
			ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
			printf("   read reg - 0x%x : value - 0x%x\n", args.reg_offset*4, args.reg_value);
			break;
		case 'W':
			args.reg_offset = reg_offset;
			args.reg_value = value;
			ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
			printf("  write reg - 0x%x : value - 0x%x\n", args.reg_offset*4, args.reg_value);
			break;
		case 'L':
			loop_flag = 0;
			break;
#if DEF_CTRLC_SAVE_FILE
		case 'F':
			file_flag = 1;
			break;
#endif
		case 'M':
			Wtdriver_Read_DMAMemory(nDevIdx, strtoull(optarg, NULL, 0));
			break;
		case '0':
#if 0
			Wtdriver_get_version(nDevIdx, &info);
			printf("version info:\n  0x%x - 0x%x\n", info.version, info.version_date);
			Wtdriver_get_board_data(nDevIdx, &data);
			Wtdriver_get_gtx_status_pl(nDevIdx, &gtx_status);
			printf("board data:\n"
				"  ID     : 0x%x\n"
				"  temp   : 0x%x\n"
				"  vccint : 0x%x\n"
				"  vccaux : 0x%x\n"
				"  vbram  : 0x%x\n"
				"  gtx_1v0: 0x%x\n"
				"  gtx_1v2: 0x%x\n"
				"  ddr_1v5: 0x%x\n"
				"  sys_3v3: 0x%x\n"
				"  mpo_temp: 0x%x\n"
				"  mpo_volt: 0x%x\n"
				"  mpo_lost: 0x%x\n"
				"  fan_adc: 0x%x\n"
				"  fan_ctr: 0x%x\n"
				"  rx_type: 0x%x\n"
				"  rx_gpsd: 0x%x\n"
				"  rx_rate: 0x%x\n"
				"  fxt_pulse: 0x%x\n"
				"  fxt_interval: 0x%x\n"
				"  fxt_times: 0x%x\n"
				"  gtx0_link_err: 0x%x\n"
				"  gtx0_hard_err: 0x%x\n"
				"  gtx0_soft_err: 0x%x\n"
				"  gtx0_frame_err: 0x%x\n"
				"  gtx0_missd_err: 0x%x\n"
				"  gtx1_link_err: 0x%x\n"
				"  gtx1_hard_err: 0x%x\n"
				"  gtx1_soft_err: 0x%x\n"
				"  gtx1_frame_err: 0x%x\n"
				"  gtx1_missd_err: 0x%x\n"
				,
				data.ID, 
				data.temp,
				data.vccint,
				data.vccaux,
				data.vbram,
				data.gtx_1v0,
				data.gtx_1v2,
				data.ddr_1v5,
				data.sys_3v3,
				data.mpo_temp,
				data.mpo_volt,
				data.mpo_lost,
				data.fan_adc,
				data.fan_ctr,
				data.rx_type,
				data.rx_gpsd,
				data.rx_rate,
				data.fxt_pulse,
				data.fxt_interval,
				data.fxt_times,
				gtx_status.gtx0_link_err,
				gtx_status.gtx0_hard_err,
				gtx_status.gtx0_soft_err,
				gtx_status.gtx0_frame_err,
				gtx_status.gtx0_missd_err,
				gtx_status.gtx1_link_err,
				gtx_status.gtx1_hard_err,
				gtx_status.gtx1_soft_err,
				gtx_status.gtx1_frame_err,
				gtx_status.gtx1_missd_err
			);
			Wtdriver_get_PHY_Status(nDevIdx, &phy_status);
			//link rate
			if((!(phy_status&(1<<0)))&&(!(phy_status&(1<<12)))){
				printf("link rate: 2.5 GT/s\n");
			} else if((!(phy_status&(1<<0)))&&((phy_status&(1<<12)))){
				printf("link rate: 8 GT/s\n");
			} else if(phy_status&(1<<0)){
				printf("link rate: 5 GT/s\n");
			} else {
				printf("phy_status: 0x%x\n", phy_status);
			}
			//link width
			if(phy_status&(1<<13)){
				printf("link width: x16\n");
			} else if(((phy_status>>1)&0x3) == 0){
				printf("link width: x1\n");
			} else if(((phy_status>>1)&0x3) == 1){
				printf("link width: x2\n");
			} else if(((phy_status>>1)&0x3) == 2){
				printf("link width: x4\n");
			} else if(((phy_status>>1)&0x3) == 3){
				printf("link width: x8\n");
			} else{
				printf("phy_status: 0x%x\n", phy_status);
			}
			//link up
			if(phy_status&(1<<11)){
				printf("link statu: link up\n");
			} else{
				printf("link statu: link down\n");
			}
#else
			Wtdriver_reg_print(nDevIdx);
#endif
			break;
		case '1':
			Wtdriver_RX_set_rate(nDevIdx, strtoull(optarg, NULL, 0));
			Wtdriver_TX_set_rate(nDevIdx, strtoull(optarg, NULL, 0));
			break;
		case '2':
			Wtdriver_RX_set_nume(nDevIdx, (unsigned short)strtoull(optarg, NULL, 0));
			break;
		case '3':
			Wtdriver_RX_start(nDevIdx);
			Wtdriver_TX_start(nDevIdx);
			break;
		case '4':
			Wtdriver_RX_set_type(nDevIdx, strtoull(optarg, NULL, 0));
			Wtdriver_TX_set_type(nDevIdx, strtoull(optarg, NULL, 0));
			break;
		case 'p':
			Wtdriver_set_FXT_PULSE(nDevIdx, strtoull(optarg, NULL, 0));
			break;
		case 'i':
			Wtdriver_set_FXT_INTERVAL(nDevIdx, strtoull(optarg, NULL, 0));
			break;
		case 't':
			Wtdriver_set_FXT_TIMES(nDevIdx, strtoull(optarg, NULL, 0));
			break;
		case '5':
			value = strtoull(optarg, NULL, 0);
                        printf("\nfpga_time str: %lld\n", value);
			Wtdriver_set_fpga_time(nDevIdx, parse_time(value));
			break;
		case 'g':
			value = strtoull(optarg, NULL, 0);
			printf("\nRX gpst_time str: %lld\n", value);
			Wtdriver_RX_set_gpst(nDevIdx, parse_time(value));
			break;
		case '7':
                        value = strtoull(optarg, NULL, 0);
                        printf("\nTX gpst_time str: %lld\n", value);
                        Wtdriver_TX_set_gpst(nDevIdx, parse_time(value));
                        break;
		case '6':
			Wtdriver_RX_set_gpst_onoff(nDevIdx, strtoull(optarg, NULL, 0));
			printf("\nWtdriver_RX_set_gpst_onoff\n");
			break;
		}
	}

	if(loop_flag){
		while(!(break_flag|finish_flag[nDevIdx])){
			sleep(1);
		}
		break_flag = 0;
		int_num = 0;
		finish_flag[nDevIdx] = 0;
	}

#if DEF_CTRLC_SAVE_FILE
	if(file_flag){
		save_data_file(nDevIdx);
	}
#endif
	Wtdriver_RX_stop(nDevIdx);
	Wtdriver_TX_stop(nDevIdx);

err_close:
	WTAPI_CloseDevice(nDevIdx);
error:
	sleep(2);
	printf("\n%s exit!\n", argv[0]);
	return ret;
}
