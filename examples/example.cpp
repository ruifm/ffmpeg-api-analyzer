// Test file: FFmpeg API calls inside C++ classes and free functions.
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/frame.h>
#include <libswresample/swresample.h>

class Demuxer {
public:
    bool open(const char *path) {
        int ret = avformat_open_input(&ctx_, path, nullptr, nullptr);
        if (ret < 0)
            return false;
        return avformat_find_stream_info(ctx_, nullptr) >= 0;
    }

    void close() {
        if (ctx_)
            avformat_close_input(&ctx_);
    }

private:
    AVFormatContext *ctx_ = nullptr;
};

class Decoder {
public:
    bool init(AVCodecID codec_id) {
        const AVCodec *codec = avcodec_find_decoder(codec_id);
        if (!codec)
            return false;
        ctx_ = avcodec_alloc_context3(codec);
        return avcodec_open2(ctx_, codec, nullptr) == 0;
    }

    void decode(const AVPacket *pkt) {
        avcodec_send_packet(ctx_, pkt);
    }

    ~Decoder() {
        if (ctx_)
            avcodec_free_context(&ctx_);
    }

private:
    AVCodecContext *ctx_ = nullptr;
};

void resample_audio() {
    SwrContext *swr = swr_alloc();
    swr_init(swr);
    swr_free(&swr);
}

int main() {
    Demuxer dmx;
    dmx.open("input.mp4");

    Decoder dec;
    dec.init(AV_CODEC_ID_H264);

    resample_audio();

    dmx.close();
    return 0;
}
