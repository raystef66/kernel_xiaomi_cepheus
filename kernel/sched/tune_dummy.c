#include <linux/cgroup.h>
#include "sched.h"

#define BOOSTGROUPS_COUNT 5

struct schedtune {
	/* SchedTune CGroup subsystem */
	struct cgroup_subsys_state css;

	/* Boost value for tasks on that SchedTune CGroup */
	int boost;

	/* Hint to bias scheduling of tasks on that SchedTune CGroup
	 * towards idle CPUs */
	int prefer_idle;

#ifdef CONFIG_UCLAMP_TASK_GROUP
	/* uclamp settings for the tasks of this group */
	struct uclamp_group ucg;
#endif
};

static struct schedtune
root_schedtune = {
	.boost	= 0,
	.prefer_idle = 0,
};

static struct schedtune *allocated_group[BOOSTGROUPS_COUNT] = {
	&root_schedtune,
	NULL,
};

static inline struct schedtune *css_st(struct cgroup_subsys_state *css)
{
	return container_of(css, struct schedtune, css);
}

#ifdef CONFIG_UCLAMP_TASK_GROUP
struct uclamp_group *task_uclamp_group(struct task_struct *p)
{
	struct schedtune *st = css_st(task_css(p, schedtune_cgrp_id));

	return st == &root_schedtune ? NULL : &st->ucg;
}

static int uclamp_min_show(struct seq_file *sf, void *v)
{
	uclamp_group_show(sf, &css_st(seq_css(sf))->ucg, UCLAMP_MIN);
	return 0;
}

static int uclamp_max_show(struct seq_file *sf, void *v)
{
	uclamp_group_show(sf, &css_st(seq_css(sf))->ucg, UCLAMP_MAX);
	return 0;
}

static ssize_t uclamp_write(struct kernfs_open_file *of, char *buf,
			    size_t nbytes, enum uclamp_id clamp_id)
{
	struct cgroup_subsys_state *css = of_css(of);
	int ret = uclamp_group_write(css, &css_st(css)->ucg, buf, clamp_id);

	return ret ? ret : nbytes;
}

static ssize_t uclamp_min_write(struct kernfs_open_file *of, char *buf,
				size_t nbytes, loff_t off)
{
	return uclamp_write(of, buf, nbytes, UCLAMP_MIN);
}

static ssize_t uclamp_max_write(struct kernfs_open_file *of, char *buf,
				size_t nbytes, loff_t off)
{
	return uclamp_write(of, buf, nbytes, UCLAMP_MAX);
}

static u64 uclamp_ls_read(struct cgroup_subsys_state *css, struct cftype *cft)
{
	return READ_ONCE(css_st(css)->ucg.latency_sensitive);
}

static int uclamp_ls_write(struct cgroup_subsys_state *css, struct cftype *cft,
			   u64 ls)
{
	if (ls > 1)
		return -EINVAL;
	WRITE_ONCE(css_st(css)->ucg.latency_sensitive, (unsigned int)ls);
	return 0;
}

static u64 uclamp_boost_read(struct cgroup_subsys_state *css,
			     struct cftype *cft)
{
	return READ_ONCE(css_st(css)->ucg.boosted);
}

static int uclamp_boost_write(struct cgroup_subsys_state *css,
			      struct cftype *cft, u64 boosted)
{
	if (boosted > 1)
		return -EINVAL;
	WRITE_ONCE(css_st(css)->ucg.boosted, (unsigned int)boosted);
	return 0;
}
#endif /* CONFIG_UCLAMP_TASK_GROUP */

static u64
prefer_idle_read(struct cgroup_subsys_state *css, struct cftype *cft)
{
	return 0;
}

static int
prefer_idle_write(struct cgroup_subsys_state *css, struct cftype *cft,
	    u64 prefer_idle)
{
	return 0;
}

static u64
prefer_high_cap_read(struct cgroup_subsys_state *css, struct cftype *cft)
{
	return 0;
}

