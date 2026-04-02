#ifndef AVCODEC_AVCODEC_H
#define AVCODEC_AVCODEC_H

typedef struct AVCodecContext AVCodecContext;
typedef struct AVCodec AVCodec;
typedef struct AVPacket AVPacket;

enum AVCodecID {
  AV_CODEC_ID_H264 = 27,
  AV_CODEC_ID_AAC = 86018
};

const AVCodec *avcodec_find_decoder(enum AVCodecID id);
const AVCodec *avcodec_find_encoder(enum AVCodecID id);
AVCodecContext *avcodec_alloc_context3(const AVCodec *codec);
int avcodec_open2(AVCodecContext *ctx, const AVCodec *codec, void **options);
int avcodec_send_packet(AVCodecContext *ctx, const AVPacket *pkt);
int avcodec_receive_packet(AVCodecContext *ctx, AVPacket *pkt);
void avcodec_free_context(AVCodecContext **ctx);

AVPacket *av_packet_alloc(void);
void av_packet_free(AVPacket **pkt);

#endif
