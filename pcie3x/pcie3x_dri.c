#include <linux/io.h>
#include <linux/errno.h>
#include <linux/init.h>
#include <linux/ioport.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/pci.h>
#include <linux/dma-mapping.h>
#include <linux/interrupt.h>
#include <linux/kfifo.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/version.h>
#include <linux/sched.h>
#include <linux/signal.h>
#include <linux/sched/signal.h>
#include <linux/spinlock.h>

#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/cdev.h>
//#include <linux/device.h>
//#include <asm/uaccess.h>
//#include <linux/ioctl.h>
//#include <linux/of_device.h>


#include "./pcie3x_dri.h"

#define DRV_NAME            "pcie3x_card_dri"
#define BAR_NUM             (1)
#define PCIE3X_BLK_DELAY    (0)

unsigned int driChanSizeInBlk =  ChanSizeInBlk;

static int minor_num = 0;
static int minor_count = 1;

int pcie3x_card_cdev_open(struct inode *inode, struct file *file)
{
    struct pcie3x_priv *priv = NULL;

    priv = container_of(inode->i_cdev, struct pcie3x_priv, chrdev);
    if(!priv){
        printk("pcie3x_card_cdev_open() find priv failed!\n");
        return -1;
    }

    file->private_data = priv;

    return 0;
}

int pcie3x_card_cdev_close(struct inode *inode, struct file *file)
{
    file->private_data = NULL;
    return 0;
}
////////////////////////////////////////////////////////////////////////////////////////
int regstr1[70] = {0x0,0x4,0x8,0x38,0x3C,0x100,0x104,0x108,0x10c,0x110,0x114,0x118,0x11C,0x120,0x124,0x128,0x12C,0x130,0x2000,0x2020,0x2040,0x2060,0x2080,0x20A0,0x20C0,0x20E0,0x2100,0x2120,0x2140,0x2160,0x2180,\
                                  0x21A0,0x21C0,0x21E0,0x2200,0x2220,0x2240,0x2260,0x2300,0x2320,0x2340,0x2360,0x2380,0x23A0,0x23C0,0x23E0,0x2500,0x2520,0x2540,0x2560,0x2580,0x25A0,0x25C0,0x25E0,0x2600,0x2620,0x2640,0x2660,\
                                  0x2680,0x26A0,0x26C0,0x26E0,0x2700,0x2720,0x2740,0x2760};
static long pcie3x_card_cdev_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    struct pcie3x_priv *priv = (struct pcie3x_priv *)file->private_data;
    struct ioctl_args *args;
    struct pci_bar *p_pci_bar;
    int ret=0;
    int i;
    unsigned short value16;
    unsigned int value32;

    args = kzalloc(sizeof(struct ioctl_args), GFP_KERNEL);
    if(!args){
        printk(KERN_DEBUG "kzalloc args error!\n");
        ret = -1;
        goto error;
    }

    ret = copy_from_user(args, (const void __user *)arg, sizeof(struct ioctl_args));
    if(ret){
        printk(KERN_DEBUG "copy_from_user() is not complate\n");
        goto err_kfree;
    }

    p_pci_bar = priv->pcie_bar;
    if(args->baroflist>=BAR_NUM){
        printk(KERN_DEBUG "input args is not corrent:\n");
        printk(KERN_DEBUG "  args->baroflist: 0x%x, MAX_BAR_NUM: 0x%x\n", args->baroflist, BAR_NUM);
        printk(KERN_DEBUG "  args->reg_offset: 0x%x, resource_len: 0x%x, numofbar: 0x%x\n", args->reg_offset, ((p_pci_bar+args->baroflist)->resource_len), ((p_pci_bar+args->baroflist)->numofbar));
        goto err_kfree;
    }

