// SPDX-License-Identifier: GPL-2.0
/*
 * The kernel side of mi_thermald, which the 4.14 kernel had in its core.
 *
 * mi_thermald (vendor) limits charging through the cooling device named
 * "battery" (thermald-devices.conf: cooling_name battery). The 4.14 power
 * supply core registered one for every supply with CHARGE_CONTROL_LIMIT
 * (psy_register_cooler); the 6.12 core does not, so the charging thermal
 * level stayed 0: at 67 W the battery went from 35 to 48 C in 75 s, where
 * the pump state machine drops out of flash charging. The level goes to the
 * charger manager, which maps it to an FCC by qcom,thermal-mitigation-*.
 * It is registered here, after the charger manager has read those tables:
 * the 6.12 thermal core takes max_state once, at registration.
 *
 * Xiaomi's 4.14 thermal_core.c also had /sys/class/thermal/thermal_message.
 * mi_thermald takes the battery level out of a two-level target by
 * screen_state (on: target / 100, off: target % 100), and applies its levels
 * again when screen_state or usb_online changes: the charger drops a level
 * written while it is offline and clears the thermal vote on plug-in.
 *
 * cpu_limits: mi_thermald writes "cpu<N> <kHz>" for each CPU. 4.14 passed
 * it to PPM sysboost (BOOST_BY_XM_THERMAL) with a cluster map written for
 * MT6877 ("cluster 0: 0-5, cluster 1: 6-7"), so on MT6893 the limits of
 * cpu0-5 went to the little cluster, those of cpu6-7 to the medium one and
 * the prime core never got one; PPM dropped a value above the cluster's top
 * frequency. Without the node mi_thermald writes scaling_max_freq of every
 * CPU instead, which caps the prime core together with the medium cluster
 * (1632 MHz under a sustained load, where 4.14 kept 2600). The 4.14 routing
 * is kept, with a frequency QoS request on the cluster's policy in place of
 * the PPM sysboost limit. A value above the top frequency lifts the limit
 * though: with PPM dropping it, the little cores kept the last limit of the
 * medium ones below 2 GHz until the next boot.
 */

#include <linux/atomic.h>
#include <linux/cpufreq.h>
#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/mutex.h>
#include <linux/notifier.h>
#include <linux/pm_qos.h>
#include <linux/power_supply.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/thermal.h>

#include <mt-plat/mtk_charger.h>
#include "mtk_disp_notify.h"
#include "mi_thermal_interface.h"

/* the "battery" cooling device: the charging thermal level */

static int batt_get_max_state(struct thermal_cooling_device *cdev,
			      unsigned long *state)
{
	/*
	 * The tables hold system_temp_level_max levels, 0 .. max - 1. 4.14
	 * reported max itself (CHARGE_CONTROL_LIMIT_MAX), which its thermal
	 * core never checked; a write of max indexes past the tables.
	 */
	int max = charger_manager_get_prop_system_temp_level_max();

	*state = max > 0 ? max - 1 : 0;
	return 0;
}

static int batt_get_cur_state(struct thermal_cooling_device *cdev,
			      unsigned long *state)
{
	*state = charger_manager_get_prop_system_temp_level();
	return 0;
}

static int batt_set_cur_state(struct thermal_cooling_device *cdev,
			      unsigned long state)
{
	/* what the battery supply did with CHARGE_CONTROL_LIMIT on 4.14 */
	charger_manager_set_prop_system_temp_level(state);
	return 0;
}

static const struct thermal_cooling_device_ops batt_cooling_ops = {
	.get_max_state = batt_get_max_state,
	.get_cur_state = batt_get_cur_state,
	.set_cur_state = batt_set_cur_state,
};

static struct thermal_cooling_device *batt_cdev;

/* /sys/class/thermal/thermal_message, the 4.14 nodes */

static atomic_t switch_mode = ATOMIC_INIT(-1);
static atomic_t balance_mode = ATOMIC_INIT(0);
static atomic_t temp_state = ATOMIC_INIT(0);
static atomic_t voice_receiver_state = ATOMIC_INIT(0);
static atomic_t charger_mode = ATOMIC_INIT(-1);
static atomic_t charge_control = ATOMIC_INIT(0);
/* the panel is on at boot; 4.14 started from 0 until the first unblank */
static int screen_state = 1;
static int usb_online;
static DEFINE_MUTEX(msg_buf_lock);
static char boost_buf[128];
static char board_sensor_temp[128];

static void thermal_message_release(struct device *dev)
{
}

static struct device thermal_message_dev = {
	.init_name = "thermal_message",
	.release = thermal_message_release,
};

