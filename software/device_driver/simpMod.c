/* simpMod.c - AXI ALU Driver
 * Combines Platform Driver (Device Tree) with Misc Device (User Interface)
 */

#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/io.h>
#include <linux/interrupt.h>
#include <linux/of_address.h>
#include <linux/of_device.h>
#include <linux/of_platform.h>
#include <linux/uaccess.h>      // Required for copy_from_user
#include <linux/miscdevice.h>   // Required for /dev/ node logic
#include <linux/fs.h>

// ------------------------------------------------------
// ALU REGISTER OFFSETS (Based on HLS)
// ------------------------------------------------------
#define REG_CTRL 0x00 
#define REG_A    0x10 
#define REG_B    0x18 
#define REG_OP   0x20 
#define REG_RES  0x28 

#define DRIVER_NAME "simpMod"
#define DEV_NAME    "tutdevice" // This will create /dev/tutdevice

/* Standard module information */
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Saad");
MODULE_DESCRIPTION("ALU Driver with Device Tree Support");

// ------------------------------------------------------
// DRIVER STATE STRUCT
// ------------------------------------------------------
struct simpMod_local {
    int irq;
    unsigned long mem_start;
    unsigned long mem_end;
    void __iomem *base_addr;
    int latest_result;          // Store the last calculation
    struct miscdevice miscdev;  // The char device structure
};

// ------------------------------------------------------
// FILE OPERATIONS (Read/Write)
// ------------------------------------------------------

// 1. WRITE: Handles echo "50,50,+" > /dev/tutdevice
static ssize_t alu_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    char kbuf[64];
    int a, b, op_val;
    char op_char;
    
    // Retrieve the driver state
    struct miscdevice *mdev = file->private_data;
    struct simpMod_local *lp = container_of(mdev, struct simpMod_local, miscdev);

    if (count > 63) count = 63;
    if (copy_from_user(kbuf, buf, count)) return -EFAULT;
    kbuf[count] = '\0';

    // Parse Input
    if (sscanf(kbuf, "%d,%d,%c", &a, &b, &op_char) != 3) {
        printk(KERN_ERR "ALU: Invalid format. Use 'A,B,+'\n");
        return -EINVAL;
    }

    // Determine Operation
    if (op_char == '+') op_val = 0;
    else if (op_char == '-') op_val = 1;
    else return -EINVAL;

    // --- HARDWARE INTERACTION ---
    iowrite32(a, lp->base_addr + REG_A);
    iowrite32(b, lp->base_addr + REG_B);
    iowrite32(op_val, lp->base_addr + REG_OP);

    // Start ALU (Write 1 to ap_start)
    iowrite32(1, lp->base_addr + REG_CTRL);

    // Poll for Done (Bit 1 of Control Reg)
    // In production, use the IRQ! But for this simple test, polling is fine.
    while ((ioread32(lp->base_addr + REG_CTRL) & 0x2) == 0);

    // Read Result
    lp->latest_result = ioread32(lp->base_addr + REG_RES);
    
    printk(KERN_INFO "ALU: %d %c %d = %d\n", a, op_char, b, lp->latest_result);
    return count;
}

// 2. READ: Handles cat /dev/tutdevice
static ssize_t alu_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    char res_str[32];
    int len;
    
    struct miscdevice *mdev = file->private_data;
    struct simpMod_local *lp = container_of(mdev, struct simpMod_local, miscdev);

    if (*ppos > 0) return 0;

    len = snprintf(res_str, 32, "%d\n", lp->latest_result);
    if (copy_to_user(buf, res_str, len)) return -EFAULT;

    *ppos += len;
    return len;
}

static const struct file_operations alu_fops = {
    .owner = THIS_MODULE,
    .write = alu_write,
    .read  = alu_read,
};

// ------------------------------------------------------
// PLATFORM PROBE (Startup)
// ------------------------------------------------------
static int simpMod_probe(struct platform_device *pdev)
{
    struct resource *r_mem;
    struct device *dev = &pdev->dev;
    struct simpMod_local *lp = NULL;
    int rc = 0;

    dev_info(dev, "ALU Driver Probing...\n");

    // 1. Allocate Memory for Driver State
    lp = (struct simpMod_local *) devm_kmalloc(dev, sizeof(struct simpMod_local), GFP_KERNEL);
    if (!lp) return -ENOMEM;
    
    dev_set_drvdata(dev, lp); // Save the pointer in the device structure

    // 2. Get Physical Address from Device Tree
    r_mem = platform_get_resource(pdev, IORESOURCE_MEM, 0);
    if (!r_mem) {
        dev_err(dev, "invalid address\n");
        return -ENODEV;
    }

    // 3. Map Physical Address to Virtual Address
    lp->mem_start = r_mem->start;
    lp->mem_end = r_mem->end;
    lp->base_addr = devm_ioremap_resource(dev, r_mem);
    if (IS_ERR(lp->base_addr)) return PTR_ERR(lp->base_addr);

    // 4. Register the /dev/tutdevice interface
    lp->miscdev.minor = MISC_DYNAMIC_MINOR;
    lp->miscdev.name  = DEV_NAME;
    lp->miscdev.fops  = &alu_fops;
    
    rc = misc_register(&lp->miscdev);
    if (rc) {
        dev_err(dev, "Failed to register misc device\n");
        return rc;
    }

    dev_info(dev, "ALU Driver Registered! Write to /dev/%s\n", DEV_NAME);
    return 0;
}

// ------------------------------------------------------
// PLATFORM REMOVE (Cleanup)
// ------------------------------------------------------
static int simpMod_remove(struct platform_device *pdev)
{
    struct device *dev = &pdev->dev;
    struct simpMod_local *lp = dev_get_drvdata(dev);

    // Unregister the /dev/ node
    misc_deregister(&lp->miscdev);

    dev_info(dev, "ALU Driver Removed\n");
    return 0;
}

// ------------------------------------------------------
// DEVICE TREE MATCHING
// ------------------------------------------------------
#ifdef CONFIG_OF
static struct of_device_id simpMod_of_match[] = {
    { .compatible = "xlnx,simple-alu-1.0", }, 
    { /* end of list */ },
};
MODULE_DEVICE_TABLE(of, simpMod_of_match);
#else
# define simpMod_of_match NULL
#endif

static struct platform_driver simpMod_driver = {
    .driver = {
        .name = DRIVER_NAME,
        .owner = THIS_MODULE,
        .of_match_table = simpMod_of_match,
    },
    .probe  = simpMod_probe,
    .remove = simpMod_remove,
};

static int __init simpMod_init(void)
{
    return platform_driver_register(&simpMod_driver);
}

static void __exit simpMod_exit(void)
{
    platform_driver_unregister(&simpMod_driver);
}

module_init(simpMod_init);
module_exit(simpMod_exit);
