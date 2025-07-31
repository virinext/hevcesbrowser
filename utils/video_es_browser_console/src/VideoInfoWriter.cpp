#include "VideoInfoWriter.h"
#include "H264InfoWriter.h"
#include "../../hevc_es_browser_console/src/HEVCInfoWriter.h"

#include <H264Parser.h>
#include <HevcParser.h>

#include <fstream>
#include <iostream>

VideoInfoWriter::VideoInfoWriter()
  : m_detectedCodec(CODEC_UNKNOWN)
  , m_h264Writer(nullptr)
  , m_hevcWriter(nullptr)
{
}

VideoInfoWriter::~VideoInfoWriter()
{
  if(m_h264Writer)
    delete static_cast<H264InfoWriter*>(m_h264Writer);
  if(m_hevcWriter)
    delete static_cast<HEVCInfoWriter*>(m_hevcWriter);
}

bool VideoInfoWriter::analyzeFile(const std::string &filename)
{
  std::ifstream in(filename.c_str(), std::ios_base::binary);
  if(!in.good())
  {
    std::cerr << "Cannot open file: " << filename << std::endl;
    return false;
  }

  in.seekg(0, std::ios::end);
  std::size_t size = in.tellg();
  in.seekg(0, std::ios::beg);

  if(size == 0)
  {
    std::cerr << "File is empty: " << filename << std::endl;
    return false;
  }

  char *pdata = new char[size];
  if(!pdata)
  {
    std::cerr << "Memory allocation failed" << std::endl;
    return false;
  }

  in.read(pdata, size);
  std::size_t actualSize = in.gcount();

  // Detect codec
  m_detectedCodec = detectCodec((const uint8_t*)pdata, actualSize);

  bool success = false;
  switch(m_detectedCodec)
  {
    case CODEC_H264:
      success = analyzeH264((const uint8_t*)pdata, actualSize);
      break;
    case CODEC_HEVC:
      success = analyzeHEVC((const uint8_t*)pdata, actualSize);
      break;
    default:
      std::cerr << "Unknown or unsupported codec" << std::endl;
      break;
  }

  delete[] pdata;
  return success;
}

VideoCodec VideoInfoWriter::detectCodec(const uint8_t *data, std::size_t size)
{
  // Look for NAL unit start codes and analyze the first few NAL units
  for(std::size_t pos = 0; pos + 4 < size; pos++)
  {
    bool naluFound = false;
    std::size_t startOffset = 0;
    
    if(data[pos] == 0 && data[pos+1] == 0 && data[pos+2] == 1)
    {
      naluFound = true;
      startOffset = 3;
    }
    else if(data[pos] == 0 && data[pos+1] == 0 && data[pos+2] == 0 && data[pos+3] == 1)
    {
      naluFound = true;
      startOffset = 4;
    }
    
    if(naluFound && pos + startOffset < size)
    {
      uint8_t nalHeader = data[pos + startOffset];
      
      // H.264 NAL unit type is in bits 0-4
      uint8_t h264NalType = nalHeader & 0x1F;
      
      // HEVC NAL unit type is in bits 1-6 (shifted right by 1)
      uint8_t hevcNalType = (nalHeader >> 1) & 0x3F;
      
      // Check for H.264 specific NAL types
      if(h264NalType == 7 || h264NalType == 8 || h264NalType == 5 || h264NalType == 1)
      {
        return CODEC_H264;
      }
      
      // Check for HEVC specific NAL types
      if(hevcNalType == 32 || hevcNalType == 33 || hevcNalType == 34 || 
         hevcNalType == 19 || hevcNalType == 20 || hevcNalType == 21)
      {
        return CODEC_HEVC;
      }
    }
  }
  
  return CODEC_UNKNOWN;
}

bool VideoInfoWriter::analyzeH264(const uint8_t *data, std::size_t size)
{
  H264::Parser *pparser = H264::Parser::create();
  if(!pparser)
    return false;

  m_h264Writer = new H264InfoWriter();
  H264InfoWriter* writer = static_cast<H264InfoWriter*>(m_h264Writer);
  
  pparser->addConsumer(writer);
  
  try
  {
    pparser->process(data, size);
  }
  catch(const std::exception& e)
  {
    std::cerr << "H.264 parsing error: " << e.what() << std::endl;
    pparser->releaseConsumer(writer);
    H264::Parser::release(pparser);
    return false;
  }
  
  pparser->releaseConsumer(writer);
  H264::Parser::release(pparser);
  return true;
}

bool VideoInfoWriter::analyzeHEVC(const uint8_t *data, std::size_t size)
{
  HEVC::Parser *pparser = HEVC::Parser::create();
  if(!pparser)
    return false;

  m_hevcWriter = new HEVCInfoWriter();
  HEVCInfoWriter* writer = static_cast<HEVCInfoWriter*>(m_hevcWriter);
  
  pparser->addConsumer(writer);
  
  try
  {
    pparser->process(data, size);
  }
  catch(const std::exception& e)
  {
    std::cerr << "HEVC parsing error: " << e.what() << std::endl;
    pparser->releaseConsumer(writer);
    HEVC::Parser::release(pparser);
    return false;
  }
  
  pparser->releaseConsumer(writer);
  HEVC::Parser::release(pparser);
  return true;
}

void VideoInfoWriter::writeAnalysis(std::ostream &out, const std::string &filename)
{
  out << filename << std::endl;
  out << "=======================" << std::endl;
  
  switch(m_detectedCodec)
  {
    case CODEC_H264:
      out << "Detected codec: H.264/AVC" << std::endl;
      if(m_h264Writer)
      {
        H264InfoWriter* writer = static_cast<H264InfoWriter*>(m_h264Writer);
        writer->write(out);
      }
      break;
      
    case CODEC_HEVC:
      out << "Detected codec: H.265/HEVC" << std::endl;
      if(m_hevcWriter)
      {
        HEVCInfoWriter* writer = static_cast<HEVCInfoWriter*>(m_hevcWriter);
        writer->write(out);
      }
      break;
      
    default:
      out << "Unknown or unsupported codec" << std::endl;
      break;
  }
}