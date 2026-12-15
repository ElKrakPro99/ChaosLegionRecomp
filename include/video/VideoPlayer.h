#pragma once
#include <GL/glew.h>
#include <string>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
}

class VideoPlayer {
public:
    VideoPlayer();
    ~VideoPlayer();

    bool Open(const std::string& path);
    void Close();

    // Devuelve true si hay un frame nuevo listo
    bool Update(double deltaTime);
    void Render(); // Dibuja el frame actual a pantalla completa

    bool IsFinished() const { return finished; }
    int  GetWidth() const { return width; }
    int  GetHeight() const { return height; }

private:
    AVFormatContext* fmtCtx { nullptr };
    AVCodecContext*  codecCtx { nullptr };
    SwsContext*      swsCtx { nullptr };
    AVFrame*         frame { nullptr };
    AVFrame*         rgbFrame { nullptr };
    AVPacket*        packet { nullptr };
    int              videoStreamIndex { -1 };
    int              width { 0 };
    int              height { 0 };
    GLuint           texture { 0 };
    double           currentTime { 0.0 };
    double           duration { 0.0 };
    bool             finished { false };
};