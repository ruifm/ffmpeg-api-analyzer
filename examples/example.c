// Test file: exercises various FFmpeg API calls across different libraries.
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/frame.h>
#include <libswscale/swscale.h>

#ifndef NULL
#define NULL ((void *)0)
#endif

void decode_video(const char *filename) {
    AVFormatContext *fmt_ctx = NULL;
    avformat_open_input(&fmt_ctx, filename, NULL, NULL);
    avformat_find_stream_info(fmt_ctx, NULL);

    const AVCodec *codec = avcodec_find_decoder(AV_CODEC_ID_H264);
    AVCodecContext *codec_ctx = avcodec_alloc_context3(codec);
    avcodec_open2(codec_ctx, codec, NULL);

    AVFrame *frame = av_frame_alloc();
    AVPacket *pkt = av_packet_alloc();

    avcodec_send_packet(codec_ctx, pkt);

    av_frame_free(&frame);
    av_packet_free(&pkt);
    avcodec_free_context(&codec_ctx);
    avformat_close_input(&fmt_ctx);
}

void encode_audio(void) {
    const AVCodec *codec = avcodec_find_encoder(AV_CODEC_ID_AAC);
    AVCodecContext *ctx = avcodec_alloc_context3(codec);
    avcodec_open2(ctx, codec, NULL);
    avcodec_free_context(&ctx);
}

void scale_frame(void) {
    struct SwsContext *sws = sws_getContext(
        1920, 1080, 0, 1280, 720, 0, 0, NULL, NULL, NULL);
    sws_freeContext(sws);
}

int main(void) {
    decode_video("test.mp4");
    encode_audio();
    scale_frame();
    return 0;
}
