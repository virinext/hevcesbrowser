#ifndef H264_PARSER_IMPL
#define H264_PARSER_IMPL

#include "H264Parser.h"
#include "BitstreamReader.h"

#include <map>
#include <list>
#include <memory>

namespace H264
{
  class H264ParserImpl: public Parser
  {
    public:
      virtual std::size_t process(const uint8_t *pdata, std::size_t size, std::size_t offset = 0);

      virtual void addConsumer(Consumer *pconsumer);
      virtual void releaseConsumer(Consumer *pconsumer);

    protected:
      void processNALUnit(const uint8_t *pdata, std::size_t size, const Parser::Info &info);
      void processNALUnitHeader(BitstreamReader &bs, NALHeader* header);
      void processSPS(std::shared_ptr<SPS> psps, BitstreamReader &bs, const Parser::Info &info);
      void processPPS(std::shared_ptr<PPS> ppps, BitstreamReader &bs, const Parser::Info &info);
      void processSlice(std::shared_ptr<Slice> pslice, BitstreamReader &bs, const Parser::Info &info);
      void processAUD(std::shared_ptr<AUD> paud, BitstreamReader &bs, const Parser::Info &info);
      void processSEI(std::shared_ptr<SEI> psei, BitstreamReader &bs, const Parser::Info &info);
      void processSliceHeader(std::shared_ptr<Slice> pslice, BitstreamReader &bs, const Parser::Info &info);
      
      VuiParameters processVuiParameters(BitstreamReader &bs);
      HrdParameters processHrdParameters(BitstreamReader &bs);

      void onWarning(const std::string &warning, const Info *pInfo, WarningType type);

      std::map<uint32_t, std::shared_ptr<SPS> >          m_spsMap;
      std::map<uint32_t, std::shared_ptr<PPS> >          m_ppsMap;
      std::shared_ptr<Slice>                             m_lastSlice;

      std::list<Consumer *>          m_consumers;
  };
}

#endif