//    spin_lock(&priv->pcie3x_lock);
    switch (cmd)
    {
	case REG_RAA:
	{
		int loop = 0;
		for(loop=0;loop<70;loop++)
		{
				args->reg_value = ioread32((void *)(((p_pci_bar+args->baroflist)->ioremap_addr)+(regstr1[loop]/4)));
				printk(KERN_DEBUG "read  0x%x : 0x%x\n", regstr1[loop], args->reg_value);
		}
		 break;
	}
		
    case REG_R32:
        args->reg_value = ioread32((void *)(((p_pci_bar+args->baroflist)->ioremap_addr)+(args->reg_offset)));
#if PCIE_DEBUG
        printk(KERN_DEBUG "read  0x%x : 0x%x\n", args->reg_offset*4, args->reg_value);
#endif	
        ret = copy_to_user((void __user *)arg, args, sizeof(struct ioctl_args));
        if(ret){
            printk(KERN_DEBUG "REG_R32 copy_to_user() is not complate\n");
            ret = -1;
        }
        break;
    case SET_BLK_SIZE:
        priv->dma_mem.DMABlkSize = args->reg_value;
        printk(KERN_DEBUG "SET BLK SIZE : %d\n", priv->dma_mem.DMABlkSize);
	iowrite32(args->reg_value*PCIE3X_DMA_BLK_NUM, (void *)(((p_pci_bar+args->baroflist)->ioremap_addr)+(PCIE3X_DMA_SIZE)));
    case REG_W32:
        iowrite32(args->reg_value, (void *)(((p_pci_bar+args->baroflist)->ioremap_addr)+(args->reg_offset)));
		if(args->reg_offset == PCIE3X_C9284_FXT_RESET)
		{
			printk(KERN_DEBUG "!!!!!!!!!!!!empty is %d\r\n",priv->dma_empty);
			priv->dma_empty = 0;
			iowrite32(
			(unsigned int)priv->dma_mem.dma_phy_addr,
			(void *)(priv->pcie_bar->ioremap_addr+PCIE3X_DMA_ADDR)
			);
			iowrite32(
			priv->dma_mem.DMABufSize,
			(void *)(priv->pcie_bar->ioremap_addr+PCIE3X_DMA_SIZE)
			);
			iowrite32(
			blk_size_v,
			(void *)(priv->pcie_bar->ioremap_addr+PCIE3X_DMA_BLK_SIZE)
			);
			printk(KERN_DEBUG "read back:\n");
			printk(KERN_DEBUG "dma_phy_addr:0x%x\n",ioread32((void *)(priv->pcie_bar->ioremap_addr+PCIE3X_DMA_ADDR)));
			printk(KERN_DEBUG "dma_buf_size:%d\n",ioread32((void *)(priv->pcie_bar->ioremap_addr+PCIE3X_DMA_SIZE)));
			printk(KERN_DEBUG "def_blk_size:%d\n",ioread32((void *)(priv->pcie_bar->ioremap_addr+PCIE3X_DMA_BLK_SIZE)));
		}
		if(args->reg_offset == PCIE3X_C9284_FXT_RX_NUME)
		{
			printk(KERN_DEBUG "PCIE3X_C9284_FXT_RX_NUME \r\n");
			driChanSizeInBlk = ChanSizeInBlk * (1<<args->reg_value);
			printk(KERN_DEBUG "driChanSizeInBlk is  %d\r\n",driChanSizeInBlk);
		}

#if PCIE_DEBUG
        printk(KERN_DEBUG "write 0x%x : 0x%x\n", args->reg_offset*4, args->reg_value);
#endif
        break;
    case READ_ID:
        args->devid.VendorID = priv->vendorID;
        args->devid.DeviceID = priv->deviceID;
        args->devid.RevisionID = priv->revision;
        ret = copy_to_user((void __user *)arg, args, sizeof(struct ioctl_args));
        if(ret){
            printk(KERN_DEBUG "READ_ID copy_to_user() is not complate\n");
            ret = -1;
        }
        break;
    case SET_SIGNAL:
        // Verify the signal is a real-time one
        printk(KERN_DEBUG "Verify the signal is a real-time one.\n");
        if (!VALID_NOTIFY_SIGNAL(args->signal)) {
            printk(KERN_DEBUG "Invalid signal %d.\n", args->signal);
            printk(KERN_DEBUG "You must specify one of the POSIX real-time signals.\n");
            return -EINVAL;
        }
        printk(KERN_DEBUG "Verify the signal OK.\n");
        printk(KERN_DEBUG "Set signal.\n");
        priv->notify_signal = args->signal;
        priv->process = get_current();
        break;
    case DEL_SIGNAL:
        printk(KERN_DEBUG "Del signal.\n");
        priv->notify_signal = 0;
        break;
    case COPY_DMA_USER:
        /* printk(KERN_DEBUG 
            "chan_size: %d\n" 
            "chan_num: %d\n"
            "dma_off: 0x%x\n"
            "cp_size: %d\n", 
            args->chan_size, 
            args->chan_num, 
            args->dma_off, 
            args->cp_size
        ); */
        //printk("user_addr: %p\n", args->user_addr);
	    for(i=0; i<args->chan_num; i++){
            ret = copy_to_user(
                (void __user *)(args->user_addr + args->chan_size*i), 
                priv->dma_mem.dma_virtual_addr + args->dma_off + driChanSizeInBlk*i, 
                args->cp_size
            );
	//	if(ret)
			{
			  //  printk(KERN_DEBUG "COPY_DMA_USER ioctl - copy_to_user() not complate - ret:0x%x\n", ret);
				printk(KERN_DEBUG "i:%d,user_off:0x%x <- dma_off 0x%x:0x%x\n", i,args->chan_size*i, args->dma_off + driChanSizeInBlk*i+0x52, *(unsigned int *)(priv->dma_mem.dma_virtual_addr + args->dma_off + driChanSizeInBlk*i+0x52));
			}
        }
        break;
    case WR_HOST_ADDR:
        iowrite32(args->dma_off, (void *)(priv->pcie_bar->ioremap_addr + PCIE3X_HOST_BUF_ADDR));
        break;
    case GET_GPST:
		ret = copy_to_user(
			(void __user *)(args->user_addr),
			priv->dma_mem.dma_virtual_addr + args->dma_off + driChanSizeInBlk*args->chan_num,
			args->cp_size
		);
		printk(KERN_DEBUG "GET_GPST user_off:0x%x <- dma_off 0x%x:0x%x\n",args->user_addr, args->dma_off + driChanSizeInBlk*args->chan_num, *(unsigned int *)(priv->dma_mem.dma_virtual_addr + args->dma_off + driChanSizeInBlk*args->chan_num),*(unsigned int *)(priv->dma_mem.dma_virtual_addr + args->dma_off + driChanSizeInBlk*args->chan_num+4));
           
		if(ret)
		{
		   printk(KERN_DEBUG "GET_GPST error:user:%p d_addr:%p\n", args->user_addr,priv->dma_mem.dma_virtual_addr + args->dma_off + driChanSizeInBlk*args->chan_num);
		}

        break;
    case DRI_READ_DMA:
        printk(KERN_DEBUG "reg_offset : 0x%x\n", args->reg_offset);
		for(i=args->reg_offset; i<(args->reg_offset+4096); i+=4){
			printk(KERN_DEBUG "0x%llx : 0x%x\n", virt_to_phys((unsigned int *)(priv->dma_mem.dma_virtual_addr + i)), *(unsigned int *)(priv->dma_mem.dma_virtual_addr + i));
		}
        break;
    }
    //spin_unlock(&priv->pcie3x_lock);

