#ifndef VIDEO_PARSER_H_
#define VIDEO_PARSER_H_

#include <memory>
#include <string>
#include <cstdint>
#include <vector>

#include <HevcParser.h>
#include <H264Parser.h>

enum class VideoCodec
{
    UNKNOWN,
    H264,
    HEVC
};

// Unified NAL Unit Base Class
class VideoNALUnit
{
public:
    virtual ~VideoNALUnit() = default;
    virtual VideoCodec getCodec() const = 0;
    virtual std::string getTypeName() const = 0;
    virtual uint32_t getSize() const = 0;
};

// HEVC NAL Unit Wrapper
class HEVCNALUnitWrapper : public VideoNALUnit
{
public:
    HEVCNALUnitWrapper(std::shared_ptr<HEVC::NALUnit> pNALUnit) : m_pNALUnit(pNALUnit) {}
    
    VideoCodec getCodec() const override { return VideoCodec::HEVC; }
    std::string getTypeName() const override;
    uint32_t getSize() const override { return 0; } // Size not available in NAL header
    
    std::shared_ptr<HEVC::NALUnit> getHEVCNALUnit() const { return m_pNALUnit; }
    
private:
    std::shared_ptr<HEVC::NALUnit> m_pNALUnit;
};

// H.264 NAL Unit Wrapper
class H264NALUnitWrapper : public VideoNALUnit
{
public:
    H264NALUnitWrapper(std::shared_ptr<H264::NALUnit> pNALUnit) : m_pNALUnit(pNALUnit) {}
    
    VideoCodec getCodec() const override { return VideoCodec::H264; }
    std::string getTypeName() const override;
    uint32_t getSize() const override { return 0; } // Size not available in NAL header
    
    std::shared_ptr<H264::NALUnit> getH264NALUnit() const { return m_pNALUnit; }
    
private:
    std::shared_ptr<H264::NALUnit> m_pNALUnit;
};

// Unified Parser Info
struct VideoParserInfo
{
    std::size_t m_position;
    VideoCodec m_codec;
    
    // Default constructor (required for Qt metatype system)
    VideoParserInfo()
        : m_position(0)
        , m_codec(VideoCodec::UNKNOWN) {}
    
    // Convert from HEVC::Parser::Info
    VideoParserInfo(const HEVC::Parser::Info& info)
        : m_position(info.m_position)
        , m_codec(VideoCodec::HEVC) {}
    
    // Convert from H264::Parser::Info
    VideoParserInfo(const H264::Parser::Info& info)
        : m_position(info.m_position)
        , m_codec(VideoCodec::H264) {}
};

// Unified Consumer Interface
class VideoParserConsumer
{
public:
    virtual ~VideoParserConsumer() = default;
    virtual void onVideoNALUnit(std::shared_ptr<VideoNALUnit> pNALUnit, const VideoParserInfo& info) = 0;
    virtual void onVideoWarning(const std::string& warning, const VideoParserInfo& info) = 0;
};

// Unified Video Parser
class VideoParser
{
public:
    VideoParser();
    ~VideoParser();
    
    VideoCodec detectCodec(const uint8_t* data, std::size_t size);
    bool setCodec(VideoCodec codec);
    
    void addConsumer(VideoParserConsumer* consumer);
    void removeConsumer(VideoParserConsumer* consumer);
    
    std::size_t process(const uint8_t* data, std::size_t size, std::size_t position);
    
private:
    class Impl;
    Impl* m_pImpl;
};

#endif // VIDEO_PARSER_H_