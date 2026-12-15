#include "video/VideoPlayer.h"
#include <iostream>
#include <cstring>

VideoPlayer::VideoPlayer() {
    avformat_network_init();
}

VideoPlayer::~VideoPlayer() {
    Close();
    avformat_network_deinit();
}

bool VideoPlayer::Open(const std::string& path) {
    Close();

    if (avformat_open_input(&fmtCtx, path.c_str(), nullptr, nullptr) < 0) {
        std::cerr << "[Video] No se pudo abrir " << path << "\n";
        return false;
    }
    if (avformat_find_stream_info(fmtCtx, nullptr) < 0) {
        std::cerr << "[Video] No se pudo encontrar stream info\n";
        return false;
    }

    for (unsigned int i = 0; i < fmtCtx->nb_streams; i++) {
        if (fmtCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            videoStreamIndex = i;
            break;
        }
    }
    if (videoStreamIndex == -1) {
        std::cerr << "[Video] No hay stream de vídeo\n";
        return false;
    }

    AVCodecParameters* codecPar = fmtCtx->streams[videoStreamIndex]->codecpar;
    const AVCodec* codec = avcodec_find_decoder(codecPar->codec_id);
    if (!codec) {
        std::cerr << "[Video] Códec no encontrado\n";
        return false;
    }

    codecCtx = avcodec_alloc_context3(codec);
    avcodec_parameters_to_context(codecCtx, codecPar);
    if (avcodec_open2(codecCtx, codec, nullptr) < 0) {
        std::cerr << "[Video] No se pudo abrir el códec\n";
        return false;
    }

    width  = codecCtx->width;
    height = codecCtx->height;

    frame = av_frame_alloc();
    rgbFrame = av_frame_alloc();
    packet = av_packet_alloc();

    // Frame RGB para OpenGL
    rgbFrame->format = AV_PIX_FMT_RGB24;
    rgbFrame->width  = width;
    rgbFrame->height = height;
    av_frame_get_buffer(rgbFrame, 32);

    swsCtx = sws_getContext(width, height, codecCtx->pix_fmt,
                            width, height, AV_PIX_FMT_RGB24,
                            SWS_BILINEAR, nullptr, nullptr, nullptr);

    duration = (double)fmtCtx->duration / AV_TIME_BASE;
    currentTime = 0.0;
    finished = false;

    // Crear textura OpenGL
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);

    std::cout << "[Video] Abierto " << path << " (" << width << "x" << height << ", " << duration << "s)\n";
    return true;
}

void VideoPlayer::Close() {
    if (swsCtx) sws_freeContext(swsCtx);
    if (rgbFrame) av_frame_free(&rgbFrame);
    if (frame) av_frame_free(&frame);
    if (packet) av_packet_free(&packet);
    if (codecCtx) avcodec_free_context(&codecCtx);
    if (fmtCtx) avformat_close_input(&fmtCtx);
    if (texture) glDeleteTextures(1, &texture);

    swsCtx = nullptr;
    rgbFrame = nullptr;
    frame = nullptr;
    packet = nullptr;
    codecCtx = nullptr;
    fmtCtx = nullptr;
    texture = 0;
    videoStreamIndex = -1;
    width = height = 0;
    currentTime = duration = 0;
    finished = false;
}

bool VideoPlayer::Update(double deltaTime) {
    if (finished) return false;
    if (!fmtCtx) return false;

    currentTime += deltaTime;

    // Leer paquetes hasta obtener un frame
    while (av_read_frame(fmtCtx, packet) >= 0) {
        if (packet->stream_index == videoStreamIndex) {
            if (avcodec_send_packet(codecCtx, packet) == 0) {
                if (avcodec_receive_frame(codecCtx, frame) == 0) {
                    sws_scale(swsCtx, frame->data, frame->linesize, 0, height,
                              rgbFrame->data, rgbFrame->linesize);

                    glBindTexture(GL_TEXTURE_2D, texture);
                    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height,
                                    GL_RGB, GL_UNSIGNED_BYTE, rgbFrame->data[0]);
                    av_packet_unref(packet);
                    return true;
                }
            }
        }
        av_packet_unref(packet);
    }

    finished = true;
    return false;
}

void VideoPlayer::Render() {
    if (!texture) return;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 800, 600, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, texture);
    glColor4f(1, 1, 1, 1);

    // Relación de aspecto para que no se deforme
    float screenAspect = 800.0f / 600.0f;
    float videoAspect  = (float)width / (float)height;
    float w = 800.0f, h = 600.0f;
    if (videoAspect > screenAspect) {
        h = 800.0f / videoAspect;
    } else {
        w = 600.0f * videoAspect;
    }
    float x = (800.0f - w) * 0.5f;
    float y = (600.0f - h) * 0.5f;

    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(x, y);
        glTexCoord2f(1, 0); glVertex2f(x + w, y);
        glTexCoord2f(1, 1); glVertex2f(x + w, y + h);
        glTexCoord2f(0, 1); glVertex2f(x, y + h);
    glEnd();
}