#define THERMAL_MESSAGE_INT_ATTR(_name, _var, _mode)			\
static ssize_t _name##_show(struct device *dev,				\
			    struct device_attribute *attr, char *buf)	\
{									\
	return sysfs_emit(buf, "%d\n", atomic_read(&_var));		\
}									\
static ssize_t _name##_store(struct device *dev,			\
			     struct device_attribute *attr,		\
			     const char *buf, size_t len)		\
{									\
	int val;							\
									\
	if (kstrtoint(buf, 10, &val))					\
		return -EINVAL;						\
	atomic_set(&_var, val);						\
	return len;							\
}									\
static DEVICE_ATTR(_name, _mode, _name##_show, _name##_store)

THERMAL_MESSAGE_INT_ATTR(sconfig, switch_mode, 0664);
THERMAL_MESSAGE_INT_ATTR(balance_mode, balance_mode, 0664);
THERMAL_MESSAGE_INT_ATTR(temp_state, temp_state, 0664);
THERMAL_MESSAGE_INT_ATTR(voice_receiver_state, voice_receiver_state, 0664);
THERMAL_MESSAGE_INT_ATTR(charger_temp, charger_mode, 0664);
THERMAL_MESSAGE_INT_ATTR(charge_control, charge_control, 0644);

/* 4.14 copied these strings with the written text as the format, unbounded */
static ssize_t msg_buf_show(char *msg, char *buf)
{
	ssize_t ret;

	mutex_lock(&msg_buf_lock);
	ret = sysfs_emit(buf, "%s", msg);
	mutex_unlock(&msg_buf_lock);
	return ret;
}

static void msg_buf_store(char *msg, size_t size, const char *buf)
{
	mutex_lock(&msg_buf_lock);
	strscpy(msg, buf, size);
	mutex_unlock(&msg_buf_lock);
}

static ssize_t boost_show(struct device *dev, struct device_attribute *attr,
			  char *buf)
{
	return msg_buf_show(boost_buf, buf);
}

static ssize_t boost_store(struct device *dev, struct device_attribute *attr,
			   const char *buf, size_t len)
{
	msg_buf_store(boost_buf, sizeof(boost_buf), buf);
	return len;
}
static DEVICE_ATTR(boost, 0644, boost_show, boost_store);

static ssize_t board_sensor_temp_show(struct device *dev,
				      struct device_attribute *attr, char *buf)
{
	return msg_buf_show(board_sensor_temp, buf);
}

static ssize_t board_sensor_temp_store(struct device *dev,
				       struct device_attribute *attr,
				       const char *buf, size_t len)
{
	msg_buf_store(board_sensor_temp, sizeof(board_sensor_temp), buf);
	return len;
}
static DEVICE_ATTR(board_sensor_temp, 0664, board_sensor_temp_show,
		   board_sensor_temp_store);

/* nothing named a board sensor on 4.14 either */
static ssize_t board_sensor_show(struct device *dev,
				 struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "invalid");
}
static DEVICE_ATTR(board_sensor, 0664, board_sensor_show, NULL);

static ssize_t screen_state_show(struct device *dev,
				 struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%d\n", READ_ONCE(screen_state));
}
static DEVICE_ATTR(screen_state, 0664, screen_state_show, NULL);

static ssize_t usb_online_show(struct device *dev,
			       struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%d\n", READ_ONCE(usb_online));
}
static DEVICE_ATTR(usb_online, 0664, usb_online_show, NULL);

/* PPM clusters 0 (cpu0-3) and 1 (cpu4-6), the targets of the 4.14 map */
static const unsigned int cpu_limits_cluster_cpu[] = { 0, 4 };
static struct freq_qos_request cpu_limits_req[ARRAY_SIZE(cpu_limits_cluster_cpu)];
static DEFINE_MUTEX(cpu_limits_lock);

static ssize_t cpu_limits_show(struct device *dev,
			       struct device_attribute *attr, char *buf)
{
	return 0;
}

static ssize_t cpu_limits_store(struct device *dev,
				struct device_attribute *attr,
				const char *buf, size_t len)
{
	struct cpufreq_policy *policy;
	unsigned int cpu, max, cluster;
	int ret = 0;

	if (sscanf(buf, "cpu%u %u", &cpu, &max) != 2)
		return -EINVAL;

	/*
	 * 4.14: cpu0-5 -> cluster 0, cpu6-7 -> cluster 1, else PPM refused. The
	 * limits of cpu7 end on the same OPP of cluster 1 as those of cpu6, and
	 * its top frequency must not lift them.
	 */
	if (cpu > 6)
		return len;
	cluster = cpu <= 5 ? 0 : 1;

	policy = cpufreq_cpu_get(cpu_limits_cluster_cpu[cluster]);
	if (!policy)
		return -ENODEV;

	if (max > policy->cpuinfo.max_freq)
		max = FREQ_QOS_MAX_DEFAULT_VALUE;

	mutex_lock(&cpu_limits_lock);
	if (freq_qos_request_active(&cpu_limits_req[cluster]))
		ret = freq_qos_update_request(&cpu_limits_req[cluster], max);
	else
		ret = freq_qos_add_request(&policy->constraints,
					   &cpu_limits_req[cluster],
					   FREQ_QOS_MAX, max);
	mutex_unlock(&cpu_limits_lock);
	cpufreq_cpu_put(policy);

	return ret < 0 ? ret : len;
}
static DEVICE_ATTR(cpu_limits, 0664, cpu_limits_show, cpu_limits_store);

