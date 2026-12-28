/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _VH_SCHED_CALLBACKS_H
#define _VH_SCHED_CALLBACKS_H

#include <linux/sched.h>
#include "../../include/sched.h"

struct cfs_rq;
struct rq_flags;
struct sched_attr;
struct seq_file;
struct vendor_task_struct;

/* core.c */
void vh_scheduler_tick_pixel_mod(void *data, struct rq *rq);
void vh_sched_switch_pixel_mod(void *data, bool preempt, struct task_struct *prev,
			       struct task_struct *next, unsigned int prev_state);
void rvh_enqueue_task_pixel_mod(void *data, struct rq *rq, struct task_struct *p, int flags);
void rvh_dequeue_task_pixel_mod(void *data, struct rq *rq, struct task_struct *p, int flags);
void rvh_set_cpus_allowed_by_task(void *data, const struct cpumask *cpu_valid_mask,
	const struct cpumask *new_mask, struct task_struct *p, unsigned int *dest_cpu);
void rvh_rtmutex_prepare_setprio_pixel_mod(void *data, struct task_struct *p,
	struct task_struct *pi_task);
void rvh_try_to_wake_up_success_pixel_mod(void *data, struct task_struct *p);
void set_cluster_enabled_cb(int cluster, int enabled);
int get_cluster_enabled(int cluster);

/* fair.c */
int sched_cpu_idle(int cpu);
void init_vendor_group_data(void);
void init_pixel_em(void);
void migrate_vendor_group_util(struct task_struct *p, unsigned int old, unsigned int new);
unsigned long cpu_util(int cpu);
struct vendor_group_property *get_vendor_group_property(enum vendor_group group);
#if IS_ENABLED(CONFIG_USE_VENDOR_GROUP_UTIL)
struct vendor_util_group_property *get_vendor_util_group_property(enum utilization_group group);
#endif
void rvh_util_fits_cpu_pixel_mod(void *data, unsigned long util, unsigned long uclamp_min,
	unsigned long uclamp_max, int cpu, bool *fits, bool *done);
int cpu_is_idle(int cpu);
void update_task_prio(struct task_struct *p, struct vendor_task_struct *vp, bool val);
int find_energy_efficient_cpu(struct task_struct *p, int prev_cpu,
		cpumask_t *valid_mask);
void rvh_set_iowait_pixel_mod(void *data, struct task_struct *p, struct rq *rq,
			      int *should_iowait_boost);
void rvh_cpu_overutilized_pixel_mod(void *data, int cpu, int *overutilized);
void initialize_vendor_group_property(void);
void rvh_check_preempt_wakeup_pixel_mod(void *data, struct rq *rq, struct task_struct *p,
			bool *preempt, bool *nopreempt, int wake_flags, struct sched_entity *se,
			struct sched_entity *pse);
void rvh_util_est_update_pixel_mod(void *data, struct cfs_rq *cfs_rq, struct task_struct *p,
				    bool task_sleep, int *ret);
void rvh_post_init_entity_util_avg_pixel_mod(void *data, struct sched_entity *se);
void vh_sched_uclamp_validate_pixel_mod(void *data, struct task_struct *tsk,
					const struct sched_attr *attr,
					int *ret, bool *done);
void vh_sched_setscheduler_uclamp_pixel_mod(void *data, struct task_struct *tsk, int clamp_id,
					    unsigned int value);
void vh_dup_task_struct_pixel_mod(void *data, struct task_struct *tsk, struct task_struct *orig);
void rvh_select_task_rq_fair_pixel_mod(void *data, struct task_struct *p, int prev_cpu, int sd_flag,
				       int wake_flags, int *target_cpu);
void rvh_set_user_nice_locked_pixel_mod(void *data, struct task_struct *p, long *nice,
					bool *allowed);
void rvh_setscheduler_prio_pixel_mod(void *data, struct task_struct *p);
void sched_newidle_balance_pixel_mod(void *data, struct rq *this_rq, struct rq_flags *rf,
		int *pulled_task, int *done);
void rvh_can_migrate_task_pixel_mod(void *data, struct task_struct *mp,
	int dst_cpu, int *can_migrate);
void rvh_attach_entity_load_avg_pixel_mod(void *data, struct cfs_rq *cfs_rq,
					  struct sched_entity *se);
void rvh_detach_entity_load_avg_pixel_mod(void *data, struct cfs_rq *cfs_rq,
					  struct sched_entity *se);
void rvh_update_load_avg_pixel_mod(void *data, u64 now, struct cfs_rq *cfs_rq,
				   struct sched_entity *se);
void rvh_remove_entity_load_avg_pixel_mod(void *data, struct cfs_rq *cfs_rq,
					  struct sched_entity *se);
void rvh_update_blocked_fair_pixel_mod(void *data, struct rq *rq);
void rvh_enqueue_task_fair_pixel_mod(void *data, struct rq *rq, struct task_struct *p, int flags);
void rvh_dequeue_task_fair_pixel_mod(void *data, struct rq *rq, struct task_struct *p, int flags);
void vh_sched_resume_end(void *data, void *unused);
unsigned long cpu_util_cfs_group_mod(int cpu);

/* procfs_node.c */
int create_procfs_node(void);

/* rt.c */
void rvh_find_lowest_rq_pixel_mod(void *data, struct task_struct *p,
				  struct task_struct *exec_ctx, struct cpumask *lowest_mask,
				  int ret, int *cpu);
void rvh_select_task_rq_rt_pixel_mod(void *data, struct task_struct *p, int prev_cpu, int sd_flag,
				     int wake_flags, int *new_cpu);
void rvh_update_rt_rq_load_avg_pixel_mod(void *data, u64 now, struct rq *rq, struct task_struct *p,
					 int running);
void rvh_set_task_cpu_pixel_mod(void *data, struct task_struct *p, unsigned int new_cpu);

/* cpufreq_gov.c */
unsigned int map_scaling_freq(int cpu, unsigned int freq);
void rvh_build_perf_domains_pixel_mod(void *data, bool *eas_check);
int pmu_poll_enable(void);
void pmu_poll_disable(void);
int pmu_poll_init(void);

/* pelt.c */
void ___update_load_avg(struct sched_avg *sa, unsigned long load);

/* sched_lib.c */
ssize_t sched_lib_name_store(struct file *filp,
			     const char __user *ubuffer, size_t count,
			     loff_t *ppos);
int sched_lib_name_show(struct seq_file *m, void *v);
void rvh_sched_setaffinity_mod(void *data, struct task_struct *task,
				const struct cpumask *in_mask, int *res);
void vh_set_task_comm_pixel_mod(void *data, struct task_struct *p, bool exec);
int set_prefer_idle_task_name(void);

#endif /* _VH_SCHED_CALLBACKS_H */
