/* Foreground, one-device libinput probe. No grabs or absolute positions. */
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <libinput.h>
#include <linux/input.h>
#include <poll.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

static int
open_device(const char *path, int flags, void *data)
{
	struct input_absinfo axis;
	int fd = open(path, flags | O_CLOEXEC);
	if (fd < 0)
		return -errno;
	if (ioctl(fd, EVIOCGABS(ABS_MT_POSITION_X), &axis) < 0 || axis.resolution <= 0) {
		close(fd);
		return -EINVAL;
	}
	*(int *)data = axis.resolution;
	return fd;
}

static void
close_device(int fd, void *data)
{
	(void)data;
	close(fd);
}

static int64_t
now_ms(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * 1000LL + ts.tv_nsec / 1000000;
}

int
main(int argc, char **argv)
{
	if (argc != 2) {
		fprintf(stderr, "Usage: %s /dev/input/eventN\n", argv[0]);
		return 2;
	}
	int resolution = 0;
	const struct libinput_interface iface = { open_device, close_device };
	struct libinput *li = libinput_path_create_context(&iface, &resolution);
	if (!li)
		return 1;
	struct libinput_device *dev = libinput_path_add_device(li, argv[1]);
	if (!dev || !resolution || libinput_device_config_tap_get_finger_count(dev) < 1 ||
	    libinput_device_config_tap_set_enabled(dev, LIBINPUT_CONFIG_TAP_ENABLED) ||
	    libinput_device_config_accel_set_speed(dev, 0.15)) {
		fprintf(stderr, "Need a readable multitouch touchpad with tap and acceleration.\n");
		libinput_unref(li);
		return 1;
	}

	fprintf(stderr, "Recording relative pointer motion for 30 seconds, %d units/mm.\n",
		resolution);
	struct pollfd fd = { .fd = libinput_get_fd(li), .events = POLLIN };
	int64_t end = now_ms() + 30000;
	uint64_t first = 0;
	int status = 0;
	while (now_ms() < end) {
		if (libinput_dispatch(li) < 0) {
			status = 1;
			break;
		}
		struct libinput_event *ev;
		while ((ev = libinput_get_event(li))) {
			enum libinput_event_type type = libinput_event_get_type(ev);
			if (type == LIBINPUT_EVENT_POINTER_MOTION) {
				struct libinput_event_pointer *p = libinput_event_get_pointer_event(ev);
				uint64_t time = libinput_event_pointer_get_time_usec(p);
				if (!first)
					first = time;
				printf("L,%" PRIu64 ",%.12g,%.12g,%.12g,%.12g\n", time - first,
				       libinput_event_pointer_get_dx_unaccelerated(p) / resolution,
				       libinput_event_pointer_get_dy_unaccelerated(p) / resolution,
				       libinput_event_pointer_get_dx(p), libinput_event_pointer_get_dy(p));
			}
			libinput_event_destroy(ev);
			if (type == LIBINPUT_EVENT_DEVICE_REMOVED)
				goto done;
		}
		int64_t remaining = end - now_ms();
		if (remaining <= 0)
			break;
		if (poll(&fd, 1, remaining) < 0 && errno != EINTR) {
			status = 1;
			break;
		}
	}
done:
	libinput_unref(li);
	return status;
}