err_kfree:
    if(args)
        kfree(args);
error:
    return ret;
}


static const struct file_operations pcie3x_card_ops = {
    .owner          = THIS_MODULE,
    .open           = pcie3x_card_cdev_open,
    .release        = pcie3x_card_cdev_close,
    .unlocked_ioctl = pcie3x_card_cdev_ioctl,
};

static int pcie3x_card_cdev_init(struct pcie3x_priv *priv)
{
    int rc;
    static int index = 0;

    printk(KERN_DEBUG "pcie3x_card_cdev_init!\r\n");
    
    sprintf(priv->cdev_name, "%s%d", CDEV_NAME, index);
    printk(KERN_DEBUG "create cdev_name: %s\n", priv->cdev_name);

    rc = alloc_chrdev_region(&priv->devid, minor_num, minor_count, priv->cdev_name);
    printk(KERN_DEBUG "priv->devid is %d\n",priv->devid);
    if (rc < 0) {
        printk(KERN_DEBUG "Unable to allocate character device region.\n");
        goto ret;
    }

    priv->dev_class = class_create(THIS_MODULE, priv->cdev_name);
    if (IS_ERR(priv->dev_class)) {
        printk(KERN_DEBUG "Unable to create a device class.\n");
        rc = PTR_ERR(priv->dev_class);
        goto free_chrdev_region;
    }

    priv->device = device_create(priv->dev_class, NULL, priv->devid, NULL, priv->cdev_name);
    if (IS_ERR(priv->device)) {
        printk(KERN_DEBUG "Unable to create a device.\n");
        rc = PTR_ERR(priv->device);
        goto class_cleanup;
    }

    cdev_init(&priv->chrdev, &pcie3x_card_ops);
    rc = cdev_add(&priv->chrdev, priv->devid, minor_count);
    if (rc < 0) {
        printk(KERN_DEBUG "Unable to add a character device.\n");
        goto device_cleanup;
    }

    index++;
    return 0;

device_cleanup:
    device_destroy(priv->dev_class, priv->devid);
class_cleanup:
    class_destroy(priv->dev_class);
free_chrdev_region:
    unregister_chrdev_region(priv->devid, minor_count);
ret:
    return rc;
}

static void pcie3x_card_cdev_exit(struct pcie3x_priv *priv)
{
    printk(KERN_DEBUG "pcie3x_card_cdev_exit()!\n");
    printk(KERN_DEBUG "destroy cdev_name: %s\n", priv->cdev_name);
    //printk(KERN_DEBUG "cdev_del()\n");
    cdev_del(&priv->chrdev);
    //printk(KERN_DEBUG "device_destroy()\n");
    device_destroy(priv->dev_class, priv->devid);
    //printk(KERN_DEBUG "class_destroy()\n");
    class_destroy(priv->dev_class);
    //printk(KERN_DEBUG "unregister_chrdev_region()\n");
    unregister_chrdev_region(priv->devid, minor_count);
    //printk(KERN_DEBUG "pcie3x_card_cdev_exit() Exit\n");
}

