#ifndef __PUBLIC_H__
#define __PUBLIC_H__

#define PCIE_DEBUG       0
#define DEBUG_ADDR_FILE  0

#define CDEV_NAME  "pcie3x_card_cdev"
#define CDEV_PATH  ("/dev/" CDEV_NAME)

#define nMaxDevice   (8)
#define nUseDevice   (1)

#define PCIe3x_VENDOR_ID						0x5754
#define PCIe3x_DEVICE_ID						0x4344
#define PCIe3x_REVISION_ID						0x25
#define PCIe3x_SUB_VENDOR_ID					0x00
#define PCIe3x_SUB_DEVICE_ID					0x00
#define PCIE3X_MSI 1
/** 
 * ioctl命令
 */
#define REG_RAA         (0x19)
#define REG_R32         (0x10)
#define REG_W32         (0x11)
#define SET_BLK_SIZE    (0x12)
#define READ_ID         (0x13)
#define SET_SIGNAL      (0x14)
#define DEL_SIGNAL      (0x15)
#define COPY_DMA_USER   (0x16)
#define WR_HOST_ADDR    (0x17)
#define GET_GPST        (0x18)

#define DRI_READ_DMA    (0x30)

struct user_meminfo{
	void	           *user_addr0;
    unsigned long long  user_size0;
    void	           *user_addr1;
    unsigned long long  user_size1;
};

struct frame_info{
	void	           *addr;
    unsigned long long  size;
    unsigned char       flag;
};

struct dev_id{
    unsigned int VendorID;
	unsigned int DeviceID;
	unsigned int RevisionID;
};

struct ioctl_args{
    unsigned char baroflist;
    unsigned int reg_offset;
    unsigned int reg_value;
    void *       user_addr;
    unsigned int dma_off;
    int signal;
    struct dev_id devid;

    unsigned int chan_size;
    unsigned int cp_size;
    unsigned int chan_num;

    unsigned char *buf;
};

#define PCIE3X_DMA_BIT_WIDTH		(32)
#define PCIE3X_DMA_BLK_NUM              (2)
#define PCIE3X_DMA_BUF_SIZE             (blk_size_u*PCIE3X_DMA_BLK_NUM)
#define blk_size_v                      (1024*16*64)  //20*16000
#define blk_size_u                      (1024*16*96)  //37*16000
#define ChanSizeInBlk                   (1024*16)
#define Chan_Point                      (25)

#define multiple_v  (4)
#define multiple_u  (3)

// bar0 reg offset
#define PCIE3X_BAR_WR_TEST  			(0x0000/4)
#define PCIE3X_BOARD_ID   			       (0x0004/4)
#define PCIE3X_BOARD_SEQ                       (0x0008/4)
#define PCIE3X_VERSION        			(0x0038/4)
#define PCIE3X_VERSION_DATE    			(0x003c/4)
#define PCIE3X_TEMPERATURE     			(0x0100/4)
#define PCIE3X_VCCINT        			(0x0104/4)
#define PCIE3X_VCCAUX        			(0x0108/4)
#define PCIE3X_VBRAM        			(0x010c/4)
#define PCIE3X_GTX_1V0      			(0x0110/4)
#define PCIE3X_GTX_1V2        			(0x0114/4)
#define PCIE3X_DDR_1V5        			(0x0118/4)
#define PCIE3X_SYS_3V3        			(0x011c/4)
#define PCIE3X_MPO_TEMP        			(0x0120/4)
#define PCIE3X_MPO_VOLT        			(0x0124/4)
#define PCIE3X_MPO_LOST        			(0x0128/4)
#define PCIE3X_FAN_ADC        			(0x012c/4)
#define PCIE3X_FAN_CTR        			(0x0130/4)

#define PCIE3X_C9284_FXT_RESET		(0x2000/4)
#define PCIE3X_C9284_FXT_RESET_VALUE    (0xAA5555AA)
#define PCIE3X_C9284_FXT_RX_START		(0x2020/4)
#define PCIE3X_C9284_FXT_RX_TYPE        (0x2040/4)
#define PCIE3X_C9284_FXT_RX_GPSD        (0x2060/4)
#define PCIE3X_C9284_FXT_RX_RATE        (0x2080/4)
#define PCIE3X_C9284_FXT_RX_NUME		(0x20a0/4)

