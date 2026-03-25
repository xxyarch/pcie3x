#include <stdio.h>
#include <sys/mman.h>           // Mmap system call
#include <signal.h>
#include <pthread.h>

//#include <stdlib.h>
//#include <stdbool.h>
//#include <assert.h>
//#include <string.h>             // Memset and memcpy functions
//#include <fcntl.h>              // Flags for open()
//#include <sys/stat.h>           // Open() system call
//#include <sys/types.h>          // Types for open()
//#include <sys/ioctl.h>          // IOCTL system call
//#include <unistd.h>             // Close() system call

#include "wtapi_pci.h"

#define HEAD_SIZE  (16)
#define GPST_SIZE  (16)
#define TAIL_SIZE  (16)
static unsigned char buf_head[HEAD_SIZE] = {0x9a, 0x78, 0x4d, 0x0c, 0xc0, 0xd4, 0x87, 0xa9, 0x9a, 0x78, 0x4d, 0x0c, 0xc0, 0xd4, 0x87, 0xa9};
static unsigned char buf_gpst[GPST_SIZE] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static unsigned char buf_tail[TAIL_SIZE] = {0xAA, 0x56, 0x4C, 0x03, 0x30, 0xC4, 0x56, 0xAA, 0xAA, 0x56, 0x4C, 0x03, 0x30, 0xC4, 0x56, 0xAA};

static unsigned char buf_wtbuf[GPST_SIZE] = {0xA9,0x87,0xDC,0x40,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};






int pcie3x_fd[nMaxDevice] = { 0 };
WT_UserHandle pUserHandle[nMaxDevice];
struct dev_id api_dev_id[nMaxDevice];
struct user_meminfo user_mem[nMaxDevice];
int user_off[nMaxDevice] = { 0 };
unsigned char userflag[nMaxDevice] = { 0 };
//unsigned char full_flag[nMaxDevice] = { 0 };
struct frame_info f_info[nMaxDevice];
static int cover_flag[nMaxDevice] = { 1, 1, 1, 1, 1, 1, 1, 1 };
static int gpst_flag[nMaxDevice] = { 1, 1, 1, 1, 1, 1, 1, 1 };
static int read_dri_flag[nMaxDevice] = { 1, 1, 1, 1, 1, 1, 1, 1 };





unsigned char finish_flag[nMaxDevice] = { 0 };
unsigned char memcpy_flag[nMaxDevice] = { 0 };
unsigned char stop_flag[nMaxDevice] = {0};


static double rate_list[6] = { 100.0, 12.5, 6.25, 3.125, 1.5625, 0.1953125 };
struct chan_info pcie_chan[nMaxDevice];

unsigned long long data_size[nMaxDevice] = { 0 };
unsigned long long frame_size[nMaxDevice];

void *user_addr_sig[nMaxDevice];
unsigned long long user_size_sig[nMaxDevice];

// thread
pthread_t pid_init;
pthread_t pid[nMaxDevice];
pthread_attr_t pattr;
unsigned char thread_exit[nMaxDevice];
/////////////////////////////////////////////////////////
struct pcie3x_gtx_status gtx_data;
static unsigned int wt_malloc_cnt = 0;
/////////////////////////////////////////////////////////
unsigned int  apiChanSizeInBlk = ChanSizeInBlk;
////////////////////////////////////////////////////////
void gpst_get(unsigned char *gpst_t,char *gpst_buf,int chan_size,int floatFlag)
{
	int i;
	int start = 0;
	int end = 1;

	int i16buff;
	float *f32buff = (float *)gpst_buf;
#if 0//WTAPI_DEBUG
	printf("gpst_get chan_size is %d\r\n",chan_size);
	for(i=0;i<32;i++)
	{
		printf("gpst_buf[%d]:0x%x \r\n",i,gpst_buf[i]);
	}
	printf("0x%x \r\n",gpst_buf);
#endif
	floatFlag -=1;
	if(floatFlag)
	{
		while(i<(chan_size-4))
		{
			for(i=end-1;i<chan_size-4;i++)
			{
				i16buff = (int)f32buff[i];
				if((i16buff&0xffff) == 0xa55a) 
				{
                   printf("start  %d \r\n",start);
					start = i;
					break;
				}
			}
			i16buff = 0;
			for(i=start+1;i<chan_size-4;i++)
			{
				i16buff = (int)f32buff[i];
				if((i16buff &0xffff)== 0xa55a)
				{
					end = i;
					break;
				}
		}
		if(4 == (end-start))
		{
			i16buff  =  (int)f32buff[start+1];
			gpst_t[2] = i16buff&0xff;
			gpst_t[3] =  (i16buff>>8)&0xff;
			i16buff  =  (int)f32buff[start+3];
		 	gpst_t[0] =  i16buff&0xff;
			gpst_t[1] =  (i16buff>>8)&0xff;
			i16buff  =  (int)f32buff[start+2];
		 	gpst_t[4] =  i16buff&0xff;
			gpst_t[5] =  (i16buff>>8)&0xff;
			break;
			}
		}

	}else{
		while(i<chan_size)
		{
			for(i=end-1;i<chan_size;i++)
			{
				if((0xff&gpst_buf[i]) == 0x5a)
				{
					if((0xff&gpst_buf[i+1]) == 0xa5)
					{
						start = i;
						break;
					}
				}
			}
			for(i=start+2;i<chan_size;i++)
			{
				if((0xff&gpst_buf[i]) == 0x5a)
				{
					if((0xff&gpst_buf[i+1]) == 0xa5)
					{
						end = i;
						break;
					}
				}
			}
			if(8 == (end-start))
			{
				gpst_t[0] =  0xFF&gpst_buf[start+6];
				gpst_t[1] =  0xFF&gpst_buf[start+7];
				gpst_t[2] =  0xFF&gpst_buf[start+2];
				gpst_t[3] =  0xFF&gpst_buf[start+3];
				gpst_t[4] =  0xFF&gpst_buf[start+4];
				gpst_t[5] =  0xFF&gpst_buf[start+5];
#if WTAPI_DEBUG
				printf("start %d, end %d \r\n",start,end);
#endif
				break;
			}

		}
	}

}
//DMA数据拷贝至内存
static int Wtdriver_copy_to_user(int nDevIdx, void *user_addr, unsigned int dma_off, unsigned int chan_size, unsigned char chan_num, unsigned int cp_size)
{
    int ret;
    struct ioctl_args args;

    memset(&args, 0, sizeof(args));

    //printf("user_addr:%p\n", user_addr);

    args.user_addr = user_addr;
    args.dma_off = dma_off;
    args.chan_size = chan_size;
    args.cp_size = cp_size;
    args.chan_num = chan_num;
    ret = ioctl(pcie3x_fd[nDevIdx], COPY_DMA_USER, (unsigned long)&args);
    return (ret)?WT_UNSUCCESS:WT_SUCCESS;
}
static int Wtdriver_gpst_to_user(int nDevIdx, unsigned int dma_off, unsigned int chan_size, unsigned char chan_num)
{
    int ret;
    char buf[0x8000];
    struct ioctl_args args;
	
    memset(&args, 0, sizeof(args));

    args.user_addr = buf;
    args.dma_off = dma_off;
    args.chan_size = chan_size;
    args.chan_num = chan_num;
    args.cp_size = apiChanSizeInBlk;
    ret = ioctl(pcie3x_fd[nDevIdx], GET_GPST, (unsigned long)&args);

    printf("pcie_chan[nDevIdx].nume is %d\r\n",pcie_chan[nDevIdx].nume);

    gpst_get(&buf_gpst[6], buf, chan_size, pcie_chan[nDevIdx].nume);

#if 0//WTAPI_DEBUG
    int data;
    char *buff = &buf_gpst[6];
    for(data = 0;data<6;data++)
    {
        printf("buf[%d] = 0x%x\r\n",data,buff[data]);
    }
    data = (buff[1]<<4)+(buff[0]>>4); //12
    printf("year is %d\r\n",data&0xff);
    data = buff[0]&0xf;//4
    printf("mon is %d\r\n",data&0xff);
    data = buff[5]>>3;//5
    printf("day is %d\r\n",data&0xff);
    data = ((buff[5]&0x7)<<2) +(buff[4]>>6);
    printf("hour is %d\r\n",data&0xff);
    data = buff[4]&0x3F;//6
    printf("min is %d\r\n",data&0xff);
    data = (buff[3]&0xff)>>2;//6
    printf("sec is %d\r\n",data&0xff);
    data = ((buff[3]&0x3)<<8)+buff[2];//10
    printf("msec is %d\r\n",data&0xff);
#endif
    printf("**********>>>>>>>>>>>>>>>>>>>>.sec is %d\r\n",((buf_gpst[9]&0xff)>>2));
    return (ret)?WT_UNSUCCESS:WT_SUCCESS;
}
static int Wtdriver_wr_host_addr(int nDevIdx, unsigned int dma_off)
{
    int ret;
    struct ioctl_args args;

    memset(&args, 0, sizeof(args));

    args.dma_off = dma_off;
    ret = ioctl(pcie3x_fd[nDevIdx], WR_HOST_ADDR, (unsigned long)&args);
    return (ret)?WT_UNSUCCESS:WT_SUCCESS;
}