////////////////////////////////////////////////////////////////////////////////////////////

int pcie3x_card_alloc_dma_buf(struct pcie3x_priv *priv, unsigned int uDMABUFLength, unsigned int uBitWidth)
{
    int ret = 0;
    unsigned long long dma_mask;

    dma_mask = DMA_BIT_MASK(uBitWidth);
    ret = dma_set_coherent_mask(&priv->p_pdev->dev, dma_mask);
    if (ret < 0) {
        printk(KERN_DEBUG "Unable to set the DMA coherent mask.\n");
        ret = -1;
        goto error;
    }

    /* Allocate space for DMA descriptors */
    priv->dma_mem.DMABufSize = uDMABUFLength;
    priv->dma_mem.dma_virtual_addr = dma_alloc_coherent(
        &priv->p_pdev->dev, 
        (priv->dma_mem.DMABufSize)*sizeof(unsigned char), 
        &priv->dma_mem.dma_phy_addr, 
        GFP_KERNEL
    );
    if((priv->dma_mem.dma_virtual_addr == NULL) || (priv->dma_mem.dma_phy_addr == 0)){
        printk(KERN_DEBUG "dma buf malloc failed!\n");
        ret = -2;
        goto error;
    }
    printk(KERN_DEBUG "Alloc DMA buf: \n");
    printk(KERN_DEBUG "  dma_virtual_addr: 0x%p\n", priv->dma_mem.dma_virtual_addr);
    printk(KERN_DEBUG "  dma_phy_addr: 0x%016llx\n", priv->dma_mem.dma_phy_addr);
    printk(KERN_DEBUG "  dma_buf_size: %d\n", priv->dma_mem.DMABufSize);
    printk(KERN_DEBUG "  def_blk_size: %d\n", blk_size_v);

    iowrite32(
        (unsigned int)priv->dma_mem.dma_phy_addr, 
        (void *)(priv->pcie_bar->ioremap_addr + PCIE3X_DMA_ADDR)
    );
    iowrite32(
        priv->dma_mem.DMABufSize, 
        (void *)(priv->pcie_bar->ioremap_addr + PCIE3X_DMA_SIZE)
    );
    iowrite32(
        blk_size_v, 
        (void *)(priv->pcie_bar->ioremap_addr + PCIE3X_DMA_BLK_SIZE)
    );
    printk(KERN_DEBUG "read back: \n");
    printk(KERN_DEBUG "  dma_phy_addr: 0x%x\n", ioread32((void *)(priv->pcie_bar->ioremap_addr + PCIE3X_DMA_ADDR)));
    printk(KERN_DEBUG "  dma_buf_size: %d\n", ioread32((void *)(priv->pcie_bar->ioremap_addr + PCIE3X_DMA_SIZE)));
    printk(KERN_DEBUG "  def_blk_size: %d\n", ioread32((void *)(priv->pcie_bar->ioremap_addr + PCIE3X_DMA_BLK_SIZE)));
error:
    return ret;
}

void pcie3x_card_free_dma_buf(struct pcie3x_priv *priv)
{
    printk(KERN_DEBUG "pcie3x_card_free_dma_buf() Enter\n");
    
    /* if(priv->test_mem.dma_virtual_addr){
        printk(KERN_DEBUG "  free test_mem buf\n");
        kfree(priv->test_mem.dma_virtual_addr);
        priv->test_mem.dma_virtual_addr = NULL;
    } */
    if(priv->dma_mem.dma_virtual_addr && priv->dma_mem.dma_phy_addr){
        printk(KERN_DEBUG "  free dma_mem buf\n");
        dma_free_coherent(
            &priv->p_pdev->dev, 
            priv->dma_mem.DMABufSize, 
            priv->dma_mem.dma_virtual_addr, 
            priv->dma_mem.dma_phy_addr
        );
        priv->dma_mem.dma_virtual_addr = NULL;
    }

    //printk(KERN_DEBUG "pcie3x_card_free_dma_buf() Exit\n");
}

////////////////////////////////////////////////////////////////////////////////////////////

static int sig_to_user(struct pcie3x_priv *priv)
{
#ifdef CONFIG_BUILD_FOR_CENTOS
    struct siginfo sig_info;
#else
    struct kernel_siginfo sig_info;
#endif
    
    if (!VALID_NOTIFY_SIGNAL(priv->notify_signal)) {
        return -1;
    }

    memset(&sig_info, 0, sizeof(sig_info));
    sig_info.si_signo = priv->notify_signal;
    sig_info.si_code = SI_QUEUE;
    sig_info.si_int = priv->sig_int;
    return send_sig_info(priv->notify_signal, &sig_info, priv->process);
}

