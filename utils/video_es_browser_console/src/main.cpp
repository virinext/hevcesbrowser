#include <iostream>
#include <fstream>

#include <boost/program_options.hpp>

#include "VideoInfoWriter.h"

int main(int argc, char **argv)
{
  namespace po = boost::program_options;
  try
  {
    po::options_description desc("Video Elementary Stream Browser - Supports both H.264 and H.265/HEVC");
    desc.add_options()
      ("help,h", "produce help message")
      ("input,i", po::value<std::string>(), "path to input video elementary stream file")
      ("output,o", po::value<std::string>(), "path to output analysis file (optional, defaults to stdout)")
    ;

    po::variables_map vm;
    po::store(po::parse_command_line(argc, argv, desc), vm);
    po::notify(vm);

    if (vm.count("help"))
    {
      std::cout << desc << "\n";
      std::cout << "\nSupported formats:\n";
      std::cout << "  - H.264/AVC elementary streams (.h264, .264)\n";
      std::cout << "  - H.265/HEVC elementary streams (.h265, .hevc)\n";
      std::cout << "\nExample usage:\n";
      std::cout << "  " << argv[0] << " -i video.h264\n";
      std::cout << "  " << argv[0] << " -i video.hevc -o analysis.txt\n";
      return 0;
    }

    if(!vm.count("input"))
    {
      std::cerr << "Error: Input file is required.\n\n";
      std::cout << desc << "\n";
      return 1;
    }

    std::string inputFile = vm["input"].as<std::string>();
    
    std::ostream *pout = &std::cout;
    std::ofstream fileOut;

    if(vm.count("output"))
    {
      std::string outputFile = vm["output"].as<std::string>();
      fileOut.open(outputFile.c_str());
      if(!fileOut.good())
      {
        std::cerr << "Error: Cannot open output file '" << outputFile << "' for writing" << std::endl;
        return 2;
      }
      pout = &fileOut;
    }

    VideoInfoWriter analyzer;
    
    std::cout << "Analyzing file: " << inputFile << std::endl;
    std::cout << "Detecting codec..." << std::endl;
    
    if(!analyzer.analyzeFile(inputFile))
    {
      std::cerr << "Error: Failed to analyze file '" << inputFile << "'" << std::endl;
      return 3;
    }
    
    std::cout << "Analysis complete. Writing results..." << std::endl;
    analyzer.writeAnalysis(*pout, inputFile);
    
    if(vm.count("output"))
    {
      std::cout << "Results written to: " << vm["output"].as<std::string>() << std::endl;
    }
  }
  catch(std::exception& e) 
  {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  }
  catch(...) 
  {
    std::cerr << "Unknown error occurred!\n";
    return 1;
  }

  return 0;
}