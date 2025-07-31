#include "Params.h"

#include <boost/filesystem.hpp>

std::string getSourceDir()
{
  boost::filesystem::path full_path(boost::filesystem::current_path());
  return full_path.string() + "/h264parser/tests";
}