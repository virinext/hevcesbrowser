#include "VideoParser.h"
#include <HevcUtils.h>
#include <H264Utils.h>
#include <vector>
#include <algorithm>
#include <memory>

// HEVC NAL Unit Type to String Function
std::string hevcNALUnitTypeToString(HEVC::NALUnitType type)
{
    switch(type)
    {
        case HEVC::NAL_TRAIL_N: return "TRAIL_N";
        case HEVC::NAL_TRAIL_R: return "TRAIL_R";
        case HEVC::NAL_TSA_N: return "TSA_N";
        case HEVC::NAL_TSA_R: return "TSA_R";
        case HEVC::NAL_STSA_N: return "STSA_N";
        case HEVC::NAL_STSA_R: return "STSA_R";
        case HEVC::NAL_RADL_N: return "RADL_N";
        case HEVC::NAL_RADL_R: return "RADL_R";
        case HEVC::NAL_RASL_N: return "RASL_N";
        case HEVC::NAL_RASL_R: return "RASL_R";
        case HEVC::NAL_BLA_W_LP: return "BLA_W_LP";
        case HEVC::NAL_BLA_W_RADL: return "BLA_W_RADL";
        case HEVC::NAL_BLA_N_LP: return "BLA_N_LP";
        case HEVC::NAL_IDR_W_RADL: return "IDR_W_RADL";
        case HEVC::NAL_IDR_N_LP: return "IDR_N_LP";
        case HEVC::NAL_CRA_NUT: return "CRA_NUT";
        case HEVC::NAL_IRAP_VCL23: return "IRAP_VCL23";
        case HEVC::NAL_VPS: return "VPS";
        case HEVC::NAL_SPS: return "SPS";
        case HEVC::NAL_PPS: return "PPS";
        case HEVC::NAL_AUD: return "AUD";
        case HEVC::NAL_EOS_NUT: return "EOS_NUT";
        case HEVC::NAL_EOB_NUT: return "EOB_NUT";
        case HEVC::NAL_FD_NUT: return "FD_NUT";
        case HEVC::NAL_SEI_PREFIX: return "SEI_PREFIX";
        case HEVC::NAL_SEI_SUFFIX: return "SEI_SUFFIX";
        default: return "UNKNOWN";
    }
}

// HEVCNALUnitWrapper implementation
std::string HEVCNALUnitWrapper::getTypeName() const
{
    return hevcNALUnitTypeToString(m_pNALUnit->m_nalHeader.type);
}

// H264NALUnitWrapper implementation
std::string H264NALUnitWrapper::getTypeName() const
{
    return H264::H264Utils::NALUnitTypeToString(m_pNALUnit->m_nalHeader.nal_unit_type);
}

// HEVC Consumer Adapter
class HEVCConsumerAdapter : public HEVC::Parser::Consumer
{
public:
    HEVCConsumerAdapter(VideoParserConsumer* consumer) : m_consumer(consumer) {}
    
    void onNALUnit(std::shared_ptr<HEVC::NALUnit> pNALUnit, const HEVC::Parser::Info* pInfo) override
    {
        if (m_consumer && pInfo)
        {
            auto wrapper = std::make_shared<HEVCNALUnitWrapper>(pNALUnit);
            VideoParserInfo info(*pInfo);
            m_consumer->onVideoNALUnit(wrapper, info);
        }
    }
    
    void onWarning(const std::string& warning, const HEVC::Parser::Info* pInfo, HEVC::Parser::WarningType) override
    {
        if (m_consumer && pInfo)
        {
            VideoParserInfo info(*pInfo);
            m_consumer->onVideoWarning(warning, info);
        }
    }
    
private:
    VideoParserConsumer* m_consumer;
};

// H.264 Consumer Adapter
class H264ConsumerAdapter : public H264::Parser::Consumer
{
public:
    H264ConsumerAdapter(VideoParserConsumer* consumer) : m_consumer(consumer) {}
    