//old gps time ,now not use
static int Wtdriver_get_gpst(int nDevIdx, unsigned char *buf)
{
    int ret;
    struct ioctl_args args;
    //struct gpst *time;

    memset(&args, 0, sizeof(args));

    args.buf = buf;
    ret = ioctl(pcie3x_fd[nDevIdx], GET_GPST, (unsigned long)&args);
#if 0
    time = (struct gpst *)buf;
    printf("num1: 0x%x\n", time->num1);
    printf("num2: 0x%x\n", time->num2);
    printf("  0x%x\n", time->num2 >> 8);
    printf("  0x%x\n", time->num2 >> 16);
    printf("  0x%x\n", time->num2 >> 24);
    printf("num3: 0x%x\n", time->num3);
//    printf("0x%x\n", *(unsigned short *)(buf));
#endif
    return (ret)?WT_UNSUCCESS:WT_SUCCESS;
}

//FPGA FIFO reset
static int Wtdriver_fifo_rst(int nDevIdx)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));
    args.reg_offset = PCIE3X_C9284_FIFO_RST;
    args.reg_value = PCIE3X_C9284_FXT_RESET_VALUE;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    return WT_SUCCESS;
}

//GET GTX STATUS FORM FPGA
int Wtdriver_get_gtx_status_pl(int nDevIdx, struct pcie3x_gtx_status *data)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));
    printf("read gtx link \r\n");
    args.reg_offset = PCIE3X_GTX0_LINK_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx0_link_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX0_HARD_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx0_hard_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX0_SOFT_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx0_soft_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX0_FRAME_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx0_frame_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX0_MISSD_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx0_missd_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX1_LINK_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx1_link_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX1_HARD_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx1_hard_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX1_SOFT_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx1_soft_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX1_FRAME_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx1_frame_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX1_MISSD_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx1_missd_err = args.reg_value;

////////////////////////////////////////////////////////
    args.reg_offset = PCIE3X_GTX2_LINK_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx2_link_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX2_HARD_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx2_hard_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX2_SOFT_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx2_soft_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX2_FRAME_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx2_frame_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX2_MISSD_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx2_missd_err = args.reg_value;

////////////////////////////////////////////////////////
    args.reg_offset = PCIE3X_GTX3_LINK_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx3_link_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX3_HARD_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx3_hard_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX3_SOFT_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx3_soft_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX3_FRAME_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx3_frame_err = args.reg_value;

    args.reg_offset = PCIE3X_GTX3_MISSD_ERR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx3_missd_err = args.reg_value;

    return WT_SUCCESS;
}

