HEVCESBrowser
==========

HEVCESBrowser is a tool for analyzing HEVC(H.265) and H.264 bitstreams.


This application displays syntax elements of HEVC and H.264 elementary streams. Input file for HEVCESBrowser should be unmuxed elementary stream. If analysis of the video in any type of container (e.g. in .ts or .mp4 files) is needed, preliminary demuxing is required. 

For HEVC streams, you can use ffmpeg for demuxing: `ffmpeg -i your_file -vcodec copy -an video.h265`

For H.264 streams, you can use ffmpeg for demuxing: `ffmpeg -i your_file -vcodec copy -an video.h264`

There are gui and cli applications in this product.

## Features

- **HEVC (H.265) Support**: Complete analysis of HEVC elementary streams including VPS, SPS, PPS, Slice headers, SEI messages, and more
- **H.264 Support**: Comprehensive analysis of H.264 elementary streams including SPS, PPS, Slice headers, AUD, SEI messages with detailed syntax information
- **Detailed Syntax Display**: Shows all syntax elements with meaningful descriptions and calculated values
- **Cross-Platform**: Available for Windows, macOS, and Linux
- **Multiple Interfaces**: Both GUI and command-line applications available


Current building status: [![Build Status](https://travis-ci.org/virinext/hevcesbrowser.svg)](https://travis-ci.org/virinext/hevcesbrowser)

Prebuilt binaries
-----

Prebuilt binaries for windows are available.

[Latest Release](https://github.com/virinext/hevcesbrowser/releases/latest)



Gui
-----

![alt tag](https://cloud.githubusercontent.com/assets/10683398/6995983/2f0a3974-db20-11e4-8d8f-cd6db7a954c4.png)


Building requirements:
-----

* boost (for testing only)

* qt5
  - brew: `brew install qt5`


Building:
-----

```bash
cd hevcesbrowser

git submodule init && git submodule update

mkdir project

cd project

cmake ../

make

cd ../utils/hevc_es_browser_gui/

qmake hevc_es_browser_gui.pro

make gitinfo

make
```

## Project Structure

The project includes the following main components:

- **hevcparser/**: HEVC (H.265) bitstream parser library
- **h264parser/**: H.264 bitstream parser library  
- **utils/hevc_es_browser_gui/**: Qt-based GUI application
- **utils/hevc_es_browser_console/**: Command-line application
- **utils/video_es_browser_console/**: Unified video stream browser

## Supported Formats

- **HEVC (H.265)**: All NAL unit types including VPS, SPS, PPS, Slice headers, SEI messages
- **H.264**: All NAL unit types including SPS, PPS, Slice headers, AUD, SEI messages with comprehensive syntax analysis

