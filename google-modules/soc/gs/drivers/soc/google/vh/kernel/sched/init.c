// SPDX-License-Identifier: GPL-2.0-only
/* init.c
 *
 * Android Vendor Hook Support
 *
 * Copyright 2020 Google LLC
 */

#include <linux/sched/cputime.h>
#include "topology_callbacks.h"
#include <kernel/sched/sched.h>
#include <linux/cpufreq.h>
#include <linux/module.h>
#include <linux/suspend.h>
#include <trace/hooks/cgroup.h>
#include <trace/hooks/sched.h>
#include <trace/hooks/cpufreq.h>
#include <trace/hooks/topology.h>

#include "sched_priv.h"
#include "sched_callbacks.h"

extern void vh_set_sugov_sched_attr_pixel_mod(void *data, struct sched_attr *attr);
extern void rvh_uclamp_eff_get_pixel_mod(void *data, struct task_struct *p,
					 enum uclamp_id clamp_id, struct uclamp_se *uclamp_max,
					 struct uclamp_se *uclamp_eff, int *ret);

#if !IS_ENABLED(CONFIG_USE_VENDOR_GROUP_UTIL)
extern void rvh_cpu_cgroup_online_pixel_mod(void *data, struct cgroup_subsys_state *css);
#endif
extern void init_uclamp_stats(void);

extern void register_set_cluster_enabled_cb(void (*func)(int, int));

extern struct cpufreq_governor sched_pixel_gov;
extern bool wait_for_init;
extern bool in_suspend_resume;

int pixel_cpu_num;
int pixel_cluster_num;
int *pixel_cluster_start_cpu;
int *pixel_cluster_cpu_num;
int *pixel_cpu_to_cluster;
int *pixel_cluster_enabled;
unsigned int *pixel_cpd_exit_latency;
bool pixel_cpu_init = false;

EXPORT_SYMBOL_GPL(pixel_cpu_num);
EXPORT_SYMBOL_GPL(pixel_cluster_num);
EXPORT_SYMBOL_GPL(pixel_cluster_start_cpu);
EXPORT_SYMBOL_GPL(pixel_cpu_init);

DEFINE_STATIC_KEY_FALSE(enqueue_dequeue_ready);

#if IS_ENABLED(CONFIG_VH_PRIO_INHERITANCE)
/*
 * @tsk: Remote task we want to access its info
 * @saved_nice: Pointer to save the old nice value if we inherited a new one.
 * @prio_inherited: Returns whether we performed prio inheritance or not
 *
 * This function helps promote current prio to that of @tsk.
 *
 * We only do such for CFS tasks. Used to handle priority inversion when
 * holding mmap_sem in GKI.
 *
 * Returns true when inheritance was performed and saved_nice was updated.
 * False if no inheritance was necessary.
 */
static void vh_prio_inheritance(void *data, struct task_struct *tsk,
				int *saved_nice, bool *prio_inherited)
{
	int current_nice = task_nice(current);
	int target_nice;

	*prio_inherited = false;

	if (tsk == current)
		return;

	if (dl_task(current) || rt_task(current))
		return;

	if (dl_task(tsk) || rt_task(tsk))
		target_nice = 0;
	else
		target_nice = task_nice(tsk);

	/* Only promote, don't demote */
	if (current_nice <= target_nice)
		return;

	*saved_nice = current_nice;
	set_user_nice(current, target_nice);

	*prio_inherited = true;
}

static void vh_prio_restore(void *data, int nice)
{
	set_user_nice(current, nice);
}
#endif

static void init_vendor_rt_rq(void)
{
	int i;
	struct vendor_rq_struct *vrq;

	for (i = 0; i < pixel_cpu_num; i++) {
		vrq = get_vendor_rq_struct(cpu_rq(i));
		raw_spin_lock_init(&vrq->lock);
		vrq->util_removed = 0;
		vrq->iowait_boost = 0;
		atomic_set(&vrq->num_adpf_tasks, 0);
	}
}

static int init_vendor_task_data(void *data)
{
	struct vendor_task_struct *v_tsk;
	struct task_struct *p, *t;

	rcu_read_lock();
	for_each_process_thread(p, t) {
		get_task_struct(t);
		v_tsk = get_vendor_task_struct(t);
		init_vendor_task_struct(v_tsk);
		v_tsk->orig_prio = t->static_prio;
		v_tsk->orig_policy = t->policy;
		v_tsk->prev_sum_exec_runtime = t->se.prev_sum_exec_runtime;
#if IS_ENABLED(CONFIG_USE_VENDOR_GROUP_UTIL)
		if (task_on_rq_queued(t) && !t->se.sched_delayed &&
		    !rt_task(t) && !dl_task(t))
			v_tsk->util_est_enqueued = _task_util_est(t);
#endif
		put_task_struct(t);
	}
	rcu_read_unlock();

	/* our module can start handling the initialization now */
	wait_for_init = false;

	return 0;
}