static int
prefer_high_cap_write(struct cgroup_subsys_state *css, struct cftype *cft,
	    u64 prefer_idle)
{
	return 0;
}

static s64
boost_read(struct cgroup_subsys_state *css, struct cftype *cft)
{
	return 0;
}

static int
boost_write(struct cgroup_subsys_state *css, struct cftype *cft,
	    s64 boost)
{
	return 0;
}

static struct cftype files[] = {
	{
		.name = "boost",
		.read_s64 = boost_read,
		.write_s64 = boost_write,
	},
	{
		.name = "prefer_idle",
		.read_u64 = prefer_idle_read,
		.write_u64 = prefer_idle_write,
	},
	{
		.name = "prefer_high_cap",
		.read_u64 = prefer_high_cap_read,
		.write_u64 = prefer_high_cap_write,
	},
#ifdef CONFIG_UCLAMP_TASK_GROUP
	{
		.name = "uclamp.min",
		.flags = CFTYPE_NOT_ON_ROOT,
		.seq_show = uclamp_min_show,
		.write = uclamp_min_write,
	},
	{
		.name = "uclamp.max",
		.flags = CFTYPE_NOT_ON_ROOT,
		.seq_show = uclamp_max_show,
		.write = uclamp_max_write,
	},
	{
		.name = "uclamp.latency_sensitive",
		.flags = CFTYPE_NOT_ON_ROOT,
		.read_u64 = uclamp_ls_read,
		.write_u64 = uclamp_ls_write,
	},
	{
		.name = "uclamp.boosted",
		.flags = CFTYPE_NOT_ON_ROOT,
		.read_u64 = uclamp_boost_read,
		.write_u64 = uclamp_boost_write,
	},
#endif
	{ }	/* terminate */
};

static struct cgroup_subsys_state *
schedtune_css_alloc(struct cgroup_subsys_state *parent_css)
{
	struct schedtune *st;
	int idx;

	if (!parent_css)
		return &root_schedtune.css;

	/* Allow only single level hierachies */
	if (parent_css != &root_schedtune.css) {
		pr_err("Nested SchedTune boosting groups not allowed\n");
		return ERR_PTR(-ENOMEM);
	}

	/* Allow only a limited number of boosting groups */
	for (idx = 1; idx < BOOSTGROUPS_COUNT; ++idx)
		if (!allocated_group[idx])
			break;
	if (idx == BOOSTGROUPS_COUNT) {
		pr_err("Trying to create more than %d SchedTune boosting groups\n",
		       BOOSTGROUPS_COUNT);
		return ERR_PTR(-ENOSPC);
	}

	st = kzalloc(sizeof(*st), GFP_KERNEL);
	if (!st)
		goto out;

#ifdef CONFIG_UCLAMP_TASK_GROUP
	uclamp_group_init(&st->ucg);
#endif
	return &st->css;

out:
	return ERR_PTR(-ENOMEM);
}

static void
schedtune_css_free(struct cgroup_subsys_state *css)
{
	struct schedtune *st = css_st(css);

	kfree(st);
}

#ifdef CONFIG_UCLAMP_TASK_GROUP
static int schedtune_css_online(struct cgroup_subsys_state *css)
{
	if (css != &root_schedtune.css)
		uclamp_group_online(css, &css_st(css)->ucg);
	return 0;
}

static void schedtune_attach(struct cgroup_taskset *tset)
{
	struct cgroup_subsys_state *css;
	struct task_struct *task;

	cgroup_taskset_for_each(task, css, tset)
		uclamp_group_attach(task);
}
#endif

struct cgroup_subsys schedtune_cgrp_subsys = {
	.css_alloc	= schedtune_css_alloc,
	.css_free	= schedtune_css_free,
#ifdef CONFIG_UCLAMP_TASK_GROUP
	.css_online	= schedtune_css_online,
	.attach		= schedtune_attach,
#endif
	.legacy_cftypes	= files,
	.early_init	= 1,
};