void pcie3x_card_work_handler(struct work_struct *work)
{
    struct pcie3x_priv *priv;
    unsigned int ret;
    int FPGA_ADDR;
    int FPGA_ADDR_FINISH;
    unsigned int FPGA_SIZE;
    unsigned int FPGA_DATA_END;
    unsigned int privid;
    unsigned int i;
    unsigned char last_send = 0;
    unsigned int DMA_BUF_SIZE = 0;

    priv = container_of(work, struct pcie3x_priv, pcie3x_work);
    if(!priv){
        printk("pcie3x_card_work_handler() find priv failed!\n");
        goto error;
    }

    //printk(KERN_DEBUG "pcie3x_card_work_handler() Enter!\n");
    
    privid = ((priv->deviceID&0xf)<<26);

    DMA_BUF_SIZE = priv->dma_mem.DMABlkSize*PCIE3X_DMA_BLK_NUM;

    printk(KERN_DEBUG "PCIE3X_DMA_BLK_NUM is 0x%x\n",DMA_BUF_SIZE);

    while(1){

        FPGA_DATA_END = ioread32((void *)(priv->pcie_bar->ioremap_addr + PCIE3X_C9284_FXT_FINISH));
		if(!(FPGA_DATA_END == 0x5a5a5a5a))
		{
			ret = ioread32((void *)(priv->pcie_bar->ioremap_addr + PCIE3X_DMA_ACCUT));
			//printk(KERN_DEBUG "ACCUT = 0 ret: %d priv->dma_empty:%d  FPGA_DATA_END:0x%x\n", ret, priv->dma_empty,FPGA_DATA_END);
			if(ret <= priv->dma_empty){
				if((0 == ret)&&(0xffffffff == priv->dma_empty))
				{
					priv->dma_empty = 0;
					printk(KERN_DEBUG "ACCUT = 0 ret: %d priv->dma_empty:%d  FPGA_DATA_END:0x%x\n", ret, priv->dma_empty,FPGA_DATA_END);
				}
				else{
					//printk(KERN_DEBUG "[Error]PCIE3X_DMA_EMPTY ret: %d priv->dma_empty:%d  FPGA_DATA_END:0x%x\n", ret, priv->dma_empty,FPGA_DATA_END);
					break;
				}			
			} else{
				priv->dma_empty++;
			}
		}
        FPGA_ADDR = ioread32((void *)(priv->pcie_bar->ioremap_addr + PCIE3X_FPGA_BUF_ADDR));
        FPGA_SIZE = ioread32((void *)(priv->pcie_bar->ioremap_addr + PCIE3X_FPGA_BUF_SIZE));
        if((FPGA_ADDR < 0) || (FPGA_ADDR > DMA_BUF_SIZE) /* || (FPGA_SIZE != blk_size_v) */){
            printk(KERN_DEBUG "  Error!  ->  FPGA_ADDR: 0x%x, FPGA_SIZE: 0x%x\n", FPGA_ADDR, FPGA_SIZE);
            goto error;
        }
        //printk(KERN_DEBUG "    FPGA_ADDR: 0x%x, FPGA_SIZE: 0x%x\n", FPGA_ADDR, FPGA_SIZE);
#if 1//PCIE_DEBUG
	printk(KERN_DEBUG "0x%x - 0x%x - 0x%x\n", ret, priv->dma_empty, FPGA_ADDR);
#endif

        FPGA_ADDR = (FPGA_ADDR<0)?(DMA_BUF_SIZE+FPGA_ADDR):FPGA_ADDR;
        if(FPGA_DATA_END == 0x5a5a5a5a){
#if PCIE_DEBUG
    	    printk(KERN_DEBUG "FPGA_DATA_END:0x%x, FPGA_ADDR:0x%x\n priv->fpga_addr_old:0x%x", FPGA_DATA_END, FPGA_ADDR,priv->fpga_addr_old);
#endif
            if(priv->fpga_addr_old != FPGA_ADDR){
             printk(KERN_DEBUG "1 ######priv->fpga_addr_old :0x%x, FPGA_ADDR:0x%x\n", priv->fpga_addr_old , FPGA_ADDR);
                if(priv->fpga_addr_old){
                    priv->sig_int = privid | priv->fpga_addr_old;
                    sig_to_user(priv);
		            last_send = 1;
                }
                priv->fpga_addr_old = FPGA_ADDR;
                continue;
            }
	    if(last_send){
	       printk(KERN_DEBUG "2 ######priv->fpga_addr_old :0x%x, FPGA_ADDR:0x%x\n", priv->fpga_addr_old , FPGA_ADDR);
	    	priv->sig_int = privid | priv->fpga_addr_old;
	    	sig_to_user(priv);
	    }
		priv->fpga_addr_old = 0;
		iowrite32(0x00, (void *)(priv->pcie_bar->ioremap_addr + PCIE3X_C9284_FXT_FINISH));
       
#if PCIE_DEBUG
            printk(KERN_DEBUG "send finish !\n");
#endif
	    priv->sig_int = privid | 0x40000000;
		sig_to_user(priv);
        } else{
            priv->sig_int = privid | FPGA_ADDR;
            sig_to_user(priv);
        }
    }
error:
    //spin_unlock(&priv->pcie3x_lock);
    //printk(KERN_DEBUG "pcie3x_card_work_handler() Exit!\n\n");
    return;
}

