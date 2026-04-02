#ifndef AVFORMAT_AVFORMAT_H
#define AVFORMAT_AVFORMAT_H

typedef struct AVFormatContext AVFormatContext;
typedef struct AVInputFormat AVInputFormat;
typedef struct AVOutputFormat AVOutputFormat;

int avformat_open_input(AVFormatContext **ps, const char *url,
                        const AVInputFormat *fmt, void **options);
int avformat_find_stream_info(AVFormatContext *ic, void **options);
void avformat_close_input(AVFormatContext **s);
AVFormatContext *avformat_alloc_context(void);
void avformat_free_context(AVFormatContext *s);

#endif