/**
 * siginfo->si_int
*/
static void sigact_callback(int signal, siginfo_t *siginfo, void *context)
{
	int ret = 0/* , i = 0 */;
	struct dev_id id;
	int nDevIdx;
	unsigned int fpga_off;
	unsigned int dma_off;
	//unsigned int times;
	unsigned int cp_size;
	static unsigned char frame_full = 0;
	// Silence the compiler
	(void)signal;
	(void)context;

	id.VendorID = PCIe3x_VENDOR_ID;
	id.DeviceID = (PCIe3x_DEVICE_ID & 0xfff0) | ((siginfo->si_int>>26) & 0xf);
	id.RevisionID = PCIe3x_REVISION_ID;
	//printf("\nsigact_callback() devid - 0x%x   siginfo->si_int - 0x%x\n", id.DeviceID, siginfo->si_int);
	nDevIdx = WTAPI_find_device(id);
	if (nDevIdx == WT_UNSUCCESS)
	{
		printf("WTAPI_CARD_FindDevice() failed!   devid - 0x%x   siginfo->si_int - 0x%x\n", id.DeviceID, siginfo->si_int);
		goto error;
	}

	if(siginfo->si_int & 0x40000000){
		printf("\nfinish received!\n\n");
		finish_flag[nDevIdx] = 1;
		user_off[nDevIdx] = 0;
		data_size[nDevIdx] = 0;
		cover_flag[nDevIdx] = 1;
		memcpy_flag[nDevIdx] = 0;
	}
	else{
		if(cover_flag[nDevIdx]){     // cover
			cover_flag[nDevIdx] = 0;
			f_info[nDevIdx].addr = NULL;
			f_info[nDevIdx].size = 0;
			user_off[nDevIdx] = 0;
			data_size[nDevIdx] = 0;
			user_addr_sig[nDevIdx] = (userflag[nDevIdx])?user_mem[nDevIdx].user_addr1:user_mem[nDevIdx].user_addr0;
			user_size_sig[nDevIdx] = (userflag[nDevIdx])?user_mem[nDevIdx].user_size1:user_mem[nDevIdx].user_size0;
			gpst_flag[nDevIdx] = 1;
			printf("11 need size: %lld, alloc size: %lld\n", data_size[nDevIdx]+frame_size[nDevIdx], user_size_sig[nDevIdx]);
		}
		fpga_off = siginfo->si_int & 0x3ffffff; 
		dma_off = (fpga_off)?fpga_off:(pcie_chan[nDevIdx].blk_size*PCIE3X_DMA_BLK_NUM); 
		dma_off = dma_off - pcie_chan[nDevIdx].blk_size;
#if DEBUG_ADDR_FILE
		printf("3 dma_off:0x%x, user_off:0x%x\n", dma_off, user_off[nDevIdx]);
#endif
		if((data_size[nDevIdx]+frame_size[nDevIdx]) <= user_size_sig[nDevIdx]){
			if(user_off[nDevIdx]+apiChanSizeInBlk < pcie_chan[nDevIdx].chan_size){
				cp_size = apiChanSizeInBlk;
			}else if(user_off[nDevIdx]+apiChanSizeInBlk == pcie_chan[nDevIdx].chan_size){
				cp_size = apiChanSizeInBlk;
				// printf("111   user_off[nDevIdx]:0x%x     apiChanSizeInBlk:0x%x   pcie_chan[nDevIdx].chan_size:0x%x\r\n",user_off[nDevIdx],apiChanSizeInBlk,pcie_chan[nDevIdx].chan_size);
				frame_full = 1;
			}
		    else if((user_off[nDevIdx]+apiChanSizeInBlk > pcie_chan[nDevIdx].chan_size) && (user_off[nDevIdx] < pcie_chan[nDevIdx].chan_size)){
			cp_size = pcie_chan[nDevIdx].chan_size - user_off[nDevIdx];
			//printf("222   user_off[nDevIdx]:0x%x     ChanSizeInBlk:0x%x   pcie_chan[nDevIdx].chan_size:0x%x\r\n",user_off[nDevIdx],ChanSizeInBlk,pcie_chan[nDevIdx].chan_size);
			frame_full = 1;
		}
		//printf("cp_size: 0x%x\n", cp_size);
		if(read_dri_flag[nDevIdx])
		{			
			pcie_chan[nDevIdx].chan_base_addr = user_addr_sig[nDevIdx] + data_size[nDevIdx] + HEAD_SIZE + 2*GPST_SIZE;
			ret = Wtdriver_copy_to_user(
			nDevIdx, 
			pcie_chan[nDevIdx].chan_base_addr+user_off[nDevIdx], 
			dma_off, 
			pcie_chan[nDevIdx].chan_size, 
			pcie_chan[nDevIdx].chan_num, 
			cp_size
			);
			if(ret){
			printf("copy data is not complete!\n");
			}
			user_off[nDevIdx] += cp_size;
		}
		if(frame_full){        
			ret = Wtdriver_gpst_to_user(
			nDevIdx, 
			dma_off, 
			pcie_chan[nDevIdx].chan_size, 
			pcie_chan[nDevIdx].chan_num
			);
			if(ret){
			printf("copy data is not complete!\n");
			}
			//  printf("\n 2  frme full callback\n");
			frame_full = 0;
			read_dri_flag[nDevIdx]= 1;

			Wtdriver_get_gtx_status_pl(nDevIdx,&gtx_data);
			Wtdriver_fifo_rst(nDevIdx);
			  
			//data_size[nDevIdx] += frame_size[nDevIdx];
			user_off[nDevIdx] = 0;

			f_info[nDevIdx].addr = user_addr_sig[nDevIdx];
			f_info[nDevIdx].size = frame_size[nDevIdx];
			f_info[nDevIdx].flag = userflag[nDevIdx];

			//Wtdriver_get_gpst(nDevIdx, &buf_gpst[6]);
			//Wtdriver_fifo_rst(nDevIdx);

			memcpy(user_addr_sig[nDevIdx], buf_head, HEAD_SIZE);
			memcpy(user_addr_sig[nDevIdx]+GPST_SIZE, buf_wtbuf, GPST_SIZE);
			memcpy(user_addr_sig[nDevIdx] + HEAD_SIZE+GPST_SIZE, buf_gpst, GPST_SIZE);

			memcpy(
			user_addr_sig[nDevIdx] + HEAD_SIZE + 2*GPST_SIZE + pcie_chan[nDevIdx].chan_size*pcie_chan[nDevIdx].chan_num, 
			buf_tail, 
			TAIL_SIZE
			);
			memcpy_flag[nDevIdx] = 1;
			pthread_kill(pid[nDevIdx], SIGUSR1);
			printf("\nsend sig to callback!\n");
			cover_flag[nDevIdx] = 1;
			usleep(1500);  //wait for thread run
		}
	}
	else {
		printf("user buffer full!\n");
		printf("22 need size: %lld, alloc size: %lld  wt_malloc_cnt :0x%d\n", data_size[nDevIdx]+frame_size[nDevIdx], user_size_sig[nDevIdx],wt_malloc_cnt);
	}
	ret = Wtdriver_wr_host_addr(nDevIdx, fpga_off);
	if(ret){
		printf("wr_host_addr wrong\n");
	}
  }
error:
	return;
}

