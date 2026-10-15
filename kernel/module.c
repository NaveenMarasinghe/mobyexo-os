#include <module.h>
#include <printk.h>

//kinit_groups_t *kgrps = NULL;
kinit_groups_t grps;

int module_init(const void *data) {
    module_data_t *md = (module_data_t*)data;
    if (md == NULL)
	return -1;
    printk("Loading module %s\n", md->name);
    return md->handler(md->data);
}

int startup_module_init() {
    printk("About to call kinit_start()...\n");
    kinit_start();
    printk("kinit_start() completed.\n");
    int ret = 0;
    printk("About to sort KINIT_GROUP_KSERVICES...\n");
    kinit_sort(KINIT_GROUP_KSERVICES);
    printk("KINIT_GROUP_KSERVICES sorted.\n");
    if (kinit_load_group(KINIT_GROUP_KSERVICES) < 0) {
	printk("Failed loading group KINIT_GROUP_KSERVICES\n");
	ret = -1;
	goto out;
    }
    printk(">>>>>>> \n");
    kinit_sort(KINIT_GROUP_BUS);
    if (kinit_load_group(KINIT_GROUP_BUS) < 0) {
	printk("Failed loading group KINIT_GROUP_BUS\n");
	ret = -1;
	goto out;
    }
    kinit_sort(KINIT_GROUP_USER);
    if (kinit_load_group(KINIT_GROUP_USER) < 0) {
	printk("Failed loading group KINIT_GROUP_USER\n");
	ret = -1;
	goto out;
    }
out:
    return ret;
}
