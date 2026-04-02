#ifndef SWRESAMPLE_SWRESAMPLE_H
#define SWRESAMPLE_SWRESAMPLE_H

typedef struct SwrContext SwrContext;

struct SwrContext *swr_alloc(void);
int swr_init(struct SwrContext *s);
void swr_free(struct SwrContext **s);

#endif