static struct attribute *thermal_message_attrs[] = {
	&dev_attr_sconfig.attr,
	&dev_attr_balance_mode.attr,
	&dev_attr_boost.attr,
	&dev_attr_charge_control.attr,
	&dev_attr_temp_state.attr,
	&dev_attr_voice_receiver_state.attr,
	&dev_attr_screen_state.attr,
	&dev_attr_board_sensor.attr,
	&dev_attr_board_sensor_temp.attr,
	&dev_attr_charger_temp.attr,
	&dev_attr_usb_online.attr,
	&dev_attr_cpu_limits.attr,
	NULL,
};
ATTRIBUTE_GROUPS(thermal_message);

/*
 * screen_state: 4.14 took FB_EARLY_EVENT_BLANK; the DSI driver sends the
 * same blank values ahead of a power change through the MTK disp notifier.
 */
static int screen_state_notifier(struct notifier_block *nb,
				 unsigned long event, void *data)
{
	if (event != MTK_DISP_EARLY_EVENT_BLANK || !data)
		return NOTIFY_DONE;

	switch (*(int *)data) {
	case MTK_DISP_BLANK_POWERDOWN:
		WRITE_ONCE(screen_state, 0);
		break;
	case MTK_DISP_BLANK_UNBLANK:
		WRITE_ONCE(screen_state, 1);
		break;
	default:
		return NOTIFY_DONE;
	}
	sysfs_notify(&thermal_message_dev.kobj, NULL, "screen_state");
	return NOTIFY_OK;
}

static struct notifier_block screen_state_nb = {
	.notifier_call = screen_state_notifier,
};

/*
 * usb_online: the online state of the "charger" supply, on every change of
 * the "usb" one, as on 4.14. mi_thermald writes its levels again on each
 * notification; around a plug-in there are several, and a level written
 * before the charger manager is online is dropped.
 */
static struct power_supply *charger_psy;

static void usb_online_update(void)
{
	union power_supply_propval val = {0,};

	if (!charger_psy)
		charger_psy = power_supply_get_by_name("charger");
	if (!charger_psy ||
	    power_supply_get_property(charger_psy, POWER_SUPPLY_PROP_ONLINE,
				      &val))
		return;

	WRITE_ONCE(usb_online, val.intval);
	sysfs_notify(&thermal_message_dev.kobj, NULL, "usb_online");
}

static int usb_online_notifier(struct notifier_block *nb,
			       unsigned long event, void *data)
{
	struct power_supply *psy = data;

	if (event == PSY_EVENT_PROP_CHANGED && !strcmp(psy->desc->name, "usb"))
		usb_online_update();
	return NOTIFY_OK;
}

static struct notifier_block usb_online_nb = {
	.notifier_call = usb_online_notifier,
};

void mi_thermal_interface_init(void)
{
	int ret;

	batt_cdev = thermal_cooling_device_register("battery", NULL,
						    &batt_cooling_ops);
	if (IS_ERR(batt_cdev)) {
		pr_err("%s: battery cooling device: %ld\n", __func__,
		       PTR_ERR(batt_cdev));
		batt_cdev = NULL;
		return;
	}

	/* the class of the thermal core, which 6.12 keeps to itself */
	thermal_message_dev.class = batt_cdev->device.class;
	thermal_message_dev.groups = thermal_message_groups;
	ret = device_register(&thermal_message_dev);
	if (ret) {
		pr_err("%s: thermal_message: %d\n", __func__, ret);
		put_device(&thermal_message_dev);
		return;
	}

	ret = mtk_disp_notifier_register("mi_thermal", &screen_state_nb);
	if (ret)
		pr_err("%s: disp notifier: %d\n", __func__, ret);

	ret = power_supply_reg_notifier(&usb_online_nb);
	if (ret)
		pr_err("%s: psy notifier: %d\n", __func__, ret);
	usb_online_update();
}

void mi_thermal_interface_exit(void)
{
	unsigned int i;

	if (!batt_cdev)
		return;

	for (i = 0; i < ARRAY_SIZE(cpu_limits_req); i++)
		if (freq_qos_request_active(&cpu_limits_req[i]))
			freq_qos_remove_request(&cpu_limits_req[i]);

	power_supply_unreg_notifier(&usb_online_nb);
	mtk_disp_notifier_unregister(&screen_state_nb);
	if (device_is_registered(&thermal_message_dev))
		device_unregister(&thermal_message_dev);
	if (charger_psy)
		power_supply_put(charger_psy);
	thermal_cooling_device_unregister(batt_cdev);
	batt_cdev = NULL;
}