    void onNALUnit(std::shared_ptr<H264::NALUnit> pNALUnit, const H264::Parser::Info* pInfo) override
    {
        if (m_consumer && pInfo)
        {
            auto wrapper = std::make_shared<H264NALUnitWrapper>(pNALUnit);
            VideoParserInfo info(*pInfo);
            m_consumer->onVideoNALUnit(wrapper, info);
        }
    }
    
    void onWarning(const std::string& warning, const H264::Parser::Info* pInfo, H264::Parser::WarningType) override
    {
        if (m_consumer && pInfo)
        {
            VideoParserInfo info(*pInfo);
            m_consumer->onVideoWarning(warning, info);
        }
    }
    
private:
    VideoParserConsumer* m_consumer;
};

// VideoParser implementation
class VideoParser::Impl
{
public:
    VideoCodec m_currentCodec = VideoCodec::UNKNOWN;
    HEVC::Parser* m_pHEVCParser = nullptr;
    H264::Parser* m_pH264Parser = nullptr;
    
    std::vector<VideoParserConsumer*> m_consumers;
    std::vector<HEVCConsumerAdapter*> m_hevcAdapters;
    std::vector<H264ConsumerAdapter*> m_h264Adapters;
    
    ~Impl()
    {
        // Clean up adapters
        for (auto adapter : m_hevcAdapters)
        {
            delete adapter;
        }
        for (auto adapter : m_h264Adapters)
        {
            delete adapter;
        }
        
        // Release parsers
        if (m_pHEVCParser)
        {
            HEVC::Parser::release(m_pHEVCParser);
        }
        if (m_pH264Parser)
        {
            H264::Parser::release(m_pH264Parser);
        }
    }
};

VideoParser::VideoParser() : m_pImpl(new Impl())
{
}

VideoParser::~VideoParser()
{
    delete m_pImpl;
}

VideoCodec VideoParser::detectCodec(const uint8_t* data, std::size_t size)
{
    if (size < 6) return VideoCodec::UNKNOWN;
    
    // Limit search range to improve performance
    std::size_t searchLimit = std::min(size, static_cast<std::size_t>(4096));
    
    // Search for NAL unit start code
    for (std::size_t i = 0; i <= searchLimit - 5; ++i)
    {
        if (data[i] == 0x00 && data[i+1] == 0x00 && data[i+2] == 0x00 && data[i+3] == 0x01)
        {
            if (i + 5 < searchLimit)
            {
                uint8_t nalHeader1 = data[i + 4];
                
                // HEVC detection: NAL unit type in bits 1-6
                uint8_t hevcType = (nalHeader1 >> 1) & 0x3F;
                
                // Prioritize HEVC-specific parameter set NAL unit types (most reliable identification method)
                if (hevcType == 32 || hevcType == 33 || hevcType == 34)  // VPS, SPS, PPS
                {
                    return VideoCodec::HEVC;
                }
                
                // H.264 detection: NAL unit type in low 5 bits
                uint8_t h264Type = nalHeader1 & 0x1F;
                
                // Prioritize H.264-specific parameter set NAL unit types (most reliable identification method)
                if (h264Type == 7 || h264Type == 8)     // SPS, PPS
                {
                    return VideoCodec::H264;
                }
                
                // Secondary check: other HEVC NAL unit types
                if (hevcType == 39 || hevcType == 40 ||                    // SEI
                    (hevcType >= 16 && hevcType <= 21))                   // IDR/CRA slices
                {
                    return VideoCodec::HEVC;
                }
                
                // Secondary check: other H.264 NAL unit types
                if (h264Type == 5 || h264Type == 6 || h264Type == 9)     // IDR slice, SEI, AUD
                {
                    return VideoCodec::H264;
                }
            }
        }
    }
    
    return VideoCodec::UNKNOWN;
}

