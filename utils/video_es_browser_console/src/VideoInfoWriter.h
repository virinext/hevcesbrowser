#ifndef VIDEO_INFO_WRITER_H_
#define VIDEO_INFO_WRITER_H_

#include <ostream>
#include <string>
#include <cstdint>

enum VideoCodec
{
  CODEC_UNKNOWN,
  CODEC_H264,
  CODEC_HEVC
};

class VideoInfoWriter
{
public:
  VideoInfoWriter();
  ~VideoInfoWriter();
  
  bool analyzeFile(const std::string &filename);
  void writeAnalysis(std::ostream &out, const std::string &filename);
  
private:
  VideoCodec detectCodec(const uint8_t *data, std::size_t size);
  bool analyzeH264(const uint8_t *data, std::size_t size);
  bool analyzeHEVC(const uint8_t *data, std::size_t size);
  
  VideoCodec m_detectedCodec;
  void* m_h264Writer;
  void* m_hevcWriter;
};

#endif