static int init_pixel_cpu(void)
{
	int i, j = 0;
	unsigned long cur_capacity = 0;

	pixel_cpu_num = cpumask_weight(cpu_possible_mask);

	if (!pixel_cpu_num)
		return -EPROBE_DEFER;

	for_each_possible_cpu(i) {
		if (arch_scale_cpu_capacity(i) > cur_capacity) {
			cur_capacity = arch_scale_cpu_capacity(i);
			pixel_cluster_num++;
		}
	}

	pixel_cpu_to_cluster  = kcalloc(pixel_cpu_num, sizeof(int), GFP_KERNEL);
	if (!pixel_cpu_to_cluster)
		return -ENOMEM;

	pixel_cluster_start_cpu = kcalloc(pixel_cluster_num, sizeof(int), GFP_KERNEL);
	if (!pixel_cluster_start_cpu)
		goto out_no_pixel_cluster_start_cpu;

	pixel_cluster_cpu_num = kcalloc(pixel_cluster_num, sizeof(int), GFP_KERNEL);
	if (!pixel_cluster_cpu_num)
		goto out_no_pixel_cluster_cpu_num;

	pixel_cluster_enabled = kmalloc_array(pixel_cluster_num, sizeof(int), GFP_KERNEL);
	if (!pixel_cluster_enabled)
		goto out_no_pixel_cluster_enabled;

	pixel_cpd_exit_latency = kcalloc(pixel_cluster_num, sizeof(int), GFP_KERNEL);
	if (!pixel_cpd_exit_latency)
		goto out_no_pixel_cpd_exit_latency;

	cur_capacity = 0;
	for_each_possible_cpu(i) {
		if (arch_scale_cpu_capacity(i) > cur_capacity) {
			pixel_cluster_start_cpu[j++] = i;
			cur_capacity = arch_scale_cpu_capacity(i);
		}

		pixel_cluster_cpu_num[j - 1]++;
		pixel_cpu_to_cluster[i] = j - 1;
	}

	for (i = 0; i < pixel_cluster_num; i++) {
		pixel_cluster_enabled[i] = 1;
		pixel_cpd_exit_latency[i] = UINT_MAX - pixel_cluster_num + i;
	}

	pixel_cpu_init = true;

	register_set_cluster_enabled_cb(set_cluster_enabled_cb);

	return 0;

out_no_pixel_cpd_exit_latency:
	kfree(pixel_cluster_enabled);
out_no_pixel_cluster_enabled:
	kfree(pixel_cluster_cpu_num);
out_no_pixel_cluster_cpu_num:
	kfree(pixel_cluster_start_cpu);
out_no_pixel_cluster_start_cpu:
	kfree(pixel_cpu_to_cluster);

	return -ENOMEM;
}

unsigned int vh_sysctl_sched_latency = 24000000U;		/* 6.1 default for 8 CPUs */
unsigned int vh_sysctl_sched_wakeup_granularity = 4000000U;	/* 6.1 default for 8 CPUs */
unsigned long vh_teo_util_threshold[CONFIG_VH_SCHED_MAX_CPU_NR];

static void init_sched_params(void)
{
	vh_sched_max_load_balance_interval = max_load_balance_interval;
	vh_sched_min_granularity_ns = sysctl_sched_min_granularity;
	vh_sched_wakeup_granularity_ns = sysctl_sched_wakeup_granularity;
	vh_sched_latency_ns = sysctl_sched_latency;
}

static int vh_sched_pm_notify(struct notifier_block *nb,
			       unsigned long mode, void *_unused)
{
	switch (mode) {
	case PM_SUSPEND_PREPARE:
		in_suspend_resume = true;
		break;

	case PM_POST_SUSPEND:
		in_suspend_resume = false;
		vh_sched_resume_end(NULL, NULL);
		break;
	default:
		break;
	}
	return 0;
}

static struct notifier_block vh_sched_pm_nb = {
	.notifier_call = vh_sched_pm_notify,
};