static irqreturn_t PCIE3X_card_irqhandler(int irq, void *ptr)
{ 
  //  printk(KERN_DEBUG "@@@@@@@@@@@@@@@@@@@@@@@@@@111 PCIE3X_card_irqhandler DMA_EMPTY ret\n");
 //   return IRQ_HANDLED;  
    unsigned int ret;
    struct pcie3x_priv *priv = (struct pcie3x_priv *)ptr;
    //static unsigned int irq_count = 0;
    unsigned int FPGA_DATA_END;
    //printk(KERN_DEBUG "111 PCIE3X_card_irqhandler DMA_EMPTY ret:0x%x, priv->dma_empty:0x%x\n", ret, priv->dma_empty);
    //printk(KERN_DEBUG "irq_count: %d\n", irq_count);

    FPGA_DATA_END = ioread32((void *)(priv->pcie_bar->ioremap_addr + PCIE3X_C9284_FXT_FINISH));
    if(FPGA_DATA_END == 0x5a5a5a5a)
    {
    	queue_work(priv->pcie3x_queue, &priv->pcie3x_work);
    }
    else{
        ret = ioread32((void *)(priv->pcie_bar->ioremap_addr + PCIE3X_DMA_ACCUT));
	 if(ret != priv->dma_empty)
	 {
            printk(KERN_DEBUG "111 PCIE3X_card_irqhandler DMA_EMPTY ret:0x%x, priv->dma_empty:0x%x\n", ret, priv->dma_empty);
	     queue_work(priv->pcie3x_queue, &priv->pcie3x_work);
	 }else{
            printk(KERN_DEBUG "[ERRRRRRRor]PCIE3X_card_irqhandler DMA_EMPTY ret:0x%x, priv->dma_empty:0x%x\n", ret, priv->dma_empty);
       }
    }
    //irq_count++;
    iowrite32(0, (void *)(priv->pcie_bar->ioremap_addr + PCIE3X_DMA_INTRT));
    return IRQ_HANDLED;     //IRQ_NONE
}

/////////////////////////////////////////////////////////////////////////////////////////////