bool VideoParser::setCodec(VideoCodec codec)
{
    if (m_pImpl->m_currentCodec == codec) return true;
    
    // Clean up existing parsers
    if (m_pImpl->m_pHEVCParser)
    {
        HEVC::Parser::release(m_pImpl->m_pHEVCParser);
        m_pImpl->m_pHEVCParser = nullptr;
    }
    if (m_pImpl->m_pH264Parser)
    {
        H264::Parser::release(m_pImpl->m_pH264Parser);
        m_pImpl->m_pH264Parser = nullptr;
    }
    
    m_pImpl->m_hevcAdapters.clear();
    m_pImpl->m_h264Adapters.clear();
    
    // Create new parsers
    if (codec == VideoCodec::HEVC)
    {
        m_pImpl->m_pHEVCParser = HEVC::Parser::create();
        if (!m_pImpl->m_pHEVCParser) return false;
        
        // Create adapters for each consumer
        for (auto consumer : m_pImpl->m_consumers)
        {
            HEVCConsumerAdapter* adapter = new HEVCConsumerAdapter(consumer);
            m_pImpl->m_pHEVCParser->addConsumer(adapter);
            m_pImpl->m_hevcAdapters.push_back(adapter);
        }
    }
    else if (codec == VideoCodec::H264)
    {
        m_pImpl->m_pH264Parser = H264::Parser::create();
        if (!m_pImpl->m_pH264Parser) return false;
        
        // Create adapters for each consumer
        for (auto consumer : m_pImpl->m_consumers)
        {
            H264ConsumerAdapter* adapter = new H264ConsumerAdapter(consumer);
            m_pImpl->m_pH264Parser->addConsumer(adapter);
            m_pImpl->m_h264Adapters.push_back(adapter);
        }
    }
    else
    {
        return false;
    }
    
    m_pImpl->m_currentCodec = codec;
    return true;
}

void VideoParser::addConsumer(VideoParserConsumer* consumer)
{
    if (std::find(m_pImpl->m_consumers.begin(), m_pImpl->m_consumers.end(), consumer) != m_pImpl->m_consumers.end())
        return; // Consumer already exists
    
    m_pImpl->m_consumers.push_back(consumer);
    
    // If a parser already exists, add the adapter
    if (m_pImpl->m_pHEVCParser)
    {
        HEVCConsumerAdapter* adapter = new HEVCConsumerAdapter(consumer);
        m_pImpl->m_pHEVCParser->addConsumer(adapter);
        m_pImpl->m_hevcAdapters.push_back(adapter);
    }
    if (m_pImpl->m_pH264Parser)
    {
        H264ConsumerAdapter* adapter = new H264ConsumerAdapter(consumer);
        m_pImpl->m_pH264Parser->addConsumer(adapter);
        m_pImpl->m_h264Adapters.push_back(adapter);
    }
}

void VideoParser::removeConsumer(VideoParserConsumer* consumer)
{
    auto it = std::find(m_pImpl->m_consumers.begin(), m_pImpl->m_consumers.end(), consumer);
    if (it != m_pImpl->m_consumers.end())
    {
        m_pImpl->m_consumers.erase(it);
        
        // Remove the corresponding adapter
        // Note: This simplification assumes that the adapter list is in the same order as the consumer list
        m_pImpl->m_hevcAdapters.clear();
        m_pImpl->m_h264Adapters.clear();
        
        // Recreate adapters
        if (m_pImpl->m_pHEVCParser)
        {
            for (auto cons : m_pImpl->m_consumers)
            {
                auto adapter = new HEVCConsumerAdapter(cons);
                m_pImpl->m_pHEVCParser->addConsumer(adapter);
                m_pImpl->m_hevcAdapters.push_back(adapter);
            }
        }
        if (m_pImpl->m_pH264Parser)
        {
            for (auto cons : m_pImpl->m_consumers)
            {
            auto adapter = new H264ConsumerAdapter(cons);
                m_pImpl->m_pH264Parser->addConsumer(adapter);
                m_pImpl->m_h264Adapters.push_back(adapter);
            }
        }
    }
}

std::size_t VideoParser::process(const uint8_t* data, std::size_t size, std::size_t position)
{
    if (m_pImpl->m_currentCodec == VideoCodec::HEVC && m_pImpl->m_pHEVCParser)
    {
        return m_pImpl->m_pHEVCParser->process(data, size, position);
    }
    else if (m_pImpl->m_currentCodec == VideoCodec::H264 && m_pImpl->m_pH264Parser)
    {
        return m_pImpl->m_pH264Parser->process(data, size, position);
    }
    
    return 0;
}