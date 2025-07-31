#include <boost/test/unit_test.hpp>

#include <H264Parser.h>
#include <H264.h>

#include "Params.h"

#include <fstream>
#include <iostream>

using namespace H264;

class Consumer: public Parser::Consumer
{
public:
  struct NALUInfo
  {
    std::shared_ptr<NALUnit>     m_pnalu;
    Parser::Info                 m_info;
  };

  virtual void onNALUnit(std::shared_ptr<NALUnit> pNALUnit, const Parser::Info *pInfo)
  {
    NALUInfo naluInfo;
    naluInfo.m_pnalu = pNALUnit;
    naluInfo.m_info = *pInfo;
    m_nalus.push_back(naluInfo);
  }

  virtual void onWarning(const std::string &warning, const Parser::Info *pInfo, Parser::WarningType)
  {
    std::cout << "Warning: " << warning << std::endl;
  }

  std::vector<NALUInfo>    m_nalus;
};

BOOST_AUTO_TEST_CASE(BASIC_PARSING)
{
  Parser *pparser = Parser::create();

  Consumer consumer;

  pparser -> addConsumer(&consumer);

  // Simple test data with SPS NAL unit
  uint8_t testData[] = {
    0x00, 0x00, 0x00, 0x01, // Start code
    0x67, // NAL header (SPS)
    0x42, 0x00, 0x1E, // profile_idc, constraints, level_idc
    0xFF, 0xE1, 0x00, 0x18, // More SPS data (simplified)
    0x00, 0x00, 0x00, 0x01, // Next start code
    0x68, // NAL header (PPS)
    0xCE, 0x3C, 0x80 // PPS data (simplified)
  };

  pparser -> process(testData, sizeof(testData));

  pparser -> releaseConsumer(&consumer);
  Parser::release(pparser);

  BOOST_CHECK(consumer.m_nalus.size() >= 1);
  if(consumer.m_nalus.size() >= 1)
  {
    BOOST_CHECK_EQUAL(consumer.m_nalus[0].m_pnalu -> getType(), NAL_SPS);
  }
}