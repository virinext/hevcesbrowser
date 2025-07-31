#include "H264Parser.h"
#include "H264ParserImpl.h"

using namespace H264;

Parser::~Parser()
{

}

Parser *Parser::create()
{
  return new H264ParserImpl;
}

void Parser::release(Parser *pparser)
{
  delete pparser;
}