static int pcie3x_card_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
    int i=0;
    struct pcie3x_priv *pcie_priv = NULL;
    struct pci_bar *p_pci_bar;
    int ret=0;

    printk(KERN_DEBUG "pcie3x_card_probe()!\n");
    printk(KERN_DEBUG "vendorID: 0x%x \ndeviceID: 0x%x \nsubsystem_vendor: 0x%x \nsubsystem_device: 0x%x \nrevision: 0x%x\n", 
        pdev->vendor, 
        pdev->device, 
        pdev->subsystem_vendor, 
        pdev->subsystem_device, 
        pdev->revision
    );

    pcie_priv = (struct pcie3x_priv *)kzalloc(sizeof(struct pcie3x_priv), GFP_KERNEL);
    if(pcie_priv == NULL){
        printk(KERN_DEBUG "kmalloc struct dmaof_priv error!\n");
        ret = -ENOMEM;
        goto error;
    }
    memset(pcie_priv, 0, sizeof(struct pcie3x_priv));
    pcie_priv->p_pdev = pdev;
    pcie_priv->vendorID = pdev->vendor;
    pcie_priv->deviceID = pdev->device;
    pcie_priv->subsystem_vendorID = pdev->subsystem_vendor;
    pcie_priv->subsystem_deviceID = pdev->subsystem_device;
    pcie_priv->revision = pdev->revision;

    pcie_priv->pcie_bar = kzalloc(BAR_NUM*sizeof(struct pci_bar), GFP_KERNEL);
    if(!pcie_priv->pcie_bar){
        printk(KERN_DEBUG "Failed to kzalloc PCI bar space\n");
		goto err_kfree_priv;
    }

    ret = pci_enable_device(pdev);
	if (ret) {
		printk(KERN_DEBUG "Failed to enable PCI device\n");
		goto err_kfree_bar;
	}
    
    ret = pci_request_regions(pdev, DRV_NAME);
    if (ret) {
		printk(KERN_DEBUG "Unable to obtain PCI resources\n");
		goto err_disable_device;
	}
    pci_set_master(pdev);

    /* pci_read_config_byte(pdev, 0x00, &val);
    printk(KERN_DEBUG "pci_read_config_byte() val = 0x%x\n", val); */

    p_pci_bar = pcie_priv->pcie_bar;
    for(i=0; ;i++){
        p_pci_bar->resource_len = pci_resource_len(pdev, i);        //单位Byte
        if(p_pci_bar->resource_len){
            p_pci_bar->resource_flags = pci_resource_flags(pdev, i);
            p_pci_bar->resource_start = pci_resource_start(pdev, i);
            p_pci_bar->resource_end   = pci_resource_end(pdev, i);
            p_pci_bar->ioremap_addr = (volatile unsigned int *)ioremap(p_pci_bar->resource_start, p_pci_bar->resource_len);
            p_pci_bar->numofbar = i;
            printk(KERN_DEBUG "numofbar=0x%x \nresource_start=0x%x \nresource_end=0x%x \nresource_len=0x%x \nioremap_addr=0x%p\n", 
                p_pci_bar->numofbar, 
                p_pci_bar->resource_start, 
                p_pci_bar->resource_end, 
                p_pci_bar->resource_len, 
                p_pci_bar->ioremap_addr
            );
            p_pci_bar++;
            pcie_priv->bar_num++;
        }
        if((pcie_priv->bar_num==BAR_NUM)||(i>=100)){
            break;
        }
    }
    if(pcie_priv->bar_num!=BAR_NUM)
        printk(KERN_DEBUG "Failed to fetch bar of number of %d , pcie_priv->bar_num=%d\n", BAR_NUM, pcie_priv->bar_num);

    /* printk(KERN_DEBUG "pcie_priv: \nnumofbar=0x%x \nresource_start=0x%x \nresource_end=0x%x \nresource_len=0x%x \nioremap_addr=0x%p\n", 
        pcie_priv->pcie_bar->numofbar, 
        pcie_priv->pcie_bar->resource_start, 
        pcie_priv->pcie_bar->resource_end, 
        pcie_priv->pcie_bar->resource_len, 
        pcie_priv->pcie_bar->ioremap_addr
    ); */
#if 1// PCIE3X_MSI
    ret = pci_enable_msi(pdev);
    if (ret){
        printk(KERN_DEBUG "Unable to get msi num, err=%d", ret);
        goto err_iounmap;
    }
#endif

    ret = request_irq(
        pdev->irq, 
        PCIE3X_card_irqhandler,
		IRQF_SHARED,
		DRV_NAME,
        (void *)pcie_priv
    );
    if (ret){
        printk(KERN_DEBUG "Unable to allocate interrupt, err=%d", ret);
#if 1// PCIE3X_MSI
        goto err_diable_msi;
#else
        goto err_iounmap;
#endif
    }

    pcie_priv->pcie3x_queue = create_singlethread_workqueue("pcie3x_workqueue");
    if(!pcie_priv->pcie3x_queue){
        printk(KERN_DEBUG "Unable to create pcie3x workqueue");
        goto err_free_irq;
    }
    INIT_WORK(&pcie_priv->pcie3x_work, pcie3x_card_work_handler);

    /* Configure DMA attributes. */
	if (pci_set_dma_mask(pdev, DMA_BIT_MASK(64))) {
		ret = pci_set_dma_mask(pdev, DMA_BIT_MASK(32));
		if (ret) {
            printk(KERN_DEBUG "Unable to set DMA mask");
			goto err_destroy_workqueue;
		}
		if (pci_set_consistent_dma_mask(pdev, DMA_BIT_MASK(32)))
			printk(KERN_DEBUG "Unable to set consistent DMA mask");
	} else {
		ret = pci_set_consistent_dma_mask(pdev, DMA_BIT_MASK(64));
		if (ret)
			printk(KERN_DEBUG "Unable to set consistent DMA mask");
	}
    
    ret = pcie3x_card_alloc_dma_buf(pcie_priv, PCIE3X_DMA_BUF_SIZE, PCIE3X_DMA_BIT_WIDTH);
    if(ret){
        goto err_destroy_workqueue;
    }

    ret = pcie3x_card_cdev_init(pcie_priv);
    if (ret) {
        goto err_free_dma_buf;
    }

    //spin_lock_init(&pcie_priv->pcie3x_lock);
    dev_set_drvdata(&pdev->dev, pcie_priv);
    return 0;