static int set_pthread_detach_attr(pthread_attr_t * pattr)
{
    if(0 != pthread_attr_init(pattr)){
        printf("pthread_attr_init() error!\n");
        return -1;
    }
    if(0 != pthread_attr_setdetachstate(pattr, PTHREAD_CREATE_DETACHED)){
        printf("pthread_attr_setdetachstate() error!\n");
        return -1;
    }
    return 0;
}

#include "wtapi_sig_thread.h"

static int set_sig(int nDevIdx)
{
    int ret;
    struct sigaction sigact;
    struct ioctl_args args;

    memset(&args, 0, sizeof(args));
    memset(&sigact, 0, sizeof(sigact));

    sigact.sa_sigaction = sigact_callback;
    sigemptyset(&sigact.sa_mask);
    sigact.sa_flags = SA_RESTART | SA_SIGINFO;
    ret = sigaction(SIGRTMIN, &sigact, NULL);
    if (ret < 0) {
        printf("Failed to register sig\n");
        return WT_UNSUCCESS;
    }
    args.signal = SIGRTMIN;
    ret = ioctl(pcie3x_fd[nDevIdx], SET_SIGNAL, (unsigned long)&args);
    if (ret < 0) {
        printf("Failed to set signal\n");
        return WT_UNSUCCESS;
    }

    if(0 != set_pthread_detach_attr(&pattr)){
        printf("set_pthread_detach_attr() error!\n");
        return WT_UNSUCCESS;
    }
    switch (nDevIdx)
    {
    case 0: ret = pthread_create(&pid[0], &pattr, thread0_handler, NULL); break;
    case 1: ret = pthread_create(&pid[1], &pattr, thread1_handler, NULL); break;
    case 2: ret = pthread_create(&pid[2], &pattr, thread2_handler, NULL); break;
    case 3: ret = pthread_create(&pid[3], &pattr, thread3_handler, NULL); break;
    case 4: ret = pthread_create(&pid[4], &pattr, thread4_handler, NULL); break;
    case 5: ret = pthread_create(&pid[5], &pattr, thread5_handler, NULL); break;
    case 6: ret = pthread_create(&pid[6], &pattr, thread6_handler, NULL); break;
    case 7: ret = pthread_create(&pid[7], &pattr, thread7_handler, NULL); break;
    }

    return ret;
}

static int del_sig(int nDevIdx)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));
    ret = ioctl(pcie3x_fd[nDevIdx], DEL_SIGNAL, (unsigned long)&args);
    if (ret < 0) {
        printf("Failed to del signal\n");
        return WT_UNSUCCESS;
    }
    return WT_SUCCESS;
}

static int WTdriver_Read_Devid(int nDevIdx, struct dev_id *id)
{
    int ret = 0;
    struct ioctl_args args;

    memset(&args, 0, sizeof(args));

    if(nDevIdx >= nMaxDevice){
        printf("assign DevId out of range\n");
        return WT_UNSUCCESS;
    }
    if(pcie3x_fd[nDevIdx]){
        ret = ioctl(pcie3x_fd[nDevIdx], READ_ID, (unsigned long)&args);
        if(!ret){
            id->VendorID = args.devid.VendorID;
            id->DeviceID = args.devid.DeviceID;
            id->RevisionID = args.devid.RevisionID;
        }
    }
    return WT_SUCCESS;
}

static int Wtdriver_set_usermem(int nDevIdx, struct user_meminfo usermem)
{
    user_mem[nDevIdx].user_addr0 = usermem.user_addr0;
    user_mem[nDevIdx].user_size0 = usermem.user_size0;
    user_mem[nDevIdx].user_addr1 = usermem.user_addr1;
    user_mem[nDevIdx].user_size1 = usermem.user_size1;
    wt_malloc_cnt = 1;
    return WT_SUCCESS;
}

static int Wtdriver_alloc_mem(int nDevIdx, unsigned long long size)
{
	int ret = 0;
	struct user_meminfo mem;
	memset(&mem, 0, sizeof(mem));

	mem.user_addr0 = malloc(size);
	mem.user_size0 = size;
	if(!mem.user_addr0){
		printf("malloc mem0 err!\n");
		ret = -1;
		goto error;
	}
	printf("memset mem0!\n");
	memset(mem.user_addr0, 0, mem.user_size0);

	mem.user_addr1 = malloc(size);
	mem.user_size1 = size;
	if(!mem.user_addr1){
		printf("malloc mem1 err!\n");
		ret = -2;
		goto err_free_mem0;
	}
	printf("memset mem1!\n");
	memset(mem.user_addr1, 0, mem.user_size1);

	printf("user_addr0 - %p - %lld\n", mem.user_addr0, mem.user_size0);
	printf("user_addr1 - %p - %lld\n", mem.user_addr1, mem.user_size1);

	ret = Wtdriver_set_usermem(nDevIdx, mem);
	if(ret){
		printf("Wtdriver_set_usermem failed\n");
		goto err_free_mem1;
	}

	return ret;

err_free_mem1:
	if(mem.user_addr1){
		free(mem.user_addr1);
		mem.user_addr1 = NULL;
		mem.user_size1 = 0;
	}
err_free_mem0:
	if(mem.user_addr0){
		free(mem.user_addr0);
		mem.user_addr0 = NULL;
		mem.user_size0 = 0;
	}
error:
	return ret;
}

