#ifndef __PCIE3X_DRI_H__
#define __PCIE3X_DRI_H__

#include <linux/types.h>
#include <asm/ioctl.h>              // IOCTL macros
#include "Public.h"

#define PCIE3X_MSI  0
#define debug_prk  0

#define PCIE3X_EMPTY_OUT  (5)

// Checks that the given integer is a valid notification signal
#define VALID_NOTIFY_SIGNAL(signal) \
    (SIGRTMIN <= (signal) && (signal) <= SIGRTMAX)

struct dma_meminfo{
	void	     *dma_virtual_addr;
	dma_addr_t	  dma_phy_addr;
    unsigned int  DMABufSize;
    unsigned int  DMABlkSize;
};

struct pci_bar{
    unsigned int resource_flags;
    unsigned int resource_start;
    unsigned int resource_end;
    unsigned int resource_len;
    volatile unsigned int *ioremap_addr;
    unsigned int numofbar;
};

struct pcie3x_priv{
    unsigned int vendorID;
    unsigned int deviceID;
    unsigned int subsystem_vendorID;
    unsigned int subsystem_deviceID;
    unsigned int revision;
    
    struct pci_dev *p_pdev;
    unsigned int bar_num;
    struct pci_bar *pcie_bar;
    struct dma_meminfo dma_mem;
    volatile unsigned int dma_empty;
    unsigned int blk_delay;
    int fpga_addr_old;
    
    char cdev_name[25];
    dev_t  devid;
    struct class *dev_class;
    struct device *device;
    struct cdev chrdev;

    struct workqueue_struct *pcie3x_queue;
    struct work_struct pcie3x_work;

    spinlock_t pcie3x_lock;
    int notify_signal;
    struct task_struct *process;
    int sig_int;
};

#endif /* __PCIE3X_DRI_H__ */
