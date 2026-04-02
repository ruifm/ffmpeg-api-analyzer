#ifndef SWSCALE_SWSCALE_H
#define SWSCALE_SWSCALE_H

typedef struct SwsContext SwsContext;

struct SwsContext *sws_getContext(int srcW, int srcH, int srcFormat,
                                 int dstW, int dstH, int dstFormat,
                                 int flags, void *srcFilter,
                                 void *dstFilter, const double *param);
int sws_scale(struct SwsContext *c, const unsigned char *const srcSlice[],
              const int srcStride[], int srcSliceY, int srcSliceH,
              unsigned char *const dst[], const int dstStride[]);
void sws_freeContext(struct SwsContext *swsContext);

#endif
