#include "includes/codexion.h"
#include "includes/structs.h"

static void	lock_dongles(t_coder *coder)
{
	if (coder->id % 2)
	{
		pthread_mutex_lock(&coder->right_dongle->mutex);
		if (coder->left_dongle != coder->right_dongle)
			pthread_mutex_lock(&coder->left_dongle->mutex);
	}
	else
	{
		pthread_mutex_lock(&coder->left_dongle->mutex);
		if (coder->left_dongle != coder->right_dongle)
			pthread_mutex_lock(&coder->right_dongle->mutex);
	}
}

static void	update_dongles(t_coder *coder, long long release_time)
{
	coder->left_dongle->is_taken = 0;
	coder->left_dongle->last_release_time = release_time;
	if (coder->left_dongle != coder->right_dongle)
	{
		coder->right_dongle->is_taken = 0;
		coder->right_dongle->last_release_time = release_time;
	}
}

static void	unlock_dongles(t_coder *coder)
{
	if (coder->left_dongle != coder->right_dongle)
	{
		if (coder->id % 2)
		{
			pthread_mutex_unlock(&coder->left_dongle->mutex);
			pthread_mutex_unlock(&coder->right_dongle->mutex);
		}
		else
		{
			pthread_mutex_unlock(&coder->right_dongle->mutex);
			pthread_mutex_unlock(&coder->left_dongle->mutex);
		}
	}
	else
		pthread_mutex_unlock(&coder->left_dongle->mutex);
}

void	release_dongles(t_coder *coder)
{
	long long	release_time;
	t_scheduler	*scheduler;

	scheduler = coder->simulation->scheduler;
	pthread_mutex_lock(&scheduler->mutex);
	lock_dongles(coder);
	release_time = timeInMilliseconds();
	update_dongles(coder, release_time);
	unlock_dongles(coder);
	pthread_cond_broadcast(&scheduler->request_cond);
	pthread_mutex_unlock(&scheduler->mutex);
}