static int Wtdriver_free_mem(int nDevIdx)
{
	printf("Wtdriver_free_mem start\r\n");
	while(1 == memcpy_flag[nDevIdx])
	{	
		 usleep(200);
		 printf("wait memcpy_flag = 0\r\n");
	}	
	if(user_mem[nDevIdx].user_addr1){
		free(user_mem[nDevIdx].user_addr1);
		user_mem[nDevIdx].user_addr1 = NULL;
		user_mem[nDevIdx].user_size1 = 0;
	}
	if(user_mem[nDevIdx].user_addr0){
		free(user_mem[nDevIdx].user_addr0);
		user_mem[nDevIdx].user_addr0 = NULL;
		user_mem[nDevIdx].user_size0 = 0;
	}
   printf("Wtdriver_free_mem end\r\n");
	wt_malloc_cnt = 0;
	return WT_SUCCESS;
}

static int WTdriver_OpenDevice(int nDevIdx)
{
    char path[25];
    struct dev_id id;
    
    if(nDevIdx >= nMaxDevice){
        printf("assign DevId out of range\n");
        return WT_UNSUCCESS;
    }
    else if(pcie3x_fd[nDevIdx] == 0){
        sprintf(path, "%s%d", CDEV_PATH, nDevIdx);
        pcie3x_fd[nDevIdx] = open(path, O_RDWR|O_EXCL);
        if(pcie3x_fd[nDevIdx] < 0){
            pcie3x_fd[nDevIdx] = 0;
            printf("  open %s failed\n", path);
            return WT_UNSUCCESS;
        }
        else{
            WTdriver_Read_Devid(nDevIdx, &id);
            api_dev_id[nDevIdx].VendorID = id.VendorID;
            api_dev_id[nDevIdx].DeviceID = id.DeviceID;
            api_dev_id[nDevIdx].RevisionID = id.RevisionID;
            printf("  0x%x - 0x%x - 0x%x\n", api_dev_id[nDevIdx].VendorID, api_dev_id[nDevIdx].DeviceID, api_dev_id[nDevIdx].RevisionID);
            set_sig(nDevIdx);
        }
    }
    Wtdriver_get_gtx_status_pl(nDevIdx,&gtx_data);
	Wtdriver_FXT_reset(nDevIdx);

#if 1
		finish_flag[nDevIdx] = 0;
		user_off[nDevIdx] = 0;
		data_size[nDevIdx] = 0;
		cover_flag[nDevIdx] = 1;
		memcpy_flag[nDevIdx] = 0;
#endif
	printf("userflag is %d\r\n",userflag[nDevIdx]);
    printf("finish_flag is %d\r\n",finish_flag[nDevIdx]);
	printf("user_off is %d\r\n",user_off[nDevIdx]);
	printf("data_size is %d\r\n",data_size[nDevIdx]);
	printf("cover_flag is %d\r\n",cover_flag[nDevIdx]);
	printf("memcpy_flag is %d\r\n",memcpy_flag[nDevIdx]);
    return nDevIdx;
}

static int WTdriver_CloseDevice(int nDevIdx)
{
    if(nDevIdx >= nMaxDevice){
        printf("assign DevId out of range\n");
        return WT_UNSUCCESS;
    }
    if(pcie3x_fd[nDevIdx]){
        Wtdriver_free_mem(nDevIdx);
        del_sig(nDevIdx);
        close(pcie3x_fd[nDevIdx]);
        pcie3x_fd[nDevIdx] = 0;
 	    thread_exit[nDevIdx] = 1;
    }
    return WT_SUCCESS;
}

static void * init_thread_handler(void *arg)
{
    int ret = WT_SUCCESSOPEN;
    int nDev = *(int *)arg;
    memset(&api_dev_id[0], 0, sizeof(struct dev_id)*nMaxDevice);
    //for(i=0; i<nUseDevice; i++){
	WTdriver_OpenDevice(nDev);
    //}
    *(int *)arg = ret;
    while (!thread_exit[nDev]){
        sleep(1);
    }
    printf("init_thread_handler exit\n");
    return NULL;
}

////////////////////////////////////////////////////////////////////////////////////////////////

int WTAPI_OpenDevice(void)
{
    int ret = 0;
    thread_exit[ret] = 0;
    if(0 != set_pthread_detach_attr(&pattr)){
        printf("set_pthread_detach_attr() error!\n");
        return WT_UNSUCCESS;
    }
    pthread_create(&pid_init, &pattr, init_thread_handler, &ret);
    printf("waiting for init...\n");
    while(!ret){
        usleep(1000);
    }
    printf("%s\n", (ret==WT_SUCCESSOPEN)?"done":"error");
    return (ret==WT_SUCCESSOPEN)?WT_SUCCESS:WT_UNSUCCESS;
}

int WTAPI_find_device(struct dev_id id)
{
	int nDevIdx;
	for(nDevIdx=0; nDevIdx<nMaxDevice; nDevIdx++){
		if((api_dev_id[nDevIdx].VendorID==id.VendorID) && (api_dev_id[nDevIdx].DeviceID==id.DeviceID) && (api_dev_id[nDevIdx].RevisionID==id.RevisionID)){
			return nDevIdx;
		}
	}
	return WT_UNSUCCESS;
}

int WTAPI_CloseDevice(int nDevIdx)
{
	printf("WTAPI_CloseDevice\r\n");
	WTdriver_CloseDevice(nDevIdx);
    return WT_SUCCESS;
}

int Wtdriver_setup_callback(int nDevIdx, WT_UserHandle function)
{
	if(pUserHandle[nDevIdx] == NULL){
        if(!function){
            printf("function() is NULL!\n");
            return WT_UNSUCCESS;
        }
		pUserHandle[nDevIdx] = function;
	}
	return WT_SUCCESS;
}

int Wtdriver_set_userflag(int nDevIdx, unsigned char flag)
{
    userflag[nDevIdx] = flag;
    user_off[nDevIdx] = 0;
    data_size[nDevIdx] = 0;
    return WT_SUCCESS;
}
int Wtdriver_get_datainfo(int nDevIdx, struct frame_info *info)
{
    info->addr = f_info[nDevIdx].addr;
    info->size = f_info[nDevIdx].size;
    info->flag = f_info[nDevIdx].flag;
    return WT_SUCCESS;
}

////////////////////////////////////////////////////////////////////////////////////////

int Wtdriver_Bar_ReadWrite_test(int nDevIdx)
{
    struct ioctl_args args;

    // write
    memset(&args, 0, sizeof(args));
    args.reg_value = 0x5a5a5a5a;
    ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    //read
    memset(&args, 0, sizeof(args));
    ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);

    return (args.reg_value == 0x5a5a5a5a)?WT_SUCCESS:WT_UNSUCCESS;
}

