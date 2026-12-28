#include "Params.h"

#include <boost/test/unit_test.hpp>

#include "Hevc.h"
#include "HevcUtils.h"

std::string getSourceDir()
{
  std::string fileName = __FILE__;
  std::size_t pos = fileName.find_last_of("\\/");

  return fileName.substr(0, pos + 1);
}

BOOST_AUTO_TEST_SUITE(ptlNames);

using namespace HEVC;

namespace
{
  ProfileTierLevel makePtl(uint8_t idc)
  {
    ProfileTierLevel ptl;
    ptl.toDefault();
    ptl.general_profile_idc = idc;

    if(idc != 0 && idc < 32)
      ptl.general_profile_compatibility_flag[idc] = 1;

    return ptl;
  }

  void setRextFlags(ProfileTierLevel &ptl, uint8_t max_12bit, uint8_t max_10bit, uint8_t max_8bit,
                    uint8_t max_422chroma, uint8_t max_420chroma, uint8_t max_monochrome,
                    uint8_t intra, uint8_t one_picture_only, uint8_t lower_bit_rate)
  {
    ptl.general_max_12bit_constraint_flag = max_12bit;
    ptl.general_max_10bit_constraint_flag = max_10bit;
    ptl.general_max_8bit_constraint_flag = max_8bit;
    ptl.general_max_422chroma_constraint_flag = max_422chroma;
    ptl.general_max_420chroma_constraint_flag = max_420chroma;
    ptl.general_max_monochrome_constraint_flag = max_monochrome;
    ptl.general_intra_constraint_flag = intra;
    ptl.general_one_picture_only_constraint_flag = one_picture_only;
    ptl.general_lower_bit_rate_constraint_flag = lower_bit_rate;
  }
}

BOOST_AUTO_TEST_CASE(MAIN_FAMILY)
{
  BOOST_CHECK_EQUAL(profileName(makePtl(1)), std::string("Main"));
  BOOST_CHECK_EQUAL(profileName(makePtl(2)), std::string("Main 10"));
  BOOST_CHECK_EQUAL(profileName(makePtl(3)), std::string("Main Still Picture"));

  ProfileTierLevel ptl = makePtl(2);
  ptl.general_one_picture_only_constraint_flag = 1;
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Main 10 Still Picture"));
}