#define PCIE3X_C9284_FXT_PULSE          (0x20c0/4)
#define PCIE3X_C9284_FXT_PULSE1         (0x20e0/4)
#define PCIE3X_C9284_FXT_INTERVAL       (0x2100/4)
#define PCIE3X_C9284_FXT_INTERVAL1      (0x2120/4)
#define PCIE3X_C9284_FXT_TIMES          (0x2140/4)

#define PCIE3X_C9284_FXT_FINISH   	(0x2160/4)

#define PCIE3X_GET_GPST_L32             (0x2180/4)
#define PCIE3X_GET_GPST_H16             (0x21a0/4)

#define PCIE3X_C9284_FIFO_RST           (0x21c0/4)

#define PCIE3X_C9284_GPST_ONOFF         (0x21e0/4)

#define PCIE3X_C9284_FXT_TX_SIM_START   (0x2200/4)
#define PCIE3X_C9284_FXT_TX_SIM_TYPE    (0x2220/4)
#define PCIE3X_C9284_FXT_TX_SIM_GPSD    (0x2240/4)
#define PCIE3X_C9284_FXT_TX_SIM_RATE    (0x2260/4)

#define PCIE3X_DMA_ADDR			(0x2300/4)
#define PCIE3X_DMA_SIZE               	(0x2320/4)
#define PCIE3X_DMA_BLK_SIZE		(0x2340/4)

#define PCIE3X_DMA_ACCUT                (0x2360/4)

#define PCIE3X_FPGA_BUF_ADDR           	(0x2380/4)
#define PCIE3X_FPGA_BUF_SIZE           	(0x23a0/4)
#define PCIE3X_HOST_BUF_ADDR           	(0x23c0/4)
#define PCIE3X_DMA_ERR                  (0x23e0/4)

#define PCIE3X_DMA_INTRT		       (0x2400/4)

#define PCIE3X_SET_FPGA_TIME            (0x2480/4)

#define PCIE3X_GTX0_LINK_ERR           	(0x2500/4)
#define PCIE3X_GTX0_HARD_ERR           	(0x2520/4)
#define PCIE3X_GTX0_SOFT_ERR           	(0x2540/4)
#define PCIE3X_GTX0_FRAME_ERR           (0x2560/4)
#define PCIE3X_GTX0_MISSD_ERR           (0x2580/4)

#define PCIE3X_GTX1_LINK_ERR           	(0x25a0/4)
#define PCIE3X_GTX1_HARD_ERR           	(0x25c0/4)
#define PCIE3X_GTX1_SOFT_ERR           	(0x25e0/4)
#define PCIE3X_GTX1_FRAME_ERR           (0x2600/4)
#define PCIE3X_GTX1_MISSD_ERR           (0x2620/4)

#define PCIE3X_GTX2_LINK_ERR           	(0x2640/4)
#define PCIE3X_GTX2_HARD_ERR           	(0x2660/4)
#define PCIE3X_GTX2_SOFT_ERR           	(0x2680/4)
#define PCIE3X_GTX2_FRAME_ERR           (0x26a0/4)
#define PCIE3X_GTX2_MISSD_ERR           (0x26c0/4)

#define PCIE3X_GTX3_LINK_ERR           	(0x26e0/4)
#define PCIE3X_GTX3_HARD_ERR           	(0x2700/4)
#define PCIE3X_GTX3_SOFT_ERR           	(0x2720/4)
#define PCIE3X_GTX3_FRAME_ERR           (0x2740/4)
#define PCIE3X_GTX3_MISSD_ERR           (0x2760/4)


#define PCIE3X_PHY_STATUS		       (0x4144/4)
#define PCIE3X_SET_FPGA_TIME		(0x2480/4)

#endif /* __PUBLIC_H__ */