int Wtdriver_get_version(int nDevIdx, struct pcie3x_version_info *info)
{
    int ret;
    struct ioctl_args args;

    memset(&args, 0, sizeof(args));
    args.reg_offset = PCIE3X_VERSION;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    info->version = args.reg_value;

    args.reg_offset = PCIE3X_VERSION_DATE;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    info->version_date = args.reg_value;

    return WT_SUCCESS;
}

int Wtdriver_get_board_data(int nDevIdx, struct pcie3x_board_data *data)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_BOARD_ID;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->ID = args.reg_value;

    args.reg_offset = PCIE3X_TEMPERATURE;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->temp = args.reg_value;

    args.reg_offset = PCIE3X_VCCINT;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->vccint = args.reg_value;

    args.reg_offset = PCIE3X_VCCAUX;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->vccaux = args.reg_value;

    args.reg_offset = PCIE3X_VBRAM;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->vbram = args.reg_value;

    args.reg_offset = PCIE3X_GTX_1V0;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx_1v0 = args.reg_value;

    args.reg_offset = PCIE3X_GTX_1V2;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->gtx_1v2 = args.reg_value;

    args.reg_offset = PCIE3X_DDR_1V5;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->ddr_1v5 = args.reg_value;

    args.reg_offset = PCIE3X_SYS_3V3;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->sys_3v3 = args.reg_value;

    args.reg_offset = PCIE3X_MPO_TEMP;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->mpo_temp = args.reg_value;

    args.reg_offset = PCIE3X_MPO_VOLT;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->mpo_volt = args.reg_value;

    args.reg_offset = PCIE3X_MPO_LOST;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->mpo_lost = args.reg_value;

    args.reg_offset = PCIE3X_FAN_ADC;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->fan_adc = args.reg_value;

    args.reg_offset = PCIE3X_FAN_CTR;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->fan_ctr = args.reg_value;

    args.reg_offset = PCIE3X_C9284_FXT_RX_TYPE;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->rx_type = args.reg_value;

    args.reg_offset = PCIE3X_C9284_FXT_RX_GPSD;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->rx_gpsd = args.reg_value;

    args.reg_offset = PCIE3X_C9284_FXT_RX_RATE;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->rx_rate = args.reg_value;

    args.reg_offset = PCIE3X_C9284_FXT_PULSE;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->fxt_pulse = args.reg_value;

    args.reg_offset = PCIE3X_C9284_FXT_INTERVAL;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->fxt_interval = args.reg_value;

    args.reg_offset = PCIE3X_C9284_FXT_TIMES;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if(ret) return WT_UNSUCCESS;
    data->fxt_times = args.reg_value;

    return WT_SUCCESS;
}

int Wtdriver_get_gtx_status(int nDevIdx, struct pcie3x_gtx_status *data)
{
    data->gtx0_link_err = gtx_data.gtx0_link_err;
    data->gtx0_hard_err = gtx_data.gtx0_hard_err;
    data->gtx0_soft_err = gtx_data.gtx0_soft_err;
    data->gtx0_frame_err = gtx_data.gtx0_frame_err;
    data->gtx0_missd_err = gtx_data.gtx0_missd_err;
    data->gtx1_link_err = gtx_data.gtx1_link_err;
    data->gtx1_hard_err = gtx_data.gtx1_hard_err;
    data->gtx1_soft_err = gtx_data.gtx1_soft_err;
    data->gtx1_frame_err = gtx_data.gtx1_frame_err;
    data->gtx1_missd_err = gtx_data.gtx1_missd_err;

    data->gtx2_link_err = gtx_data.gtx2_link_err;
    data->gtx2_hard_err = gtx_data.gtx2_hard_err;
    data->gtx2_soft_err = gtx_data.gtx2_soft_err;
    data->gtx2_frame_err = gtx_data.gtx2_frame_err;
    data->gtx2_missd_err = gtx_data.gtx2_missd_err;

    data->gtx3_link_err = gtx_data.gtx3_link_err;
    data->gtx3_hard_err = gtx_data.gtx3_hard_err;
    data->gtx3_soft_err = gtx_data.gtx3_soft_err;
    data->gtx3_frame_err = gtx_data.gtx3_frame_err;
    data->gtx3_missd_err = gtx_data.gtx3_missd_err;

    return WT_SUCCESS;
}

int Wtdriver_set_fan_ctr(int nDevIdx, int temp)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_FAN_CTR;
    args.reg_value = temp;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    return WT_SUCCESS;
}

int Wtdriver_FXT_reset(int nDevIdx)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_C9284_FXT_RESET;
    args.reg_value = PCIE3X_C9284_FXT_RESET_VALUE;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    return WT_SUCCESS;
}

int Wtdriver_set_FXT_PULSE(int nDevIdx, unsigned int value)
{
    printf("FXT_PULSE is %d\n",value);
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));
    unsigned int chan_point;
    unsigned int pulse_size;
	apiChanSizeInBlk = 0x4000;
    unsigned int reg_size;
    shortTchar((short)value,&buf_wtbuf[10]);

    printf("\nmultiple - %d  pulse_val - %d\n", pcie_chan[nDevIdx].multiple, value);
    chan_point = (unsigned int)CH_POINT(value, rate_list[pcie_chan[nDevIdx].rate]);
    pcie_chan[nDevIdx].chan_size = 4 * chan_point;
    printf("\nchan_point: %d \nchan_size: %d\n", chan_point, pcie_chan[nDevIdx].chan_size);

    if(value && (pcie_chan[nDevIdx].chan_size%apiChanSizeInBlk)){
	pulse_size = ((pcie_chan[nDevIdx].chan_size/apiChanSizeInBlk + 1) * apiChanSizeInBlk) / 4;
    }else{
        pulse_size = pcie_chan[nDevIdx].chan_size / 4;
    }
#if 1
    if(pulse_size%Chan_Point){
        pulse_size = (pulse_size/Chan_Point + 1) * Chan_Point;
    }