static int vh_sched_init(void)
{
	int ret;

	init_sched_params();

	ret = init_pixel_cpu();
	if (ret) {
		pr_err("pixel cpu init failed\n");
		return ret;
	}

	ret = pmu_poll_init();
	if (ret) {
		pr_err("pmu poll init failed\n");
		return ret;
	}

#if IS_ENABLED(CONFIG_UCLAMP_STATS)
	init_uclamp_stats();
#endif

	update_auto_fits_capacity();

	ret = create_procfs_node();
	if (ret)
		return ret;

	init_vendor_rt_rq();

	init_vendor_group_data();

	init_pixel_em();

	register_pm_notifier(&vh_sched_pm_nb);

	/*
	 * We must register this first but it won't do anything until we
	 * initialize vendor task data for all currently running tasks.
	 *
	 * We can't call this directly in init_vendor_task_data() as it'll hold
	 * a mutex and the context in stop_machine is atomic.
	 *
	 * init_vendor_task_data() should set a flag to enable this function to
	 * work as soon as we have initialized the task data.
	 */
	ret = register_trace_android_vh_dup_task_struct(vh_dup_task_struct_pixel_mod, NULL);
	if (ret)
		return ret;

	/*
	 * Heavy handed, but necessary. We want to initialize our private data
	 * structure for every task running in the system now. And register
	 * a hook to ensure we initialize them for future ones via
	 * dup_task_struct() vh.
	 *
	 * stop_machine provides atomic way to guarantee this without races.
	 */
	ret = stop_machine(init_vendor_task_data, NULL, cpumask_of(raw_smp_processor_id()));
	if (ret)
		return ret;

	ret = register_trace_android_rvh_enqueue_task(rvh_enqueue_task_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_dequeue_task(rvh_dequeue_task_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_can_migrate_task(rvh_can_migrate_task_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_enqueue_task_fair(rvh_enqueue_task_fair_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_dequeue_task_fair(rvh_dequeue_task_fair_pixel_mod, NULL);
	if (ret)
		return ret;

	static_branch_enable(&enqueue_dequeue_ready);

#if IS_ENABLED(CONFIG_USE_VENDOR_GROUP_UTIL)
	ret = register_trace_android_rvh_attach_entity_load_avg(
		rvh_attach_entity_load_avg_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_detach_entity_load_avg(
		rvh_detach_entity_load_avg_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_update_load_avg(rvh_update_load_avg_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_remove_entity_load_avg(
		rvh_remove_entity_load_avg_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_update_blocked_fair(
		rvh_update_blocked_fair_pixel_mod, NULL);
	if (ret)
		return ret;
#endif

	ret = register_trace_android_rvh_rtmutex_prepare_setprio(
		rvh_rtmutex_prepare_setprio_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_update_rt_rq_load_avg(rvh_update_rt_rq_load_avg_pixel_mod,
							       NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_set_task_cpu(rvh_set_task_cpu_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_set_iowait(rvh_set_iowait_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_select_task_rq_rt(rvh_select_task_rq_rt_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_vh_scheduler_tick(vh_scheduler_tick_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_sched_switch(vh_sched_switch_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_cpu_overutilized(rvh_cpu_overutilized_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_uclamp_eff_get(rvh_uclamp_eff_get_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_util_est_update(rvh_util_est_update_pixel_mod, NULL);
	if (ret)
		return ret;

#if !IS_ENABLED(CONFIG_USE_VENDOR_GROUP_UTIL)

	ret = register_trace_android_rvh_cpu_cgroup_online(
		rvh_cpu_cgroup_online_pixel_mod, NULL);
	if (ret)
		return ret;
#endif

	ret = register_trace_android_rvh_sched_newidle_balance(
		sched_newidle_balance_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_post_init_entity_util_avg(
		rvh_post_init_entity_util_avg_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_check_preempt_wakeup_fair(
		rvh_check_preempt_wakeup_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_select_task_rq_fair(rvh_select_task_rq_fair_pixel_mod,
							     NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_set_cpus_allowed_by_task(
		rvh_set_cpus_allowed_by_task, NULL);
	if (ret)
		return ret;


	ret = register_trace_android_vh_uclamp_validate(
		vh_sched_uclamp_validate_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_vh_setscheduler_uclamp(
		vh_sched_setscheduler_uclamp_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_build_perf_domains(
		rvh_build_perf_domains_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = cpufreq_register_governor(&sched_pixel_gov);
	if (ret)
		return ret;

#if IS_ENABLED(CONFIG_RVH_SCHED_LIB)

	ret = register_trace_android_rvh_sched_setaffinity(rvh_sched_setaffinity_mod, NULL);
	if (ret)
		return ret;
#endif /* IS_ENABLED(CONFIG_RVH_SCHED_LIB) */

	ret = register_trace_android_vh_use_amu_fie(android_vh_use_amu_fie_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_set_user_nice_locked(rvh_set_user_nice_locked_pixel_mod,
		NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_setscheduler_prio(rvh_setscheduler_prio_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_find_lowest_rq(rvh_find_lowest_rq_pixel_mod, NULL);
	if (ret)
		return ret;

#if IS_ENABLED(CONFIG_VH_PRIO_INHERITANCE)
	ret = register_trace_android_vh_prio_inheritance(vh_prio_inheritance, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_vh_prio_restore(vh_prio_restore, NULL);
	if (ret)
		return ret;
#endif

	ret = register_trace_android_rvh_util_fits_cpu(rvh_util_fits_cpu_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_try_to_wake_up_success(
		rvh_try_to_wake_up_success_pixel_mod, NULL);
	if (ret)
		return ret;

	ret = register_trace_android_rvh_set_task_comm(vh_set_task_comm_pixel_mod, NULL);
	if (ret)
		return ret;

	// Disable TTWU_QUEUE.
	sysctl_sched_features &= ~(1UL << __SCHED_FEAT_TTWU_QUEUE);
	static_key_disable(&sched_feat_keys[__SCHED_FEAT_TTWU_QUEUE].key_true.key);

	return 0;
}

module_init(vh_sched_init);
MODULE_DESCRIPTION("Google Pixel vendor scheduler hooks");
MODULE_LICENSE("GPL v2");
