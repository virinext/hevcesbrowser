#ifndef H264_INFO_WRITER_H_
#define H264_INFO_WRITER_H_

#include <H264Parser.h>

#include <vector>
#include <map>
#include <ostream>

class H264InfoWriter: public H264::Parser::Consumer
{
  public:
    virtual void onNALUnit(std::shared_ptr<H264::NALUnit> pNALUnit, const H264::Parser::Info *pInfo);
    virtual void onWarning(const std::string &warning, const H264::Parser::Info *pInfo, H264::Parser::WarningType) {};

    void write(std::ostream &out);

  protected:

    struct NALUInfo
    {
      std::shared_ptr<H264::NALUnit>     m_pNALUnit;
      H264::Parser::Info                 m_info;
    };

    virtual void writeNALHeader(const NALUInfo& naluInfo, std::ostream &out);
    virtual void writeSPS(std::shared_ptr<H264::SPS> pSPS, std::ostream &out);
    virtual void writePPS(std::shared_ptr<H264::PPS> pPPS, std::ostream &out);
    virtual void writeSlice(std::shared_ptr<H264::Slice> pSlice, std::ostream &out);
    virtual void writeAUD(std::shared_ptr<H264::AUD> pAUD, std::ostream &out);
    virtual void writeSEI(std::shared_ptr<H264::SEI> pSEI, std::ostream &out);

    virtual void writeVuiParameters(const H264::VuiParameters &vui, std::ostream &out, const std::string &prefix);
    virtual void writeHrdParameters(const H264::HrdParameters &hrd, std::ostream &out, const std::string &prefix);

    std::vector<NALUInfo>    m_nalus;

    std::map<uint32_t, std::shared_ptr<H264::SPS> >          m_spsMap;
    std::map<uint32_t, std::shared_ptr<H264::PPS> >          m_ppsMap;

};


#endif