#endif
	reg_size = pulse_size * pcie_chan[nDevIdx].multiple;
	if(pcie_chan[nDevIdx].type)
	{
	//	reg_size = reg_size/2;
	}
    
    args.reg_offset = PCIE3X_C9284_FXT_PULSE;
    args.reg_value = reg_size;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    pcie_chan[nDevIdx].pulse_point = args.reg_value;
    printf("pulse_point0: %d\n", args.reg_value);

    args.reg_offset = PCIE3X_C9284_FXT_PULSE1;
    args.reg_value = reg_size;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    pcie_chan[nDevIdx].pulse_point1 = args.reg_value;
    printf("pulse_point1: %d\n", args.reg_value);
///////hy add begin
    pcie_chan[nDevIdx].chan_size = pcie_chan[nDevIdx].chan_size*pcie_chan[nDevIdx].nume;
///////////hy add end     
    frame_size[nDevIdx] = HEAD_SIZE + 2*GPST_SIZE + pcie_chan[nDevIdx].chan_size*pcie_chan[nDevIdx].chan_num + TAIL_SIZE;
    printf("free    stop_flag id %d\r\n",stop_flag[nDevIdx]);
    if(1 == stop_flag[nDevIdx])
	{
        Wtdriver_free_mem(nDevIdx);
		stop_flag[nDevIdx] = 0;
	}
    ret = Wtdriver_alloc_mem(nDevIdx, frame_size[nDevIdx]);
    printf("frame_size: %lld    malloc ret :%d\n\n", frame_size[nDevIdx],ret);
	
	apiChanSizeInBlk = 0x4000*pcie_chan[nDevIdx].nume;
	
    intTchar(pcie_chan[nDevIdx].chan_size,&buf_wtbuf[4]);

    return ret;
}

int Wtdriver_set_FXT_INTERVAL(int nDevIdx, unsigned int value)
{
    printf("Wtdriver_set_FXT_INTERVAL is %d\n",value);
    int ret;
    struct ioctl_args args;
    unsigned int interval_size;
    unsigned int interval_size1;
    if((value >= 1000)&&((0 != pcie_chan[nDevIdx].type)||(5 != pcie_chan[nDevIdx].rate)||(5 == pcie_chan[nDevIdx].rate)&&(0 == pcie_chan[nDevIdx].times)))
    {
		value -= 50;
	}

    shortTchar((short)value,&buf_wtbuf[8]);

    interval_size = (unsigned int)(pcie_chan[nDevIdx].multiple*CH_POINT(value, rate_list[pcie_chan[nDevIdx].rate]));
    
    if(interval_size < pcie_chan[nDevIdx].pulse_point){
        printf("INTERVAL_point:%d invalid! less than pulse_point(%d) Byte\n", interval_size,pcie_chan[nDevIdx].pulse_point);
        printf("process exit!\n");
        exit(1);
    }
	if(pcie_chan[nDevIdx].type)
	{
		//interval_size = interval_size/2;
	}
     interval_size1 = interval_size;
   
    if(interval_size%100)
	{
			interval_size = (interval_size/100+1)*100;
	}
    if(interval_size1%100)
	{
			interval_size1 = (interval_size1/100+1)*100;
	}
	printf("\ninterval_point0: %d\n", interval_size);
    printf("interval_point1: %d\n\n", interval_size1);

    memset(&args, 0, sizeof(args));
    args.reg_offset = PCIE3X_C9284_FXT_INTERVAL;
    args.reg_value = interval_size;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }

    args.reg_offset = PCIE3X_C9284_FXT_INTERVAL1;
    args.reg_value = interval_size1;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }

    return WT_SUCCESS;
}

int Wtdriver_set_FXT_TIMES(int nDevIdx, unsigned int value)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_C9284_FXT_TIMES;
    args.reg_value = value;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    pcie_chan[nDevIdx].times = value;
    return WT_SUCCESS;
}

int Wtdriver_get_PHY_Status(int nDevIdx, unsigned int *status)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_PHY_STATUS;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    *status = args.reg_value;
    printf("4144 is %x\r\n",*status);
    return WT_SUCCESS;
}

int Wtdriver_TX_start(int nDevIdx)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_C9284_FXT_TX_SIM_START;
    args.reg_value = 0x01;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
	//printf("Wtdriver_TX_start\r\n");
    return WT_SUCCESS;
}

int Wtdriver_TX_set_type(int nDevIdx, unsigned int type)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_C9284_FXT_TX_SIM_TYPE;
    args.reg_value = type;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
	//printf("Wtdriver_TX_set_type type:%d\r\n",type);
    return WT_SUCCESS;
}

int Wtdriver_TX_set_gpst(int nDevIdx, unsigned int gps_time)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_C9284_FXT_TX_SIM_GPSD;
    args.reg_value = gps_time;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }

    return WT_SUCCESS;
}

int Wtdriver_TX_set_rate(int nDevIdx, unsigned int rate)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_C9284_FXT_TX_SIM_RATE;
    args.reg_value = rate;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }

    return WT_SUCCESS;
}

int Wtdriver_TX_stop(int nDevIdx)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_C9284_FXT_TX_SIM_START;
    args.reg_value = 0x00;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }

    return WT_SUCCESS;
}

int Wtdriver_RX_start(int nDevIdx)
{
    int ret;
    struct ioctl_args args;
#if 0
    //rst
    memset(&args, 0, sizeof(args));
    args.reg_offset = PCIE3X_C9284_FIFO_RST;
    args.reg_value = PCIE3X_C9284_FXT_RESET_VALUE;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
#endif
    //start
    memset(&args, 0, sizeof(args));
    args.reg_offset = PCIE3X_C9284_FXT_RX_START;
    args.reg_value = 0x01;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }

    return WT_SUCCESS;
}

