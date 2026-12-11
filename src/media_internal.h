#ifndef MEDIA_INTERNAL_H
#define MEDIA_INTERNAL_H

/* Shared by media.c, media_pipeline.c, osd.c and web_sock.c only. */

#include <stdatomic.h>
#include <stddef.h>

/* True while the producer threads are to run. */
extern atomic_bool media_producers_run;

/* media_pipeline.c */
int  vi_dev_init(void);
void vi_dev_deinit(void);
int  aiq_init(void);
void aiq_stop(void);
int  venc_set_framerate(int chn, int fps);
int  record_pipeline_init(void);
void record_pipeline_deinit(void);
int  motion_pipeline_init(void);
void motion_pipeline_deinit(void);
int  live_pipeline_init(void);
void live_pipeline_deinit(void);

/* osd.c */
int   osd_init(void);
void  osd_deinit(void);
void *osd_thread(void *arg);

/* web_sock.c */
void web_sock_srv_init(void);
void web_sock_push(const void *data, size_t len);
void web_sock_close(void);

#endif