err_free_dma_buf:
    pcie3x_card_free_dma_buf(pcie_priv);
err_destroy_workqueue:
    destroy_workqueue(pcie_priv->pcie3x_queue);
err_free_irq:
    free_irq(pdev->irq, (void *)pcie_priv);
#if 1// PCIE3X_MSI
err_diable_msi:
    pci_disable_msi(pdev);
#endif
err_iounmap:
    p_pci_bar = pcie_priv->pcie_bar;
    for(i=0;i<pcie_priv->bar_num;i++){
        if(p_pci_bar->ioremap_addr){
            iounmap(p_pci_bar->ioremap_addr);
            p_pci_bar->ioremap_addr = NULL;
        }
        p_pci_bar++;
    }
//err_clear_master:
    pci_clear_master(pdev);
//err_release_regions:
	pci_release_regions(pdev);
err_disable_device:
	pci_disable_device(pdev);
err_kfree_bar:
    if(pcie_priv->pcie_bar){
        kfree(pcie_priv->pcie_bar);
        pcie_priv->pcie_bar = NULL;
    }
err_kfree_priv:
    if(pcie_priv){
        kfree(pcie_priv);
        pcie_priv = NULL;
    }
error:
    printk(KERN_DEBUG "pcie3x_card_probe() exit err=0x%x", ret);
    return ret;
}
static void pcie3x_card_remove(struct pci_dev *pdev)
{
    int i;
    struct pcie3x_priv *pcie_priv = NULL;
    struct pci_bar *p_pci_bar;

    printk(KERN_DEBUG "pcie3x_card_remove Enter\n");

    pcie_priv = dev_get_drvdata(&pdev->dev);
    if(!pcie_priv){
        printk(KERN_DEBUG "remove() err - pcie_priv is NULL\n");
        goto error;
    }

    pcie3x_card_cdev_exit(pcie_priv);

    pcie3x_card_free_dma_buf(pcie_priv);

    printk(KERN_DEBUG "remove - destroy_workqueue()\n");
    destroy_workqueue(pcie_priv->pcie3x_queue);
    printk(KERN_DEBUG "remove - free_irq()\n");
    free_irq(pcie_priv->p_pdev->irq, (void *)pcie_priv);
#if 1//PCIE3X_MSI
    printk(KERN_DEBUG "remove - pci_disable_msi()\n");
    pci_disable_msi(pcie_priv->p_pdev);
#endif

    printk(KERN_DEBUG "remove - iounmap()\n");
    p_pci_bar = pcie_priv->pcie_bar;
    for(i=0;i<pcie_priv->bar_num;i++){
        if(p_pci_bar->ioremap_addr){
            iounmap(p_pci_bar->ioremap_addr);
            p_pci_bar->ioremap_addr = NULL;
        }
        p_pci_bar++;
    }
	
    printk(KERN_DEBUG "remove - pci_clear_master()\n");
    pci_clear_master(pcie_priv->p_pdev);
    printk(KERN_DEBUG "remove - pci_release_regions()\n");
    pci_release_regions(pcie_priv->p_pdev);
    printk(KERN_DEBUG "remove - pci_disable_device()\n");
	pci_disable_device(pcie_priv->p_pdev);

    printk(KERN_DEBUG "remove - kfree()\n");
    if(pcie_priv->pcie_bar){
        kfree(pcie_priv->pcie_bar);
        pcie_priv->pcie_bar = NULL;
    }
    if(pcie_priv){
        kfree(pcie_priv);
        pcie_priv = NULL;
    }

error:
    printk(KERN_DEBUG "pcie3x_card_remove Exit\n");
}

static const struct pci_device_id pcie3x_card_tbl[] = {
	{ PCI_DEVICE(0x5754, 0x4344) },
	{ 0, }	/* terminate list */
};

MODULE_DEVICE_TABLE(pci, pcie3x_card_tbl);

static struct pci_driver pcie3x_card_driver = {
	.name		= DRV_NAME,
	.id_table	= pcie3x_card_tbl,
	.probe		= pcie3x_card_probe,
	.remove	= pcie3x_card_remove,
};

module_pci_driver(pcie3x_card_driver);

MODULE_LICENSE("GPL");



//[  818.183802] write 0x21c0 : 0xaa5555aa
//[  819.761780] 111 PCIE3X_card_irqhandler DMA_EMPTY ret:0x805, priv->dma_empty:0x804  //第一个中断时间
//[  820.097655] 111 PCIE3X_card_irqhandler DMA_EMPTY ret:0xc06, priv->dma_empty:0xc05  //最后一个中断时间
//[  820.255813] read  0x2500 : 0x7