int Wtdriver_RX_set_type(int nDevIdx, unsigned int type)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_C9284_FXT_RX_TYPE;
    args.reg_value = type;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }

    //0:V  1:U
    if(0 == type)
    {
        buf_wtbuf[14] = 64;
    }else{
        buf_wtbuf[14] = 96;
    }

    pcie_chan[nDevIdx].type = type;
    pcie_chan[nDevIdx].chan_num = (type)?CH_NUM_U:CH_NUM_V;
    pcie_chan[nDevIdx].blk_size = (type)?blk_size_u:blk_size_v;
	pcie_chan[nDevIdx].blk_size = pcie_chan[nDevIdx].blk_size*pcie_chan[nDevIdx].nume;
    pcie_chan[nDevIdx].multiple = (type)?multiple_u:multiple_v;
    pcie_chan[nDevIdx].multiple1 = (type)?(multiple_u):multiple_v;
	printf("pcie multiple :%d  %d\r\n",pcie_chan[nDevIdx].multiple,pcie_chan[nDevIdx].multiple1);
    args.reg_offset = PCIE3X_DMA_BLK_SIZE;
    args.reg_value = pcie_chan[nDevIdx].blk_size;
    ret = ioctl(pcie3x_fd[nDevIdx], SET_BLK_SIZE, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }

    return WT_SUCCESS;
}

int Wtdriver_RX_set_rate(int nDevIdx, unsigned int rate)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    buf_wtbuf[13] = rate;
   
    args.reg_offset = PCIE3X_C9284_FXT_RX_RATE;
    args.reg_value = rate;
	printf("!!!!!!!!set PCIE3X_C9284_FXT_RX_RATE is 0x%x\r\n",rate);
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    pcie_chan[nDevIdx].rate = rate;

    return WT_SUCCESS;
}

int Wtdriver_RX_set_nume(int nDevIdx, unsigned short nume)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    buf_wtbuf[15] = nume;

    args.reg_offset = PCIE3X_C9284_FXT_RX_NUME;
    args.reg_value = nume;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    pcie_chan[nDevIdx].nume = 1<<nume;

    apiChanSizeInBlk = ChanSizeInBlk*pcie_chan[nDevIdx].nume;
	printf("apiChanSizeInBlk is %x\r\n",apiChanSizeInBlk);

    memcpy(&buf_gpst[4], &nume, 2);

    return WT_SUCCESS;
}

int Wtdriver_RX_set_gpst(int nDevIdx, unsigned int gps_time)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_C9284_FXT_RX_GPSD;
    args.reg_value = gps_time;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }

    return WT_SUCCESS;
}

int Wtdriver_RX_set_gpst_onoff(int nDevIdx, unsigned int onoff)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    printf("\nWtdriver set gpst %s\n", (onoff)?"on":"off");
    args.reg_offset = PCIE3X_C9284_GPST_ONOFF;
    args.reg_value = (onoff)?PCIE3X_C9284_FXT_RESET_VALUE:0;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }

    return WT_SUCCESS;
}

int Wtdriver_RX_stop(int nDevIdx)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_C9284_FXT_RX_START;
    args.reg_value = 0x00;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
	stop_flag[nDevIdx] = 1; 
    printf("stop_flag id %d\r\n",stop_flag[nDevIdx]);
    return WT_SUCCESS;
}

int Wtdriver_RX_get_param(int nDevIdx, struct rx_param *param)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_C9284_FXT_RX_TYPE;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    param->type = args.reg_value;

    args.reg_offset = PCIE3X_C9284_FXT_RX_GPSD;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    param->gps_time = args.reg_value;

    args.reg_offset = PCIE3X_C9284_FXT_RX_RATE;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    param->rate = args.reg_value;

    args.reg_offset = PCIE3X_C9284_FXT_RX_NUME;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    param->nume = args.reg_value;

    args.reg_offset = PCIE3X_C9284_GPST_ONOFF;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }
    param->gps_onoff = args.reg_value;

    return WT_SUCCESS;
}

int Wtdriver_set_fpga_time(int nDevIdx, unsigned int fpga_time)
{
    int ret;
    struct ioctl_args args;
    memset(&args, 0, sizeof(args));

    args.reg_offset = PCIE3X_SET_FPGA_TIME;
    args.reg_value = fpga_time;
    ret = ioctl(pcie3x_fd[nDevIdx], REG_W32, (unsigned long)&args);
    if (ret){
        return WT_UNSUCCESS;
    }

    return WT_SUCCESS;
}

////////////////////////////////////////////////////////////////////////////////////////

int Wtdriver_Read_DMAMemory(int nDevIdx, unsigned int reg)
{
    int ret;
    struct ioctl_args args;

    memset(&args, 0, sizeof(args));
    
    args.reg_offset = reg;
    ret = ioctl(pcie3x_fd[nDevIdx], DRI_READ_DMA, (unsigned long)&args);
    return (ret)?WT_UNSUCCESS:WT_SUCCESS;
}
////////////////////////////////////////////////////////////////////////////////////////
int regstr[70] = {0x0,0x4,0x8,0x38,0x3C,0x100,0x104,0x108,0x10c,0x110,0x114,0x118,0x11C,0x120,0x124,0x128,0x12C,0x130,0x2000,0x2020,0x2040,0x2060,0x2080,0x20A0,0x20C0,0x20E0,0x2100,0x2120,0x2140,0x2160,0x2180,\
                                  0x21A0,0x21C0,0x21E0,0x2200,0x2220,0x2240,0x2260,0x2300,0x2320,0x2340,0x2360,0x2380,0x23A0,0x23C0,0x23E0,0x2500,0x2520,0x2540,0x2560,0x2580,0x25A0,0x25C0,0x25E0,0x2600,0x2620,0x2640,0x2660,\
                                  0x2680,0x26A0,0x26C0,0x26E0,0x2700,0x2720,0x2740,0x2760};
int Wtdriver_reg_print(nDevIdx)
{
#if 1
    int ret,i;
	int value[70];
    struct ioctl_args args;
	for(i=0;i<70;i++)
	{
    	memset(&args, 0, sizeof(args));
		args.reg_offset = regstr[i]/4;
		ret = ioctl(pcie3x_fd[nDevIdx], REG_R32, (unsigned long)&args);
		if (ret){
		    return WT_UNSUCCESS;
		}
		value[i] = args.reg_value;
    }
	for(i=0;i<70;i++)
	{
		printf("reg:0x%x = 0x%x\r\n",regstr[i],value[i]);
	}
	Wtdriver_FXT_reset(nDevIdx);
#else 
    int ret;
    struct ioctl_args args;
	memset(&args, 0, sizeof(args));
	ret = ioctl(pcie3x_fd[nDevIdx], REG_RAA, (unsigned long)&args);
	if (ret){
	    return WT_UNSUCCESS;
	}
#endif 
    return WT_SUCCESS;
}