BOOST_AUTO_TEST_CASE(RANGE_EXTENSIONS)
{
  ProfileTierLevel ptl = makePtl(4);
  setRextFlags(ptl, 1, 1, 1, 1, 1, 1, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Monochrome"));

  ptl = makePtl(4);
  setRextFlags(ptl, 1, 0, 0, 1, 1, 1, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Monochrome 12"));

  ptl = makePtl(4);
  setRextFlags(ptl, 1, 0, 0, 1, 1, 0, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Main 12 / Main 4:2:2 12"));

  ptl = makePtl(4);
  setRextFlags(ptl, 1, 1, 0, 0, 0, 0, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Main 4:4:4 10"));

  ptl = makePtl(4);
  setRextFlags(ptl, 1, 1, 1, 0, 0, 0, 1, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Main 4:4:4 Intra"));

  ptl = makePtl(4);
  setRextFlags(ptl, 0, 0, 0, 0, 0, 0, 0, 1, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Main 4:4:4 16 Still Picture"));

  ptl = makePtl(4);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Format Range Extensions (unspecified)"));
}

BOOST_AUTO_TEST_CASE(HIGH_THROUGHPUT_AND_SCC)
{
  ProfileTierLevel ptl = makePtl(5);
  ptl.general_max_14bit_constraint_flag = 1;
  setRextFlags(ptl, 1, 1, 1, 0, 0, 0, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("High Throughput 4:4:4"));

  ptl = makePtl(5);
  setRextFlags(ptl, 0, 0, 0, 0, 0, 0, 1, 0, 0);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("High Throughput 4:4:4 16 Intra"));

  ptl = makePtl(9);
  ptl.general_max_14bit_constraint_flag = 1;
  setRextFlags(ptl, 1, 1, 0, 1, 1, 0, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Screen-Extended Main 10"));

  ptl = makePtl(11);
  ptl.general_max_14bit_constraint_flag = 1;
  setRextFlags(ptl, 1, 1, 1, 0, 0, 0, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Screen-Extended High Throughput 4:4:4"));

  ptl = makePtl(11);
  ptl.general_max_14bit_constraint_flag = 1;
  setRextFlags(ptl, 0, 0, 0, 0, 0, 0, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Screen-Extended High Throughput 4:4:4 14"));
}

BOOST_AUTO_TEST_CASE(MULTIVIEW_SCALABLE_3D)
{
  ProfileTierLevel ptl = makePtl(6);
  setRextFlags(ptl, 1, 1, 1, 1, 1, 0, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Multiview Main"));

  ptl = makePtl(6);
  setRextFlags(ptl, 1, 1, 0, 1, 1, 0, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Multiview Main 10"));

  ptl = makePtl(7);
  setRextFlags(ptl, 1, 1, 1, 1, 1, 0, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Scalable Main"));

  ptl = makePtl(8);
  setRextFlags(ptl, 1, 1, 1, 1, 1, 0, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("3D Main"));

  ptl = makePtl(10);
  ptl.general_max_14bit_constraint_flag = 1;
  setRextFlags(ptl, 1, 1, 1, 1, 1, 1, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Scalable Monochrome"));

  ptl = makePtl(12);
  setRextFlags(ptl, 1, 1, 1, 1, 1, 0, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Multiview Extended"));

  ptl = makePtl(13);
  setRextFlags(ptl, 1, 1, 0, 1, 1, 0, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Multiview Extended 10"));

  ptl = makePtl(14);
  ptl.general_max_14bit_constraint_flag = 1;
  setRextFlags(ptl, 1, 1, 1, 1, 1, 1, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Multiview Monochrome"));

  ptl = makePtl(14);
  setRextFlags(ptl, 0, 0, 0, 1, 1, 1, 0, 0, 1);
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Multiview Monochrome 16"));
}

BOOST_AUTO_TEST_CASE(UNKNOWN_AND_COMPAT_FALLBACK)
{
  BOOST_CHECK_EQUAL(profileName(makePtl(15)), std::string("Unknown (idc 15)"));
  BOOST_CHECK_EQUAL(profileName(makePtl(200)), std::string("Unknown (idc 200)"));

  ProfileTierLevel ptl;
  ptl.toDefault();
  ptl.general_profile_compatibility_flag[1] = 1;
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Main"));

  ptl.toDefault();
  ptl.general_profile_compatibility_flag[2] = 1;
  BOOST_CHECK_EQUAL(profileName(ptl), std::string("Main 10"));
}

BOOST_AUTO_TEST_CASE(LEVEL_NAMES)
{
  BOOST_CHECK_EQUAL(levelName(0), std::string("0"));
  BOOST_CHECK_EQUAL(levelName(30), std::string("1"));
  BOOST_CHECK_EQUAL(levelName(63), std::string("2.1"));
  BOOST_CHECK_EQUAL(levelName(93), std::string("3.1"));
  BOOST_CHECK_EQUAL(levelName(120), std::string("4"));
  BOOST_CHECK_EQUAL(levelName(123), std::string("4.1"));
  BOOST_CHECK_EQUAL(levelName(156), std::string("5.2"));
  BOOST_CHECK_EQUAL(levelName(186), std::string("6.2"));
  BOOST_CHECK_EQUAL(levelName(189), std::string("6.3"));
  BOOST_CHECK_EQUAL(levelName(210), std::string("7"));
  BOOST_CHECK_EQUAL(levelName(213), std::string("7.1"));
  BOOST_CHECK_EQUAL(levelName(216), std::string("7.2"));
  BOOST_CHECK_EQUAL(levelName(255), std::string("8.5"));
}

BOOST_AUTO_TEST_SUITE_END();
