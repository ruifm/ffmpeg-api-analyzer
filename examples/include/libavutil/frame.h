#ifndef AVUTIL_FRAME_H
#define AVUTIL_FRAME_H

typedef struct AVFrame AVFrame;

AVFrame *av_frame_alloc(void);
void av_frame_free(AVFrame **frame);

#endif
