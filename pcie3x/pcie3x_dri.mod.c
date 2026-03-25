#include <linux/build-salt.h>
#include <linux/module.h>
#include <linux/vermagic.h>
#include <linux/compiler.h>

BUILD_SALT;

MODULE_INFO(vermagic, VERMAGIC_STRING);
MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(.gnu.linkonce.this_module) = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

#ifdef CONFIG_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif

static const struct modversion_info ____versions[]
__used __section(__versions) = {
	{ 0xf791d5f9, "module_layout" },
	{ 0x66857be8, "pci_unregister_driver" },
	{ 0x3fa7981e, "__pci_register_driver" },
	{ 0x3b1b498, "cdev_add" },
	{ 0x98f46b7e, "cdev_init" },
	{ 0x80412237, "device_create" },
	{ 0xd534463c, "__class_create" },
	{ 0xe3ec2f2b, "alloc_chrdev_region" },
	{ 0x3c3ff9fd, "sprintf" },
	{ 0xd226d8cb, "dma_set_mask" },
	{ 0xdf9208c0, "alloc_workqueue" },
	{ 0x2072ee9b, "request_threaded_irq" },
	{ 0xe763960e, "pci_enable_msi" },
	{ 0x93a219c, "ioremap_nocache" },
	{ 0xcc5d2010, "pci_set_master" },
	{ 0x9f1c79ec, "pci_request_regions" },
	{ 0x1ba36dfa, "pci_enable_device" },
	{ 0xf2da8e4d, "pci_disable_device" },
	{ 0x1294cfe3, "pci_release_regions" },
	{ 0x8179341e, "pci_clear_master" },
	{ 0xedc03953, "iounmap" },
	{ 0xf68acd31, "pci_disable_msi" },
	{ 0xc1514a3b, "free_irq" },
	{ 0x8c03d20c, "destroy_workqueue" },
	{ 0x6091b333, "unregister_chrdev_region" },
	{ 0xb7f16200, "class_destroy" },
	{ 0x728f5025, "device_destroy" },
	{ 0xa9d443d1, "cdev_del" },
	{ 0x5637e14b, "dma_free_attrs" },
	{  0x6a638, "dma_alloc_attrs" },
	{ 0xfb84fe0e, "dma_set_coherent_mask" },
	{ 0x4c9d28b0, "phys_base" },
	{ 0x22901cfd, "current_task" },
	{ 0x7cd8d75e, "page_offset_base" },
	{ 0xc5534d64, "ioread16" },
	{ 0x88db9f48, "__check_object_size" },
	{ 0x37a0cba, "kfree" },
	{ 0xb44ad4b3, "_copy_to_user" },
	{ 0x362ef408, "_copy_from_user" },
	{ 0x2eb5ecaa, "kmem_cache_alloc_trace" },
	{ 0x7699879, "kmalloc_caches" },
	{ 0x4a453f53, "iowrite32" },
	{ 0x6989e1dc, "queue_work_on" },
	{ 0x3722b557, "send_sig_info" },
	{ 0xdecd0b29, "__stack_chk_fail" },
	{ 0xe484e35f, "ioread32" },
	{ 0xc5850110, "printk" },
	{ 0xbdfb6dbb, "__fentry__" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("pci:v00005754d00004344sv*sd*bc*sc*i*");

MODULE_INFO(srcversion, "626AD6BA804B4ADD9A978FC");
